#include <clocale>
#include <exception>
#include <filesystem>
#include <iostream>
#include <memory>
#include <string>

#ifdef _WIN32
#include <windows.h>
#endif

#include <ftxui/component/screen_interactive.hpp>

#include "db/database.h"
#include "db/paths.h"
#include "ui/app.h"

int main() {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
#endif
    std::setlocale(LC_ALL, ".UTF-8");

    std::error_code error;
    std::filesystem::create_directories(paths::dataDirectory(), error);

    try {
        Database database(paths::databaseFile().string());
        auto screen = ftxui::ScreenInteractive::Fullscreen();
        auto application = std::make_shared<Application>(database, screen);

        application->Initialize();
        screen.Loop(application);
    } catch (const std::exception& exception) {
        std::cerr << "Не удалось запустить приложение: " << exception.what() << std::endl;
        return 1;
    }

    return 0;
}
