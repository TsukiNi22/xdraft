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
#include "xdraft/ui/web/run.hpp"
#ifdef XDRAFT_GUI
    #include "xdraft/ui/gui/picture.hpp"
    #include "xdraft/ui/gui/run.hpp"
#endif
#include "xdraft/App.hpp"
#include <x/app/environment.hpp>
#include <filesystem>
#include <iostream>

#ifdef XDRAFT_GUI
    // A window can be shown: Windows always has a desktop
    static bool has_display(void)
    {
        #ifdef _WIN32
            return true;
        #else
            const x::app::Environment environment = x::app::process_environment();

            return environment("WAYLAND_DISPLAY").has_value() || environment("DISPLAY").has_value();
        #endif
    }

    // The window also starts with no project: one is opened or made from it
    static std::filesystem::path window_project(const xdraft::cli::Session& session)
    {
        try {
            return xdraft::cli::project_folder(session);
        } catch (const utils::exception::IException& e) {
            if (e.getCode() != utils::exception::InternalCode::Read) throw;
            return {};
        }
    }
#endif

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

    if (asked == x::app::Interface::Web) {
        this->_code = xdraft::web::run_editor(xdraft::cli::project_folder(session), session.trustFile,
            this->_arguments.port, std::cout, this->_arguments.lan, this->_arguments.confirm);
        return;
    }
    #ifdef XDRAFT_GUI
        if (asked == x::app::Interface::Gui && !has_display())
            throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidAction, "no display to open a window on");
        if (asked == x::app::Interface::Gui || (asked == x::app::Interface::Auto && has_display())) {
            this->_code = xdraft::gui::run_editor(window_project(session), session.trustFile);
            return;
        }
    #else
        if (asked == x::app::Interface::Gui)
            throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidAction, "this build has no Qt editor");
    #endif
    this->_code = xdraft::tty::run_editor(xdraft::cli::project_folder(session), session.trustFile);
}

void xdraft::App::run(void)
{
    if (this->wantsEditor_()) {
        this->openEditor_();
        return;
    }
    xdraft::cli::Session session = {this->_arguments, std::cin, std::cout, std::cerr, std::filesystem::current_path(), xdraft::check::trust_file(), {}};
    #ifdef XDRAFT_GUI
        session.picture = xdraft::gui::write_png;
    #endif
    this->_code = xdraft::cli::run_command(session);
}
