#include "db/data_file.h"

#include <charconv>
#include <cstddef>
#include <fstream>
#include <string_view>
#include <vector>

#include "db/date.h"
#include "db/text_utils.h"

namespace {

std::vector<std::string> splitLine(const std::string& line) {
    std::vector<std::string> parts;
    std::size_t start = 0;

    while (true) {
        const auto position = line.find(':', start);
        if (position == std::string::npos) {
            parts.push_back(text_utils::trim(std::string_view(line).substr(start)));
            break;
        }

        parts.push_back(text_utils::trim(std::string_view(line).substr(start, position - start)));
        start = position + 1;
    }

    return parts;
}

bool parseInteger(std::string_view value, int& result) {
    if (value.empty()) {
        return false;
    }

    const auto conversion = std::from_chars(value.data(), value.data() + value.size(), result);
    return conversion.ec == std::errc{} && conversion.ptr == value.data() + value.size();
}

bool parseBigInteger(std::string_view value, std::int64_t& result) {
    if (value.empty()) {
        return false;
    }

    const auto conversion = std::from_chars(value.data(), value.data() + value.size(), result);
    return conversion.ec == std::errc{} && conversion.ptr == value.data() + value.size();
}

bool tryCreatePatient(const std::vector<std::string>& parts, Patient& patient) {
    if (parts.size() != 8) {
        return false;
    }

    if (parts[0].empty() || parts[1].empty() || parts[5].empty() || parts[6].empty()) {
        return false;
    }

    const auto current = date_utils::today();
    int year = 0;
    if (!parseInteger(parts[3], year) || year < 1900 || year > current.year) {
        return false;
    }

    std::int64_t oms = 0;
    if (!parseBigInteger(parts[4], oms) || oms <= 0) {
        return false;
    }

    const auto date = date_utils::parse(parts[7]);
    if (!date) {
        return false;
    }

    patient = Patient{};
    patient.surname = parts[0];
    patient.name = parts[1];
    patient.secondName = parts[2];
    patient.year = year;
    patient.oms = oms;
    patient.address = parts[5];
    patient.disease = parts[6];
    patient.medicDate = date_utils::toIso(*date);
    return true;
}

}

TextImportResult readPatientsFromText(const std::string& filePath) {
    TextImportResult result;
    std::ifstream input(filePath, std::ios::binary);

    if (!input) {
        return result;
    }

    result.opened = true;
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
        if (text_utils::trim(line).empty()) {
            continue;
        }

        Patient patient;
        if (tryCreatePatient(splitLine(line), patient)) {
            result.patients.push_back(std::move(patient));
        } else {
            ++result.skipped;
        }
    }

    return result;
}

bool writePatientsToText(const std::string& filePath, const std::vector<Patient>& patients) {
    std::ofstream output(filePath, std::ios::binary | std::ios::trunc);

    if (!output) {
        return false;
    }

    for (const auto& patient : patients) {
        output << patient.surname << ':'
               << patient.name << ':'
               << patient.secondName << ':'
               << patient.year << ':'
               << patient.oms << ':'
               << patient.address << ':'
               << patient.disease << ':'
               << patient.medicDate << '\n';
    }

    return static_cast<bool>(output);
}
