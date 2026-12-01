#include "ui/patient_form.h"

#include <algorithm>
#include <charconv>
#include <cstddef>
#include <cstdint>
#include <string>
#include <system_error>
#include <utility>
#include <vector>

#include <ftxui/component/component_options.hpp>

#include "db/date.h"
#include "db/text_utils.h"
#include "ui/ascii_art.h"
#include "ui/theme.h"

namespace {

bool parseInt(const std::string& value, int& result) {
    if (value.empty()) {
        return false;
    }

    const auto conversion = std::from_chars(value.data(), value.data() + value.size(), result);
    return conversion.ec == std::errc{} && conversion.ptr == value.data() + value.size();
}

bool parseInt64(const std::string& value, std::int64_t& result) {
    if (value.empty()) {
        return false;
    }

    const auto conversion = std::from_chars(value.data(), value.data() + value.size(), result);
    return conversion.ec == std::errc{} && conversion.ptr == value.data() + value.size();
}

}

PatientForm::PatientForm(std::string title,
                         const Patient& initial,
                         SubmitHandler onSubmit,
                         std::function<void()> onCancel)
    : title_(std::move(title)),
      onSubmit_(std::move(onSubmit)),
      onCancel_(std::move(onCancel)),
      editingId_(initial.id),
      surname_(initial.surname),
      name_(initial.name),
      secondName_(initial.secondName),
      year_(initial.id == 0 ? std::string{} : std::to_string(initial.year)),
      oms_(initial.id == 0 ? std::string{} : std::to_string(initial.oms)),
      address_(initial.address),
      disease_(initial.disease),
      date_(initial.id == 0 ? std::string{} : date_utils::toDisplay(initial.medicDate)),
      portrait_(loadAsciiArt("anonymous_user.txt")) {
    BuildFields();
}

void PatientForm::BuildFields() {
    const auto addField = [this](std::string& value, const std::string& placeholder) {
        ftxui::InputOption option;
        option.content = &value;
        option.placeholder = placeholder;
        option.multiline = false;
        option.transform = [](ftxui::InputState state) {
            if (state.is_placeholder) {
                state.element |= ftxui::dim;
            }
            if (state.focused) {
                state.element |= ftxui::inverted;
            }
            return state.element;
        };
        option.on_enter = [this] {
            Submit();
        };
        inputs_.push_back(ftxui::Input(option));
    };

    addField(surname_, "Иванов");
    addField(name_, "Иван");
    addField(secondName_, "Иванович");
    addField(year_, "1985");
    addField(oms_, "16 цифр");
    addField(address_, "город, улица, дом");
    addField(disease_, "диабет 2 типа");
    addField(date_, "ДД.ММ.ГГГГ");

    cancelButton_ = ftxui::Button(" Отмена ", [this] {
        if (onCancel_) {
            onCancel_();
        }
    }, ftxui::ButtonOption::Ascii());

    saveButton_ = ftxui::Button(" Сохранить ", [this] {
        Submit();
    }, ftxui::ButtonOption::Ascii());

    ftxui::Components children = inputs_;
    children.push_back(cancelButton_);
    children.push_back(saveButton_);
    container_ = ftxui::Container::Vertical(std::move(children));
}

ftxui::Element PatientForm::Render() {
    std::vector<ftxui::Element> rows;
    rows.push_back(RenderField(0, "Фамилия"));
    rows.push_back(RenderField(1, "Имя"));
    rows.push_back(RenderField(2, "Отчество"));
    rows.push_back(RenderField(3, "Год рождения"));
    rows.push_back(RenderField(4, "Полис ОМС"));
    rows.push_back(RenderField(5, "Адрес"));
    rows.push_back(RenderField(6, "Заболевание"));
    rows.push_back(RenderField(7, "Дата посещения"));
    rows.push_back(ftxui::text("  формат ДД.ММ.ГГГГ · месяц 1–12 · день по календарю") | ftxui::color(theme::muted));
    rows.push_back(ftxui::separatorEmpty());
    rows.push_back(ftxui::hbox({
        ftxui::filler(),
        cancelButton_->Render(),
        ftxui::text("  "),
        saveButton_->Render(),
    }));

    auto fields = ftxui::vbox(std::move(rows));
    auto card = ftxui::hbox({
        fields | ftxui::flex,
        ftxui::text("   "),
        RenderPortrait(),
    });

    std::vector<ftxui::Element> content;
    content.push_back(std::move(card));

    if (!errors_.empty()) {
        content.push_back(ftxui::separatorLight());
        content.push_back(RenderErrors());
    }

    return theme::panel(title_, ftxui::vbox(std::move(content))) | ftxui::flex;
}

ftxui::Element PatientForm::RenderField(std::size_t index, const std::string& label) const {
    const bool focused = inputs_[index]->Focused();

    return ftxui::hbox({
        ftxui::text(focused ? "▸ " : "  ") | ftxui::color(theme::accent),
        ftxui::text(label) | ftxui::size(ftxui::WIDTH, ftxui::EQUAL, 15) |
            ftxui::color(focused ? theme::accent : theme::soft) |
            (focused ? ftxui::bold : ftxui::dim),
        inputs_[index]->Render() | ftxui::size(ftxui::WIDTH, ftxui::EQUAL, 30),
    });
}

ftxui::Element PatientForm::RenderPortrait() const {
    std::vector<ftxui::Element> lines;

    if (portrait_.empty()) {
        lines.push_back(ftxui::text("нет файла") | ftxui::color(theme::muted));
    } else {
        for (const auto& line : portrait_) {
            lines.push_back(ftxui::text(" " + line + " ") | ftxui::color(theme::soft));
        }
    }

    return ftxui::vbox({
               ftxui::text("ANON") | ftxui::bold | ftxui::hcenter | ftxui::color(theme::accent),
               ftxui::separatorLight(),
               ftxui::vbox(std::move(lines)),
               ftxui::separatorLight(),
               ftxui::text("ФОТО 3×4") | ftxui::hcenter | ftxui::color(theme::muted),
           }) |
           ftxui::borderStyled(ftxui::ROUNDED, theme::accent) |
           ftxui::bgcolor(theme::portraitBackground) |
           ftxui::size(ftxui::WIDTH, ftxui::EQUAL, 21);
}

ftxui::Element PatientForm::RenderErrors() const {
    std::vector<ftxui::Element> lines;
    lines.push_back(ftxui::text("Проверьте данные") | ftxui::bold | ftxui::color(theme::danger));

    const std::size_t visible = std::min<std::size_t>(errors_.size(), 3);
    for (std::size_t index = 0; index < visible; ++index) {
        lines.push_back(ftxui::text(" ✖ " + errors_[index]) | ftxui::color(theme::danger));
    }
    if (errors_.size() > visible) {
        lines.push_back(ftxui::text("   и ещё " + std::to_string(errors_.size() - visible)) |
                        ftxui::color(theme::muted));
    }

    return ftxui::vbox(std::move(lines));
}

bool PatientForm::OnEvent(ftxui::Event event) {
    return container_ && container_->OnEvent(std::move(event));
}

void PatientForm::Submit() {
    std::vector<std::string> errors;

    Patient patient;
    patient.id = editingId_;
    patient.surname = text_utils::trim(surname_);
    patient.name = text_utils::trim(name_);
    patient.secondName = text_utils::trim(secondName_);
    patient.address = text_utils::trim(address_);
    patient.disease = text_utils::trim(disease_);

    if (patient.surname.empty()) {
        errors.push_back("Заполните фамилию.");
    }
    if (patient.name.empty()) {
        errors.push_back("Заполните имя.");
    }
    if (patient.address.empty()) {
        errors.push_back("Заполните адрес.");
    }
    if (patient.disease.empty()) {
        errors.push_back("Заполните заболевание.");
    }

    const std::string yearText = text_utils::trim(year_);
    int year = 0;
    const auto current = date_utils::today();
    if (!parseInt(yearText, year) || year < 1900 || year > current.year) {
        errors.push_back("Год рождения должен быть числом от 1900 до " + std::to_string(current.year) + ".");
    } else {
        patient.year = year;
    }

    const std::string omsText = text_utils::trim(oms_);
    std::int64_t oms = 0;
    if (!parseInt64(omsText, oms) || oms <= 0 || omsText.size() > 16) {
        errors.push_back("Полис ОМС должен состоять не более чем из 16 цифр.");
    } else {
        patient.oms = oms;
    }

    const auto visitDate = date_utils::parse(date_);
    if (!visitDate) {
        errors.push_back("Дата посещения: ДД.ММ.ГГГГ, месяц 1–12, день по календарю.");
    } else {
        patient.medicDate = date_utils::toIso(*visitDate);
    }

    if (!errors.empty()) {
        errors_ = std::move(errors);
        return;
    }

    if (onSubmit_) {
        auto submitErrors = onSubmit_(patient);
        if (!submitErrors.empty()) {
            errors_ = std::move(submitErrors);
            return;
        }
    }

    errors_.clear();
}
