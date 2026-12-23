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
##  @file App.cpp

File Description:
##  You know, I don t think there are good or bad descriptions,
##  for me, life is all about functions...
\**************************************************************/

#define _Attribute
#define _Exception
#include <utils/utils.hpp>
#include "xdraft/core/check/trust.hpp"
#include "xdraft/ui/cli/commands.hpp"
#include "xdraft/ui/tty/run.hpp"
#include "xdraft/App.hpp"
#include <filesystem>
#include <iostream>

bool xdraft::App::wantsEditor_(void) const
{
    const x::app::Common& common = this->_arguments.common;
    const std::string& command = this->_arguments.command;

    if (common.version || common.doctor || !common.completion.empty()) return false;
    return command.empty() || command == "tty" || command == "gui" || command == "web";
}

void xdraft::App::openEditor_(void)
{
    const xdraft::cli::Session session{this->_arguments, std::cin, std::cout, std::cerr, std::filesystem::current_path(),
        xdraft::check::trust_file(), {}};
    const std::string& command = this->_arguments.command;
    const x::app::Interface asked = command == "gui" ? x::app::Interface::Gui
        : command == "web" ? x::app::Interface::Web
        : command == "tty" ? x::app::Interface::Tty : this->_arguments.common.interface;

    if (asked == x::app::Interface::Gui || asked == x::app::Interface::Web)
        throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidAction,
            "this build has the terminal editor only");
    this->_code = xdraft::tty::run_editor(xdraft::cli::project_folder(session), session.trustFile);
}

void xdraft::App::run(void)
{
    if (this->wantsEditor_()) {
        this->openEditor_();
        return;
    }
    this->_code = xdraft::cli::run_command({this->_arguments, std::cin, std::cout, std::cerr,
        std::filesystem::current_path(), xdraft::check::trust_file(), {}});
}
