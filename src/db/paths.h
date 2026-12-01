#pragma once

#include <filesystem>
#include <string>

namespace paths {

const std::filesystem::path& projectRoot();
std::filesystem::path dataDirectory();
std::filesystem::path databaseFile();
std::filesystem::path patientsTextFile();
std::filesystem::path searchResultFile();
std::filesystem::path resourceFile(const std::string& name);

}
