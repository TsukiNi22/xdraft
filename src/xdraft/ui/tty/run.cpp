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
#include "xdraft/ui/tty/Screen.hpp"
#include "xdraft/ui/tty/run.hpp"
#include <x/term/tui/terminal/ITerminal.hpp>
#include <x/term/tui/Loop.hpp>
#include <chrono>

static constexpr std::chrono::milliseconds REFRESH{1000}; // another editor or an AI may change the files

int xdraft::tty::run_editor(const std::filesystem::path& project, const std::filesystem::path& trustFile,
    const std::filesystem::path& runtime)
{
    const x::term::Capabilities capabilities = x::term::detect_capabilities("XDRAFT_TTY");
    const std::unique_ptr<x::term::ITerminal> terminal = x::term::make_terminal();
    xdraft::model::Workspace workspace(project, runtime);
    xdraft::tty::Screen screen(workspace, trustFile, capabilities);
    x::term::Loop loop(*terminal, capabilities);

    loop.every(REFRESH, [&screen]() {(void)screen.refresh();});
    loop.run(
        [&screen, &loop](const x::term::Event& event) {
            screen.handle(event);
            if (screen.done()) loop.quit();
        },
        [&screen](x::term::Grid& grid) {return screen.draw(grid);});
    return 0;
}
