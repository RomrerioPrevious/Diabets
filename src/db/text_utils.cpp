#include "db/text_utils.h"

#include <cctype>
#include <cstddef>

namespace text_utils {

std::string trim(std::string_view value) {
    const auto isSpace = [](unsigned char symbol) {
        return std::isspace(symbol) != 0;
    };

    while (!value.empty() && isSpace(static_cast<unsigned char>(value.front()))) {
        value.remove_prefix(1);
    }
    while (!value.empty() && isSpace(static_cast<unsigned char>(value.back()))) {
        value.remove_suffix(1);
    }
    return std::string(value);
}

std::string toLower(std::string_view value) {
    std::string result(value);

    for (std::size_t index = 0; index < result.size();) {
        const auto symbol = static_cast<unsigned char>(result[index]);

        if (symbol >= 'A' && symbol <= 'Z') {
            result[index] = static_cast<char>(symbol - 'A' + 'a');
            ++index;
            continue;
        }

        if (symbol == 0xD0 && index + 1 < result.size()) {
            const auto next = static_cast<unsigned char>(result[index + 1]);

            if (next >= 0x90 && next <= 0x9F) {
                result[index + 1] = static_cast<char>(next + 0x20);
                index += 2;
                continue;
            }
            if (next >= 0xA0 && next <= 0xAF) {
                result[index] = static_cast<char>(0xD1);
                result[index + 1] = static_cast<char>(next - 0x20);
                index += 2;
                continue;
            }
            if (next == 0x81) {
                result[index] = static_cast<char>(0xD1);
                result[index + 1] = static_cast<char>(0x91);
                index += 2;
                continue;
            }
        }

        ++index;
    }

    return result;
}

std::string firstGlyph(std::string_view value) {
    if (value.empty()) {
        return {};
    }

    const auto symbol = static_cast<unsigned char>(value.front());
    std::size_t length = 1;

    if ((symbol & 0xE0) == 0xC0) {
        length = 2;
    } else if ((symbol & 0xF0) == 0xE0) {
        length = 3;
    } else if ((symbol & 0xF8) == 0xF0) {
        length = 4;
    }

    if (length > value.size()) {
        length = value.size();
    }

    return std::string(value.substr(0, length));
}

}
