#pragma once

#include <optional>
#include <string>
#include <string_view>

namespace date_utils {

struct Date {
    int year = 0;
    int month = 0;
    int day = 0;
};

bool isLeapYear(int year);
int daysInMonth(int year, int month);
bool isValid(int year, int month, int day);
std::optional<Date> parse(std::string_view value);
std::string toIso(const Date& date);
std::string toDisplay(std::string_view value);
Date today();
bool isOverdue(std::string_view visitDate, int months, const Date& current);

}
