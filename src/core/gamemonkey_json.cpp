#include "gamemonkey_json.h"
#include "gmMachine.h"
#include "gmStringObject.h"
#include "gmTableObject.h"
#include <rapidjson/memorystream.h>
#include <rapidjson/reader.h>
#include <cerrno>
#include <charconv>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <limits>
#include <string>
#include <vector>

namespace {

class PartialJsonHandler : public rapidjson::BaseReaderHandler<rapidjson::UTF8<>, PartialJsonHandler> {
public:
    PartialJsonHandler(gmMachine& machine, GameMonkeyJsonMode mode)
        : m_machine(machine), m_mode(mode), m_root(machine.AllocTableObject()) {}

    gmVariable Result() const { return gmVariable(m_root); }
    bool Null() { return Add(gmVariable::s_null); }
    bool Bool(bool value) { return Add(gmVariable(static_cast<gmint>(value))); }
    bool Double(double value) { return Add(gmVariable(static_cast<float>(value))); }
    bool String(const char* value, rapidjson::SizeType length, bool) {
        return Add(gmVariable(m_machine.AllocStringObject(value, static_cast<int>(length))));
    }
    bool RawNumber(const char* value, rapidjson::SizeType length, bool) {
        const std::string_view token(value, length);
        if (token.find_first_of(".eE") == std::string_view::npos) {
            int64_t integer = 0;
            const auto parsed = std::from_chars(token.data(), token.data() + token.size(), integer);
            if (parsed.ec != std::errc{} || parsed.ptr != token.data() + token.size()) return false;
            if (m_mode == GameMonkeyJsonMode::Leaderboard && integer >= 0x100000000LL)
                return Add(gmVariable(m_machine.AllocStringObject(std::to_string(integer).c_str())));
            return Add(gmVariable(static_cast<gmint>(integer)));
        }

        const std::string number(token);
        char* end = nullptr;
        errno = 0;
        const double parsed = std::strtod(number.c_str(), &end);
        const bool rangeOverflow = errno == ERANGE &&
            (parsed == std::numeric_limits<double>::max() ||
             parsed == std::numeric_limits<double>::lowest());
        if (end != number.c_str() + number.size() || rangeOverflow || !std::isfinite(parsed)) return false;
        return Double(parsed);
    }
    bool Key(const char* value, rapidjson::SizeType length, bool) {
        if (m_stack.empty()) return false;
        m_stack.back().key.assign(value, length);
        return true;
    }
    bool StartObject() { return Start(false); }
    bool StartArray() { return Start(true); }
    bool EndObject(rapidjson::SizeType) { return End(); }
    bool EndArray(rapidjson::SizeType) { return End(); }

private:
    struct Frame {
        gmTableObject* table;
        bool array;
        int index = 0;
        std::string key;
    };
    bool Add(const gmVariable& value) {
        if (m_stack.empty()) return false;
        Frame& frame = m_stack.back();
        if (frame.array) frame.table->Set(&m_machine, frame.index++, value);
        else frame.table->Set(&m_machine, frame.key.c_str(), value);
        return true;
    }
    bool Start(bool array) {
        gmTableObject* table = m_root;
        if (!m_stack.empty()) {
            table = m_machine.AllocTableObject();
            if (!Add(gmVariable(table))) return false;
        }
        if (array && m_mode == GameMonkeyJsonMode::Save) table->SetJsonArray(true);
        m_stack.push_back({table, array, 0, {}});
        return true;
    }
    bool End() {
        if (m_stack.empty()) return false;
        m_stack.pop_back();
        return true;
    }
    gmMachine& m_machine;
    GameMonkeyJsonMode m_mode;
    gmTableObject* m_root;
    std::vector<Frame> m_stack;
};

} // namespace

GameMonkeyJsonResult ParseGameMonkeyJson(gmMachine& machine, std::string_view bytes, GameMonkeyJsonMode mode) {
    PartialJsonHandler handler(machine, mode);
    rapidjson::MemoryStream stream(bytes.data(), bytes.size());
    rapidjson::Reader reader;
    const auto result = reader.Parse<rapidjson::kParseNumbersAsStringsFlag>(stream, handler);
    // Retail reports the input feed status. Finalizing a truncated document
    // can fail later, after the feed has already succeeded.
    bool feedError = stream.Tell() < bytes.size();
    if (result.Code() == rapidjson::kParseErrorTermination ||
        result.Code() == rapidjson::kParseErrorNumberTooBig) {
        feedError = true;
    }
    return {handler.Result(), feedError};
}
