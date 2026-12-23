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
##  @file versions.cpp

File Description:
##  You know, I don t think there are good or bad descriptions,
##  for me, life is all about functions...
\**************************************************************/

#define _Attribute
#define _Exception
#include <utils/utils.hpp>
#include "xdraft/core/model/versions.hpp"
#include "xdraft/core/model/codec.hpp"
#include "xdraft/core/model/stamp.hpp"

static xdraft::model::Version header_of(const xdraft::model::Value& record)
{
    const std::string id = xdraft::model::text_of(record, "id", "version");

    return {
        .id = id,
        .label = xdraft::model::text_of(record, "label", id),
        .created = xdraft::model::text_of(record, "created", id),
        .author = xdraft::model::text_of(record, "author", id),
        .design = {},
        .map = {},
    };
}

std::string xdraft::model::save_version(const xdraft::model::Project& project, std::string_view label, std::string_view author)
{
    return xdraft::model::add_record(project.folder / "versions", {
        {"label", std::string(label)},
        {"created", xdraft::model::now_text()},
        {"author", std::string(author)},
        {"design", xdraft::model::to_value(project.design)},
        {"map", xdraft::model::to_value(project.map)},
    });
}

std::vector<xdraft::model::Version> xdraft::model::list_versions(const std::filesystem::path& folder)
{
    std::vector<xdraft::model::Version> versions;

    // A broken file does not hide the others
    for (const std::string& id: xdraft::model::record_ids(folder / "versions")) {
        try {
            versions.push_back(header_of(xdraft::model::read_record(folder / "versions", id)));
        } catch (const utils::exception::IException&) {
            versions.push_back({.id = id, .label = "[unreadable]", .created = {}, .author = {}, .design = {}, .map = {}});
        }
    }
    return versions;
}

xdraft::model::Version xdraft::model::load_version(const xdraft::model::Project& project, std::string_view id)
{
    if (id == "current")
        return {.id = "current", .label = "current files", .created = {}, .author = {}, .design = project.design, .map = project.map};

    const xdraft::model::Value record = xdraft::model::read_record(project.folder / "versions", id);
    xdraft::model::Version version = header_of(record);

    version.design = xdraft::model::elements_from(record.value("design", xdraft::model::Value::object()));
    version.map = xdraft::model::elements_from(record.value("map", xdraft::model::Value::object()));
    return version;
}
