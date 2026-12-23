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
##  @file trust.hpp

File Description:
##  Scripts you agreed to run, by their content
\**************************************************************/

#ifndef TRUST_H
    #define TRUST_H

    //----------------------------------------------------------------//
    /* INCLUDE */

    #include "../model/ModelType.hpp"   // xdraft::model::Config
    #include <string_view>              // std::string_view
    #include <filesystem>               // std::filesystem::path
    #include <optional>                 // std::optional
    #include <string>                   // std::string
    #include <vector>                   // std::vector

    //----------------------------------------------------------------//
    /* PROTOTYPE */

namespace xdraft::check { // namespace start

std::filesystem::path trust_file(void); // in the data folder of the user, never in the project
// The script of a rule: nullopt when it is not a plain file inside the project folder
std::optional<std::filesystem::path> script_file(const std::filesystem::path& project, const std::string& script);
std::vector<std::string> script_rules(const xdraft::model::Config& config); // scripts named by the rules
// `hash`: of the content about to run
bool is_trusted(const std::filesystem::path& file, const std::filesystem::path& project, const std::string& script, const std::string& hash);
std::string hash_of(const std::filesystem::path& script); // SHA-256, hexadecimal
// Records the scripts of the rules as they are now, returns their names
std::vector<std::string> trust_scripts(const std::filesystem::path& file, const std::filesystem::path& project,
    const xdraft::model::Config& config);
void forget_scripts(const std::filesystem::path& file, const std::filesystem::path& project);

} // namespace end

#endif /* TRUST_H */
