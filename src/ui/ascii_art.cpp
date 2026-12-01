#include "ui/ascii_art.h"

#include <fstream>
#include <string>

#include "db/paths.h"

std::vector<std::string> loadAsciiArt(const std::string& fileName) {
    std::vector<std::string> lines;
    std::ifstream input(paths::resourceFile(fileName), std::ios::binary);

    if (!input) {
        return lines;
    }

    std::string line;
    bool isFirstLine = true;

    while (std::getline(input, line)) {
        if (isFirstLine) {
            isFirstLine = false;
            if (line.size() >= 3 &&
                static_cast<unsigned char>(line[0]) == 0xEF &&
                static_cast<unsigned char>(line[1]) == 0xBB &&
                static_cast<unsigned char>(line[2]) == 0xBF) {
                line.erase(0, 3);
            }
        }

        if (!line.empty() && line.back() == '\r') {
            line.pop_back();
        }
        lines.push_back(std::move(line));
    }

    return lines;
}
