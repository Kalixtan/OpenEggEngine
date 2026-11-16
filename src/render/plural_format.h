#pragma once

#include <algorithm>
#include <cctype>
#include <cstdint>
#include <cstdlib>
#include <limits>
#include <string>
#include <vector>

// The retail value resolver uses a 0x1000-byte scratch buffer. Keep complete
// UTF-8 sequences when an input would exceed its 4095-byte payload.
inline void LimitRetailChoiceSource(std::string& text) {
    if (text.size() <= 0xfff) return;
    size_t offset = 0;
    while (offset < 0xfff) {
        const unsigned char lead = static_cast<unsigned char>(text[offset]);
        const size_t length = lead < 0x80 ? 1 : lead < 0xe0 ? 2 : lead < 0xf0 ? 3 :
                              lead < 0xf8 ? 4 : lead < 0xfc ? 5 : 6;
        if (offset + length > 0xfff) break;
        offset += length;
    }
    text.resize(offset);
}

// Retail 0x14678 parses a decimal argument number after '%'; zero and
// negative numbers select the first argument, and '%%' produces one percent.
inline std::string FormatRetailArguments(const std::string& format,
                                         const std::vector<std::string>& args,
                                         const std::vector<bool>* available = nullptr,
                                         bool* unresolved = nullptr) {
    if (unresolved) *unresolved = false;
    std::string output;
    const auto append = [&output](const std::string& text) {
        size_t offset = 0;
        while (offset < text.size() && output.size() < 0xfff) {
            const unsigned char lead = static_cast<unsigned char>(text[offset]);
            size_t length = lead < 0x80 ? 1 : lead < 0xe0 ? 2 : lead < 0xf0 ? 3 :
                            lead < 0xf8 ? 4 : lead < 0xfc ? 5 : 6;
            length = std::min(length, text.size() - offset);
            if (output.size() + length > 0xfff) break;
            output.append(text, offset, length);
            offset += length;
        }
    };
    for (size_t pos = 0; pos < format.size() && output.size() < 0xfff;) {
        if (format[pos] != '%') {
            const unsigned char lead = static_cast<unsigned char>(format[pos]);
            size_t length = lead < 0x80 ? 1 : lead < 0xe0 ? 2 : lead < 0xf0 ? 3 :
                            lead < 0xf8 ? 4 : lead < 0xfc ? 5 : 6;
            length = std::min(length, format.size() - pos);
            if (output.size() + length > 0xfff) break;
            output.append(format, pos, length);
            pos += length;
            continue;
        }
        const size_t tokenStart = pos++;
        if (pos < format.size() && format[pos] == '%') {
            output.push_back('%');
            ++pos;
            continue;
        }
        const size_t numberStart = pos;
        while (pos < format.size() && std::isspace(static_cast<unsigned char>(format[pos]))) ++pos;
        if (pos < format.size() && (format[pos] == '-' || format[pos] == '+')) ++pos;
        while (pos < format.size() && std::isdigit(static_cast<unsigned char>(format[pos]))) ++pos;
        const std::string number = format.substr(numberStart, pos - numberStart);
        const long parsed = std::strtol(number.c_str(), nullptr, 10);
        const size_t index = parsed <= 1 ? 0 : static_cast<size_t>(parsed - 1);
        if (index < args.size() && (!available || (*available)[index])) append(args[index]);
        else {
            if (unresolved) *unresolved = true;
            append(format.substr(tokenStart, pos - tokenStart));
        }
    }
    return output;
}

// Retail 0x141cc selects the first matching [min:max] alternative and
// replaces each non-escaped percent token with the integer value.
inline std::string FormatRetailIntegerChoice(int32_t value, const std::string& format) {
    size_t start = 0;
    while (start < format.size()) {
        size_t end = format.find('|', start);
        if (end == std::string::npos) end = format.size();
        size_t body = start;
        while (body < end && std::isspace(static_cast<unsigned char>(format[body]))) ++body;
        bool selected = true;
        if (body < end && format[body] == '[') {
            const size_t close = format.find(']', body + 1);
            if (close == std::string::npos || close >= end) return {};
            size_t cursor = body + 1;
            auto skipSpace = [&] {
                while (cursor < end && std::isspace(static_cast<unsigned char>(format[cursor])))
                    ++cursor;
            };
            auto parse = [&] {
                const char* first = format.c_str() + cursor;
                char* tail = nullptr;
                const long parsed = std::strtol(first, &tail, 10);
                // Native 0x13e8c scans whitespace, sign and digits even when
                // strtol finds no digits.
                skipSpace();
                if (cursor < end && (format[cursor] == '-' || format[cursor] == '+')) ++cursor;
                while (cursor < end && std::isdigit(static_cast<unsigned char>(format[cursor])))
                    ++cursor;
                if (tail == first) return int32_t{0};
                if (parsed > std::numeric_limits<int32_t>::max()) return std::numeric_limits<int32_t>::max();
                if (parsed < std::numeric_limits<int32_t>::min()) return std::numeric_limits<int32_t>::min();
                return static_cast<int32_t>(parsed);
            };
            skipSpace();
            const int32_t low = cursor < end && format[cursor] == ':'
                ? std::numeric_limits<int32_t>::min() : parse();
            skipSpace();
            int32_t high = low;
            if (cursor < end && format[cursor] == ':') {
                ++cursor;
                skipSpace();
                high = cursor < end && format[cursor] == ']'
                    ? std::numeric_limits<int32_t>::max() : parse();
            }
            selected = low <= value && value <= high;
            // The parser consumes one character at the cursor without
            // checking for ']'. This exposes malformed-selector characters
            // and upper-bound trailing whitespace in the output.
            const unsigned char lead = cursor < end ? static_cast<unsigned char>(format[cursor]) : 0;
            const size_t length = lead < 0x80 ? 1 : lead < 0xe0 ? 2 : lead < 0xf0 ? 3 :
                                  lead < 0xf8 ? 4 : lead < 0xfc ? 5 : 6;
            body = cursor + std::min(length, end - cursor);
        }
        if (selected) {
            std::string output;
            const std::string number = std::to_string(value);
            while (body < end && output.size() < 0xfff) {
                if (format[body] == '%' && body + 1 < end) {
                    ++body;
                    if (format[body] == '%') {
                        output.push_back('%');
                        ++body;
                    } else {
                        if (output.size() + number.size() > 0xfff) break;
                        output += number;
                        const unsigned char lead = static_cast<unsigned char>(format[body]);
                        size_t length = lead < 0x80 ? 1 : lead < 0xe0 ? 2 : lead < 0xf0 ? 3 :
                                        lead < 0xf8 ? 4 : lead < 0xfc ? 5 : 6;
                        body += std::min(length, end - body);
                    }
                } else {
                    const unsigned char lead = static_cast<unsigned char>(format[body]);
                    size_t length = lead < 0x80 ? 1 : lead < 0xe0 ? 2 : lead < 0xf0 ? 3 :
                                    lead < 0xf8 ? 4 : lead < 0xfc ? 5 : 6;
                    length = std::min(length, end - body);
                    if (output.size() + length > 0xfff) break;
                    output.append(format, body, length);
                    body += length;
                }
            }
            return output;
        }
        if (end == format.size()) break;
        start = end + 1;
    }
    return {};
}
