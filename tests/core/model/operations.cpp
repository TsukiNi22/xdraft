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
##  @file operations.cpp

File Description:
##  You know, I don t think there are good or bad descriptions,
##  for me, life is all about functions...
\**************************************************************/

#include "xdraft/core/model/declaration.hpp"
#include "xdraft/core/model/operations.hpp"
#include "xdraft/core/model/codec.hpp"
#include "support/Project.hpp"

using xdraft::test::add;
using xdraft::test::link;

static xdraft::model::Value member_put(const std::string& id, const std::string& declaration)
{
    return {{"op", "member_put"}, {"id", id}, {"member", xdraft::model::to_value(xdraft::model::parse_member(declaration))}};
}

TEST(Operations, AddsAnElementAndItsModules)
{
    xdraft::model::Elements elements;
    const xdraft::model::Changeset changes = xdraft::model::apply_operations(elements, add("core/model/Store", "class"));

    EXPECT_EQ(changes.size(), 3U);
    EXPECT_EQ(elements.at("core").kind, "module");
    EXPECT_EQ(elements.at("core/model").kind, "module");
    EXPECT_EQ(elements.at("core/model/Store").kind, "class");
}

TEST(Operations, RefusesTheSameNameInAnotherCase)
{
    xdraft::model::Elements elements;

    (void)xdraft::model::apply_operations(elements, add("Store", "class"));
    EXPECT_CODE(xdraft::model::apply_operations(elements, add("store", "class")), InvalidAction);
}

TEST(Operations, AppliesAllOrNothing)
{
    xdraft::model::Elements elements;
    const xdraft::model::Value ops = {add("A", "class"), link("A", "depends", "Missing")};

    EXPECT_CODE(xdraft::model::apply_operations(elements, ops), InvalidAction);
    EXPECT_TRUE(elements.empty());
}

TEST(Operations, ReplacesAMemberOfTheSameSignature)
{
    xdraft::model::Elements elements;

    (void)xdraft::model::apply_operations(elements, add("A", "class"));
    (void)xdraft::model::apply_operations(elements, member_put("A", "load(path: Path): bool"));
    (void)xdraft::model::apply_operations(elements, member_put("A", "load(path: Path): int"));
    (void)xdraft::model::apply_operations(elements, member_put("A", "load(): int"));
    ASSERT_EQ(elements.at("A").members.size(), 2U);
    EXPECT_EQ(elements.at("A").members[0].type, "int");

    // Two overloads: the parameters say which one
    EXPECT_CODE(xdraft::model::apply_operations(elements, xdraft::model::member_removal("A", "load")), InvalidAction);
    (void)xdraft::model::apply_operations(elements, xdraft::model::member_removal("A", "load()"));
    EXPECT_EQ(elements.at("A").members.size(), 1U);
}

TEST(Operations, RenamesASubtreeAndItsLinks)
{
    xdraft::model::Elements elements;

    (void)xdraft::model::apply_operations(elements, xdraft::model::Value{add("a/A", "class"), add("b/B", "class"), link("b/B", "depends", "a/A")});
    (void)xdraft::model::apply_operations(elements, {{"op", "rename"}, {"id", "a"}, {"to", "c"}});
    EXPECT_TRUE(elements.contains("c/A"));
    EXPECT_FALSE(elements.contains("a/A"));
    EXPECT_EQ(elements.at("b/B").links.at(0).to, "c/A");
    EXPECT_CODE(xdraft::model::apply_operations(elements, {{"op", "rename"}, {"id", "c"}, {"to", "c/d"}}), InvalidAction);
}

TEST(Operations, RemovesASubtreeAndTheDanglingLinks)
{
    xdraft::model::Elements elements;

    (void)xdraft::model::apply_operations(elements, xdraft::model::Value{add("a/A", "class"), add("B", "class"), link("B", "depends", "a/A")});
    (void)xdraft::model::apply_operations(elements, {{"op", "remove"}, {"id", "a"}});
    EXPECT_EQ(elements.size(), 1U);
    EXPECT_TRUE(elements.at("B").links.empty());
}

TEST(Operations, ReversesAChangeset)
{
    xdraft::model::Elements elements;

    (void)xdraft::model::apply_operations(elements, add("A", "class"));
    const xdraft::model::Elements before = elements;
    const xdraft::model::Changeset changes = xdraft::model::apply_operations(elements, {{"op", "set"}, {"id", "A"}, {"summary", "new"}});

    xdraft::model::apply_changeset(elements, changes, true);
    EXPECT_EQ(elements, before);
    xdraft::model::apply_changeset(elements, changes, false);
    EXPECT_EQ(elements.at("A").summary, "new");
}

TEST(Operations, RefusesAChangesetOnAMovedState)
{
    xdraft::model::Elements elements;
    const xdraft::model::Changeset changes = xdraft::model::apply_operations(elements, add("A", "class"));

    (void)xdraft::model::apply_operations(elements, {{"op", "set"}, {"id", "A"}, {"summary", "moved"}});
    EXPECT_CODE((xdraft::model::apply_changeset(elements, changes, true), 0), InvalidAction);
}

TEST(Operations, TellsTheChangesBetweenTwoStates)
{
    xdraft::model::Elements from;

    (void)xdraft::model::apply_operations(from, add("A", "class"));
    xdraft::model::Elements to = from;
    (void)xdraft::model::apply_operations(to, add("B", "class"));
    EXPECT_EQ(xdraft::model::changes_between(from, to).size(), 1U);
    EXPECT_TRUE(xdraft::model::changes_between(to, to).empty());
}
