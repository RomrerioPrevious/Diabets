#include "db/date.h"

#include <algorithm>
#include <ctime>
#include <iomanip>
#include <sstream>
#include <tuple>

#include "db/text_utils.h"

namespace date_utils {

namespace {

bool parseNumber(std::string_view value, int& result) {
    if (value.empty()) {
        return false;
    }

    int number = 0;
    for (const char symbol : value) {
        if (symbol < '0' || symbol > '9') {
            return false;
        }
        number = number * 10 + (symbol - '0');
    }

    result = number;
    return true;
}

std::string twoDigits(int value) {
    return value < 10 ? "0" + std::to_string(value) : std::to_string(value);
}

}

bool isLeapYear(int year) {
    return (year % 4 == 0 && year % 100 != 0) || year % 400 == 0;
}

int daysInMonth(int year, int month) {
    static const int days[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};

    if (month == 2 && isLeapYear(year)) {
        return 29;
    }
    if (month < 1 || month > 12) {
        return 0;
    }
    return days[month - 1];
}

bool isValid(int year, int month, int day) {
    if (year < 1 || month < 1 || month > 12 || day < 1) {
        return false;
    }
    return day <= daysInMonth(year, month);
}

std::optional<Date> parse(std::string_view value) {
    const std::string cleaned = text_utils::trim(value);

    if (cleaned.size() != 10) {
        return std::nullopt;
    }

    Date date;

    if (cleaned[4] == '-' || cleaned[4] == '.' || cleaned[4] == '/') {
        const char separator = cleaned[4];
        if (cleaned[7] != separator) {
            return std::nullopt;
        }
        if (!parseNumber(std::string_view(cleaned).substr(0, 4), date.year) ||
            !parseNumber(std::string_view(cleaned).substr(5, 2), date.month) ||
            !parseNumber(std::string_view(cleaned).substr(8, 2), date.day)) {
            return std::nullopt;
        }
    } else if (cleaned[2] == '.' || cleaned[2] == '/' || cleaned[2] == '-') {
        const char separator = cleaned[2];
        if (cleaned[5] != separator) {
            return std::nullopt;
        }
        if (!parseNumber(std::string_view(cleaned).substr(0, 2), date.day) ||
            !parseNumber(std::string_view(cleaned).substr(3, 2), date.month) ||
            !parseNumber(std::string_view(cleaned).substr(6, 4), date.year)) {
            return std::nullopt;
        }
    } else {
        return std::nullopt;
    }

    if (!isValid(date.year, date.month, date.day)) {
        return std::nullopt;
    }
    return date;
}

std::string toIso(const Date& date) {
    std::ostringstream stream;
    stream << std::setfill('0') << std::setw(4) << date.year << '-'
           << std::setw(2) << date.month << '-'
           << std::setw(2) << date.day;
    return stream.str();
}

std::string toDisplay(std::string_view value) {
    const auto date = parse(value);
    if (!date) {
        return std::string(value);
    }
    return twoDigits(date->day) + "." + twoDigits(date->month) + "." + std::to_string(date->year);
}

Date today() {
    const std::time_t now = std::time(nullptr);
    std::tm local{};

#ifdef _WIN32
    localtime_s(&local, &now);
#else
    localtime_r(&now, &local);
#endif

    return Date{local.tm_year + 1900, local.tm_mon + 1, local.tm_mday};
}

bool isOverdue(std::string_view visitDate, int months, const Date& current) {
    const auto visit = parse(visitDate);
    if (!visit) {
        return false;
    }

    const int totalMonths = visit->year * 12 + (visit->month - 1) + months;
    const int year = totalMonths / 12;
    const int month = totalMonths % 12 + 1;
    const Date threshold{year, month, std::min(visit->day, daysInMonth(year, month))};

    return std::tie(current.year, current.month, current.day) >
           std::tie(threshold.year, threshold.month, threshold.day);
}

}
