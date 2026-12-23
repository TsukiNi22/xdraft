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
##  @file McpService.hpp

File Description:
##  One project as MCP tools: compact reading, controlled writing
\**************************************************************/

#ifndef MCPSERVICE_H
    #define MCPSERVICE_H

    //----------------------------------------------------------------//
    /* INCLUDE */

    #define _Attribute
    #include <utils/utils.hpp>          // _nodiscard, _cold
    #include "../model/Workspace.hpp"   // xdraft::model::Workspace, McpLevel
    #include "../pack/PackSet.hpp"      // xdraft::pack::PackSet
    #include <x/mcp/Registry.hpp>       // x::mcp::Registry, Policy, Call, ToolResult
    #include <x/mcp/Server.hpp>         // x::mcp::Server, ServerInfo
    #include <filesystem>               // std::filesystem::path
    #include <functional>               // std::function
    #include <string>                   // std::string
    #include <mutex>                    // std::mutex

    //----------------------------------------------------------------//
    /* CLASS */

namespace xdraft::mcp { // namespace start

/*
 * The level of the project is read again at every call: none, read, propose (changes wait for you), write.
 * Scripts of the rules are never run from here
*/
class McpService {
    private:
        xdraft::model::Workspace _workspace;
        x::mcp::Registry _registry;
        std::mutex _lock; // the workspace serves one call at a time

        // ---------- Pre-Function -------- //
        /* setup */
        void addReadTools_(void);
        void addWriteTools_(void);
        void add_(const std::string& name, const std::string& description, const xdraft::model::Value& schema,
            const xdraft::model::McpLevel needed, std::function<std::string(const xdraft::model::Value&)> run);
        /* tools */
        _nodiscard xdraft::pack::PackSet packs_(void) const;

    public:
        // ---------- Pre-Function -------- //
        /* getter */
        _nodiscard x::mcp::Policy policy(void); // of the level of the project now
        _nodiscard static x::mcp::ServerInfo info(void);

        // ------------ Function ---------- //
        /* getter */
        _nodiscard inline x::mcp::Registry& registry(void) {return this->_registry;};

        // ---------- Constructor --------- //
        // `folder`: the .xdraft one, `runtime`: empty for the folder of the user
        explicit McpService(std::filesystem::path folder, std::filesystem::path runtime = {});
};

    //----------------------------------------------------------------//
    /* PROTOTYPE */

// Token of the HTTP server, created in `file` (0600) the first time
std::string http_token(const std::filesystem::path& file);

} // namespace end

#endif /* MCPSERVICE_H */
