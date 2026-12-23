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
##  @file github.cpp

File Description:
##  You know, I don t think there are good or bad descriptions,
##  for me, life is all about functions...
\**************************************************************/

//@

#include "xdraft/core/generate/exports/github.hpp"
#include "xdraft/core/model/ModelType.hpp"
#include "support/Project.hpp"
#include <algorithm>
#include <fstream>

TEST(Github, ReadsADestination)
{
    const xdraft::exports::Destination destination = xdraft::exports::destination_of("me/app:docs/design.md", "main");

    EXPECT_EQ(destination.repository, "me/app");
    EXPECT_EQ(destination.path, "docs/design.md");
    EXPECT_EQ(destination.branch, "main");
    for (const std::string& text: {"app:design.md", "me/app", "me/app:../x", "me/..:x", "me/a b:x"})
        EXPECT_CODE(xdraft::exports::destination_of(text), InvalidArgument);
}

TEST(Github, AsksForTheVersionThere)
{
    const xdraft::exports::Destination destination = xdraft::exports::destination_of("me/app:a b.md");
    std::vector<std::string> asked;
    x::app::CommandResult answer = {.code = 0, .output = "abc\n"};
    const xdraft::exports::Gh gh = [&asked, &answer](const std::vector<std::string>& args) {
        asked = args;
        return answer;
    };

    EXPECT_EQ(xdraft::exports::remote_version(destination, gh), "abc");
    ASSERT_GT(asked.size(), 1U);
    EXPECT_EQ(asked[1], "repos/me/app/contents/a%20b.md");
    answer = {.code = 1, .output = "gh: Not Found (HTTP 404)"};
    EXPECT_FALSE(xdraft::exports::remote_version(destination, gh).has_value());
    answer = {.code = 1, .output = "gh: Forbidden (HTTP 403)"};
    EXPECT_CODE(xdraft::exports::remote_version(destination, gh), InvalidAction);
}

TEST(Github, SendsTheContentAndLeavesNoFile)
{
    const xdraft::test::Project project; // its sandbox holds the data folder
    const xdraft::exports::Destination destination = xdraft::exports::destination_of("me/app:design.txt");
    std::filesystem::path body;
    xdraft::model::Value sent;
    const xdraft::exports::Gh gh = [&body, &sent](const std::vector<std::string>& args) {
        body = *std::next(std::ranges::find(args, "--input"));
        std::ifstream file(body);
        sent = xdraft::model::Value::parse(file);
        return x::app::CommandResult{.code = 0, .output = "def"};
    };

    xdraft::exports::upload(destination, "hello", "abc", gh);
    EXPECT_EQ(sent.value("content", ""), "aGVsbG8=");
    EXPECT_EQ(sent.value("sha", ""), "abc");
    EXPECT_FALSE(sent.contains("branch"));
    EXPECT_FALSE(std::filesystem::exists(body));
}
