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
    #include <functional>        // std::function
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
    /* TYPEDEF */

// Why what was typed is refused, empty: it is applied
using Refusal = std::optional<std::string>;

    //----------------------------------------------------------------//
    /* PROTOTYPE */

/* typed: OK applies, a refused entry is shown and stays typed. true: applied */
_nodiscard bool ask_text(QWidget* parent, const QString& title, const QString& label, const QString& initial, const bool multiline,
    const std::function<xdraft::gui::Refusal(const std::string& text)>& apply);
// `prefix`: the module the element is made in, "shop/"
_nodiscard bool ask_element(QWidget* parent, const std::vector<xdraft::gui::Choice>& kinds, const QString& prefix,
    const std::function<xdraft::gui::Refusal(const xdraft::gui::Created& created)>& apply);
_nodiscard bool ask_link(QWidget* parent, const QString& title, const std::vector<xdraft::gui::Choice>& kinds,
    const std::vector<std::string>& targets, const std::function<xdraft::gui::Refusal(const xdraft::gui::Linked& linked)>& apply);
_nodiscard bool ask_project(QWidget* parent, const std::vector<xdraft::gui::Choice>& packs,
    const std::function<xdraft::gui::Refusal(const xdraft::gui::NewProject& project)>& apply);

/* picked */
// Position in `choices`
_nodiscard std::optional<std::size_t> ask_choice(QWidget* parent, const QString& title, const QString& label, const QStringList& choices);

} // namespace end

#endif /* DIALOGS_H */
