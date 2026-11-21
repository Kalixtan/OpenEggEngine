#include "save_data.h"
#include <filesystem>
#include <fstream>
#include <sstream>
#include <cstdio>
#include <limits>
#include <mutex>
#include <unordered_map>
#include <utility>
#include <vector>
#include <zlib.h>

#if defined(__linux__)
#include <unistd.h>
#include <limits.h>
#elif defined(_WIN32)
#include <windows.h>
#ifdef DeleteFile
#undef DeleteFile // Win32's encoding alias collides with SaveData::DeleteFile.
#endif
#endif

namespace fs = std::filesystem;

namespace {

// Directory the running executable lives in. /proc/self/exe (Linux) /
// GetModuleFileName (Windows) rather than argv[0] or getcwd(): whatever
// launched this (a shell in some other directory, a debugger, a desktop
// shortcut) shouldn't change where save data ends up -- "next to the exe"
// has to mean the exe's real location, not "wherever the process happened
// to start".
fs::path ExeDir() {
#if defined(__linux__)
    char buf[PATH_MAX];
    ssize_t n = readlink("/proc/self/exe", buf, sizeof(buf) - 1);
    if (n > 0) {
        buf[n] = '\0';
        return fs::path(buf).parent_path();
    }
#elif defined(_WIN32)
    std::wstring buf(32768, L'\0');
    DWORD n = GetModuleFileNameW(nullptr, buf.data(), (DWORD)buf.size());
    if (n > 0 && n < buf.size()) {
        buf.resize(n);
        return fs::path(buf).parent_path();
    }
#endif
    // Fallback (macOS, or either lookup above failing) -- current directory
    // is at least deterministic for a given launch, if not ideal.
    std::error_code ec;
    fs::path cwd = fs::current_path(ec);
    return ec ? fs::path(".") : cwd;
}

} // namespace

namespace SaveData {

namespace {
std::unordered_map<std::string, std::string> g_transient;
std::recursive_mutex g_saveDataMutex;

enum class LegacyKind { String, CompressedString, Screenshot };

struct LegacySaveRequest {
    std::string path;
    std::string bytes;
    int area = 0;
    LegacyKind kind = LegacyKind::String;
};

std::vector<LegacySaveRequest> g_legacyRequests;
bool g_legacySaveLocked = false;

std::string NormalizeLegacyFilename(std::string filename) {
    const auto replaceSuffix = [&filename](const char* suffix,
                                           const char* replacement) {
        const size_t at = filename.find(suffix);
        if (at != std::string::npos)
            filename.replace(at, std::char_traits<char>::length(suffix), replacement);
    };

    // Retail rewrites these compressed serialization suffixes before applying
    // its fixed-width save-name rules.
    if (filename.find(".xml.z") != std::string::npos)
        replaceSuffix(".xml.z", ".zml");
    else
        replaceSuffix(".json.z", ".zsn");

    for (char& c : filename) {
        const unsigned char byte = static_cast<unsigned char>(c);
        if (byte >= 'a' && byte <= 'z') {
            c = static_cast<char>(byte - ('a' - 'A'));
        } else if (!((byte >= 'A' && byte <= 'Z') ||
                     (byte >= '0' && byte <= '9') || byte == '.')) {
            c = '_';
        }
    }

    size_t dot = filename.rfind('.');
    if (dot == std::string::npos) dot = filename.size();

    // The PS3 descriptor accepts an eight-character basename and a three-
    // character extension. For long basenames retail keeps the trailing 8.
    if (filename.size() - dot > 4)
        filename.resize(dot + 4);
    if (dot > 8)
        filename.erase(0, dot - 8);
    return filename;
}

bool DeflateLegacyString(const std::string& input, std::string& output) {
    if (input.size() > std::numeric_limits<uInt>::max() - 0x80u)
        return false;
    const size_t capacity = input.size() + 0x80u;
    std::string buffer(capacity, '\0');
    z_stream stream{};
    if (deflateInit_(&stream, Z_BEST_COMPRESSION, "1.2.5",
                    static_cast<int>(sizeof(stream))) != Z_OK) return false;
    stream.next_in = reinterpret_cast<Bytef*>(
        const_cast<char*>(input.data()));
    stream.avail_in = static_cast<uInt>(input.size());
    stream.next_out = reinterpret_cast<Bytef*>(buffer.data());
    stream.avail_out = static_cast<uInt>(buffer.size());
    const int result = deflate(&stream, Z_FINISH);
    const size_t written = static_cast<size_t>(stream.total_out);
    const int endResult = deflateEnd(&stream);
    if (result != Z_STREAM_END || endResult != Z_OK || written == 0 ||
        written > buffer.size()) return false;
    buffer.resize(written);
    output = std::move(buffer);
    return true;
}
}

const std::string& ExecutableDirectory() {
    static const std::string directory = ExeDir().u8string();
    return directory;
}

const std::string& Dir() {
    static std::string dir = [] {
        fs::path p = ExeDir() / "savedata";
        std::error_code ec;
        fs::create_directories(p, ec);
        if (ec) {
            std::fprintf(stderr, "SaveData::Dir: could not create '%s': %s\n",
                         p.string().c_str(), ec.message().c_str());
        }
        return p.u8string();
    }();
    return dir;
}

bool CompressString(const std::string& a_content, std::string& a_compressed) {
    return DeflateLegacyString(a_content, a_compressed);
}

bool ReadFile(const std::string& a_relativePath, std::string& a_outContent) {
    std::lock_guard<std::recursive_mutex> lock(g_saveDataMutex);
    const auto found = g_transient.find(a_relativePath);
    if (found != g_transient.end()) { a_outContent = found->second; return true; }
    fs::path full = fs::u8path(Dir()) / fs::u8path(a_relativePath);
    std::ifstream in(full, std::ios::binary);
    if (!in) return false;
    std::ostringstream ss;
    ss << in.rdbuf();
    a_outContent = ss.str();
    return true;
}

bool WriteFile(const std::string& a_relativePath, const std::string& a_content) {
    std::lock_guard<std::recursive_mutex> lock(g_saveDataMutex);
    fs::path full = fs::u8path(Dir()) / fs::u8path(a_relativePath);
    std::error_code ec;
    fs::create_directories(full.parent_path(), ec);
    std::ofstream out(full, std::ios::binary | std::ios::trunc);
    if (!out) return false;
    out.write(a_content.data(), (std::streamsize)a_content.size());
    const bool written = out.good();
    if (written) g_transient.erase(a_relativePath);
    return written;
}

bool FileExists(const std::string& a_relativePath) {
    std::lock_guard<std::recursive_mutex> lock(g_saveDataMutex);
    if (g_transient.find(a_relativePath) != g_transient.end()) return true;
    fs::path full = fs::u8path(Dir()) / fs::u8path(a_relativePath);
    std::error_code ec;
    return fs::exists(full, ec) && fs::is_regular_file(full, ec);
}

long long FileSize(const std::string& a_relativePath) {
    std::lock_guard<std::recursive_mutex> lock(g_saveDataMutex);
    const auto found = g_transient.find(a_relativePath);
    if (found != g_transient.end()) return static_cast<long long>(found->second.size());
    fs::path full = fs::u8path(Dir()) / fs::u8path(a_relativePath);
    std::error_code ec;
    auto sz = fs::file_size(full, ec);
    return ec ? -1 : (long long)sz;
}

std::string FindLegacyFile(const std::string& filename) {
    std::lock_guard<std::recursive_mutex> lock(g_saveDataMutex);
    const fs::path root = fs::u8path(Dir());
    std::error_code error;
    const fs::path canonicalRoot = fs::weakly_canonical(root, error);
    if (error) return {};

    const auto inSaveDirectory = [&](const std::string& name) {
        const auto path = fs::u8path(name);
        if (path.empty() || path.has_root_path()) return false;
        const auto resolved = fs::weakly_canonical(root / path, error);
        if (error) return false;
        const auto relative = resolved.lexically_relative(canonicalRoot);
        return !relative.empty() && relative != "." && *relative.begin() != ".." &&
               FileExists(name);
    };

    const std::string normalized = NormalizeLegacyFilename(filename);
    if (inSaveDirectory(normalized)) return normalized;
    if (filename != normalized && inSaveDirectory(filename)) return filename;
    return {};
}

std::string FindDeleteTarget(const std::string& filename) {
    return FindLegacyFile(filename);
}

bool DeleteFile(const std::string& a_relativePath) {
    std::lock_guard<std::recursive_mutex> lock(g_saveDataMutex);
    g_transient.erase(a_relativePath);
    fs::path full = fs::u8path(Dir()) / fs::u8path(a_relativePath);
    std::error_code ec;
    fs::remove(full, ec);
    return !ec;
}

bool QueueLegacyString(const std::string& a_relativePath,
                       const std::string& a_content,
                       bool a_compressed,
                       int a_area) {
    std::lock_guard<std::recursive_mutex> lock(g_saveDataMutex);
    if (g_legacySaveLocked) return false;
    try {
        LegacySaveRequest request;
        request.path = NormalizeLegacyFilename(a_relativePath);
        request.area = a_area;
        request.kind = a_compressed ? LegacyKind::CompressedString : LegacyKind::String;
        if (a_compressed) {
            if (!DeflateLegacyString(a_content, request.bytes)) return false;
        } else {
            request.bytes = a_content;
        }
        g_legacyRequests.push_back(std::move(request));
    } catch (const std::bad_alloc&) {
        return false;
    }
    return true;
}

bool CanQueueLegacySave() {
    std::lock_guard<std::recursive_mutex> lock(g_saveDataMutex);
    return !g_legacySaveLocked;
}

void QueueLegacyScreenshot(const std::string& filename, std::string png, int area) {
    std::lock_guard<std::recursive_mutex> lock(g_saveDataMutex);
    if (g_legacySaveLocked || png.empty()) return;
    try {
        g_legacyRequests.push_back(
            {NormalizeLegacyFilename(filename), std::move(png), area, LegacyKind::Screenshot});
    } catch (const std::bad_alloc&) {
        // The script API has no return value on allocation failure.
    }
}

bool FlushLegacyRequests() {
    std::lock_guard<std::recursive_mutex> lock(g_saveDataMutex);
    if (g_legacySaveLocked) return false;
    g_legacySaveLocked = true;
    std::vector<LegacySaveRequest> requests = std::move(g_legacyRequests);
    g_legacyRequests.clear();
    bool success = true;
    for (LegacyKind kind : {LegacyKind::String, LegacyKind::CompressedString, LegacyKind::Screenshot}) {
        for (const LegacySaveRequest& request : requests) {
            if (request.kind == kind &&
                !WriteFile(request.path, request.bytes)) {
                std::fprintf(stderr, "SAVEDATA_SaveAll: failed to write %s\n",
                             request.path.c_str());
                success = false;
            }
        }
    }
    g_legacySaveLocked = false;
    return success;
}

void RegisterTransient(const std::string& a_relativePath, const std::string& a_content) {
    std::lock_guard<std::recursive_mutex> lock(g_saveDataMutex);
    g_transient[a_relativePath] = a_content;
}

bool FlushTransient() {
    std::lock_guard<std::recursive_mutex> lock(g_saveDataMutex);
    while (!g_transient.empty()) {
        // WriteFile removes the entry on success; copy before invalidation.
        const auto entry = *g_transient.begin();
        if (!WriteFile(entry.first, entry.second)) return false;
    }
    return true;
}

} // namespace SaveData
