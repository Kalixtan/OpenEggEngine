#include "gmThread.h"
#include "gmStringObject.h"
#include "gmTableObject.h"
#include "gmHelpers.h"
#include "stringhelper_bindings.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cctype>
#include <string>
#include <vector>
#include <algorithm>

namespace {

gmType g_stringStreamType = -1;
struct StringStreamData { std::string text; };

int GM_CDECL gmf_String_Float(gmThread* a_thread) {
    const gmVariable* self = a_thread->GetThis();
    if (!self || self->m_type != GM_STRING) return GM_EXCEPTION;
    auto* string = static_cast<gmStringObject*>(a_thread->GetMachine()->GetObject(self->m_value.m_ref));
    if (!string) return GM_EXCEPTION;
    a_thread->PushFloat(static_cast<gmfloat>(std::strtod(string->GetString(), nullptr)));
    return GM_OK;
}

int GM_CDECL gmf_String_Length(gmThread* a_thread) {
    const gmVariable* self = a_thread->GetThis();
    if (!self || self->m_type != GM_STRING) {
        a_thread->PushNull();
        return GM_OK;
    }
    gmStringObject* string = static_cast<gmStringObject*>(
        a_thread->GetMachine()->GetObject(self->m_value.m_ref));
    a_thread->PushInt(string ? string->GetLength() : 0);
    return GM_OK;
}

int GM_CDECL gmf_String_Mid(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(2);
    gmint first = 0;
    gmint count = 0;
    if (!gmGetFloatOrIntParamAsInt(a_thread, 0, first) ||
        !gmGetFloatOrIntParamAsInt(a_thread, 1, count)) {
        return GM_EXCEPTION;
    }
    const gmVariable* self = a_thread->GetThis();
    if (!self || self->m_type != GM_STRING) return GM_EXCEPTION;
    auto* string = static_cast<gmStringObject*>(
        a_thread->GetMachine()->GetObject(self->m_value.m_ref));
    if (!string) return GM_EXCEPTION;

    const gmint length = string->GetLength();
    first = std::max<gmint>(first, 0);
    count = std::max<gmint>(count, 0);
    if (first >= length) {
        first = length;
        count = 0;
    } else {
        count = std::min(count, length - first);
    }
    const std::string result(string->GetString() + first, static_cast<size_t>(count));
    a_thread->PushNewString(result.c_str(), count);
    return GM_OK;
}

gmFunctionEntry s_stringLib[] = {
    {"Float", gmf_String_Float, nullptr},
    {"Length", gmf_String_Length, nullptr},
    {"Mid", gmf_String_Mid, nullptr},
};

gmint ReadTimeMilliseconds(gmThread* a_thread) {
    const gmVariable value = a_thread->Param(0);
    if (value.m_type == GM_FLOAT) return static_cast<gmint>(value.m_value.m_float);
    return value.m_value.m_int;
}

struct RetailTimeParts {
    int minutes;
    int seconds;
    int hundredths;
};

RetailTimeParts GetRetailTimeParts(gmint a_milliseconds, bool a_clampInput) {
    long long magnitude = a_milliseconds;
    if (magnitude < 0) magnitude = -magnitude;
    if (a_clampInput) magnitude = std::min<long long>(magnitude, 5999990);

    // Retail converts through single precision: ms * 0.001, then / 60.
    // Keep each step rounded as float; integer division differs near some
    // minute boundaries on the PS3 build.
    const float milliseconds = static_cast<float>(magnitude);
    volatile float seconds = milliseconds * 0.001f;
    volatile float totalMinutes = seconds * (1.0f / 60.0f);
    const int minutes = static_cast<int>(totalMinutes);
    volatile float minuteFraction = totalMinutes - static_cast<float>(minutes);
    volatile float secondValue = minuteFraction * 60.0f;
    const int wholeSeconds = static_cast<int>(secondValue);

    const long long elapsedSeconds = magnitude / 1000;
    volatile float millisecondRemainder = milliseconds -
        static_cast<float>(elapsedSeconds * 1000);
    volatile float hundredthValue = millisecondRemainder * 0.1f;
    return {
        a_clampInput ? minutes : std::min(minutes, 99),
        wholeSeconds,
        static_cast<int>(hundredthValue),
    };
}

std::string FormatRetailTime(const RetailTimeParts& a_time) {
    char buf[32];
    std::snprintf(buf, sizeof(buf), "%02d:%02d.%02d",
                  a_time.minutes, a_time.seconds, a_time.hundredths);
    return buf;
}

char ReadRetailCharArgument(gmThread* a_thread, int a_param) {
    // These retail wrappers cast the argument's raw 32-bit value to char.
    // For normal script calls this is an integer character code. Keep the same
    // low-byte behavior for other tags rather than treating strings as text.
    const gmVariable value = a_thread->Param(a_param, gmVariable::s_null);
    return static_cast<char>(static_cast<unsigned char>(value.m_value.m_int));
}

gmint ReadRetailIntArgument(gmThread* a_thread, int a_param) {
    const gmVariable value = a_thread->Param(a_param, gmVariable::s_null);
    return value.m_value.m_int;
}

/**
 * @ingroup script_api
 * @brief `STRINGHELPER_ConvertToInt`
 * Script call: `STRINGHELPER_ConvertToInt(str: string) -> int | null`.
 * Parses a decimal integer; returns null when no digits are found.
 */
int GM_CDECL gmf_STRINGHELPER_ConvertToInt(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    GM_STRING_PARAM(str, 0, "");
    char* end = nullptr;
    long value = std::strtol(str, &end, 10);
    if (end == str) {
        a_thread->PushNull();
    } else {
        a_thread->PushInt((gmint)value);
    }
    return GM_OK;
}

int GM_CDECL gmf_STRINGHELPER_MakeTimeTable(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    gmMachine* machine = a_thread->GetMachine();
    const RetailTimeParts time = GetRetailTimeParts(ReadTimeMilliseconds(a_thread), true);
    gmTableObject* result = a_thread->PushNewTable();
    // Retail keys root table with 0=format and 1..3=component tables.
    // Component order is minutes, seconds, hundredths; each child stores one
    // string under "untranslated".
    gmStringObject* format = a_thread->PushNewString("%1:%2.%3");
    result->Set(machine, 0, gmVariable(format));
    a_thread->Pop();

    const int values[] = {time.minutes, time.seconds, time.hundredths};
    for (int i = 0; i < 3; ++i) {
        char value[8];
        std::snprintf(value, sizeof(value), "%02d", values[i]);
        gmTableObject* component = a_thread->PushNewTable();
        gmStringObject* text = a_thread->PushNewString(value);
        component->Set(machine, "untranslated", gmVariable(text));
        a_thread->Pop();
        result->Set(machine, i + 1, gmVariable(component));
        a_thread->Pop();
    }
    return GM_OK;
}

int GM_CDECL gmf_STRINGHELPER_ConvertHexStringToInt(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    GM_STRING_PARAM(str, 0, "");
    a_thread->PushInt((gmint)std::strtol(str, nullptr, 16));
    return GM_OK;
}

/**
 * @ingroup script_api
 * @brief `STRINGHELPER_GetFirstOccurrence`
 * Script call: `STRINGHELPER_GetFirstOccurrence(needle: string, haystack: string) -> int`.
 * Returns the 1-based match position, or 0 if there is no match.
 */
int GM_CDECL gmf_STRINGHELPER_GetFirstOccurrence(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(2);
    GM_STRING_PARAM(needle, 0, "");
    GM_STRING_PARAM(haystack, 1, "");
    if (!needle || !*needle) { a_thread->PushInt(0); return GM_OK; }
    const char* found = std::strstr(haystack, needle);
    a_thread->PushInt(found ? (gmint)((found - haystack) + 1) : 0);
    return GM_OK;
}

int GM_CDECL gmf_STRINGHELPER_CopyAndSetChar(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(3);
    const gmint index = ReadRetailIntArgument(a_thread, 0);
    GM_STRING_PARAM(newChar, 1, "");
    GM_STRING_PARAM(source, 2, "");
    std::string out = source;
    // Retail checks this zero-based index against the byte length, then
    // writes the replacement's first byte at that offset (Ghidra: 0xa9308).
    int i = index;
    if (i >= 0 && i < (int)out.size() && newChar && *newChar) {
        out[(size_t)i] = newChar[0];
    }
    a_thread->PushNewString(out.c_str());
    return GM_OK;
}

/**
 * @ingroup script_api
 * @brief `STRINGHELPER_GetLength`
 * Script call: `STRINGHELPER_GetLength(str: string) -> int`.
 * Returns the byte length of `str`.
 */
int GM_CDECL gmf_STRINGHELPER_GetLength(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    const gmVariable value = a_thread->Param(0, gmVariable::s_null);
    if (value.m_type != GM_STRING) {
        a_thread->PushInt(0);
        return GM_OK;
    }
    const auto* string = static_cast<gmStringObject*>(
        a_thread->GetMachine()->GetObject(value.m_value.m_ref));
    // Retail STRINGHELPER_GetLength reads the GameMonkey string object's
    // stored length (Ghidra: 0x000a8868), which can differ from strlen when
    // a native returns a buffer length including its terminator.
    a_thread->PushInt(string ? string->GetLength() : 0);
    return GM_OK;
}

int GM_CDECL gmf_STRINGHELPER_GetChar(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(2);
    const gmint index = ReadRetailIntArgument(a_thread, 0);
    GM_STRING_PARAM(str, 1, "");
    char buf[2] = {0, 0};
    size_t len = std::strlen(str);
    if (index >= 0 && (size_t)index < len) buf[0] = str[index];
    a_thread->PushNewString(buf);
    return GM_OK;
}

/**
 * @ingroup script_api
 * @brief `STRINGHELPER_Char`
 * Script call: `STRINGHELPER_Char(code: any) -> string`.
 * Returns a one-byte string made from the low byte of the argument payload.
 */
int GM_CDECL gmf_STRINGHELPER_Char(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    const char value = ReadRetailCharArgument(a_thread, 0);
    const char bytes[2] = {value, '\0'};
    // Retail passes an explicit byte count of one, so code zero remains a
    // one-byte string rather than becoming an empty C string.
    a_thread->PushNewString(bytes, 1);
    return GM_OK;
}

int GM_CDECL gmf_MakeGMScriptFilename(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    GM_STRING_PARAM(typeName, 0, "");
    std::string path = typeName;
    path += ".gm";
    for (char& c : path) if (c == '_') c = '/';
    a_thread->PushNewString(path.c_str());
    return GM_OK;
}

/**
 * @ingroup script_api
 * @brief `STRINGHELPER_GetLastOccurrence`
 * Script call: `STRINGHELPER_GetLastOccurrence(needle: string, haystack: string) -> int`.
 * Returns the 1-based last match position, or 0 if there is no match.
 */
int GM_CDECL gmf_STRINGHELPER_GetLastOccurrence(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(2);
    GM_STRING_PARAM(needle, 0, "");
    GM_STRING_PARAM(haystack, 1, "");
    if (!needle || !*needle) { a_thread->PushInt(0); return GM_OK; }
    std::string hay(haystack);
    size_t pos = hay.rfind(needle);
    a_thread->PushInt(pos == std::string::npos ? 0 : (gmint)(pos + 1));
    return GM_OK;
}

/**
 * @ingroup script_api
 * @brief `STRINGHELPER_FormatLevelName`
 * Script call: `STRINGHELPER_FormatLevelName(name: string) -> string`.
 * Replaces path/control characters with spaces and trims the result.
 */
int GM_CDECL gmf_STRINGHELPER_FormatLevelName(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    GM_STRING_PARAM(name, 0, "");
    std::string s(name);
    for (char& c : s) {
        if (c == '^' || c == '\\' || c == '/' || c == '\n' || c == '{' || c == '}') c = ' ';
    }
    size_t begin = s.find_first_not_of(" \t");
    size_t end = s.find_last_not_of(" \t");
    a_thread->PushNewString(begin == std::string::npos ? "" : s.substr(begin, end - begin + 1).c_str());
    return GM_OK;
}

int GM_CDECL gmf_STRINGHELPER_Backspace(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    GM_STRING_PARAM(str, 0, "");
    std::string s(str);
    // Retail copies the string, then FUN_000c9710 writes NUL over its last byte.
    if (!s.empty()) s.pop_back();
    a_thread->PushNewString(s.c_str());
    return GM_OK;
}

/**
 * @ingroup script_api
 * @brief `STRINGHELPER_MakeTimeString`
 * Script call: `STRINGHELPER_MakeTimeString(milliseconds: number) -> string`.
 * Formats milliseconds as `MM:SS.hh`; minutes cap at 99.
 */
int GM_CDECL gmf_STRINGHELPER_MakeTimeString(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    const RetailTimeParts time = GetRetailTimeParts(ReadTimeMilliseconds(a_thread), false);
    const std::string result = FormatRetailTime(time);
    a_thread->PushNewString(result.c_str());
    return GM_OK;
}

int GM_CDECL gmf_STRINGHELPER_IsBackspace(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    const char c = ReadRetailCharArgument(a_thread, 0);
    a_thread->PushInt((c == 8 || c == 127) ? 1 : 0);
    return GM_OK;
}
int GM_CDECL gmf_STRINGHELPER_IsLowercase(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    const char c = ReadRetailCharArgument(a_thread, 0);
    a_thread->PushInt(std::islower(static_cast<unsigned char>(c)) ? 1 : 0);
    return GM_OK;
}
int GM_CDECL gmf_STRINGHELPER_IsUppercase(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    const char c = ReadRetailCharArgument(a_thread, 0);
    a_thread->PushInt(std::isupper(static_cast<unsigned char>(c)) ? 1 : 0);
    return GM_OK;
}
int GM_CDECL gmf_STRINGHELPER_IsAlpha(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    const gmVariable value = a_thread->Param(0, gmVariable::s_null);
    bool isAlpha = false;
    if (value.m_type == GM_STRING) {
        const auto* str = static_cast<const gmStringObject*>(
            a_thread->GetMachine()->GetObject(value.m_value.m_ref));
        if (str && str->GetLength() == 1) {
            isAlpha = std::isalpha(static_cast<unsigned char>(str->GetString()[0])) != 0;
        }
    }
    // Retail requires a one-byte GM string here; integer character codes are
    // handled by the other character predicates, not IsAlpha (Ghidra: 0xa8a4c).
    a_thread->PushInt(isAlpha ? 1 : 0);
    return GM_OK;
}
int GM_CDECL gmf_STRINGHELPER_IsWhitespace(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    const gmVariable value = a_thread->Param(0, gmVariable::s_null);
    if (value.m_type == GM_INT) {
        const char c = static_cast<char>(static_cast<unsigned char>(value.m_value.m_int));
        a_thread->PushInt(std::isspace(static_cast<unsigned char>(c)) ? 1 : 0);
        return GM_OK;
    }
    if (value.m_type == GM_STRING) {
        const auto* str = static_cast<const gmStringObject*>(
            a_thread->GetMachine()->GetObject(value.m_value.m_ref));
        const bool whitespace = str && str->GetLength() == 1 &&
            std::isspace(static_cast<unsigned char>(str->GetString()[0]));
        a_thread->PushInt(whitespace ? 1 : 0);
        return GM_OK;
    }
    // Retail returns GM_EXCEPTION for null, float, and non-string object tags.
    return GM_EXCEPTION;
}
int GM_CDECL gmf_STRINGHELPER_IsNumeric(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    const gmVariable value = a_thread->Param(0, gmVariable::s_null);
    const auto* string = value.m_type == GM_STRING
        ? static_cast<const gmStringObject*>(a_thread->GetMachine()->GetObject(value.m_value.m_ref))
        : nullptr;
    bool numeric = string && string->GetLength() > 0;
    if (numeric) {
        const char* bytes = string->GetString();
        for (gmint i = 0; i < string->GetLength(); ++i) {
            if (bytes[i] < '0' || bytes[i] > '9') {
                numeric = false;
                break;
            }
        }
    }
    a_thread->PushInt(numeric ? 1 : 0);
    return GM_OK;
}
int GM_CDECL gmf_STRINGHELPER_IsAlphanumeric(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    const char c = ReadRetailCharArgument(a_thread, 0);
    a_thread->PushInt(std::isalnum(static_cast<unsigned char>(c)) ? 1 : 0);
    return GM_OK;
}

int GM_CDECL gmf_STRINGHELPER_MakeLowercase(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    GM_STRING_PARAM(str, 0, "");
    std::string s(str);
    for (char& c : s) c = (char)std::tolower((unsigned char)c);
    a_thread->PushNewString(s.c_str());
    return GM_OK;
}
int GM_CDECL gmf_STRINGHELPER_MakeUppercase(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    GM_STRING_PARAM(str, 0, "");
    std::string s(str);
    for (char& c : s) c = (char)std::toupper((unsigned char)c);
    a_thread->PushNewString(s.c_str());
    return GM_OK;
}

int GM_CDECL gmf_STRINGHELPER_GetSubString(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(3);
    const gmint start = ReadRetailIntArgument(a_thread, 0);
    const gmint end = ReadRetailIntArgument(a_thread, 1);
    GM_STRING_PARAM(str, 2, "");
    int len = (int)std::strlen(str);
    if (end < start || start < 0 || end < 0 || end >= len) {
        a_thread->PushNewString("");
        return GM_OK;
    }
    a_thread->PushNewString(std::string(str + start, (size_t)(end - start + 1)).c_str());
    return GM_OK;
}

int GM_CDECL gmf_STRINGHELPER_ConvertToReal(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    GM_STRING_PARAM(str, 0, "");
    char* end = nullptr;
    float value = std::strtof(str, &end);
    if (end == str) { a_thread->PushNull(); return GM_OK; }
    a_thread->PushFloat(value);
    return GM_OK;
}

int GM_CDECL gmf_STRINGHELPER_ConvertMSStringToSecondInt(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    GM_STRING_PARAM(str, 0, "");
    char* end = nullptr;
    long long ms = std::strtoll(str, &end, 10);
    if (end == str) { a_thread->PushNull(); return GM_OK; }
    a_thread->PushInt((gmint)(ms / 1000));
    return GM_OK;
}

int GM_CDECL gmf_STRINGHELPER_MakeHexString(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    const gmint value = ReadRetailIntArgument(a_thread, 0);
    char buf[16];
    std::snprintf(buf, sizeof(buf), "%X", (unsigned int)value);
    a_thread->PushNewString(buf);
    return GM_OK;
}

int GM_CDECL gmf_STRINGHELPER_BeginsWith(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(2);
    GM_STRING_PARAM(str, 0, "");
    GM_STRING_PARAM(prefix, 1, "");
    size_t plen = std::strlen(prefix);
    a_thread->PushInt((std::strlen(str) >= plen && std::strncmp(str, prefix, plen) == 0) ? 1 : 0);
    return GM_OK;
}
int GM_CDECL gmf_STRINGHELPER_BeginsWithSkipSpaceNoCase(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(2);
    GM_STRING_PARAM(str, 0, "");
    GM_STRING_PARAM(prefix, 1, "");
    const char* s = str;
    while (*s == ' ' || *s == '\t') ++s;
    size_t plen = std::strlen(prefix);
    bool ok = std::strlen(s) >= plen;
    for (size_t i = 0; ok && i < plen; ++i) {
        ok = std::tolower((unsigned char)s[i]) == std::tolower((unsigned char)prefix[i]);
    }
    a_thread->PushInt(ok ? 1 : 0);
    return GM_OK;
}

int GM_CDECL gmf_STRINGHELPER_IsEntireStringWhitespace(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    GM_STRING_PARAM(str, 0, "");
    bool allSpace = true;
    for (const char* p = str; *p; ++p) { if (!std::isspace((unsigned char)*p)) { allSpace = false; break; } }
    a_thread->PushInt(allSpace ? 1 : 0);
    return GM_OK;
}

int GM_CDECL gmf_STRINGHELPER_StringCompare(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(2);
    GM_STRING_PARAM(a, 0, "");
    GM_STRING_PARAM(b, 1, "");
    a_thread->PushInt((gmint)std::strcmp(a, b));
    return GM_OK;
}

int GM_CDECL gmf_STRINGHELPER_SortAscending(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_TABLE_PARAM(table, 0);
    bool sortByValue = true;
    // Retail only reads the selector for exactly two args, and only if it is GM_INT.
    if (a_thread->GetNumParams() == 2 && a_thread->Param(1).m_type == GM_INT) {
        sortByValue = a_thread->ParamInt(1, 1) != 0;
    }

    gmMachine& m = *a_thread->GetMachine();
    std::vector<std::string> strings;
    gmTableIterator it;
    for (gmTableNode* n = table->GetFirst(it); n; n = table->GetNext(it)) {
        const gmVariable& field = sortByValue ? n->m_value : n->m_key;
        if (field.m_type == GM_STRING) {
            strings.emplace_back(((gmStringObject*)m.GetObject(field.m_value.m_ref))->GetString());
        }
    }
    std::sort(strings.begin(), strings.end());

    gmTableObject* out = m.AllocTableObject();
    for (size_t i = 0; i < strings.size(); ++i) {
        out->Set(&m, (int)i, gmVariable(m.AllocStringObject(strings[i].c_str())));
    }
    out->Set(&m, "size", gmVariable((gmint)strings.size()));
    a_thread->PushTable(out);
    return GM_OK;
}


StringStreamData* ThisStringStream(gmThread* a_thread, int a_param) {
    gmVariable v = a_thread->Param(a_param);
    if (v.m_type != g_stringStreamType) return nullptr;
    return (StringStreamData*)((gmUserObject*)a_thread->GetMachine()->GetObject(v.m_value.m_ref))->m_user;
}

int GM_CDECL gmf_STRINGSTREAM_Create(gmThread* a_thread) {
    (void)a_thread;
    StringStreamData* data = new StringStreamData();
    gmUserObject* obj = a_thread->GetMachine()->AllocUserObject(data, g_stringStreamType);
    a_thread->Push(gmVariable(obj));
    return GM_OK;
}
int GM_CDECL gmf_STRINGSTREAM_Append(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(2);
    StringStreamData* ss = ThisStringStream(a_thread, 0);
    if (!ss) { GM_EXCEPTION_MSG("STRINGSTREAM_Append: expecting a StringStream as param 0"); return GM_EXCEPTION; }
    gmVariable v = a_thread->Param(1);
    if (v.m_type == GM_INT) {
        ss->text += std::to_string(v.m_value.m_int);
    } else if (v.m_type == GM_FLOAT) {
        char buf[64]; std::snprintf(buf, sizeof(buf), "%g", v.m_value.m_float);
        ss->text += buf;
    } else if (v.m_type == GM_STRING) {
        ss->text += ((gmStringObject*)a_thread->GetMachine()->GetObject(v.m_value.m_ref))->GetString();
    } else {
        GM_EXCEPTION_MSG("STRINGSTREAM_Append: expecting an int, float, or string value");
        return GM_EXCEPTION;
    }
    return GM_OK;
}
int GM_CDECL gmf_STRINGSTREAM_GetString(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    StringStreamData* ss = ThisStringStream(a_thread, 0);
    if (!ss) { GM_EXCEPTION_MSG("STRINGSTREAM_GetString: expecting a StringStream as param 0"); return GM_EXCEPTION; }
    a_thread->PushNewString(ss->text.c_str());
    return GM_OK;
}
int GM_CDECL gmf_STRINGSTREAM_Delete(gmThread* a_thread) {
    (void)a_thread; // no-op, see header comment above
    return GM_OK;
}

void GM_CDECL StringStreamGCDestruct(gmMachine* a_machine, gmUserObject* a_object) {
    (void)a_machine;
    delete (StringStreamData*)a_object->m_user;
}

} // namespace

void RegisterStringHelperBindings(gmMachine& a_machine) {
    a_machine.RegisterTypeLibrary(GM_STRING, s_stringLib,
                                  sizeof(s_stringLib) / sizeof(s_stringLib[0]));
    a_machine.RegisterLibraryFunction("STRINGHELPER_MakeTimeTable", gmf_STRINGHELPER_MakeTimeTable);
    a_machine.RegisterLibraryFunction("STRINGHELPER_ConvertToInt", gmf_STRINGHELPER_ConvertToInt);
    a_machine.RegisterLibraryFunction("STRINGHELPER_ConvertHexStringToInt", gmf_STRINGHELPER_ConvertHexStringToInt);
    a_machine.RegisterLibraryFunction("STRINGHELPER_GetFirstOccurrence", gmf_STRINGHELPER_GetFirstOccurrence);
    a_machine.RegisterLibraryFunction("STRINGHELPER_CopyAndSetChar", gmf_STRINGHELPER_CopyAndSetChar);
    a_machine.RegisterLibraryFunction("MakeGMScriptFilename", gmf_MakeGMScriptFilename);
    a_machine.RegisterLibraryFunction("STRINGHELPER_GetLength", gmf_STRINGHELPER_GetLength);
    a_machine.RegisterLibraryFunction("STRINGHELPER_GetChar", gmf_STRINGHELPER_GetChar);
    a_machine.RegisterLibraryFunction("STRINGHELPER_Char", gmf_STRINGHELPER_Char);
    a_machine.RegisterLibraryFunction("STRINGHELPER_GetLastOccurrence", gmf_STRINGHELPER_GetLastOccurrence);
    a_machine.RegisterLibraryFunction("STRINGHELPER_FormatLevelName", gmf_STRINGHELPER_FormatLevelName);
    a_machine.RegisterLibraryFunction("STRINGHELPER_Backspace", gmf_STRINGHELPER_Backspace);
    a_machine.RegisterLibraryFunction("STRINGHELPER_MakeTimeString", gmf_STRINGHELPER_MakeTimeString);
    a_machine.RegisterLibraryFunction("STRINGHELPER_IsBackspace", gmf_STRINGHELPER_IsBackspace);
    a_machine.RegisterLibraryFunction("STRINGHELPER_IsLowercase", gmf_STRINGHELPER_IsLowercase);
    a_machine.RegisterLibraryFunction("STRINGHELPER_IsUppercase", gmf_STRINGHELPER_IsUppercase);
    a_machine.RegisterLibraryFunction("STRINGHELPER_IsAlpha", gmf_STRINGHELPER_IsAlpha);
    a_machine.RegisterLibraryFunction("STRINGHELPER_IsWhitespace", gmf_STRINGHELPER_IsWhitespace);
    a_machine.RegisterLibraryFunction("STRINGHELPER_IsNumeric", gmf_STRINGHELPER_IsNumeric);
    a_machine.RegisterLibraryFunction("STRINGHELPER_IsAlphanumeric", gmf_STRINGHELPER_IsAlphanumeric);
    a_machine.RegisterLibraryFunction("STRINGHELPER_MakeLowercase", gmf_STRINGHELPER_MakeLowercase);
    a_machine.RegisterLibraryFunction("STRINGHELPER_MakeUppercase", gmf_STRINGHELPER_MakeUppercase);
    a_machine.RegisterLibraryFunction("STRINGHELPER_GetSubString", gmf_STRINGHELPER_GetSubString);
    a_machine.RegisterLibraryFunction("STRINGHELPER_ConvertToReal", gmf_STRINGHELPER_ConvertToReal);
    a_machine.RegisterLibraryFunction("STRINGHELPER_ConvertMSStringToSecondInt", gmf_STRINGHELPER_ConvertMSStringToSecondInt);
    a_machine.RegisterLibraryFunction("STRINGHELPER_MakeHexString", gmf_STRINGHELPER_MakeHexString);
    a_machine.RegisterLibraryFunction("STRINGHELPER_BeginsWith", gmf_STRINGHELPER_BeginsWith);
    a_machine.RegisterLibraryFunction("STRINGHELPER_BeginsWithSkipSpaceNoCase", gmf_STRINGHELPER_BeginsWithSkipSpaceNoCase);
    a_machine.RegisterLibraryFunction("STRINGHELPER_IsEntireStringWhitespace", gmf_STRINGHELPER_IsEntireStringWhitespace);
    a_machine.RegisterLibraryFunction("STRINGHELPER_StringCompare", gmf_STRINGHELPER_StringCompare);
    a_machine.RegisterLibraryFunction("STRINGHELPER_SortAscending", gmf_STRINGHELPER_SortAscending);

    g_stringStreamType = a_machine.CreateUserType("StringStream");
    a_machine.RegisterUserCallbacks(g_stringStreamType, nullptr, StringStreamGCDestruct, nullptr);
    a_machine.RegisterLibraryFunction("STRINGSTREAM_Create", gmf_STRINGSTREAM_Create);
    a_machine.RegisterLibraryFunction("STRINGSTREAM_Append", gmf_STRINGSTREAM_Append);
    a_machine.RegisterLibraryFunction("STRINGSTREAM_GetString", gmf_STRINGSTREAM_GetString);
    a_machine.RegisterLibraryFunction("STRINGSTREAM_Delete", gmf_STRINGSTREAM_Delete);
}
