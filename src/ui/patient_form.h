#pragma once

#include <cstddef>
#include <functional>
#include <string>
#include <vector>

#include <ftxui/component/component.hpp>
#include <ftxui/component/event.hpp>
#include <ftxui/dom/elements.hpp>

#include "db/patient.h"

class PatientForm : public ftxui::ComponentBase {
public:
    using SubmitHandler = std::function<std::vector<std::string>(const Patient&)>;

    PatientForm(std::string title,
                const Patient& initial,
                SubmitHandler onSubmit,
                std::function<void()> onCancel);

    ftxui::Element Render() override;
    bool OnEvent(ftxui::Event event) override;

private:
    void BuildFields();
    void Submit();
    ftxui::Element RenderField(std::size_t index, const std::string& label) const;
    ftxui::Element RenderPortrait() const;
    ftxui::Element RenderErrors() const;

    std::string title_;
    SubmitHandler onSubmit_;
    std::function<void()> onCancel_;
    int editingId_ = 0;

    std::string surname_;
    std::string name_;
    std::string secondName_;
    std::string year_;
    std::string oms_;
    std::string address_;
    std::string disease_;
    std::string date_;

    std::vector<ftxui::Component> inputs_;
    ftxui::Component container_;
    ftxui::Component saveButton_;
    ftxui::Component cancelButton_;
    std::vector<std::string> portrait_;
    std::vector<std::string> errors_;
};
