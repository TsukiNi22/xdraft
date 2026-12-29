#!/usr/bin/env python3
"""A demo project for the screenshots: modules, members, links, long and accented texts, a proposal, gaps.

usage: demo.py <program> <folder>   (the project is <folder>/shop.xdraft)
"""

import json
import os
import subprocess
import sys

LONG = ("Keeps the orders of the day, sends one receipt per order (12 €, café, naïve, 漢字, 😀) and never loses a line "
        "even when the text is far wider than its box, so that the cut of every front-end is seen.")

def run(program: str, project: str, *words: str, text: str | None = None) -> None:
    subprocess.run([program, "-C", project, *words], input=text, text=True, check=True, stdout=subprocess.DEVNULL)

def add(identifier: str, kind: str, summary: str) -> dict:
    return {"op": "add", "id": identifier, "kind": kind, "summary": summary}

def link(source: str, kind: str, target: str) -> dict:
    return {"op": "link", "id": source, "kind": kind, "to": target}

def write_code(folder: str) -> None:
    os.makedirs(folder, exist_ok=True)
    with open(os.path.join(folder, "store.py"), "w", encoding="utf-8") as file:
        file.write("class Store:\n    def save(self, order):\n        return order\n\n"
                   "class Cache:\n    def clear(self):\n        pass\n")

def main() -> None:
    program, folder = sys.argv[1], sys.argv[2]
    project = os.path.join(folder, "shop.xdraft")

    os.makedirs(folder, exist_ok=True)
    subprocess.run([program, "new", folder, "--name", "shop", "--packs", "object,python"], check=True, stdout=subprocess.DEVNULL)

    operations = [
        add("core/Store", "class", LONG),
        add("core/Order", "class", "One order of a customer"),
        add("core/Repository", "interface", "Where orders are kept"),
        add("core/AVeryLongElementNameThatDoesNotFitInItsBoxAtAll", "class", "A long name"),
        add("web/Api", "class", "Requests of the shop"),
        add("web/Session", "class", "Une très longue description accentuée : déjà vu, à côté, ÉLÈVE"),
        add("web/Cart", "class", ""),
        add("mail/Receipt", "class", "Sent after payment"),
        link("core/Store", "implements", "core/Repository"),
        link("core/Store", "composes", "core/Order"),
        link("web/Api", "calls", "core/Store"),
        link("web/Cart", "aggregates", "core/Order"),
        link("mail/Receipt", "calls", "web/Session"),
    ]
    run(program, project, "apply", "-", text=json.dumps(operations))
    run(program, project, "member", "core/Store", "+ save(order: Order): bool")
    run(program, project, "member", "core/Store", "- orders: list[Order]")
    run(program, project, "member", "core/Repository", "+ find(identifier: str, limit: int, offset: int): list[Order]")
    run(program, project, "member", "core/Order", "+ total: float")

    write_code(os.path.join(folder, "code"))
    run(program, project, "link-project", os.path.join(folder, "code"))
    run(program, project, "scan")

    proposal = [add("core/Invoice", "class", "A bill for one order"), link("core/Invoice", "calls", "core/Order")]
    requests = [
        {"jsonrpc": "2.0", "id": 1, "method": "initialize",
         "params": {"protocolVersion": "2025-06-18", "capabilities": {}, "clientInfo": {"name": "demo", "version": "1"}}},
        {"jsonrpc": "2.0", "method": "notifications/initialized"},
        {"jsonrpc": "2.0", "id": 2, "method": "tools/call",
         "params": {"name": "propose", "arguments": {"ops": proposal, "summary": "bill each order, asked by the shop"}}},
    ]
    # A proposal is made by an AI through MCP: without it the view is only empty
    try:
        subprocess.run([program, "-C", project, "mcp"], input="".join(json.dumps(request) + "\n" for request in requests),
                       text=True, stdout=subprocess.DEVNULL, timeout=30, check=False)
    except subprocess.TimeoutExpired:
        sys.stderr.write("mcp: no end after its input closed\n")

if __name__ == "__main__":
    main()
