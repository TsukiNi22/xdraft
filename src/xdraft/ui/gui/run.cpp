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
##  @file run.cpp

File Description:
##  You know, I don t think there are good or bad descriptions,
##  for me, life is all about functions...
\**************************************************************/

#define _Attribute
#define _Exception
#include <utils/utils.hpp>
#include "xdraft/ui/gui/Window.hpp"
#include "xdraft/ui/gui/run.hpp"
#include <x/ui/widgets/keyboard.hpp>
#include <x/app/paths/Paths.hpp>
#include <x/ui/theme/Theme.hpp>
#include <QApplication>
#include <iostream>

int xdraft::gui::run_editor(const std::filesystem::path& project, const std::filesystem::path& trustFile,
    const std::filesystem::path& runtime)
{
    static char name[] = "xdraft";
    static char* arguments[] = {name, nullptr};
    static int count = 1; // Qt keeps a reference on it

    QApplication application(count, arguments);
    x::app::Document settings(x::app::Paths("xdraft").config() / "settings.toml");

    QApplication::setApplicationName("xdraft");
    QApplication::setDesktopFileName("xdraft");
    try {
        (void)settings.load();
    } catch (const utils::exception::IException& e) {
        std::cerr << e.formated() << std::endl; // the file is kept as it is: nothing is saved over it
    }
    x::ui::Theme::apply(application, x::design::parse_mode(settings.get("theme", "system")));
    x::ui::install_keyboard(application);

    xdraft::gui::Window window(trustFile, settings, runtime);
    window.show();
    if (!project.empty()) window.open(project);
    return QApplication::exec();
}
