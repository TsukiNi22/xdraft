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
##  @file skeleton.cpp

File Description:
##  You know, I don t think there are good or bad descriptions,
##  for me, life is all about functions...
\**************************************************************/

//@

#define _Exception
#include <utils/utils.hpp>
#include "xdraft/core/generate/skeleton.hpp"
#include "xdraft/core/generate/render.hpp"
#include "xdraft/core/generate/files.hpp"
#include "xdraft/core/generate/tags.hpp"
#include "xdraft/core/model/ids.hpp"
#include <algorithm>
#include <set>

// "src//name" of an element of the root is "src/name"
static std::string collapsed(const std::string& path)
{
    std::string result;

    for (const char c: path)
        if (c != '/' || (!result.empty() && result.back() != '/')) result += c;
    return result;
}

static void add_element(xdraft::generate::Skeleton& skeleton, std::set<std::string>& paths,
    const xdraft::model::Project& project, const xdraft::model::Element& element, const xdraft::pack::PackSet& packs,
    const xdraft::generate::SkeletonOptions& options)
{
    const std::vector<const xdraft::pack::Template*> templates = packs.templates(element.kind, options.pack);

    if (templates.empty()) {
        skeleton.notes.push_back(element.id + ": no template for " + element.kind);
        return;
    }

    const xdraft::model::Value tags = xdraft::generate::tags_of(project.design, element, packs, project.config.name);
    for (const xdraft::pack::Template* form: templates) {
        const std::string where = "template of " + form->type + " (" + form->path + ")";
        const std::string path = collapsed(xdraft::generate::render(form->path, tags, where));
        if (!xdraft::generate::inside_path(path))
            skeleton.notes.push_back(element.id + ": the path leaves the folder: " + path);
        else if (!paths.insert(path).second)
            skeleton.notes.push_back(element.id + ": " + path + " is already made by another element");
        else skeleton.files.push_back({.path = path, .content = xdraft::generate::render(form->content, tags, where)});
    }
}

xdraft::generate::Skeleton xdraft::generate::make_skeleton(const xdraft::model::Project& project,
    const xdraft::pack::PackSet& packs, const xdraft::generate::SkeletonOptions& options)
{
    xdraft::generate::Skeleton skeleton;
    std::set<std::string> paths;
    bool found = options.module.empty();

    for (const auto &[id, element]: project.design) {
        if (!options.module.empty() && !xdraft::model::is_under(id, options.module)) continue;
        found = true;
        if (element.kind != xdraft::model::MODULE_KIND) add_element(skeleton, paths, project, element, packs, options);
    }
    if (!found)
        throw utils::exception::ErrorException(utils::exception::InternalCode::UnknownId, "no element: " + options.module);
    return skeleton;
}
