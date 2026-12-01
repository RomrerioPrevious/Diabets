#include "db/paths.h"

#include <string>

#ifdef _WIN32
#include <windows.h>
#endif

namespace paths {

namespace {

bool isProjectRoot(const std::filesystem::path& directory) {
    std::error_code error;
    const bool hasData = std::filesystem::is_directory(directory / "data", error);
    const bool hasSource = std::filesystem::is_directory(directory / "src", error);
    return hasData && hasSource;
}

std::filesystem::path searchUpwards(std::filesystem::path start) {
    std::error_code error;
    const auto canonical = std::filesystem::weakly_canonical(start, error);
    if (!error) {
        start = canonical;
    }

    while (!start.empty()) {
        if (isProjectRoot(start)) {
            return start;
        }

        const auto parent = start.parent_path();
        if (parent == start) {
            break;
        }
        start = parent;
    }

    return {};
}

std::filesystem::path executableDirectory() {
#ifdef _WIN32
    char buffer[1024] = {};
    const DWORD length = GetModuleFileNameA(nullptr, buffer, static_cast<DWORD>(sizeof(buffer)));
    if (length > 0) {
        return std::filesystem::path(std::string(buffer, length)).parent_path();
    }
#endif
    return {};
}

std::filesystem::path findProjectRoot() {
    std::error_code error;
    const auto workingDirectory = std::filesystem::current_path(error);

    if (!error) {
        const auto fromWorkingDirectory = searchUpwards(workingDirectory);
        if (!fromWorkingDirectory.empty()) {
            return fromWorkingDirectory;
        }
    }

    const auto fromExecutable = searchUpwards(executableDirectory());
    if (!fromExecutable.empty()) {
        return fromExecutable;
    }

    return error ? std::filesystem::path{} : workingDirectory;
}

}

const std::filesystem::path& projectRoot() {
    static const std::filesystem::path root = findProjectRoot();
    return root;
}

std::filesystem::path dataDirectory() {
    return projectRoot() / "data";
}

std::filesystem::path databaseFile() {
    return dataDirectory() / "data.sqlite";
}

std::filesystem::path patientsTextFile() {
    return dataDirectory() / "data.txt";
}

std::filesystem::path searchResultFile() {
    return dataDirectory() / "search_result.txt";
}

std::filesystem::path resourceFile(const std::string& name) {
    return projectRoot() / "resources" / name;
}

}
