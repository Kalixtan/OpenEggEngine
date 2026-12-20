#include "system_config.h"
#include "credential_store.h"

#include <algorithm>
#include <charconv>
#include <cctype>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <string>
#include <system_error>
#include <utility>

namespace {

std::string Trim(std::string value) {
    const auto first = std::find_if_not(value.begin(), value.end(),
        [](unsigned char c) { return std::isspace(c) != 0; });
    const auto last = std::find_if_not(value.rbegin(), value.rend(),
        [](unsigned char c) { return std::isspace(c) != 0; }).base();
    if (first >= last) return {};
    return std::string(first, last);
}

std::string Lower(std::string value) {
    std::transform(value.begin(), value.end(), value.begin(),
        [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return value;
}

bool ParseBool(const std::string& value, bool& out) {
    const std::string normalized = Lower(Trim(value));
    if (normalized == "true" || normalized == "yes" || normalized == "1" || normalized == "on") {
        out = true;
        return true;
    }
    if (normalized == "false" || normalized == "no" || normalized == "0" || normalized == "off") {
        out = false;
        return true;
    }
    return false;
}

bool ParseDlcPacks(const std::string& value, std::set<int>& out) {
    std::set<int> parsed;
    size_t start = 0;
    while (start < value.size()) {
        const size_t end = value.find(',', start);
        const std::string item = Trim(value.substr(start, end == std::string::npos
            ? std::string::npos : end - start));
        int pack = 0;
        const auto result = std::from_chars(item.data(), item.data() + item.size(), pack);
        if (item.empty() || result.ec != std::errc() || result.ptr != item.data() + item.size() ||
            pack < 1 || pack > 15)
            return false;
        parsed.insert(pack);
        if (end == std::string::npos) break;
        start = end + 1;
        if (start == value.size()) return false;
    }
    out = std::move(parsed);
    return true;
}

bool ParseOsId(const std::string& value, OsId& out) {
    const std::string normalized = Lower(Trim(value));
    if (normalized == "windows" || normalized == "win32" || normalized == "0") out = OsId::WINDOWS;
    else if (normalized == "osx" || normalized == "macos" || normalized == "1") out = OsId::OSX;
    else if (normalized == "ps3" || normalized == "2") out = OsId::PS3;
    else if (normalized == "ps4" || normalized == "3") out = OsId::PS4;
    else if (normalized == "ngp" || normalized == "vita" || normalized == "psvita" || normalized == "4") out = OsId::NGP;
    else if (normalized == "vitatv" || normalized == "vita_tv" || normalized == "5") out = OsId::VITATV;
    else return false;
    return true;
}

bool ParseLanguage(const std::string& value, int& out) {
    const std::string normalized = Lower(Trim(value));
    if (normalized == "ja" || normalized == "japanese") out = 0;
    else if (normalized == "en" || normalized == "en_us" || normalized == "english_us") out = 1;
    else if (normalized == "fr" || normalized == "french") out = 2;
    else if (normalized == "es" || normalized == "spanish") out = 3;
    else if (normalized == "de" || normalized == "german") out = 4;
    else if (normalized == "it" || normalized == "italian") out = 5;
    else if (normalized == "nl" || normalized == "dutch") out = 6;
    else if (normalized == "pt" || normalized == "pt_pt" || normalized == "portuguese_pt") out = 7;
    else if (normalized == "ru" || normalized == "russian") out = 8;
    else if (normalized == "ko" || normalized == "korean") out = 9;
    else if (normalized == "zh_hant" || normalized == "chinese_t") out = 10;
    else if (normalized == "zh" || normalized == "zh_hans" || normalized == "chinese_s") out = 11;
    else if (normalized == "fi" || normalized == "finnish") out = 12;
    else if (normalized == "sv" || normalized == "swedish") out = 13;
    else if (normalized == "da" || normalized == "danish") out = 14;
    else if (normalized == "no" || normalized == "norwegian") out = 15;
    else if (normalized == "pl" || normalized == "polish") out = 16;
    else if (normalized == "pt_br" || normalized == "portuguese_br") out = 17;
    else if (normalized == "en_gb" || normalized == "english_gb") out = 18;
    else if (normalized == "es_mx" || normalized == "spanish_mx") out = 19;
    else {
        try {
            size_t consumed = 0;
            const int code = std::stoi(normalized, &consumed);
            if (consumed != normalized.size() || code < 0 || code > 19) return false;
            out = code;
        } catch (...) {
            return false;
        }
    }
    return true;
}

} // namespace

const char* SystemConfig::OsIdName() const {
    switch (osId) {
        case OsId::WINDOWS: return "windows";
        case OsId::OSX: return "osx";
        case OsId::PS3: return "ps3";
        case OsId::PS4: return "ps4";
        case OsId::NGP: return "ngp";
        case OsId::VITATV: return "vitatv";
    }
    return "unknown";
}

bool SystemConfig::LoadFromIni(const std::string& path) {
    std::ifstream input(std::filesystem::u8path(path));
    if (!input) return false;

    std::string line;
    std::string section;
    unsigned lineNumber = 0;
    bool containsSensitiveNetworkSettings = false;
    while (std::getline(input, line)) {
        ++lineNumber;
        line = Trim(std::move(line));
        if (line.empty() || line.front() == ';' || line.front() == '#') continue;
        if (line.front() == '[' && line.back() == ']') {
            section = Lower(Trim(line.substr(1, line.size() - 2)));
            continue;
        }
        const auto equals = line.find('=');
        if (equals == std::string::npos) {
            std::fprintf(stderr, "system config: ignoring malformed line %u in '%s'\n", lineNumber, path.c_str());
            continue;
        }
        if (!section.empty() && section != "system" && section != "network") continue;
        const std::string key = Lower(Trim(line.substr(0, equals)));
        const std::string value = Trim(line.substr(equals + 1));
        if (section == "network" && key == "session_id")
            containsSensitiveNetworkSettings = true;
        bool valid = false;
        if (key == "os_id" || key == "osid" || key == "platform") {
            OsId parsed;
            valid = ParseOsId(value, parsed);
            if (valid) osId = parsed;
        } else if (key == "language" || key == "language_code") {
            int parsed = languageCode;
            valid = ParseLanguage(value, parsed);
            if (valid) languageCode = parsed;
        } else if (key == "is_retail_build" || key == "retail_build") {
            bool parsed = isRetailBuild;
            valid = ParseBool(value, parsed);
            if (valid) isRetailBuild = parsed;
        } else if (key == "debug_all_dlc_available" || key == "all_dlc_available") {
            bool parsed = debugAllDlcAvailable;
            valid = ParseBool(value, parsed);
            if (valid) debugAllDlcAvailable = parsed;
        } else if (section == "system" && key == "dlc_available_packs") {
            std::set<int> parsed;
            valid = value.empty() || ParseDlcPacks(value, parsed);
            if (valid) availableDlcPacks = std::move(parsed);
        } else if (key == "letterbox" || key == "letterboxing") {
            bool parsed = letterbox;
            valid = ParseBool(value, parsed);
            if (valid) letterbox = parsed;
        } else if (section == "system" && key == "post_antialiasing") {
            bool parsed = postAntialiasing;
            valid = ParseBool(value, parsed);
            if (valid) postAntialiasing = parsed;
        } else if (section == "system" && key == "dev_keyboard") {
            bool parsed = devKeyboard;
            valid = ParseBool(value, parsed);
            if (valid) devKeyboard = parsed;
        } else if (section == "system" && key == "frame_shader") {
            frameShaderPath = value.empty() ? std::string() :
                (std::filesystem::u8path(path).parent_path() / std::filesystem::u8path(value)).lexically_normal().u8string();
            valid = true;
        } else if (key == "network_base_url" || (section == "network" && key == "server_url")) {
            valid = value.empty() || value.rfind("http://", 0) == 0 || value.rfind("https://", 0) == 0;
            if (valid) networkBaseUrl = value;
        } else if (section == "network" && key == "image_base_url") {
            valid = value.rfind("http://", 0) == 0 || value.rfind("https://", 0) == 0;
            if (valid) networkImageBaseUrl = value;
        } else if (section == "network" && key == "product_region") {
            const std::string region = Lower(value);
            valid = region == "scea" || region == "scee" || region == "scej" || region == "sceh";
            if (valid) {
                networkProductRegion = region;
                std::transform(networkProductRegion.begin(), networkProductRegion.end(), networkProductRegion.begin(),
                               [](unsigned char c) { return static_cast<char>(std::toupper(c)); });
            }
        } else if (key == "network_session_id" || (section == "network" && key == "session_id")) {
            networkSessionId = value;
            valid = true;
        } else if (key == "network_user_id" || (section == "network" && key == "user_id")) {
            networkUserId = value;
            valid = true;
        } else if (section == "network" && key == "community_allowed") {
            bool parsed = networkCommunityAllowed;
            valid = ParseBool(value, parsed);
            if (valid) networkCommunityAllowed = parsed;
        } else if (section == "network" && key == "account_restricted") {
            bool parsed = networkAccountRestricted;
            valid = ParseBool(value, parsed);
            if (valid) networkAccountRestricted = parsed;
        } else {
            continue;
        }
        if (!valid) {
            std::fprintf(stderr, "system config: invalid %s value on line %u in '%s'; keeping default/current value\n",
                         key.c_str(), lineNumber, path.c_str());
        }
    }
    if (containsSensitiveNetworkSettings) {
        std::error_code error;
        std::filesystem::permissions(std::filesystem::u8path(path),
            std::filesystem::perms::owner_read | std::filesystem::perms::owner_write,
            std::filesystem::perm_options::replace, error);
        if (error)
            std::fprintf(stderr, "system config: could not restrict permissions on credential-bearing INI '%s'\n",
                         path.c_str());
    }
    return true;
}

bool SystemConfig::LoadLoginCredentials(const std::string& profile) {
    m_loginProfile = profile;
    std::string secret;
    if (!LoadCredential(profile, networkBaseUrl, "account", secret)) return false;
    const size_t first = secret.find('\n');
    const size_t second = first == std::string::npos ? first : secret.find('\n', first + 1);
    if (first == std::string::npos || second == std::string::npos) return false;
    networkAccountUsername = secret.substr(0, first);
    networkAccountEmail = secret.substr(first + 1, second - first - 1);
    networkAccountPassword = secret.substr(second + 1);
    networkRememberAccount = !networkAccountPassword.empty();
    return networkRememberAccount;
}

bool SystemConfig::SaveLoginCredentials(const std::string& username, const std::string& email,
                                        const std::string& password, bool remember) {
    if (m_loginProfile.empty() || username.find_first_of("\r\n") != std::string::npos ||
        email.find_first_of("\r\n") != std::string::npos ||
        password.find_first_of("\r\n") != std::string::npos) return false;
    const bool saved = remember
        ? StoreCredential(m_loginProfile, networkBaseUrl, "account", username + "\n" + email + "\n" + password)
        : ClearCredential(m_loginProfile, networkBaseUrl, "account");
    if (!saved) return false;
    networkAccountUsername = remember ? username : std::string();
    networkAccountEmail = remember ? email : std::string();
    networkAccountPassword = remember ? password : std::string();
    networkRememberAccount = remember;
    return true;
}
