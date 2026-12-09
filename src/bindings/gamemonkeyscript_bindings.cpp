#include "gmThread.h"
#include "gamemonkeyscript_bindings.h"
#include "gmTableObject.h"
#include "gmStringObject.h"
#include "gmIncGC.h"
#include "savedata_bindings.h"
#include "vector2d_bindings.h"
#include "entity_handle.h"
#include "process_handle_bindings.h"
#include "../core/engine_context.h"
#include "../core/process_manager.h"
#include "../core/gamemonkey_json.h"
#include "../core/save_data.h"
#include "../core/script_reflection.h"
#include "tinyxml2.h"
#include "gmCall.h"
#include "gmFunctionObject.h"
#include "rapidjson/document.h"
#include "rapidjson/prettywriter.h"
#include "rapidjson/writer.h"
#include "rapidjson/stringbuffer.h"
#include <algorithm>
#include <array>
#include <iomanip>
#include <zlib.h>
#include <cctype>
#include <cstdint>
#include <climits>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <unordered_map>

namespace {

int g_cleanPassesRemaining = 0;
std::string g_errorFilename;
int g_errorLine = 0;
int g_errorColumn = 0;
constexpr std::size_t kLoggerSlots = 512;
constexpr std::size_t kLoggerSlotSize = 64;
// Retail's continuation writes can extend four bytes into the next slot.
// The guard keeps the last slot's overflow inside the logger allocation.
std::array<char, kLoggerSlots * kLoggerSlotSize + kLoggerSlotSize> g_loggerBytes{};
std::uint32_t g_loggerHead = 0;
std::uint32_t g_loggerChangeId = 0;
std::unordered_map<std::string, bool> g_loadedScripts;
gmTableObject* g_gameHooks = nullptr;
std::string g_preDrawErrorPath;
bool g_preDrawErrorPending = false;

gmint RetailArgumentWord(gmMachine& machine, const gmVariable& value) {
    float x, y;
    if (GetVector2D(machine, value, x, y)) {
        gmint bits;
        static_assert(sizeof(bits) == sizeof(x));
        std::memcpy(&bits, &x, sizeof(bits));
        return bits;
    }
    return value.m_value.m_int;
}

int GM_CDECL gmf_RegisterGameFunctionCallbacks(gmThread* thread) {
    gmMachine& machine = *thread->GetMachine();
    const char* names[] = {"GAME_Update", "GAME_PreDraw", "GAME_PostDraw"};
    for (int i = 0; i < 3; ++i) {
        gmVariable function = machine.GetGlobals()->Get(&machine, names[i]);
        g_gameHooks->Set(&machine, i, function.m_type == GM_FUNCTION ? function : gmVariable::s_null);
    }
    return GM_OK;
}

int GM_CDECL gmf_GameMonkeyScript_enableGC(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    a_thread->GetMachine()->EnableGC(a_thread->Param(0).m_value.m_int != 0);
    return GM_OK;
}

int GM_CDECL gmf_GameMonkeyScript_clearErrorFileStuff(gmThread*) {
    g_errorFilename.clear();
    g_errorLine = 0;
    g_errorColumn = 0;
    return GM_OK;
}

int GM_CDECL gmf_GameMonkeyScript_getErrorFilename(gmThread* a_thread) {
    a_thread->PushNewString(g_errorFilename.c_str());
    return GM_OK;
}

int GM_CDECL gmf_GameMonkeyScript_getErrorFileLine(gmThread* a_thread) {
    a_thread->PushInt(g_errorLine);
    return GM_OK;
}

int GM_CDECL gmf_GameMonkeyScript_getErrorFileCol(gmThread* a_thread) {
    a_thread->PushInt(g_errorColumn);
    return GM_OK;
}

int GM_CDECL gmf_Logger_reset(gmThread*) {
    g_loggerBytes.fill(0);
    ++g_loggerChangeId;
    return GM_OK;
}

int GM_CDECL gmf_Logger_getChangeID(gmThread* a_thread) {
    a_thread->PushInt(static_cast<gmint>(g_loggerChangeId));
    return GM_OK;
}

int GM_CDECL gmf_Logger_getOutput(gmThread* a_thread) {
    gmMachine& machine = *a_thread->GetMachine();
    gmTableObject* result = machine.AllocTableObject();
    for (int i = 0; i < 512; ++i) {
        const char* line = &g_loggerBytes[((g_loggerHead + i) & 511u) * kLoggerSlotSize];
        result->Set(&machine, i, gmVariable(machine.AllocStringObject(line)));
    }
    result->Set(&machine, "size", gmVariable(static_cast<gmint>(512)));
    a_thread->Push(gmVariable(result));
    return GM_OK;
}

void LoggerWrite(const std::string& message, unsigned int initialIndent = 0) {
    std::fprintf(stdout, "%s\n", message.c_str());
    if (message.empty()) {
        char* slot = &g_loggerBytes[g_loggerHead * kLoggerSlotSize];
        slot[0] = '\n';
        slot[1] = '\0';
        g_loggerHead = (g_loggerHead + 1) & 511u;
        ++g_loggerChangeId;
        return;
    }
    std::size_t pos = 0;
    bool continuation = false;
    initialIndent = std::min(initialIndent, 8u);
    const std::size_t maxText = 63 - initialIndent * 4;
    do {
        const std::size_t newline = message.find('\n', pos);
        const std::size_t remaining = (newline == std::string::npos ? message.size() : newline) - pos;
        const std::size_t count = std::min(remaining, maxText);
        char* slot = &g_loggerBytes[g_loggerHead * kLoggerSlotSize];
        const std::size_t indent = initialIndent ? initialIndent * 4 : (continuation ? 4 : 0);
        if (indent) std::memset(slot, ' ', indent);
        std::memcpy(slot + indent, message.data() + pos, count);
        slot[indent + count] = '\0';
        g_loggerHead = (g_loggerHead + 1) & 511u;
        pos += count;
        if (pos < message.size() && message[pos] == '\n') ++pos;
        continuation = true;
    } while (pos < message.size());
    ++g_loggerChangeId;
}

int GM_CDECL gmf_Logger_logText(gmThread* a_thread) {
    std::ostringstream text;
    text << std::showpoint << std::setprecision(6);
    char buffer[256];
    for (int i = 0; i < a_thread->GetNumParams(); ++i) {
        const gmVariable value = a_thread->Param(i);
        float x = 0.0f, y = 0.0f;
        if (value.m_type == GM_NULL) text << "<null 0>";
        else if (value.m_type == GM_FLOAT) text << value.m_value.m_float;
        else if (value.m_type == GM_INT) text << value.m_value.m_int;
        else if (value.m_type == GM_STRING) text << value.GetStringObjectSafe()->GetString();
        else if (GetVector2D(*a_thread->GetMachine(), value, x, y)) text << "v(" << x << "," << y << ")";
        else {
            gmMachine& machine = *a_thread->GetMachine();
            const char* name = nullptr;
            if (value.m_type == GM_TABLE) name = value.GetTableObjectSafe()->GetNativeTypeName();
            if (!name) name = machine.GetTypeName(value.m_type);
            const int retailType = RetailScriptTypeId(name);
            if (retailType == 63 && IsEntityHandle(value)) {
                gmTableObject* entity = EntityHandleStorage(value);
                const gmVariable id = entity->Get(&machine, "__objectID");
                const gmVariable type = entity->Get(&machine, "__typeName");
                const gmVariable player = entity->Get(&machine, "__isPlayer");
                const char* entityType = type.m_type == GM_STRING ? type.GetStringObjectSafe()->GetString() : "";
                text << "<ENTITY id=" << id.GetIntSafe() << " type="
                     << (*entityType ? entityType : "UNDEFINED_ENTITY")
                     << " player=" << (player.GetIntSafe() ? "yes" : "no") << '>';
            } else if (retailType >= 9 && retailType <= 13) {
                text << "<ref " << retailType << '>';
            }
            else if (retailType >= 0) text << '<' << name << ' ' << retailType << '>';
            else text << value.AsString(&machine, buffer, sizeof(buffer));
        }
    }
    LoggerWrite(text.str());
    return GM_OK;
}

int GM_CDECL gmf_Logger_outputToFile(gmThread* a_thread) {
    if (a_thread->GetNumParams() > 0 && a_thread->Param(0).m_type == GM_NULL) {
        std::fprintf(stderr, "Logger.outputToFile: a null filename crashed retail PS3 in the parity probe\n");
    }
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_STRING_PARAM(filename, 0);
    LoggerWrite(std::string("Writing output to ") + filename);
    std::ofstream file(std::filesystem::u8path(filename), std::ios::binary | std::ios::trunc);
    if (file) {
        for (std::size_t i = 0; i < kLoggerSlots; ++i) {
            const char* line = &g_loggerBytes[((g_loggerHead + i) & 511u) * kLoggerSlotSize];
            while (*line) {
                // Retail formats each line without arguments. Handle the tested
                // percent conversion without reading nonexistent arguments.
                if (*line == '%') {
                    const char* end = line + 1;
                    bool left = false;
                    while (*end == '-' || *end == '+' || *end == ' ' || *end == '#' || *end == '0') {
                        left |= *end == '-';
                        ++end;
                    }
                    unsigned width = 0;
                    while (*end >= '0' && *end <= '9') {
                        width = std::min(100000u, width * 10 + unsigned(*end - '0'));
                        ++end;
                    }
                    if (*end == '.') {
                        ++end;
                        while (*end >= '0' && *end <= '9') ++end;
                    }
                    if (*end == '%') {
                        const unsigned padding = width > 1 ? width - 1 : 0;
                        if (!left) for (unsigned n = 0; n < padding; ++n) file.put(' ');
                        file.put('%');
                        if (left) for (unsigned n = 0; n < padding; ++n) file.put(' ');
                        line = end + 1;
                        continue;
                    }
                }
                file.put(*line++);
            }
            file.put('\n');
        }
    }
    return GM_OK;
}

int GM_CDECL gmf_forAllProcesses(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_FUNCTION_PARAM(callback, 0);
    gmMachine& machine = *a_thread->GetMachine();
    ProcessManager* processes = GetEngineContext().processManager;
    if (!processes) return GM_OK;

    for (int i = 0; i < processes->GetCount(); ++i) {
        Process* process = processes->GetByIndex(i);
        if (!process) continue;
        gmVariable handle = CreateProcessHandle(machine, process->id);
        gmCall call;
        if (call.BeginFunction(&machine, callback, *a_thread->GetThis())) {
            call.AddParam(handle);
            call.End();
        }
    }
    return GM_OK;
}

// Retail has separate raw and compressed table loaders. The compressed
// wrappers always enter the zlib path; do not infer compression from bytes.
bool InflateRequired(std::string& a_text) {
    uLongf destLen = (uLongf)a_text.size() * 8 + 1024;
    for (int attempt = 0; attempt < 6; ++attempt) {
        std::string out(destLen, '\0');
        uLongf outLen = destLen;
        int rc = uncompress((Bytef*)out.data(), &outLen, (const Bytef*)a_text.data(), (uLong)a_text.size());
        if (rc == Z_OK) { out.resize(outLen); a_text = std::move(out); return true; }
        if (rc != Z_BUF_ERROR) return false; // corrupt/wrong format, not just "buffer too small"
        destLen *= 4;
    }
    return false;
}

bool ReadSaveRequest(gmMachine& machine, const gmVariable& request, std::string& bytes) {
    // Older desktop callers can pass a filename directly.
    if (request.m_type == GM_STRING) {
        auto* filename = static_cast<gmStringObject*>(machine.GetObject(request.m_value.m_ref));
        return filename && SaveData::ReadFile(filename->GetString(), bytes);
    }
    return ReadSaveTicketBytes(request, bytes) && !bytes.empty();
}

bool IsAllDigits(const std::string& a_s) {
    if (a_s.empty()) return false;
    size_t i = (a_s[0] == '-') ? 1 : 0;
    if (i >= a_s.size()) return false;
    for (; i < a_s.size(); ++i) if (!std::isdigit((unsigned char)a_s[i])) return false;
    return true;
}

void SetTableKey(gmMachine& a_machine, gmTableObject* a_table, const std::string& a_key, const gmVariable& a_value) {
    if (IsAllDigits(a_key)) a_table->Set(&a_machine, std::atoi(a_key.c_str()), a_value);
    else a_table->Set(&a_machine, a_key.c_str(), a_value);
}

// JSON object member names are always strings, including numeric-looking
// names such as DLC pack IDs "1" through "15". Arrays are handled separately
// by JsonToGmVariable and receive integer indexes. Do not use SetTableKey for
// JSON objects: its numeric-key coercion is only appropriate for the retail
// XML table format above and made persisted DLC flags unreadable on reload.
void SetJsonObjectKey(gmMachine& a_machine, gmTableObject* a_table,
                      const char* a_key, const gmVariable& a_value) {
    a_table->Set(&a_machine, a_key, a_value);
}

bool IsWholeNumber(const char* a_value, size_t a_len) {
    size_t i = (a_len > 0 && (a_value[0] == '-' || a_value[0] == '+')) ? 1 : 0;
    if (i >= a_len) return false;
    for (; i < a_len; ++i) if (!std::isdigit((unsigned char)a_value[i])) return false;
    return true;
}

gmVariable ParseLeafValue(gmMachine& a_machine, const char* a_value,
                          bool a_forceString) {
    if (!a_value) a_value = "";
    if (a_forceString) return gmVariable(a_machine.AllocStringObject(a_value));
    char* numEnd = nullptr;
    double d = std::strtod(a_value, &numEnd);
    if (numEnd != a_value && *numEnd == '\0') {
        if (IsWholeNumber(a_value, (size_t)(numEnd - a_value)) &&
            d >= (double)INT32_MIN && d <= (double)INT32_MAX) {
            return gmVariable((gmint)d);
        }
        return gmVariable((gmfloat)d);
    }
    return gmVariable(a_machine.AllocStringObject(a_value));
}

void ParseXmlElementInto(gmMachine& a_machine, gmTableObject* a_table,
                         const tinyxml2::XMLElement* a_elem, int a_fallbackIndex,
                         bool a_forceStringValues) {
    const char* key = a_elem->Attribute("key");

    if (std::strcmp(a_elem->Name(), "tableElement") == 0) {
        gmTableObject* child = a_machine.AllocTableObject();
        int childIndex = 0;
        for (const tinyxml2::XMLElement* c = a_elem->FirstChildElement(); c; c = c->NextSiblingElement()) {
            ParseXmlElementInto(a_machine, child, c, childIndex++,
                                a_forceStringValues);
        }
        if (key) SetTableKey(a_machine, a_table, key, gmVariable(child));
        else a_table->Set(&a_machine, a_fallbackIndex, gmVariable(child));
    } else if (std::strcmp(a_elem->Name(), "element") == 0) {
        gmVariable v = ParseLeafValue(a_machine, a_elem->Attribute("value"),
                                      a_forceStringValues);
        if (key) SetTableKey(a_machine, a_table, key, v);
        else a_table->Set(&a_machine, a_fallbackIndex, v);
    }
}

gmTableObject* ParseXmlTable(gmMachine& a_machine, const std::string& a_text,
                             bool a_forceStringValues) {
    tinyxml2::XMLDocument doc;
    if (doc.Parse(a_text.c_str(), a_text.size()) != tinyxml2::XML_SUCCESS)
        return nullptr;
    gmTableObject* table = a_machine.AllocTableObject();
    int topIndex = 0;
    for (const tinyxml2::XMLElement* elem = doc.FirstChildElement(); elem;
         elem = elem->NextSiblingElement()) {
        ParseXmlElementInto(a_machine, table, elem, topIndex++, a_forceStringValues);
    }
    return table;
}

// GameMonkeyScript's retail XML and JSON loaders forward their area argument
// to the same FileHelper area conventions. The desktop maps area 2 to a
// literal host path, matching system_bindings.cpp's FILEHELPER_AREA_HOST path.
bool ReadGameMonkeyScriptFile(int a_area, const std::string& a_path,
                              std::string& a_out) {
    if (a_area == 0) {
        if (SaveData::ReadFile(a_path, a_out)) return true;
        const std::string normalized = SaveData::FindLegacyFile(a_path);
        return !normalized.empty() && SaveData::ReadFile(normalized, a_out);
    }
    if (a_area == 1) {
        FileHelper* files = GetEngineContext().fileHelper;
        return files && files->ReadTextFile(a_path, a_out);
    }
    if (a_area == 2) {
        std::ifstream file(std::filesystem::u8path(a_path), std::ios::binary);
        if (!file) return false;
        std::ostringstream contents;
        contents << file.rdbuf();
        a_out = contents.str();
        return true;
    }
    // Retail's area formatter has no path branch for values outside 0..2.
    return false;
}

gmVariable JsonToGmVariable(gmMachine& a_machine, const rapidjson::Value& a_v) {
    if (a_v.IsObject()) {
        gmTableObject* table = a_machine.AllocTableObject();
        for (auto it = a_v.MemberBegin(); it != a_v.MemberEnd(); ++it) {
            SetJsonObjectKey(a_machine, table, it->name.GetString(),
                             JsonToGmVariable(a_machine, it->value));
        }
        return gmVariable(table);
    }
    if (a_v.IsArray()) {
        gmTableObject* table = a_machine.AllocTableObject();
        table->SetJsonArray(true);
        int i = 0;
        for (const auto& elem : a_v.GetArray()) {
            table->Set(&a_machine, i++, JsonToGmVariable(a_machine, elem));
        }
        return gmVariable(table);
    }
    if (a_v.IsString()) return gmVariable(a_machine.AllocStringObject(a_v.GetString()));
    // Same int-vs-float table-key distinction as ParseLeafValue above --
    // rapidjson already tells us whether the literal was integral
    // (no decimal point/exponent in the source JSON), so trust it
    // directly rather than re-deriving it.
    if (a_v.IsInt()) return gmVariable((gmint)a_v.GetInt());
    if (a_v.IsNumber()) return gmVariable((gmfloat)a_v.GetDouble());
    if (a_v.IsBool()) return gmVariable((gmint)(a_v.GetBool() ? 1 : 0));
    return gmVariable::s_null;
}

int GM_CDECL gmf_GameMonkeyScript_loadScript(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    if (a_thread->GetNumParams() > 2) return GM_EXCEPTION;
    GM_STRING_PARAM(path, 0, "");
    const std::string scriptPath(path);
    const auto existing = g_loadedScripts.find(scriptPath);
    const bool force = a_thread->GetNumParams() == 2 &&
                       RetailArgumentWord(*a_thread->GetMachine(), a_thread->Param(1)) != 0;
    if (existing != g_loadedScripts.end() && !existing->second && !force) return GM_OK;

    EngineContext& ctx = GetEngineContext();
    std::string source;
    if (!ctx.fileHelper->ReadTextFile(path, source)) {
        LoggerWrite(std::string("ERROR: Could not load script ") + path + " because file does not exist.");
        return GM_OK;
    }

    gmMachine& machine = *a_thread->GetMachine();
    const gmLog::Marker marker = machine.GetLog().GetMarker();
    int errors = machine.ExecuteString(source.c_str(), nullptr, true, path);
    if (errors) {
        LogGameMonkeyScriptCompilationError(machine, scriptPath);
        machine.GetLog().Reset();
    }
    // Runtime errors belong to the calling process's log batch. Leave them
    // there so its normal exception reporting can include the loaded script.
    else if (!machine.GetLog().HasRuntimeExceptionSince(marker)) {
        bool first = true;
        const char* entry;
        while ((entry = machine.GetLog().GetEntryAfter(marker, first)) != nullptr) {
            std::fprintf(stderr, "[gm] %s: %s\n", path, entry);
        }
        machine.GetLog().DiscardAfter(marker);
    }
    if (!errors) g_loadedScripts.emplace(scriptPath, false);
    return GM_OK;
}

int GM_CDECL gmf_GameMonkeyScript_setAlwaysReloadScript(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(2);
    GM_CHECK_STRING_PARAM(path, 0);
    const auto found = g_loadedScripts.find(path);
    if (found != g_loadedScripts.end()) {
        const gmVariable value = a_thread->Param(1);
        const int enabled = value.m_type == GM_FLOAT ? static_cast<int>(value.m_value.m_float)
                                                    : RetailArgumentWord(*a_thread->GetMachine(), value);
        found->second = enabled != 0;
    }
    return GM_OK;
}

int LoadTableFromXMLFile(gmThread* a_thread, bool a_compressed) {
    GM_CHECK_NUM_PARAMS(1);
    GM_STRING_PARAM(path, 0, "");
    if (a_thread->GetNumParams() > 3) return GM_EXCEPTION;

    int area = 1; // FILEHELPER_AREA_GAMEDATA
    if (a_thread->GetNumParams() >= 2) {
        // Retail forwards the argument's raw payload to FileHelper.
        area = RetailArgumentWord(*a_thread->GetMachine(), a_thread->Param(1));
    }
    // Retail's third argument selects string values in XML leaf elements;
    // the native converter emits GM_STRING even when the value looks numeric.
    const bool forceStringValues = a_thread->GetNumParams() == 3 &&
                                   RetailArgumentWord(*a_thread->GetMachine(), a_thread->Param(2)) != 0;

    std::string text;
    const bool found = ReadGameMonkeyScriptFile(area, path, text);
    if (!found) {
        std::fprintf(stderr, "GameMonkeyScript.loadTableFromXMLFile: '%s' not found\n", path);
        a_thread->PushNull();
        return GM_OK;
    }
    if (a_compressed && !InflateRequired(text)) {
        std::fprintf(stderr, "GameMonkeyScript.loadTableFromCompressedXMLFile: zlib inflate failed for '%s'\n", path);
        a_thread->PushNull();
        return GM_OK;
    }

    gmMachine& machine = *a_thread->GetMachine();
    gmTableObject* table = ParseXmlTable(machine, text, forceStringValues);
    if (!table) {
        std::fprintf(stderr, "GameMonkeyScript.loadTableFromXMLFile: XML parse failed for '%s'\n",
                     path);
        a_thread->PushNull();
        return GM_OK;
    }
    a_thread->PushTable(table);
    return GM_OK;
}

int GM_CDECL gmf_GameMonkeyScript_loadTableFromXMLFile(gmThread* a_thread) {
    return LoadTableFromXMLFile(a_thread, false);
}

int GM_CDECL gmf_GameMonkeyScript_loadTableFromCompressedXMLFile(gmThread* a_thread) {
    return LoadTableFromXMLFile(a_thread, true);
}

int LoadTableFromXMLSaveRequest(gmThread* a_thread, bool a_compressed) {
    GM_CHECK_NUM_PARAMS(1);
    if (a_thread->GetNumParams() > 2) return GM_EXCEPTION;
    const bool forceStringValues = a_thread->GetNumParams() == 2 &&
                                   a_thread->Param(1).m_value.m_int != 0;
    std::string text;
    if (!ReadSaveRequest(*a_thread->GetMachine(), a_thread->Param(0), text) ||
        (a_compressed && !InflateRequired(text))) {
        a_thread->PushNull();
        return GM_OK;
    }

    gmTableObject* table = ParseXmlTable(*a_thread->GetMachine(), text,
                                         forceStringValues);
    if (!table) {
        a_thread->PushNull();
        return GM_OK;
    }
    a_thread->PushTable(table);
    return GM_OK;
}

int GM_CDECL gmf_GameMonkeyScript_loadTableFromXMLSaveRequest(gmThread* a_thread) {
    return LoadTableFromXMLSaveRequest(a_thread, false);
}

int GM_CDECL gmf_GameMonkeyScript_loadTableFromCompressedXMLSaveRequest(
    gmThread* a_thread) {
    return LoadTableFromXMLSaveRequest(a_thread, true);
}

int LoadTableFromJsonFile(gmThread* a_thread, bool a_compressed) {
    GM_CHECK_NUM_PARAMS(1);
    GM_STRING_PARAM(path, 0, "");
    if (a_thread->GetNumParams() > (a_compressed ? 3 : 2)) return GM_EXCEPTION;
    int area = 1;
    if (a_thread->GetNumParams() >= 2) {
        area = RetailArgumentWord(*a_thread->GetMachine(), a_thread->Param(1));
    }

    std::string text;
    const bool found = ReadGameMonkeyScriptFile(area, path, text);
    if (!found) {
        std::fprintf(stderr, "GameMonkeyScript.loadTableFromJsonFile: '%s' not found\n", path);
        a_thread->PushNull();
        return GM_OK;
    }
    if (a_compressed && !InflateRequired(text)) {
        std::fprintf(stderr, "GameMonkeyScript.loadTableFromCompressedJsonFile: zlib inflate failed for '%s'\n", path);
        a_thread->PushNull();
        return GM_OK;
    }

    rapidjson::Document doc;
    if (doc.Parse<rapidjson::kParseTrailingCommasFlag>(text.c_str()).HasParseError()) {
        std::fprintf(stderr, "GameMonkeyScript.loadTableFromJsonFile: JSON parse failed for '%s'\n", path);
        if (text.empty()) {
            a_thread->PushNull();
        } else {
            // Retail retains fields parsed before malformed input.
            a_thread->Push(ParseGameMonkeyJson(*a_thread->GetMachine(), text, GameMonkeyJsonMode::Save).table);
        }
        return GM_OK;
    }

    a_thread->Push(JsonToGmVariable(*a_thread->GetMachine(), doc));
    return GM_OK;
}

int GM_CDECL gmf_GameMonkeyScript_loadTableFromJsonFile(gmThread* a_thread) {
    return LoadTableFromJsonFile(a_thread, false);
}

int GM_CDECL gmf_GameMonkeyScript_loadTableFromCompressedJsonFile(gmThread* a_thread) {
    return LoadTableFromJsonFile(a_thread, true);
}

int GM_CDECL gmf_GameMonkeyScript_loadTableFromJsonString(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    GM_STRING_PARAM(json, 0, "");
    rapidjson::Document doc;
    if (doc.Parse<rapidjson::kParseTrailingCommasFlag>(json).HasParseError()) {
        a_thread->Push(ParseGameMonkeyJson(*a_thread->GetMachine(), json, GameMonkeyJsonMode::Save).table);
        return GM_OK;
    }
    a_thread->Push(JsonToGmVariable(*a_thread->GetMachine(), doc));
    return GM_OK;
}

// --- save-data JSON read/write (GmVariableToJson / GmTableToJsonString) ---
//
// Retail 0x115f0 checks table entries in iteration order. An empty table
// qualifies as an array; object keys that are not strings are omitted.
bool IsArrayLikeTable(gmTableObject* a_table, int& a_outCount) {
    int count = 0;
    gmTableIterator it;
    for (gmTableNode* node = a_table->GetFirst(it); !a_table->IsNull(it); node = a_table->GetNext(it)) {
        if (node->m_key.m_type != GM_INT || node->m_key.m_value.m_int != count) return false;
        ++count;
    }
    a_outCount = count;
    return true;
}

bool IsGmJsonValueSupported(const gmVariable& value) {
    switch (value.m_type) {
    case GM_NULL:
    case GM_INT:
    case GM_FLOAT:
    case GM_STRING:
        return true;
    case GM_TABLE: {
        const char* type = value.GetTableObjectSafe()->GetNativeTypeName();
        return !type || std::strcmp(type, "PROCESS") != 0;
    }
    default:
        return false;
    }
}

template<typename Writer>
void WriteGmJson(gmMachine& machine, const gmVariable& value, Writer& writer) {
    switch (value.m_type) {
    case GM_NULL:
        writer.Null();
        return;
    case GM_INT:
        writer.Int(value.m_value.m_int);
        return;
    case GM_FLOAT: {
        // Retail's JSON writer formats floats with %.5g (0x179c14).
        char buffer[32];
        std::snprintf(buffer, sizeof(buffer), "%.5g", static_cast<double>(value.m_value.m_float));
        writer.RawValue(buffer, static_cast<rapidjson::SizeType>(std::strlen(buffer)), rapidjson::kNumberType);
        return;
    }
    case GM_STRING:
        writer.String(value.GetStringObjectSafe()->GetString());
        return;
    case GM_TABLE: {
        gmTableObject* table = value.GetTableObjectSafe();
        const char* nativeType = table->GetNativeTypeName();
        if (nativeType && std::strcmp(nativeType, "PROCESS") == 0) {
            // Process handles use a table internally, but are not script data.
            writer.Null();
            return;
        }
        int count = 0;
        gmTableIterator it;
        if (IsArrayLikeTable(table, count)) {
            writer.StartArray();
            for (gmTableNode* node = table->GetFirst(it); !table->IsNull(it); node = table->GetNext(it)) {
                if (IsGmJsonValueSupported(node->m_value))
                    WriteGmJson(machine, node->m_value, writer);
            }
            writer.EndArray();
        } else {
            writer.StartObject();
            for (gmTableNode* node = table->GetFirst(it); !table->IsNull(it); node = table->GetNext(it)) {
                if (node->m_key.m_type != GM_STRING) continue;
                writer.Key(node->m_key.GetStringObjectSafe()->GetString());
                WriteGmJson(machine, node->m_value, writer);
            }
            writer.EndObject();
        }
        return;
    }
    default:
        writer.Null();
        return;
    }
}

std::string GmTableToJsonString(gmMachine& machine, const gmVariable& value, bool compact = false) {
    rapidjson::StringBuffer buffer;
    if (compact) {
        rapidjson::Writer<rapidjson::StringBuffer> writer(buffer);
        WriteGmJson(machine, value, writer);
    } else {
        rapidjson::PrettyWriter<rapidjson::StringBuffer> writer(buffer);
        WriteGmJson(machine, value, writer);
    }
    return buffer.GetString();
}

int SaveTableToJsonFile(gmThread* a_thread, bool compressed) {
    GM_CHECK_NUM_PARAMS(2);
    if (a_thread->GetNumParams() > 3) return GM_EXCEPTION;
    GM_STRING_PARAM(filename, 0, "");
    const int area = a_thread->GetNumParams() == 3 ? a_thread->Param(2).m_value.m_int : 1;
    const std::string json = GmTableToJsonString(*a_thread->GetMachine(), a_thread->Param(1), true);
    a_thread->PushInt(SaveData::QueueLegacyString(filename, json, compressed, area) ? 1 : 0);
    return GM_OK;
}

int GM_CDECL gmf_GameMonkeyScript_saveTableToJsonFile(gmThread* a_thread) {
    return SaveTableToJsonFile(a_thread, false);
}

int GM_CDECL gmf_GameMonkeyScript_saveTableToCompressedJsonFile(gmThread* a_thread) {
    return SaveTableToJsonFile(a_thread, true);
}

int GM_CDECL gmf_GameMonkeyScript_saveTableToJsonSaveRequest(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(2);
    GM_STRING_PARAM(filename, 0, "");
    const int count = a_thread->GetNumParams();
    if (count != 2 && count != 4) return GM_EXCEPTION;
    const int minimumSize = count == 4 ? a_thread->Param(3).m_value.m_int : 0x20000;
    if (minimumSize < 0) return GM_EXCEPTION;
    std::string json = GmTableToJsonString(*a_thread->GetMachine(), a_thread->Param(1));
    if (json.size() < static_cast<size_t>(minimumSize))
        json.resize(static_cast<size_t>(minimumSize), '\0');
    a_thread->Push(SaveRequestBytes(*a_thread->GetMachine(), filename, json));
    return GM_OK;
}

int GM_CDECL gmf_GameMonkeyScript_saveTableToCompressedJsonSaveRequest(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(2);
    GM_STRING_PARAM(filename, 0, "");
    if (a_thread->GetNumParams() != 2) return GM_EXCEPTION;
    const std::string json = GmTableToJsonString(*a_thread->GetMachine(), a_thread->Param(1));
    a_thread->Push(SaveRequestBytes(*a_thread->GetMachine(), filename, json, true));
    return GM_OK;
}

int LoadJsonSaveRequest(gmThread* a_thread, bool compressed) {
    GM_CHECK_NUM_PARAMS(1);
    std::string text;
    if (!ReadSaveRequest(*a_thread->GetMachine(), a_thread->Param(0), text)) {
        a_thread->PushNull();
        return GM_OK;
    }
    if (compressed && a_thread->GetNumParams() != 1) return GM_EXCEPTION;
    if (compressed && !InflateRequired(text)) {
        a_thread->PushNull();
        return GM_OK;
    }
    auto& machine = *a_thread->GetMachine();
    const auto parsed = ParseGameMonkeyJson(machine, text, GameMonkeyJsonMode::Save);
    if (!compressed && a_thread->GetNumParams() == 2 && a_thread->Param(1).m_type == GM_TABLE) {
        auto* status = static_cast<gmTableObject*>(machine.GetObject(a_thread->Param(1).m_value.m_ref));
        status->Set(&machine, "result", gmVariable(static_cast<gmint>(parsed.parseError)));
    }
    a_thread->Push(parsed.table);
    return GM_OK;
}

int GM_CDECL gmf_GameMonkeyScript_loadTableFromJsonSaveRequest(gmThread* a_thread) {
    return LoadJsonSaveRequest(a_thread, false);
}

int GM_CDECL gmf_GameMonkeyScript_loadTableFromCompressedJsonSaveRequest(gmThread* a_thread) {
    return LoadJsonSaveRequest(a_thread, true);
}

int GM_CDECL gmf_GameMonkeyScript_setIsCheckingInfiniteLoop(gmThread* a_thread) {
    if (a_thread->GetNumParams() > 0) {
        GetEngineContext().gameSystem.checkingInfiniteLoops =
            a_thread->Param(0).m_value.m_int != 0;
    }
    return GM_OK;
}

int GM_CDECL gmf_GameMonkeyScript_clean(gmThread* a_thread) {
    const int argc = a_thread->GetNumParams();
    if (argc == 0) {
        g_cleanPassesRemaining = 4;
    } else if (argc == 1) {
        // Retail reads the raw 32-bit argument value, without GM type
        // conversion, then clamps nonpositive counts to one.
        g_cleanPassesRemaining = std::max(a_thread->Param(0).m_value.m_int, 1);
    }
    return GM_OK;
}

int GM_CDECL gmf_GameMonkeyScript_isCollectingGarbage(gmThread* a_thread) {
    a_thread->PushInt(g_cleanPassesRemaining > 0 ? 1 : 0);
    return GM_OK;
}

int GM_CDECL gmf_GameMonkeyScript_scriptCheckpointNoop(gmThread*) {
    return GM_OK;
}

int GM_CDECL gmf_GameMonkeyScript_getNumObjectsInGC(gmThread* a_thread) {
    a_thread->PushInt(a_thread->GetMachine()->GetGC()->GetNumAllocated());
    return GM_OK;
}

// Retail displays a diagnostic and does not invoke the collector here.
int GM_CDECL gmf_sysCollectGarbage(gmThread*) {
    constexpr const char* message = "gmCollectGarbage was called! It should not be called!";
    if (GetEngineContext().showMessage) GetEngineContext().showMessage("GameMonkeyScript", message);
    else std::fprintf(stderr, "%s\n", message);
    return GM_OK;
}

// These GameMonkey globals use the argument's raw value word on PS3.
int GM_CDECL gmf_sysSetDesiredMemoryUsageHard(gmThread* thread) {
    if (thread->GetNumParams() < 1) return GM_EXCEPTION;
    thread->GetMachine()->SetDesiredByteMemoryUsageHard(thread->Param(0).m_value.m_int);
    return GM_OK;
}

int GM_CDECL gmf_sysSetDesiredMemoryUsageSoft(gmThread* thread) {
    if (thread->GetNumParams() < 1) return GM_EXCEPTION;
    thread->GetMachine()->SetDesiredByteMemoryUsageSoft(thread->Param(0).m_value.m_int);
    return GM_OK;
}

int GM_CDECL gmf_sysSetDesiredMemoryUsageAuto(gmThread* thread) {
    if (thread->GetNumParams() < 1) return GM_EXCEPTION;
    thread->GetMachine()->SetAutoMemoryUsage(thread->Param(0).m_value.m_int != 0);
    return GM_OK;
}

gmFunctionEntry s_gameMonkeyScriptLib[] = {
    {"loadScript", gmf_GameMonkeyScript_loadScript, nullptr},
    {"setAlwaysReloadScript", gmf_GameMonkeyScript_setAlwaysReloadScript, nullptr},
    {"enableGC", gmf_GameMonkeyScript_enableGC, nullptr},
    {"clearErrorFileStuff", gmf_GameMonkeyScript_clearErrorFileStuff, nullptr},
    {"getErrorFilename", gmf_GameMonkeyScript_getErrorFilename, nullptr},
    {"getErrorFileLine", gmf_GameMonkeyScript_getErrorFileLine, nullptr},
    {"getErrorFileCol", gmf_GameMonkeyScript_getErrorFileCol, nullptr},
    {"setIsCheckingInfiniteLoop", gmf_GameMonkeyScript_setIsCheckingInfiniteLoop, nullptr},
    {"setScriptCheckpoint", gmf_GameMonkeyScript_scriptCheckpointNoop, nullptr},
    {"restoreScriptCheckpoint", gmf_GameMonkeyScript_scriptCheckpointNoop, nullptr},
    {"traceInfo", gmf_GameMonkeyScript_scriptCheckpointNoop, nullptr},
    {"clean", gmf_GameMonkeyScript_clean, nullptr},
    {"isCollectingGarbage", gmf_GameMonkeyScript_isCollectingGarbage, nullptr},
    {"getNumObjectsInGC", gmf_GameMonkeyScript_getNumObjectsInGC, nullptr},
    {"loadTableFromXMLFile", gmf_GameMonkeyScript_loadTableFromXMLFile, nullptr},
    {"loadTableFromCompressedXMLFile", gmf_GameMonkeyScript_loadTableFromCompressedXMLFile, nullptr},
    {"loadTableFromXMLSaveRequest", gmf_GameMonkeyScript_loadTableFromXMLSaveRequest, nullptr},
    {"loadTableFromCompressedXMLSaveRequest", gmf_GameMonkeyScript_loadTableFromCompressedXMLSaveRequest, nullptr},
    {"loadTableFromJsonFile", gmf_GameMonkeyScript_loadTableFromJsonFile, nullptr},
    {"loadTableFromCompressedJsonFile", gmf_GameMonkeyScript_loadTableFromCompressedJsonFile, nullptr},
    {"loadTableFromJsonString", gmf_GameMonkeyScript_loadTableFromJsonString, nullptr},
    {"saveTableToJsonFile", gmf_GameMonkeyScript_saveTableToJsonFile, nullptr},
    {"saveTableToCompressedJsonFile", gmf_GameMonkeyScript_saveTableToCompressedJsonFile, nullptr},
    {"saveTableToJsonSaveRequest", gmf_GameMonkeyScript_saveTableToJsonSaveRequest, nullptr},
    {"saveTableToCompressedJsonSaveRequest", gmf_GameMonkeyScript_saveTableToCompressedJsonSaveRequest, nullptr},
    {"loadTableFromJsonSaveRequest", gmf_GameMonkeyScript_loadTableFromJsonSaveRequest, nullptr},
    {"loadTableFromCompressedJsonSaveRequest", gmf_GameMonkeyScript_loadTableFromCompressedJsonSaveRequest, nullptr},
};

gmFunctionEntry s_loggerLib[] = {
    {"logText", gmf_Logger_logText, nullptr},
    {"reset", gmf_Logger_reset, nullptr},
    {"getOutput", gmf_Logger_getOutput, nullptr},
    {"getChangeID", gmf_Logger_getChangeID, nullptr},
    {"outputToFile", gmf_Logger_outputToFile, nullptr},
};

} // namespace

void RememberGameMonkeyScriptLoaded(const std::string& path) {
    g_loadedScripts.emplace(path, false);
}

void RecordGameMonkeyScriptCompilationError(gmMachine& machine, const std::string& path) {
    if (!g_errorFilename.empty()) return;
    bool first = true;
    const char* entry;
    int line = -1;
    while ((entry = machine.GetLog().GetEntry(first, &line)) != nullptr) {
        if (line >= 0) {
            g_errorFilename = path;
            g_errorLine = line;
            g_errorColumn = 0;
            return;
        }
    }
}

void LogGameMonkeyScriptCompilationError(gmMachine& machine, const std::string& path) {
    RecordGameMonkeyScriptCompilationError(machine, path);
    LoggerWrite("In " + path + ":");
    bool first = true;
    bool runtimeSource = false;
    bool stack = false;
    int sourceLine = -1;
    const char* entry;
    while ((entry = machine.GetLog().GetEntry(first, &sourceLine, &runtimeSource)) != nullptr) {
        std::string message(entry);
        if (!message.empty() && message.back() == '\n') message.pop_back();
        if (!message.empty() && message.back() == '\r') message.pop_back();
        if (runtimeSource) {
            stack = false;
            message = "unknown(0) : ";
        } else if (message == "\ncallstack..") {
            stack = true;
        } else if (sourceLine >= 0) {
            stack = false;
            const auto end = message.find(") ");
            if (end != std::string::npos)
                message.replace(0, end + 2, "error (" + path + ":" + std::to_string(sourceLine) + ") ");
        } else if (stack && !message.empty()) {
            message = "  0: __unknown ";
        }
        LoggerWrite(message, 1);
    }
}

void LogMissingScript(const std::string& path, bool fileMissing) {
    if (fileMissing)
        LoggerWrite("ERROR: Could not load script " + path + " because file does not exist.");
    LoggerWrite("ERROR: could not find script: " + path);
}

void LogMissingShaderParameter(const std::string& name) {
    LoggerWrite("Error: Param " + name + " not found in shader (GetShaderParamID)");
}

void LogEntityCreationFailure(const std::string& name) {
    LoggerWrite("ENTITYMANAGER: Failed to create entity type \"" + name + "\"!!");
}

void LogDisabledAudioUnload() {
    LoggerWrite("WARNING: disabled Audio.unloadAllSounds for now because it may crash dirac");
}

bool LogProcessRuntimeException(gmMachine& machine, const std::string& path, const gmLog::Marker& marker,
                                const std::string& globalFunction, bool globalScope, bool includePending) {
    if (!includePending && !machine.GetLog().HasRuntimeExceptionSince(marker)) return false;

    bool first = true;
    bool source = false;
    bool stack = false;
    const char* entry;
    bool hasSource = false;
    while ((entry = machine.GetLog().GetEntryAfter(marker, first, &source)) != nullptr)
        hasSource = hasSource || source;
    if (!hasSource) return false;
    first = true;
    entry = machine.GetLog().GetEntryAfter(marker, first, &source);
    LoggerWrite("Error in file " + path + (globalScope ? ", in global scope:" :
        (globalFunction.empty() ? ", in function unknown:" : ", in global function " + globalFunction + ":")));
    do {
        std::fprintf(stderr, "[gm] %s\n", entry);
        std::string message(entry);
        if (!message.empty() && message.back() == '\n') message.pop_back();
        if (!message.empty() && message.back() == '\r') message.pop_back();
        if (source) {
            // The retail release VM omits script debug metadata.
            stack = false;
            message = "unknown(0) : ";
        } else if (message == "\ncallstack..") {
            stack = true;
        } else if (stack && !message.empty()) {
            message = "  0: __unknown ";
        }
        LoggerWrite(message, 1);
    } while ((entry = machine.GetLog().GetEntryAfter(marker, first, &source)) != nullptr);
    machine.GetLog().DiscardAfter(marker);
    return true;
}

void LogProcessInitWarning(const std::string& path) {
    LoggerWrite(path + ": expecting 'init()' to return a boolean.  Assuming true.");
}

void RequestGameMonkeyScriptCleanPasses(int a_passes) {
    g_cleanPassesRemaining = std::max(a_passes, 1);
}

int GetGameMonkeyScriptCleanPassesRemaining() {
    return g_cleanPassesRemaining;
}

void ServiceGameMonkeyScriptCleanPass(gmMachine& a_machine) {
    if (g_cleanPassesRemaining <= 0) return;
    // Approximation only: retail advances a separately managed, budgeted
    // cleanup cycle here; the local VM exposes only a forced full collection.
    a_machine.CollectGarbage(true);
    --g_cleanPassesRemaining;
}

gmVariable JsonStringToGmVariable(gmMachine& a_machine, const std::string& a_json, const gmVariable* a_extra) {
    rapidjson::Document doc;
    doc.Parse(a_json.c_str());
    if (doc.HasParseError()) return gmVariable::s_null;
    if (a_extra && a_extra->m_type == GM_TABLE && doc.IsObject()) {
        gmTableObject* table = (gmTableObject*)a_machine.GetObject(a_extra->m_value.m_ref);
        for (auto it = doc.MemberBegin(); it != doc.MemberEnd(); ++it) {
            SetJsonObjectKey(a_machine, table, it->name.GetString(),
                             JsonToGmVariable(a_machine, it->value));
        }
        return *a_extra;
    }
    return JsonToGmVariable(a_machine, doc);
}

std::string GmVariableToJsonString(gmMachine& a_machine, const gmVariable& a_var) {
    return GmTableToJsonString(a_machine, a_var);
}

void RegisterGameMonkeyScriptBindings(gmMachine& a_machine) {
    g_loadedScripts.clear();
    g_errorFilename.clear();
    g_errorLine = 0;
    g_errorColumn = 0;
    g_loggerBytes.fill(0);
    g_loggerHead = 0;
    g_loggerChangeId = 1;
    g_gameHooks = a_machine.AllocTableObject();
    RootGmVariable(a_machine, gmVariable(g_gameHooks));
    g_preDrawErrorPending = false;
    g_preDrawErrorPath.clear();
    a_machine.RegisterLibrary(s_gameMonkeyScriptLib, sizeof(s_gameMonkeyScriptLib) / sizeof(s_gameMonkeyScriptLib[0]), "GameMonkeyScript");
    a_machine.RegisterLibrary(s_loggerLib, sizeof(s_loggerLib) / sizeof(s_loggerLib[0]), "Logger");
    a_machine.RegisterLibraryFunction("sysCollectGarbage", gmf_sysCollectGarbage);
    a_machine.RegisterLibraryFunction("sysSetDesiredMemoryUsageHard", gmf_sysSetDesiredMemoryUsageHard);
    a_machine.RegisterLibraryFunction("sysSetDesiredMemoryUsageSoft", gmf_sysSetDesiredMemoryUsageSoft);
    a_machine.RegisterLibraryFunction("sysSetDesiredMemoryUsageAuto", gmf_sysSetDesiredMemoryUsageAuto);
    a_machine.RegisterLibraryFunction("forAllProcesses", gmf_forAllProcesses);
    a_machine.RegisterLibraryFunction("GAME_RegisterFunctionCallbacks", gmf_RegisterGameFunctionCallbacks);
}

void CallRegisteredGameHook(gmMachine& machine, GameHook hook, int argument, bool hasArgument) {
    if (!g_gameHooks) return;
    gmVariable function = g_gameHooks->Get(gmVariable(static_cast<gmint>(hook)));
    if (function.m_type != GM_FUNCTION) {
        if (hook == GameHook::PostDraw && g_preDrawErrorPending) {
            gmLog::Marker marker = machine.GetLog().GetMarker();
            marker.tail = nullptr;
            LogProcessRuntimeException(machine, g_preDrawErrorPath, marker, {}, false, true);
            g_preDrawErrorPending = false;
        }
        return;
    }
    gmFunctionObject* callback = function.GetFunctionObjectSafe();
    const char* source = nullptr;
    const char* filename = nullptr;
    std::string path;
    if (machine.GetSourceCode(callback->GetSourceId(), source, filename) && filename)
        path = filename;
    gmCall call;
    if (!call.BeginFunction(&machine, callback)) return;
    const gmLog::Marker marker = machine.GetLog().GetMarker();
    if (hasArgument) call.AddParamInt(argument);
    call.End();
    if (hook == GameHook::PreDraw) {
        if (machine.GetLog().HasRuntimeExceptionSince(marker)) {
            g_preDrawErrorPath = path;
            g_preDrawErrorPending = true;
        }
        return;
    }
    gmLog::Marker batchMarker = marker;
    if (hook == GameHook::PostDraw) batchMarker.tail = nullptr;
    LogProcessRuntimeException(machine, path, batchMarker, {}, false, hook == GameHook::PostDraw);
    if (hook == GameHook::PostDraw) g_preDrawErrorPending = false;
}

bool FlushPendingGamePreDrawError(gmMachine& machine, const std::string& processPath) {
    if (!g_preDrawErrorPending) return false;
    gmLog::Marker marker = machine.GetLog().GetMarker();
    marker.tail = nullptr;
    bool first = true, source = false, found = false;
    while (machine.GetLog().GetEntryAfter(marker, first, &source)) found |= source;
    if (found) LogProcessRuntimeException(machine, processPath, marker, {}, false, true);
    g_preDrawErrorPending = false;
    return found;
}
