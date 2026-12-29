/**************************************************************\

 ██╗  ██╗ █████╗ ██████╗ ████████╗ █████╗ ███╗   ██╗██╗ █████╗
 ╚██╗██╔╝██╔══██╗██╔══██╗╚══██╔══╝██╔══██╗████╗  ██║██║██╔══██╗
  ╚███╔╝ ███████║██████╔╝   ██║   ███████║██╔██╗ ██║██║███████║
  ██╔██╗ ██╔══██║██╔══██╗   ██║   ██╔══██║██║╚██╗██║██║██╔══██║
 ██╔╝ ██╗██║  ██║██║  ██║   ██║   ██║  ██║██║ ╚████║██║██║  ██║
 ╚═╝  ╚═╝╚═╝  ╚═╝╚═╝  ╚═╝   ╚═╝   ╚═╝  ╚═╝╚═╝  ╚═══╝╚═╝╚═╝  ╚═╝

Edition:
##  @date 23/12/2026 by @author TsukiNi

File Name:
##  @file Window.hpp

File Description:
##  Window of the Qt editor: a tab per open project
\**************************************************************/

#ifndef WINDOW_H
    #define WINDOW_H

    //----------------------------------------------------------------//
    /* INCLUDE */

    #define _Attribute
    #include <utils/utils.hpp>               // _nodiscard
    #include "ProjectPage.hpp"               // xdraft::gui::ProjectPage
    #include <x/app/settings/Document.hpp>   // x::app::Document
    #include <x/ui/widgets/controls.hpp>     // x::ui::show_toast, x::ui::make_theme_switch
    #include <x/design/shortcuts.hpp>        // x::design::Shortcut
    #include <x/design/Texts.hpp>            // x::design::Texts
    #include <QStackedWidget>                // QStackedWidget
    #include <QListWidget>                   // QListWidget
    #include <QMainWindow>                   // QMainWindow
    #include <string_view>                   // std::string_view
    #include <QTabWidget>                    // QTabWidget
    #include <filesystem>                    // std::filesystem::path
    #include <QString>                       // QString
    #include <vector>                        // std::vector

    //----------------------------------------------------------------//
    /* CLASS */

namespace xdraft::gui { // namespace start

class Window: public QMainWindow {
    private:
        std::filesystem::path _trustFile;
        std::filesystem::path _runtime; // empty: the folder of the user
        x::app::Document& _settings;
        x::design::Texts _texts;
        QStackedWidget* _stack = nullptr; // the widgets are owned by the window
        QTabWidget* _tabs = nullptr;
        QListWidget* _recent = nullptr; // projects opened before, on the empty window

        // ---------- Pre-Function -------- //
        /* build */
        _nodiscard QWidget* buildWelcome_(void);
        void buildBar_(void);
        void buildShortcuts_(void);

        /* actions */
        void act_(std::string_view action); // an id of the actions table
        void chooseProject_(void);
        void newProject_(void);
        void closeTab_(const int index);
        void stepTab_(const int step);
        void help_(void);
        void switchTheme_(void);
        void saveTheme_(void);
        void save_(void); // the settings, a failure is shown

        /* recent */
        void fillRecent_(void);
        void remember_(const std::filesystem::path& folder, const bool opened); // first of the list, or taken out

        /* events */
        void closeEvent(QCloseEvent* event) override; // the size is kept

        /* tools */
        void refresh_(void); // titles and status of what is open
        _nodiscard std::vector<x::design::Shortcut> shortcuts_(void) const;

        // ------------ Function ---------- //
        inline void toast_(const QString& text, const x::ui::Tone tone) {x::ui::show_toast(this, text, tone);};
        /* tools */ // every tab is a page. null: no tab at this position
        _nodiscard inline xdraft::gui::ProjectPage* page_(const int index) const {return static_cast<xdraft::gui::ProjectPage*>(this->_tabs->widget(index));};

    public:
        // ---------- Pre-Function -------- //
        void open(const std::filesystem::path& folder); // a tab, or the one already open. Errors are shown

        // ---------- Constructor --------- //
        // `settings` must outlive the window
        Window(std::filesystem::path trustFile, x::app::Document& settings, std::filesystem::path runtime = {},
            QWidget* parent = nullptr);

        // ----------- Destructor --------- //
        ~Window(void) override;
};

} // namespace end

#endif /* WINDOW_H */
