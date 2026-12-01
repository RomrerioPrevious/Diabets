#pragma once

#include <string>
#include <string_view>

namespace text_utils {

std::string trim(std::string_view value);
std::string toLower(std::string_view value);
std::string firstGlyph(std::string_view value);

}
