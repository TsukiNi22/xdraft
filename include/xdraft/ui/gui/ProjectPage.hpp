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
##  @file ProjectPage.hpp

File Description:
##  One open project of the window: the list, the canvas and the side panels
\**************************************************************/

#ifndef PROJECTPAGE_H
    #define PROJECTPAGE_H

    //----------------------------------------------------------------//
    /* INCLUDE */

    #define _Attribute
    #include <utils/utils.hpp>           // _nodiscard
    #include "../shared/Board.hpp"       // xdraft::ui::Board
    #include "canvas/Canvas.hpp"         // xdraft::gui::Canvas
    #include <x/ui/widgets/controls.hpp> // x::ui::show_toast
    #include <x/ui/widgets/basics.hpp>   // x::ui::Tone
    #include <x/design/Texts.hpp>        // x::design::Texts
    #include <QPlainTextEdit>            // QPlainTextEdit
    #include <QTreeWidget>               // QTreeWidget
    #include <string_view>               // std::string_view
    #include <QTabWidget>                // QTabWidget
    #include <filesystem>                // std::filesystem::path
    #include <functional>                // std::function
    #include <QLineEdit>                 // QLineEdit
    #include <QString>                   // QString
    #include <QWidget>                   // QWidget
    #include <string>                    // std::string

    //----------------------------------------------------------------//
    /* CLASS */

namespace xdraft::gui { // namespace start

class ProjectPage: public QWidget {
    private:
        xdraft::ui::Board _board;
        const x::design::Texts& _texts;
        std::function<void(void)> _changed; // the window updates what it shows of the page
        std::string _selected; // id, empty: none
        xdraft::gui::Canvas* _canvas = nullptr; // the widgets are owned by the page
        QLineEdit* _search = nullptr;
        QTreeWidget* _tree = nullptr;
        QTabWidget* _side = nullptr;
        QPlainTextEdit* _details = nullptr;
        QTreeWidget* _checks = nullptr;
        QTreeWidget* _proposals = nullptr;
        QPlainTextEdit* _changes = nullptr; // of the chosen proposal
        QTreeWidget* _gaps = nullptr;
        bool _filling = false; // the lists are being filled: their signals are ignored

        // ---------- Pre-Function -------- //
        /* build */
        _nodiscard QWidget* buildList_(void);
        _nodiscard QWidget* buildElement_(void);
        _nodiscard QWidget* buildGaps_(void);
        _nodiscard QWidget* buildSide_(void);
        /* fill */
        void fillTree_(void);
        void filterTree_(void);
        void fillDetails_(void);
        void fillChecks_(void);
        void fillProposals_(void);
        void fillGaps_(void);
        void previewProposal_(void);
        /* actions */
        void attempt_(const std::function<void(void)>& run); // every error is shown
        void edit_(const xdraft::model::Value& ops);
        void create_(const std::string& module);
        void editSummary_(void);
        void editMember_(void);
        void removeMember_(void);
        void link_(void);
        void unlink_(void);
        void rename_(void);
        void remove_(void);
        void history_(const bool redo);
        void decide_(const bool accept);
        void acceptGaps_(void);
        void scan_(void);
        void export_(void); // to a file asked for
        void generate_(void); // skeleton files into a folder asked for
        _nodiscard std::string chosenProposal_(void) const;
        _nodiscard std::string selectedModule_(void) const; // the selection if it is one, else its module
        void focusSearch_(void);
        void checkAgain_(const bool show);
        void switchView_(void);
        // ------------ Function ---------- //
        inline void toast_(const QString& text, const x::ui::Tone tone) {x::ui::show_toast(this->window(), text, tone);};

    public:
        // ---------- Pre-Function -------- //
        void act(std::string_view action); // an id of the actions table
        void reload(void); // draws again what the board holds
        void select(const std::string& id);
        void tick(void); // picks up the edits of others
        void restyle(void); // the theme changed

        // ------------ Function ---------- //
        /* getter */
        _nodiscard inline const xdraft::ui::Board& board(void) const {return this->_board;};

        // ---------- Constructor --------- //
        // Throws as Board does. `texts` must outlive the page
        ProjectPage(const std::filesystem::path& folder, const std::filesystem::path& trustFile, const x::design::Texts& texts,
            std::function<void(void)> changed, QWidget* parent = nullptr, const std::filesystem::path& runtime = {});
};

} // namespace end

#endif /* PROJECTPAGE_H */
