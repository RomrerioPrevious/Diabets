#include "ui/app.h"

#include <cstddef>
#include <exception>
#include <memory>
#include <string>
#include <utility>
#include <vector>

#include <ftxui/component/component_options.hpp>

#include "db/data_file.h"
#include "db/date.h"
#include "db/paths.h"
#include "ui/patient_form.h"
#include "ui/patient_table.h"
#include "ui/theme.h"

namespace {

constexpr int overdueMonths = 3;

std::string plural(int count, const char* one, const char* few, const char* many) {
    const int lastTwo = count % 100;
    if (lastTwo >= 11 && lastTwo <= 14) {
        return many;
    }

    switch (count % 10) {
    case 1:
        return one;
    case 2:
    case 3:
    case 4:
        return few;
    default:
        return many;
    }
}

std::string records(int count) {
    return std::to_string(count) + " " + plural(count, "запись", "записи", "записей");
}

std::string diabetics(int count) {
    return std::to_string(count) + " " + plural(count, "диабетик", "диабетика", "диабетиков");
}

std::string patientName(const Patient& patient) {
    if (patient.name.empty()) {
        return patient.surname;
    }
    return patient.surname + " " + patient.name;
}

ftxui::Element metric(const std::string& label, int value, ftxui::Color color) {
    return ftxui::hbox({
        ftxui::text(" " + label) | ftxui::color(theme::soft),
        ftxui::filler(),
        ftxui::text(std::to_string(value)) | ftxui::bold | ftxui::color(color),
        ftxui::text(" "),
    });
}

}

Application::Application(Database& database, ftxui::ScreenInteractive& screen)
    : database_(database),
      screen_(screen) {
    BuildMenu();
}

void Application::Initialize() {
    try {
        const auto result = readPatientsFromText(paths::patientsTextFile().string());

        if (!result.opened) {
            database_.clear();
            AddStatus("Файл data/data.txt не найден — база очищена.");
        } else {
            database_.replaceAll(result.patients);
            std::string message = "Импорт при запуске: " + records(static_cast<int>(result.patients.size())) + ".";
            if (result.skipped > 0) {
                message += " Пропущено строк: " + std::to_string(result.skipped) + ".";
            }
            AddStatus(std::move(message));
        }
    } catch (const std::exception& error) {
        AddStatus("Ошибка базы данных: " + std::string(error.what()));
    }

    ShowMenu();
}

ftxui::Element Application::Render() {
    ftxui::Element body;

    if (screenKind_ == Screen::Menu || !active_) {
        body = RenderMenu();
    } else {
        body = active_->Render();
    }

    return ftxui::vbox({
               RenderHeader(),
               std::move(body) | ftxui::flex,
               RenderFooter(),
           }) |
           ftxui::flex;
}

bool Application::OnEvent(ftxui::Event event) {
    if (event == ftxui::Event::Escape) {
        if (screenKind_ != Screen::Menu) {
            SetPending([this] {
                ShowMenu();
            });
            RunPending();
        }
        return true;
    }

    if (screenKind_ == Screen::Menu && event.is_character()) {
        const std::string character = event.character();
        if (character.size() == 1 && character[0] >= '1' && character[0] <= '8') {
            menuSelected_ = character[0] - '1';
            ExecuteMenuItem(menuSelected_);
            RunPending();
            return true;
        }
    }

    bool handled = false;
    if (active_) {
        handled = active_->OnEvent(event);
    }

    RunPending();
    return handled;
}

void Application::BuildMenu() {
    menuEntries_ = {
        "1   Импорт из data.txt",
        "2   Добавить пациента",
        "3   Список пациентов",
        "4   Экспорт в data.txt",
        "5   Сортировка по фамилии",
        "6   Редактировать карточку",
        "7   Поиск: диабет и визиты",
        "8   Выход",
    };

    ftxui::MenuOption option;
    option.entries = &menuEntries_;
    option.selected = &menuSelected_;
    option.underline.enabled = false;
    option.entries_option.transform = [](const ftxui::EntryState& state) {
        const std::string label = (state.active ? " ▸ " : "   ") + state.label;
        auto element = ftxui::text(label);

        if (state.active) {
            element |= ftxui::bold | ftxui::color(theme::accent) | ftxui::bgcolor(theme::selection);
        } else if (state.focused) {
            element |= ftxui::color(theme::soft);
        } else {
            element |= ftxui::color(theme::soft) | ftxui::dim;
        }

        return element;
    };
    option.on_enter = [this] {
        ExecuteMenuItem(menuSelected_);
    };

    menu_ = ftxui::Menu(option);
}

void Application::ShowMenu() {
    screenKind_ = Screen::Menu;
    active_ = menu_;
    RefreshSummary();
}

void Application::ShowTable(Screen kind,
                            std::string title,
                            std::vector<Patient> patientsList,
                            std::vector<std::string> summary,
                            std::function<void(const Patient&)> onEnter) {
    screenKind_ = kind;
    active_ = std::make_shared<PatientTable>(
        std::move(title), std::move(patientsList), std::move(summary), std::move(onEnter));
}

void Application::ShowList() {
    try {
        auto patientsList = database_.all();
        std::vector<std::string> summary = {
            "Всего: " + records(static_cast<int>(patientsList.size())) + ". Порядок: по номеру карточки.",
            "Даты посещений старше 3 месяцев выделены красным.",
        };
        ShowTable(Screen::List, "СПИСОК ПАЦИЕНТОВ", std::move(patientsList), std::move(summary));
    } catch (const std::exception& error) {
        AddStatus("Не удалось загрузить список: " + std::string(error.what()));
        ShowMenu();
    }
}

void Application::ShowSorted() {
    try {
        auto patientsList = database_.sortedBySurname();
        std::vector<std::string> summary = {
            "Всего: " + records(static_cast<int>(patientsList.size())) + ". Сортировка: фамилия по алфавиту, А → Я.",
            "При равных фамилиях учитываются имя и отчество.",
        };
        ShowTable(Screen::Sorted, "СОРТИРОВКА ПО ФАМИЛИИ", std::move(patientsList), std::move(summary));
    } catch (const std::exception& error) {
        AddStatus("Не удалось выполнить сортировку: " + std::string(error.what()));
        ShowMenu();
    }
}

void Application::ShowSearch() {
    try {
        const int totalDiabetics = database_.diabeticCount();
        auto overdue = database_.overdueDiabetics(overdueMonths);
        const bool written = writePatientsToText(paths::searchResultFile().string(), overdue);

        std::vector<std::string> summary = {
            "Всего диабетиков: " + diabetics(totalDiabetics) + ".",
            "Не были у врача более 3 месяцев: " + diabetics(static_cast<int>(overdue.size())) + ".",
            written ? "Результат сохранён в data/search_result.txt."
                    : "Не удалось записать data/search_result.txt.",
        };

        AddStatus("Поиск: " + diabetics(static_cast<int>(overdue.size())) +
                  " без визита более 3 месяцев из " + std::to_string(totalDiabetics) + ".");
        ShowTable(Screen::Search,
                  "ПОИСК · ДИАБЕТ · ВИЗИТ БОЛЕЕ 3 МЕСЯЦЕВ",
                  std::move(overdue),
                  std::move(summary));
    } catch (const std::exception& error) {
        AddStatus("Ошибка поиска: " + std::string(error.what()));
        ShowMenu();
    }
}

void Application::ShowEditSelect() {
    try {
        auto patientsList = database_.all();
        std::vector<std::string> summary = {
            "Выберите запись стрелками и нажмите Enter, чтобы открыть карточку.",
        };
        ShowTable(Screen::EditSelect,
                  "РЕДАКТИРОВАНИЕ · ВЫБОР ЗАПИСИ",
                  std::move(patientsList),
                  std::move(summary),
                  [this](const Patient& patient) {
                      SetPending([this, patient] {
                          ShowEditForm(patient);
                      });
                  });
    } catch (const std::exception& error) {
        AddStatus("Не удалось открыть список: " + std::string(error.what()));
        ShowMenu();
    }
}

void Application::ShowAddForm() {
    screenKind_ = Screen::AddForm;
    active_ = std::make_shared<PatientForm>(
        "НОВАЯ КАРТОЧКА",
        Patient{},
        [this](const Patient& patient) -> std::vector<std::string> {
            try {
                database_.add(patient);
            } catch (const std::exception& error) {
                return {"Не удалось сохранить: " + std::string(error.what())};
            }

            AddStatus("Добавлен пациент: " + patientName(patient) + ".");
            SetPending([this] {
                ShowMenu();
            });
            return {};
        },
        [this] {
            SetPending([this] {
                ShowMenu();
            });
        });
}

void Application::ShowEditForm(const Patient& patient) {
    screenKind_ = Screen::EditForm;
    active_ = std::make_shared<PatientForm>(
        "КАРТОЧКА №" + std::to_string(patient.id),
        patient,
        [this](const Patient& updated) -> std::vector<std::string> {
            try {
                database_.update(updated);
            } catch (const std::exception& error) {
                return {"Не удалось сохранить: " + std::string(error.what())};
            }

            AddStatus("Сохранена карточка №" + std::to_string(updated.id) + ".");
            SetPending([this] {
                ShowMenu();
            });
            return {};
        },
        [this] {
            SetPending([this] {
                ShowMenu();
            });
        });
}

void Application::ExecuteMenuItem(int index) {
    if (index < 0 || index >= 8) {
        return;
    }

    SetPending([this, index] {
        switch (index) {
        case 0:
            ImportFromText();
            break;
        case 1:
            ShowAddForm();
            break;
        case 2:
            ShowList();
            break;
        case 3:
            ExportToText();
            break;
        case 4:
            ShowSorted();
            break;
        case 5:
            ShowEditSelect();
            break;
        case 6:
            ShowSearch();
            break;
        case 7:
            screen_.Exit();
            break;
        default:
            break;
        }
    });
}

void Application::ImportFromText() {
    try {
        const auto result = readPatientsFromText(paths::patientsTextFile().string());

        if (!result.opened) {
            AddStatus("Не удалось открыть data/data.txt.");
        } else {
            database_.replaceAll(result.patients);
            std::string message = "Импорт: " + records(static_cast<int>(result.patients.size())) + ".";
            if (result.skipped > 0) {
                message += " Пропущено строк: " + std::to_string(result.skipped) + ".";
            }
            AddStatus(std::move(message));
        }
    } catch (const std::exception& error) {
        AddStatus("Ошибка импорта: " + std::string(error.what()));
    }

    ShowMenu();
}

void Application::ExportToText() {
    try {
        const auto patientsList = database_.all();
        if (writePatientsToText(paths::patientsTextFile().string(), patientsList)) {
            AddStatus("Экспорт: " + records(static_cast<int>(patientsList.size())) + " в data/data.txt.");
        } else {
            AddStatus("Не удалось записать data/data.txt.");
        }
    } catch (const std::exception& error) {
        AddStatus("Ошибка экспорта: " + std::string(error.what()));
    }

    ShowMenu();
}

void Application::RefreshSummary() {
    try {
        totalCount_ = database_.count();
        diabeticCount_ = database_.diabeticCount();
        overdueCount_ = static_cast<int>(database_.overdueDiabetics(overdueMonths).size());
    } catch (const std::exception& error) {
        AddStatus("Не удалось обновить сводку: " + std::string(error.what()));
    }
}

void Application::AddStatus(std::string message) {
    statusLines_.insert(statusLines_.begin(), std::move(message));

    constexpr std::size_t limit = 6;
    if (statusLines_.size() > limit) {
        statusLines_.resize(limit);
    }
}

void Application::RunPending() {
    if (!pendingAction_) {
        return;
    }

    auto action = std::move(pendingAction_);
    pendingAction_ = {};
    action();
}

void Application::SetPending(std::function<void()> action) {
    pendingAction_ = std::move(action);
}

ftxui::Element Application::RenderMenu() const {
    auto menuBody = menu_ ? menu_->Render() : theme::hint("Меню недоступно");

    auto menuPanel = theme::panel("РАЗДЕЛЫ", ftxui::vbox({
                                                 theme::hint("Выберите действие"),
                                                 ftxui::separatorEmpty(),
                                                 std::move(menuBody),
                                                 ftxui::filler(),
                                             })) |
                     ftxui::flex;

    auto left = ftxui::vbox({
                    std::move(menuPanel),
                }) |
                ftxui::size(ftxui::WIDTH, ftxui::EQUAL, 43);

    auto right = ftxui::vbox({
                     RenderSummaryPanel(),
                     RenderStatusPanel() | ftxui::flex,
                 }) |
                 ftxui::flex;

    return ftxui::hbox({
        std::move(left),
        ftxui::text(" "),
        std::move(right),
    });
}

ftxui::Element Application::RenderHeader() const {
    const std::string today = date_utils::toDisplay(date_utils::toIso(date_utils::today()));

    return ftxui::vbox({
        ftxui::hbox({
            ftxui::text(" РЕГИСТР ПАЦИЕНТОВ ") | ftxui::bold | ftxui::color(theme::accent),
            ftxui::text("· эндокринологический кабинет") | ftxui::color(theme::soft),
            ftxui::filler(),
            ftxui::text("Сегодня: " + today + " ") | ftxui::color(theme::muted),
        }),
        ftxui::separator() | ftxui::color(theme::muted),
    });
}

ftxui::Element Application::RenderFooter() const {
    return ftxui::vbox({
        ftxui::separator() | ftxui::color(theme::muted),
        ftxui::hbox({
            theme::hint(" Enter — выбрать · Tab — переход · ↑/↓ — навигация · Esc — назад · 1–8 — разделы "),
            ftxui::filler(),
            theme::hint(" data/data.sqlite "),
        }),
    });
}

ftxui::Element Application::RenderSummaryPanel() const {
    const float ratio = diabeticCount_ > 0
                            ? static_cast<float>(overdueCount_) / static_cast<float>(diabeticCount_)
                            : 0.0F;

    return theme::panel("СВОДКА", ftxui::vbox({
                                            metric("Всего пациентов", totalCount_, theme::accent),
                                            metric("Пациентов с диабетом", diabeticCount_, theme::warning),
                                            metric("Без визита более 3 месяцев", overdueCount_, theme::danger),
                                            ftxui::separatorEmpty(),
                                            ftxui::gauge(ratio) | ftxui::color(theme::danger),
                                            ftxui::separatorLight(),
                                            ftxui::hbox({
                                                theme::hint(" Файл базы"),
                                                ftxui::filler(),
                                                theme::hint("data/data.sqlite "),
                                            }),
                                            ftxui::hbox({
                                                theme::hint(" Отчёт поиска"),
                                                ftxui::filler(),
                                                theme::hint("data/search_result.txt "),
                                            }),
                                        }));
}

ftxui::Element Application::RenderStatusPanel() const {
    std::vector<ftxui::Element> lines;

    if (statusLines_.empty()) {
        lines.push_back(theme::hint(" Пока нет событий"));
    } else {
        for (const auto& line : statusLines_) {
            lines.push_back(ftxui::text(" • " + line) | ftxui::color(theme::soft));
        }
    }

    return theme::panel("ЖУРНАЛ", ftxui::vbox(std::move(lines)));
}
