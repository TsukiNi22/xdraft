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
##  @file operations.hpp

File Description:
##  The operations every front-end edits the design with
\**************************************************************/

#ifndef OPERATIONS_H
    #define OPERATIONS_H

    //----------------------------------------------------------------//
    /* INCLUDE */

    #include "ModelType.hpp"   // xdraft::model::Elements, Changeset, Value
    #include <string>          // std::string

    //----------------------------------------------------------------//
    /* PROTOTYPE */

namespace xdraft::model { // namespace start

/*
 * `ops` is one operation or a list (docs/dev/FORMAT.md). All or nothing: on an error the elements are
 * left as they were and ErrorException is thrown with the index of the operation
*/
xdraft::model::Changeset apply_operations(xdraft::model::Elements& elements, const xdraft::model::Value& ops);
// Puts the state before (reverse) or after the changeset, refused when the elements moved meanwhile
void apply_changeset(xdraft::model::Elements& elements, const xdraft::model::Changeset& changes, const bool reverse);
// The changeset that turns `from` into `to`
xdraft::model::Changeset changes_between(const xdraft::model::Elements& from, const xdraft::model::Elements& to);
std::string signature_of(const xdraft::model::Member& member); // name and parameter types

} // namespace end

#endif /* OPERATIONS_H */
