#pragma once

#include <memory>
#include <string>
#include <vector>

#include "db/patient.h"

class Database {
public:
    explicit Database(const std::string& filePath);
    ~Database();

    Database(const Database&) = delete;
    Database& operator=(const Database&) = delete;
    Database(Database&&) noexcept;
    Database& operator=(Database&&) noexcept;

    void clear();
    void add(const Patient& patient);
    void update(const Patient& patient);
    void replaceAll(const std::vector<Patient>& patients);

    std::vector<Patient> all() const;
    std::vector<Patient> sortedBySurname() const;
    std::vector<Patient> diabetics() const;
    std::vector<Patient> overdueDiabetics(int months) const;

    int count() const;
    int diabeticCount() const;

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};
