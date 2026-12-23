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
##  @file dialogs.hpp

File Description:
##  The questions the window asks: each one returns nothing when it is closed
\**************************************************************/

#ifndef DIALOGS_H
    #define DIALOGS_H

    //----------------------------------------------------------------//
    /* INCLUDE */

    #define _Attribute
    #include <utils/utils.hpp>   // _nodiscard
    #include <QStringList>       // QStringList
    #include <filesystem>        // std::filesystem::path
    #include <optional>          // std::optional
    #include <QString>           // QString
    #include <QWidget>           // QWidget
    #include <string>            // std::string
    #include <vector>            // std::vector

    //----------------------------------------------------------------//
    /* STRUCT */

namespace xdraft::gui { // namespace start

// A value of a list and what is shown for it
struct Choice {
    std::string value;
    std::string label;
};

struct Created {
    std::string id;
    std::string kind;
};

struct Linked {
    std::string kind;
    std::string to;
};

struct NewProject {
    std::filesystem::path folder; // where <name>.xdraft is created
    std::string name;
    std::vector<std::string> packs;
};

    //----------------------------------------------------------------//
    /* PROTOTYPE */

_nodiscard std::optional<QString> ask_text(QWidget* parent, const QString& title, const QString& label, const QString& initial);
// Position in `choices`
_nodiscard std::optional<std::size_t> ask_choice(QWidget* parent, const QString& title, const QString& label, const QStringList& choices);
// `prefix`: the module the element is made in, "shop/"
_nodiscard std::optional<xdraft::gui::Created> ask_element(QWidget* parent, const std::vector<xdraft::gui::Choice>& kinds, const QString& prefix);
_nodiscard std::optional<xdraft::gui::Linked> ask_link(QWidget* parent, const QString& title, const std::vector<xdraft::gui::Choice>& kinds,
    const std::vector<std::string>& targets);
_nodiscard std::optional<xdraft::gui::NewProject> ask_project(QWidget* parent, const std::vector<xdraft::gui::Choice>& packs);

} // namespace end

#endif /* DIALOGS_H */
