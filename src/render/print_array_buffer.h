#pragma once

#include <cstddef>
#include <string>

// The retail printArray wrapper uses a 0x800-byte concatenation buffer.
inline void AppendPrintArrayItem(std::string& output, const std::string& item) {
    constexpr std::size_t capacity = 0x800;
    if (output.size() >= capacity) return;
    std::size_t remaining = capacity - output.size();
    std::size_t offset = 0;
    while (remaining > 1 && offset < item.size() && item[offset] != '\0') {
        const auto lead = static_cast<unsigned char>(item[offset]);
        const std::size_t length = lead < 0x80 ? 1 : lead < 0xe0 ? 2 :
                                   lead < 0xf0 ? 3 : lead < 0xf8 ? 4 :
                                   lead < 0xfc ? 5 : 6;
        if (length >= remaining || length > item.size() - offset) break;
        output.append(item, offset, length);
        offset += length;
        remaining -= length;
    }
    if (remaining > 0) output.push_back(' ');
}
