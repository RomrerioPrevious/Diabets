cmake_minimum_required(VERSION 3.24)
project(Diabetes CXX C)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

include(FetchContent)

set(FTXUI_BUILD_DOCS OFF CACHE BOOL "" FORCE)
set(FTXUI_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(FTXUI_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(FTXUI_ENABLE_INSTALL OFF CACHE BOOL "" FORCE)

FetchContent_Declare(
        ftxui
        GIT_REPOSITORY https://github.com/ArthurSonzogni/FTXUI.git
        GIT_TAG v5.0.0
)

FetchContent_Declare(
        sqlite_orm
        GIT_REPOSITORY https://github.com/fnc12/sqlite_orm.git
        GIT_TAG v1.8.2
        SOURCE_SUBDIR cmake/headers-only
)

FetchContent_Declare(
        sqlite3
        URL https://www.sqlite.org/2024/sqlite-amalgamation-3460100.zip
        DOWNLOAD_EXTRACT_TIMESTAMP TRUE
)

FetchContent_MakeAvailable(ftxui sqlite_orm sqlite3)

add_library(sqlite3_lib STATIC ${sqlite3_SOURCE_DIR}/sqlite3.c)
target_include_directories(sqlite3_lib PUBLIC ${sqlite3_SOURCE_DIR})
target_compile_definitions(sqlite3_lib PRIVATE SQLITE_THREADSAFE=1)

add_executable(Diabetes
        src/main.cpp
        src/db/database.cpp
        src/db/data_file.cpp
        src/db/date.cpp
        src/db/paths.cpp
        src/db/text_utils.cpp
        src/ui/app.cpp
        src/ui/ascii_art.cpp
        src/ui/patient_form.cpp
        src/ui/patient_table.cpp
)

target_include_directories(Diabetes PRIVATE
        src
        ${sqlite_orm_SOURCE_DIR}/include
        ${sqlite3_SOURCE_DIR}
)

target_link_libraries(Diabetes PRIVATE
        sqlite3_lib
        ftxui::screen
        ftxui::dom
        ftxui::component
)

if (MSVC)
    target_compile_options(Diabetes PRIVATE /utf-8 /W4)
else ()
    target_compile_options(Diabetes PRIVATE -Wall -Wextra -Wpedantic)
endif ()

if (MINGW)
    target_link_options(Diabetes PRIVATE -static)
endif ()
