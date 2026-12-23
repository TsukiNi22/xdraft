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
##  @file ViewType.hpp

File Description:
##  What a node editor draws: the window and the web page show the same boxes, frames and edges
\**************************************************************/

#ifndef VIEWTYPE_H
    #define VIEWTYPE_H

    //----------------------------------------------------------------//
    /* INCLUDE */

    #include <cstddef> // std::size_t
    #include <string>  // std::string
    #include <vector>  // std::vector

    //----------------------------------------------------------------//
    /* DEFINE */

    #define FRAME_PAD 24.0 // around the content of a module
    #define FRAME_HEADER 30.0 // title of a module

    //----------------------------------------------------------------//
    /* STRUCT */

namespace xdraft::view { // namespace start

struct Point {
    double x = 0;
    double y = 0;
};

struct Rect {
    double x = 0; // left
    double y = 0; // top
    double width = 0;
    double height = 0;
};

struct Box {
    std::string id;
    std::string kind;
    std::string title; // name of the id
    std::string tone = "muted"; // of the node type: a role of the theme
    std::string summary;
    std::string severity; // worst finding: "error", "warning", "info", empty: none
    std::vector<std::string> rows; // one per member, the last one counts the hidden ones
    xdraft::view::Rect area;
};

// A module, drawn around what it holds
struct Frame {
    std::string id;
    std::string title;
    std::string tone = "muted";
    std::string summary;
    std::string severity;
    std::size_t depth = 0; // frames of a greater depth are drawn above
    xdraft::view::Rect area;
};

struct Edge {
    std::string from;
    std::string to;
    std::string kind; // link type
    std::string label;
    std::string category = "dependency";
    std::string line = "solid"; // solid, dashed
    std::string head = "arrow"; // arrow, triangle, diamond, none
    bool inCycle = false;
    xdraft::view::Point start; // on the border of `from`
    xdraft::view::Point end; // on the border of `to`
};

struct View {
    std::vector<xdraft::view::Frame> frames; // outer first
    std::vector<xdraft::view::Box> boxes;
    std::vector<xdraft::view::Edge> edges;
    xdraft::view::Rect bounds; // of everything
};

// One line of the tree of the modules
struct TreeLine {
    std::string id;
    std::string name; // last segment of the id
    std::string kind;
    std::size_t depth = 0; // 0 = at the root
};

} // namespace end

#endif /* VIEWTYPE_H */
