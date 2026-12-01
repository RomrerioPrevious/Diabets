#include "ui/patient_table.h"

#include <algorithm>
#include <cstddef>
#include <string>
#include <utility>
#include <vector>

#include "db/date.h"
#include "db/text_utils.h"
#include "ui/theme.h"

namespace {

std::string fullName(const Patient& patient) {
    std::string result = patient.surname + " " + text_utils::firstGlyph(patient.name) + ".";

    if (!patient.secondName.empty()) {
        result += " " + text_utils::firstGlyph(patient.secondName) + ".";
    }

    return result;
}

ftxui::Element cell(const std::string& value, int width) {
    return ftxui::text(value) | ftxui::size(ftxui::WIDTH, ftxui::EQUAL, width);
}

}

PatientTable::PatientTable(std::string title,
                           std::vector<Patient> patients,
                           std::vector<std::string> summary,
                           std::function<void(const Patient&)> onEnter)
    : title_(std::move(title)),
      patients_(std::move(patients)),
      summary_(std::move(summary)),
      onEnter_(std::move(onEnter)) {
    EnsureVisible();
}

ftxui::Element PatientTable::Render() {
    std::vector<ftxui::Element> content;

    if (!summary_.empty()) {
        std::vector<ftxui::Element> summaryLines;
        for (const auto& line : summary_) {
            summaryLines.push_back(ftxui::text(" " + line) | ftxui::color(theme::soft));
        }
        content.push_back(ftxui::vbox(std::move(summaryLines)));
        content.push_back(ftxui::separatorLight());
    }

    content.push_back(ftxui::hbox({
                          cell("№", 4),
                          ftxui::separatorLight(),
                          cell("Фамилия И. О.", 28),
                          ftxui::separatorLight(),
                          cell("Год", 4),
                          ftxui::separatorLight(),
                          cell("ОМС", 16),
                          ftxui::separatorLight(),
                          cell("Адрес", 18),
                          ftxui::separatorLight(),
                          cell("Заболевание", 18),
                          ftxui::separatorLight(),
                          cell("Посещение", 10),
                      }) |
                      ftxui::bold | ftxui::color(theme::accent));
    content.push_back(ftxui::separatorLight());

    if (patients_.empty()) {
        content.push_back(ftxui::filler());
        content.push_back(ftxui::hcenter(ftxui::text("Записей нет") | ftxui::color(theme::muted)));
        content.push_back(ftxui::filler());
    } else {
        const auto current = date_utils::today();
        const int last = std::min<int>(offset_ + visibleRows, static_cast<int>(patients_.size()));

        for (int index = offset_; index < last; ++index) {
            const Patient& patient = patients_[static_cast<std::size_t>(index)];

            auto visit = cell(date_utils::toDisplay(patient.medicDate), 10);
            if (date_utils::isOverdue(patient.medicDate, 3, current)) {
                visit |= ftxui::color(theme::danger) | ftxui::bold;
            }

            auto row = ftxui::hbox({
                           cell(std::to_string(patient.id), 4),
                           ftxui::separatorLight(),
                           cell(fullName(patient), 28),
                           ftxui::separatorLight(),
                           cell(std::to_string(patient.year), 4),
                           ftxui::separatorLight(),
                           cell(std::to_string(patient.oms), 16),
                           ftxui::separatorLight(),
                           cell(patient.address, 18),
                           ftxui::separatorLight(),
                           cell(patient.disease, 18),
                           ftxui::separatorLight(),
                           std::move(visit),
                       });

            if (index == selected_) {
                row |= ftxui::bgcolor(theme::selection) | ftxui::bold;
            }

            content.push_back(std::move(row));
        }

        for (int index = last - offset_; index < visibleRows; ++index) {
            content.push_back(ftxui::text(" "));
        }
        content.push_back(ftxui::filler());
    }

    content.push_back(ftxui::separatorLight());

    const std::string hintText = onEnter_
                                     ? "Enter — открыть · ↑/↓ — выбор · Esc — назад"
                                     : "↑/↓ — прокрутка · PgUp/PgDn — страница · Esc — назад";
    const std::string position = patients_.empty()
                                     ? "0 записей"
                                     : "Запись " + std::to_string(selected_ + 1) + " из " +
                                           std::to_string(patients_.size());

    content.push_back(ftxui::hbox({
        theme::hint(" " + hintText),
        ftxui::filler(),
        theme::hint(position + " "),
    }));

    return theme::panel(title_, ftxui::vbox(std::move(content))) | ftxui::flex;
}

bool PatientTable::OnEvent(ftxui::Event event) {
    if (event == ftxui::Event::ArrowUp) {
        Move(-1);
        return true;
    }
    if (event == ftxui::Event::ArrowDown) {
        Move(1);
        return true;
    }
    if (event == ftxui::Event::PageUp) {
        Move(-visibleRows);
        return true;
    }
    if (event == ftxui::Event::PageDown) {
        Move(visibleRows);
        return true;
    }
    if (event == ftxui::Event::Home) {
        if (!patients_.empty()) {
            selected_ = 0;
            EnsureVisible();
        }
        return true;
    }
    if (event == ftxui::Event::End) {
        if (!patients_.empty()) {
            selected_ = static_cast<int>(patients_.size()) - 1;
            EnsureVisible();
        }
        return true;
    }
    if (event == ftxui::Event::Return && onEnter_ && !patients_.empty()) {
        onEnter_(patients_[static_cast<std::size_t>(selected_)]);
        return true;
    }

    return false;
}

void PatientTable::Move(int delta) {
    if (patients_.empty()) {
        return;
    }

    const int maximum = static_cast<int>(patients_.size()) - 1;
    selected_ = std::clamp(selected_ + delta, 0, maximum);
    EnsureVisible();
}

void PatientTable::EnsureVisible() {
    if (patients_.empty()) {
        selected_ = 0;
        offset_ = 0;
        return;
    }

    const int maximum = static_cast<int>(patients_.size()) - 1;
    selected_ = std::clamp(selected_, 0, maximum);

    if (selected_ < offset_) {
        offset_ = selected_;
    }
    if (selected_ >= offset_ + visibleRows) {
        offset_ = selected_ - visibleRows + 1;
    }

    const int maximumOffset = std::max(0, static_cast<int>(patients_.size()) - visibleRows);
    offset_ = std::clamp(offset_, 0, maximumOffset);
}
