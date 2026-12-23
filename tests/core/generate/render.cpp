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
##  @file render.cpp

File Description:
##  You know, I don t think there are good or bad descriptions,
##  for me, life is all about functions...
\**************************************************************/

//@

#include "xdraft/core/generate/render.hpp"
#include "support/Project.hpp"

static std::string rendered(const std::string& text, const xdraft::model::Value& context)
{
    return xdraft::generate::render(text, context, "test");
}

static std::string repeated(const std::string& text, const std::size_t count)
{
    std::string result;

    for (std::size_t i = 0; i < count; ++i)
        result += text;
    return result;
}

TEST(Render, PutsTheValuesAndRepeatsTheBlocks)
{
    const xdraft::model::Value context = {{"name", "a"},
        {"list", {{{"item", "x"}, {"sep", true}}, {{"item", "y"}, {"sep", false}}}}}};

    EXPECT_EQ(rendered("{{name}}:{{#list}}{{item}}{{#sep}},{{/sep}}{{/list}}", context), "a:x,y");
}

TEST(Render, WritesNoLineForABlockTagAlone)
{
    const std::string text = "{{#on}}\nyes\n{{/on}}\n{{^on}}\nno\n{{/on}}\n";

    EXPECT_EQ(rendered(text, {{"on", true}}), "yes\n");
    EXPECT_EQ(rendered(text, {{"on", false}}), "no\n");
}

TEST(Render, KeepsWhatIsNoTag)
{
    EXPECT_EQ(rendered("{{missing}}|{{ spaced }}|{{", xdraft::model::Value::object()), "|{{ spaced }}|{{");
}

TEST(Render, RefusesBadOrEndlessTemplates)
{
    const xdraft::model::Value none = xdraft::model::Value::object();

    EXPECT_CODE(rendered("{{#a}}", none), Parser);
    EXPECT_CODE(rendered("{{/a}}", none), Parser);
    EXPECT_CODE(rendered(repeated("{{#a}}", 33) + repeated("{{/a}}", 33), none), OutOfBounds);
}
