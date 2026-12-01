#pragma once

#include <functional>
#include <string>
#include <vector>

#include <ftxui/component/component.hpp>
#include <ftxui/component/event.hpp>
#include <ftxui/component/screen_interactive.hpp>
#include <ftxui/dom/elements.hpp>

#include "db/database.h"
#include "db/patient.h"

class Application : public ftxui::ComponentBase {
public:
    Application(Database& database, ftxui::ScreenInteractive& screen);

    void Initialize();

    ftxui::Element Render() override;
    bool OnEvent(ftxui::Event event) override;

private:
    enum class Screen {
        Menu,
        List,
        Sorted,
        Search,
        EditSelect,
        AddForm,
        EditForm,
    };

    void BuildMenu();
    void ShowMenu();
    void ShowTable(Screen kind,
                   std::string title,
                   std::vector<Patient> patients,
                   std::vector<std::string> summary,
                   std::function<void(const Patient&)> onEnter = {});
    void ShowList();
    void ShowSorted();
    void ShowSearch();
    void ShowEditSelect();
    void ShowAddForm();
    void ShowEditForm(const Patient& patient);
    void ExecuteMenuItem(int index);
    void ImportFromText();
    void ExportToText();
    void RefreshSummary();
    void AddStatus(std::string message);
    void RunPending();
    void SetPending(std::function<void()> action);

    ftxui::Element RenderMenu() const;
    ftxui::Element RenderHeader() const;
    ftxui::Element RenderFooter() const;
    ftxui::Element RenderSummaryPanel() const;
    ftxui::Element RenderStatusPanel() const;

    Database& database_;
    ftxui::ScreenInteractive& screen_;
    ftxui::Component active_;
    ftxui::Component menu_;
    std::function<void()> pendingAction_;
    std::vector<std::string> menuEntries_;
    std::vector<std::string> statusLines_;
    int menuSelected_ = 0;
    int totalCount_ = 0;
    int diabeticCount_ = 0;
    int overdueCount_ = 0;
    Screen screenKind_ = Screen::Menu;
};
