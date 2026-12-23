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
##  @file stamp.hpp

File Description:
##  Dates and ids of the files of a project (versions, proposals)
\**************************************************************/

#ifndef STAMP_H
    #define STAMP_H

    //----------------------------------------------------------------//
    /* INCLUDE */

    #include "ModelType.hpp"   // xdraft::model::Value
    #include <string_view>     // std::string_view
    #include <filesystem>      // std::filesystem::path
    #include <string>          // std::string
    #include <vector>          // std::vector

    //----------------------------------------------------------------//
    /* PROTOTYPE */

namespace xdraft::model { // namespace start

std::string now_text(void); // local time: 2026-12-23T10:30:00
/* JSON records: one file per record, named by its id (date then number) */
// Writes `record` under a new id of `folder`, returns the id (also set in the record)
std::string add_record(const std::filesystem::path& folder, xdraft::model::Value record);
std::vector<std::string> record_ids(const std::filesystem::path& folder); // oldest first
xdraft::model::Value read_record(const std::filesystem::path& folder, std::string_view id); // throws UnknownId, Parser
void remove_record(const std::filesystem::path& folder, std::string_view id); // throws UnknownId, Write

} // namespace end

#endif /* STAMP_H */
