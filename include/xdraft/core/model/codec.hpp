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
##  @file codec.hpp

File Description:
##  Elements and configuration to and from values (TOML files, operations, MCP, web)
\**************************************************************/

#ifndef MODEL_CODEC_H
    #define MODEL_CODEC_H

    //----------------------------------------------------------------//
    /* INCLUDE */

    #include "ModelType.hpp"   // xdraft::model::Element, Member, Link, Config, Rule, Value
    #include <string_view>     // std::string_view
    #include <string>          // std::string

    //----------------------------------------------------------------//
    /* PROTOTYPE */

namespace xdraft::model { // namespace start

/* writing: empty values and false are left out, the id is not written */
xdraft::model::Value to_value(const xdraft::model::Member& member);
xdraft::model::Value to_value(const xdraft::model::Link& link);
xdraft::model::Value to_value(const xdraft::model::Element& element);
xdraft::model::Value to_value(const xdraft::model::Elements& elements); // {id: element}

/* reading: a wrong type throws Parser with `where` */
xdraft::model::Member member_from(const xdraft::model::Value& value, std::string_view where);
xdraft::model::Link link_from(const xdraft::model::Value& value, std::string_view where);
xdraft::model::Element element_from(std::string_view id, const xdraft::model::Value& value);
xdraft::model::Elements elements_from(const xdraft::model::Value& value);
xdraft::model::Rule rule_from(const xdraft::model::Value& value, std::string_view where);
xdraft::model::Config config_from(const xdraft::model::Value& value, std::string_view where);

/* typed access of a key, throws Parser on another type */
std::string text_of(const xdraft::model::Value& object, const char* key, std::string_view where, const std::string& fallback = "");
std::vector<std::string> texts_of(const xdraft::model::Value& object, const char* key, std::string_view where);
bool flag_of(const xdraft::model::Value& object, const char* key, std::string_view where);

/* MCP level */
std::string_view level_name(const xdraft::model::McpLevel level);
xdraft::model::McpLevel level_from(std::string_view name); // throws InvalidArgument

} // namespace end

#endif /* MODEL_CODEC_H */
