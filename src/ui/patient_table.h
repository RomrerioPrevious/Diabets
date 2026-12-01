#pragma once

#include <functional>
#include <string>
#include <vector>

#include <ftxui/component/component.hpp>
#include <ftxui/component/event.hpp>
#include <ftxui/dom/elements.hpp>

#include "db/patient.h"

class PatientTable : public ftxui::ComponentBase {
public:
    PatientTable(std::string title,
                 std::vector<Patient> patients,
                 std::vector<std::string> summary,
                 std::function<void(const Patient&)> onEnter = {});

    ftxui::Element Render() override;
    bool OnEvent(ftxui::Event event) override;

private:
    static constexpr int visibleRows = 13;

    void Move(int delta);
    void EnsureVisible();

    std::string title_;
    std::vector<Patient> patients_;
    std::vector<std::string> summary_;
    std::function<void(const Patient&)> onEnter_;
    int selected_ = 0;
    int offset_ = 0;
};
