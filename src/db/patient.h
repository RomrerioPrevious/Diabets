#pragma once

#include <cstdint>
#include <string>

struct Patient {
    int id = 0;
    std::string name;
    std::string secondName;
    std::string surname;
    int year = 0;
    std::int64_t oms = 0;
    std::string address;
    std::string disease;
    std::string medicDate;
};
