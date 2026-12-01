#pragma once

#include <string>
#include <utility>

#include <ftxui/dom/elements.hpp>
#include <ftxui/screen/color.hpp>

namespace theme {

inline const ftxui::Color accent = ftxui::Color::CyanLight;
inline const ftxui::Color muted = ftxui::Color::GrayDark;
inline const ftxui::Color soft = ftxui::Color::GrayLight;
inline const ftxui::Color success = ftxui::Color::GreenLight;
inline const ftxui::Color warning = ftxui::Color::YellowLight;
inline const ftxui::Color danger = ftxui::Color::RedLight;
inline const ftxui::Color selection = ftxui::Color::RGB(28, 63, 96);
inline const ftxui::Color portraitBackground = ftxui::Color::RGB(26, 30, 36);

inline ftxui::Element panel(const std::string& title, ftxui::Element content) {
    return ftxui::window(ftxui::text(" " + title + " ") | ftxui::bold | ftxui::color(accent),
                         std::move(content));
}

inline ftxui::Element hint(const std::string& value) {
    return ftxui::text(value) | ftxui::color(muted);
}

inline ftxui::Element strong(const std::string& value) {
    return ftxui::text(value) | ftxui::bold;
}

}
