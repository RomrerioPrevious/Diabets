#include "db/database.h"

#include <algorithm>
#include <string>
#include <utility>

#include <sqlite_orm/sqlite_orm.h>

#include "db/date.h"
#include "db/text_utils.h"

namespace {

auto makeStorage(const std::string& filePath) {
    using namespace sqlite_orm;

    return make_storage(
        filePath,
        make_table("patients",
                   make_column("id", &Patient::id, primary_key().autoincrement()),
                   make_column("name", &Patient::name),
                   make_column("second_name", &Patient::secondName),
                   make_column("surname", &Patient::surname),
                   make_column("year", &Patient::year),
                   make_column("oms", &Patient::oms),
                   make_column("adress", &Patient::address),
                   make_column("diseace", &Patient::disease),
                   make_column("medic_date", &Patient::medicDate)));
}

using Storage = decltype(makeStorage(std::declval<const std::string&>()));

bool isDiabetic(const Patient& patient) {
    return text_utils::toLower(patient.disease).find("диабет") != std::string::npos;
}

std::string sortKey(const Patient& patient) {
    return text_utils::toLower(patient.surname) + "\n" +
           text_utils::toLower(patient.name) + "\n" +
           text_utils::toLower(patient.secondName);
}

}

struct Database::Impl {
    explicit Impl(const std::string& filePath) : storage(makeStorage(filePath)) {
        storage.sync_schema(true);
    }

    Storage storage;
};

Database::Database(const std::string& filePath)
    : impl_(std::make_unique<Impl>(filePath)) {
}

Database::~Database() = default;

Database::Database(Database&&) noexcept = default;

Database& Database::operator=(Database&&) noexcept = default;

void Database::clear() {
    impl_->storage.remove_all<Patient>();
}

void Database::add(const Patient& patient) {
    impl_->storage.insert(patient);
}

void Database::update(const Patient& patient) {
    impl_->storage.update(patient);
}

void Database::replaceAll(const std::vector<Patient>& patients) {
    impl_->storage.transaction([&] {
        impl_->storage.remove_all<Patient>();
        for (const auto& patient : patients) {
            impl_->storage.insert(patient);
        }
        return true;
    });
}

std::vector<Patient> Database::all() const {
    using namespace sqlite_orm;
    return impl_->storage.get_all<Patient>(order_by(&Patient::id));
}

std::vector<Patient> Database::sortedBySurname() const {
    auto patients = all();

    std::sort(patients.begin(), patients.end(), [](const Patient& left, const Patient& right) {
        return sortKey(left) < sortKey(right);
    });

    return patients;
}

std::vector<Patient> Database::diabetics() const {
    auto patients = all();

    std::erase_if(patients, [](const Patient& patient) {
        return !isDiabetic(patient);
    });

    std::sort(patients.begin(), patients.end(), [](const Patient& left, const Patient& right) {
        return sortKey(left) < sortKey(right);
    });

    return patients;
}

std::vector<Patient> Database::overdueDiabetics(int months) const {
    auto patients = diabetics();
    const auto current = date_utils::today();

    std::erase_if(patients, [&](const Patient& patient) {
        return !date_utils::isOverdue(patient.medicDate, months, current);
    });

    std::sort(patients.begin(), patients.end(), [](const Patient& left, const Patient& right) {
        if (left.medicDate != right.medicDate) {
            return left.medicDate < right.medicDate;
        }
        return sortKey(left) < sortKey(right);
    });

    return patients;
}

int Database::count() const {
    return impl_->storage.count<Patient>();
}

int Database::diabeticCount() const {
    const auto patients = all();

    return static_cast<int>(std::count_if(patients.begin(), patients.end(), [](const Patient& patient) {
        return isDiabetic(patient);
    }));
}
