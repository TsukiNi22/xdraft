/**************************************************************\

 ██╗  ██╗ █████╗ ██████╗ ████████╗ █████╗ ███╗   ██╗██╗ █████╗
 ╚██╗██╔╝██╔══██╗██╔══██╗╚══██╔══╝██╔══██╗████╗  ██║██║██╔══██╗
  ╚███╔╝ ███████║██████╔╝   ██║   ███████║██╔██╗ ██║██║███████║
  ██╔██╗ ██╔══██║██╔══██╗   ██║   ██╔══██║██║╚██╗██║██║██╔══██║
 ██╔╝ ██╗██║  ██║██║  ██║   ██║   ██║  ██║██║ ╚████║██║██║  ██║
 ╚═╝  ╚═╝╚═╝  ╚═╝╚═╝  ╚═╝   ╚═╝   ╚═╝  ╚═╝╚═╝  ╚═══╝╚═╝╚═╝  ╚═╝

Edition:
##  @date 29/12/2026 by @author TsukiNi

File Name:
##  @file NameBox.hpp

File Description:
##  The name typed on the drawing: a new element or one renamed
\**************************************************************/

#ifndef NAMEBOX_H
    #define NAMEBOX_H

    //----------------------------------------------------------------//
    /* INCLUDE */

    #define _Attribute
    #include <utils/utils.hpp>   // _nodiscard
    #include "../dialogs.hpp"    // xdraft::gui::Choice, Refusal
    #include <functional>        // std::function
    #include <QComboBox>         // QComboBox
    #include <QLineEdit>         // QLineEdit
    #include <QString>           // QString
    #include <QFrame>            // QFrame
    #include <QLabel>            // QLabel
    #include <string>            // std::string
    #include <vector>            // std::vector

    //----------------------------------------------------------------//
    /* STRUCT */

namespace xdraft::gui { // namespace start

struct Naming {
    std::string id; // renamed element, empty: a new one
    std::string name; // the whole id asked for
    std::string kind; // of a new element
    double x = 0; // where a new element is put, in the scene
    double y = 0;
};

    //----------------------------------------------------------------//
    /* TYPEDEF */

using Named = std::function<xdraft::gui::Refusal(const xdraft::gui::Naming& naming)>;

    //----------------------------------------------------------------//
    /* CLASS */

// Enter sends, Escape closes. A refused name stays typed
class NameBox: public QFrame {
    private:
        xdraft::gui::Named _send;
        xdraft::gui::Naming _naming;
        QString _prefix; // module kept in front of what is typed
        QString _initial; // nothing typed while the field holds it
        QLineEdit* _name = nullptr; // the widgets are owned by the box
        QComboBox* _kind = nullptr;
        QLabel* _problem = nullptr;

        // ---------- Pre-Function -------- //
        void submit_(void);
        void close_(void);
        void keyPressEvent(QKeyEvent* event) override;

    public:
        // ---------- Pre-Function -------- //
        // `kinds` of a new element, empty for a renamed one. `at`: in the parent
        void open(xdraft::gui::Naming naming, const QString& prefix, const std::vector<xdraft::gui::Choice>& kinds, const QPoint& at);

        // ------------ Function ---------- //
        // Closes unless something was typed
        inline void dismiss(void) {if (this->isVisible() && this->_name->text() == this->_initial) this->close_();};

        // ---------- Constructor --------- //
        NameBox(xdraft::gui::Named send, QWidget* parent);

        // ----------- Destructor --------- //
        ~NameBox(void) override = default;
};

} // namespace end

#endif /* NAMEBOX_H */
