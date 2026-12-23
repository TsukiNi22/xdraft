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
##  @file exports.cpp

File Description:
##  You know, I don t think there are good or bad descriptions,
##  for me, life is all about functions...
\**************************************************************/

//@

#include "xdraft/core/generate/exports/exports.hpp"
#include "support/Project.hpp"

using xdraft::test::link;
using xdraft::test::add;

TEST(Exports, KnowTheirFormatsByName)
{
    for (const xdraft::exports::FormatInfo& format: xdraft::exports::formats())
        EXPECT_EQ(xdraft::exports::format_of(format.name), format.format);
    EXPECT_FALSE(xdraft::exports::format_of("pdf").has_value());
}

TEST(Exports, WriteTheElementsInEveryTextFormat)
{
    const xdraft::test::Project project;
    xdraft::model::Workspace workspace = project.workspace();

    (void)workspace.edit({add("io/Reader", "class"), add("io/File", "class"), link("io/Reader", "depends", "io/File")},
        "test");
    const xdraft::pack::PackSet packs(workspace.project().config.packs, xdraft::pack::project_folders(project.folder));
    const xdraft::exports::Subject subject = xdraft::exports::subject_of(workspace.project(), packs, false);

    for (const xdraft::exports::FormatInfo& format: xdraft::exports::formats()) {
        if (format.format == xdraft::exports::Format::Png) continue;
        const std::string text = xdraft::exports::text_of(subject, format.format);
        EXPECT_NE(text.find("Reader"), std::string::npos) << format.name;
    }
    EXPECT_CODE(xdraft::exports::text_of(subject, xdraft::exports::Format::Png), InvalidArgument);
}

TEST(Exports, EscapeTheTextsInXml)
{
    const xdraft::test::Project project;
    xdraft::model::Workspace workspace = project.workspace();

    (void)workspace.edit({{{"op", "add"}, {"id", "A"}, {"kind", "class"}, {"summary", "a < b & \"c\""}}}, "test");
    const xdraft::pack::PackSet packs(workspace.project().config.packs, xdraft::pack::project_folders(project.folder));
    const std::string xml = xdraft::exports::xml_text(xdraft::exports::subject_of(workspace.project(), packs, false));

    EXPECT_NE(xml.find("a &lt; b &amp; &quot;c&quot;"), std::string::npos);
}
