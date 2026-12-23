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
##  @file skeleton.hpp

File Description:
##  Skeleton of a design: the files the templates of the packs make for its elements
\**************************************************************/

//@

#ifndef SKELETON_H
    #define SKELETON_H

    //----------------------------------------------------------------//
    /* INCLUDE */

    #include "../model/ModelType.hpp"   // xdraft::model::Project
    #include "../pack/PackSet.hpp"      // xdraft::pack::PackSet
    #include "GenerateType.hpp"         // xdraft::generate::Skeleton, SkeletonOptions

    //----------------------------------------------------------------//
    /* PROTOTYPE */

namespace xdraft::generate { // namespace start

// Nothing is written. An element without template, or whose path leaves the folder, is told in the notes.
// Throws UnknownId when options.module names nothing
xdraft::generate::Skeleton make_skeleton(const xdraft::model::Project& project, const xdraft::pack::PackSet& packs,
    const xdraft::generate::SkeletonOptions& options);

} // namespace end

#endif /* SKELETON_H */
