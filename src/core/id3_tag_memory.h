#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

struct RetailId3Tag {
    std::string name;
    std::uint32_t valueBytes;
    int type;
    bool text;
    bool temporaryValue = true;
};

inline std::optional<std::vector<RetailId3Tag>> RetailId3v1Tags(
    const std::uint8_t* footer, std::size_t size) {
    if (!footer || size != 128 || footer[0] != 'T' || footer[1] != 'A' || footer[2] != 'G')
        return std::nullopt;
    std::vector<RetailId3Tag> tags;
    const auto addText = [&](const char* name, std::size_t start, std::size_t capacity) {
        std::size_t length = 0;
        while (length < capacity && footer[start + length]) ++length;
        if (length) tags.push_back({name, static_cast<std::uint32_t>(length + 1), 3, false, false});
    };
    addText("TITLE", 3, 30);
    addText("ARTIST", 33, 30);
    addText("ALBUM", 63, 30);
    addText("YEAR", 93, 4);
    addText("COMMENT", 97, 30);
    if (footer[125] == 0 && footer[126] != 0) {
        const auto number = std::to_string(footer[126]);
        tags.push_back({"TRACK", static_cast<std::uint32_t>(number.size() + 1), 3, false, false});
    }
    const auto genre = std::to_string(footer[127]);
    tags.push_back({"GENRE", static_cast<std::uint32_t>(genre.size() + 1), 3, false, false});
    return tags;
}

// Extract allocation-relevant ID3v2.3/v2.4 frame metadata. Retail reads the
// frame length as a big-endian integer for both versions, including v2.4.
inline std::optional<std::vector<RetailId3Tag>> RetailId3Tags(
    const std::uint8_t* data, std::size_t size) {
    if (!data || size < 10 || data[0] != 'I' || data[1] != 'D' || data[2] != '3' ||
        (data[3] != 3 && data[3] != 4) || data[5] != 0) return std::nullopt;
    for (unsigned i = 6; i < 10; ++i) if (data[i] & 0x80) return std::nullopt;
    const std::uint32_t tagBytes = (std::uint32_t(data[6]) << 21) |
        (std::uint32_t(data[7]) << 14) | (std::uint32_t(data[8]) << 7) | data[9];
    if (tagBytes > size - 10) return std::nullopt;
    const std::size_t tagEnd = 10 + tagBytes;
    std::vector<RetailId3Tag> tags;
    for (std::size_t at = 10; at + 10 <= tagEnd;) {
        if (data[at] == 0) break;
        for (unsigned i = 0; i < 4; ++i)
            if (data[at + i] < 0x20 || data[at + i] >= 0x80) return std::nullopt;
        if (data[at + 8] || data[at + 9]) return std::nullopt;
        const std::uint32_t length = (std::uint32_t(data[at + 4]) << 24) |
            (std::uint32_t(data[at + 5]) << 16) | (std::uint32_t(data[at + 6]) << 8) | data[at + 7];
        if (!length || length >= 0x100000 || length > size - at - 10) return std::nullopt;
        const bool text = data[at] == 'T';
        int type = 0;
        if (text) {
            const unsigned encoding = data[at + 10];
            if (encoding <= 3) type = static_cast<int>(encoding) + 3;
        }
        tags.push_back({std::string{char(data[at + 3]), char(data[at + 2]),
                                    char(data[at + 1]), char(data[at])},
                        length - (text ? 1u : 0u), type, text});
        at += 10 + length;
    }
    return tags;
}
