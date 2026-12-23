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
##  @file Project.hpp

File Description:
##  A project in a temporary folder, shared by the tests
\**************************************************************/

#ifndef TESTS_PROJECT_H
    #define TESTS_PROJECT_H

    //----------------------------------------------------------------//
    /* INCLUDE */

    #define _Attribute
    #define _Exception
    #include <utils/utils.hpp>                 // utils::exception::*
    #include "xdraft/core/model/Workspace.hpp" // xdraft::model::Workspace
    #include "xdraft/core/model/store.hpp"     // xdraft::model::create_project
    #include <x/testkit/Sandbox.hpp>           // x::testkit::Sandbox
    #include <gtest/gtest.h>                   // EXPECT_EQ, FAIL
    #include <filesystem>                      // std::filesystem::path
    #include <fstream>                         // std::ofstream
    #include <string>                          // std::string
    #include <vector>                          // std::vector

// The call throws a libutils exception of this code
    #define EXPECT_CODE(call, expected) \
    do { \
        try { \
            (void)(call); \
            ADD_FAILURE() << "nothing thrown: " #call; \
        } catch (const utils::exception::IException& e) { \
            EXPECT_EQ(e.getCode(), utils::exception::InternalCode::expected) << e.info(); \
        } \
    } while (false)

    //----------------------------------------------------------------//
    /* CLASS */

namespace xdraft::test { // namespace start

// Empty project of the given packs, in a sandbox removed at the end
class Project {
    public:
        x::testkit::Sandbox sandbox;
        std::filesystem::path folder;
        std::filesystem::path runtime;

        // ------------ Function ---------- //
        /* setup */
        inline void write(const std::string& relative, const std::string& content) const
        {
            std::filesystem::create_directories((this->folder / relative).parent_path());
            std::ofstream(this->folder / relative, std::ios::binary) << content;
        }
        /* getter */
        _nodiscard inline xdraft::model::Workspace workspace(void) const {return xdraft::model::Workspace(this->folder, this->runtime);};

        // ---------- Constructor --------- //
        explicit Project(const std::vector<std::string>& packs = {"object"})
        : folder{this->sandbox.path("shop.xdraft")}, runtime{this->sandbox.path("run")}
        {
            xdraft::model::create_project(this->folder, "shop", packs);
        }
};

    //----------------------------------------------------------------//
    /* PROTOTYPE */

// The operation that adds an element
inline xdraft::model::Value add(const std::string& id, const std::string& kind)
{
    return {{"op", "add"}, {"id", id}, {"kind", kind}};
}

// The operation that links two elements
inline xdraft::model::Value link(const std::string& from, const std::string& kind, const std::string& to)
{
    return {{"op", "link"}, {"id", from}, {"kind", kind}, {"to", to}};
}

} // namespace end

#endif /* TESTS_PROJECT_H */
