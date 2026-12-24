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
##  @file main.cpp

File Description:
##  You know, I don t think there are good or bad descriptions,
##  for me, life is all about functions...
\**************************************************************/

#define _Exception
#define _Attribute
#include <utils/utils.hpp>
#include "xdraft/App.hpp"
#include <exception>
#include <iostream>
#ifdef _WIN32
    #include <windows.h>
#endif

_cold int main(int argc, char* argv[])
{
    #ifdef _WIN32
        // The text of the program is UTF-8, the console starts in the code page of the system
        SetConsoleOutputCP(CP_UTF8);
        SetConsoleCP(CP_UTF8);
    #endif

    xdraft::App app;

    try {
        app.init(argc, argv);
        app.run();
    } catch (const utils::exception::IException& e) {
        if (e.isNone() && e.getCode() == utils::exception::InternalCode::Exit) return OK;
        std::cerr << e.formated() << std::endl;
        return KO;
    } catch (const std::exception& e) {
        std::cerr << e.what() << std::endl;
        return KO;
    }
    return app.exit();
}
