#!/usr/bin/env python3
"""A picture of every view of the web editor, phone to very wide, light and dark.

usage: web.py <program> <work folder> <pictures folder> <chromium>
"""

import json
import os
import re
import subprocess
import sys
import threading
import time
from collections.abc import Callable

from playwright.sync_api import Page, sync_playwright

PORT = 47610
EMPTY_PORT = 47611
LAN_PORT = 47612
RUNS = [("phone", 390, 844, "light"), ("phone", 390, 844, "dark"), ("small", 800, 600, "light"),
        ("desktop", 1440, 900, "light"), ("desktop", 1440, 900, "dark"), ("wide", 2560, 1080, "dark")]

program, work, folder, chromium = sys.argv[1:5]
failed: list[str] = []

def serve(project: str, port: int, *words: str) -> tuple[subprocess.Popen, list[str]]:
    server = subprocess.Popen([program, "-C", project, "web", "--port", str(port), *words], stdout=subprocess.PIPE,
                              stderr=subprocess.STDOUT, stdin=subprocess.DEVNULL, text=True)
    lines: list[str] = []

    threading.Thread(target=lambda: lines.extend(iter(server.stdout.readline, "")), daemon=True).start()
    for _ in range(100):
        if any("Ctrl+C" in line for line in lines) or (words and len(lines) > 2):
            break
        time.sleep(0.2)
    return server, lines

def stop(server: subprocess.Popen) -> None:
    server.terminate()
    try:
        server.wait(timeout=10)
    except subprocess.TimeoutExpired:
        server.kill()

def link(lines: list[str]) -> str:
    for line in lines:
        found = re.search(r"https?://127\.0\.0\.1:\d+/\?ticket=\S+", line)
        if found:
            return found.group(0)
    raise RuntimeError("no link given: " + "".join(lines))

def take(page: Page, prefix: str, name: str, steps: Callable[[], object] | None = None) -> None:
    """A missing control is a finding, not the end of the run."""
    try:
        if steps:
            steps()
        time.sleep(0.7)
        page.screenshot(path=f"{folder}/web-{prefix}-{name}.png")
        overflow = page.evaluate("() => [document.documentElement.scrollWidth, window.innerWidth]")
        if overflow[0] > overflow[1]:
            failed.append(f"{prefix}-{name}: page wider than the screen {overflow}")
    except Exception as error:
        failed.append(f"{prefix}-{name}: {str(error).splitlines()[0]}")

def step(name: str, steps: Callable[[], object]) -> None:
    """A step between two pictures: a failure is a finding too."""
    try:
        steps()
    except Exception as error:
        failed.append(f"{name}: {str(error).splitlines()[0]}")

def covered(page: Page, name: str) -> None:
    """A control of the top bar that something else is drawn over cannot be used."""
    hidden = page.evaluate("""() => [...document.querySelectorAll(".topbar button")].filter(button => {
        const area = button.getBoundingClientRect();
        const top = document.elementFromPoint(area.x + area.width / 2, area.y + area.height / 2);
        return area.width > 0 && !button.contains(top);
    }).map(button => button.textContent)""")
    if hidden:
        failed.append(f"{name}: covered controls {hidden}")

def close(page: Page) -> None:
    page.keyboard.press("Escape")
    time.sleep(0.3)
    page.keyboard.press("Escape")

def button(page: Page, scope: str, name: str) -> None:
    page.locator(scope).get_by_role("button", name=name, exact=True).first.click(timeout=4000)

def tab(page: Page, title: str) -> None:
    page.locator("#panel").get_by_text(re.compile("^" + title)).first.click(timeout=4000)

def element(page: Page, identifier: str) -> None:
    toggle = page.locator(".menu-toggle")

    if toggle.is_visible():
        toggle.click()
    page.locator(f'#tree [data-line="{identifier}"]').first.click(timeout=4000)
    if toggle.is_visible() and page.locator(f'#tree [data-line="{identifier}"]').first.is_visible():
        toggle.click()

def walk(page: Page, prefix: str) -> None:
    take(page, prefix, "01-start")
    step(f"{prefix}-01-start", lambda: covered(page, f"{prefix}-01-start"))
    if page.locator(".menu-toggle").is_visible():
        take(page, prefix, "02-drawer", lambda: page.locator(".menu-toggle").click())
        step(f"{prefix}-drawer", lambda: page.locator(".menu-toggle").click())
    take(page, prefix, "03-selected", lambda: element(page, "core/Store"))
    take(page, prefix, "04-long-name", lambda: element(page, "core/AVeryLongElementNameThatDoesNotFitInItsBoxAtAll"))
    step(f"{prefix}-select", lambda: element(page, "core/Store"))
    for number, name in (("05", "Summary"), ("06", "Add member"), ("07", "Remove member"), ("08", "Link"),
                         ("09", "Unlink"), ("10", "Rename"), ("11", "Delete")):
        take(page, prefix, f"{number}-dialog-{name.lower().replace(' ', '-')}", lambda: button(page, "#panel", name))
        close(page)
    take(page, prefix, "12-checks", lambda: tab(page, "Checks"))
    take(page, prefix, "13-proposals", lambda: tab(page, "Proposals"))
    take(page, prefix, "14-gaps", lambda: tab(page, "Gaps"))
    step(f"{prefix}-details", lambda: tab(page, "Details"))
    for number, name in (("15", "New"), ("16", "Export"), ("17", "?")):
        take(page, prefix, f"{number}-dialog-{'help' if name == '?' else name.lower()}",
             lambda: button(page, "#actions", "Shortcuts" if name == "?" else name))
        close(page)
    take(page, prefix, "18-map", lambda: button(page, "#views", "Map"))
    step(f"{prefix}-design", lambda: button(page, "#views", "Design"))
    take(page, prefix, "19-search", lambda: page.locator("[data-search]").fill("order"))
    take(page, prefix, "20-search-none", lambda: page.locator("[data-search]").fill("zzzzzz"))
    step(f"{prefix}-clear", lambda: page.locator("[data-search]").fill(""))

def main() -> None:
    os.makedirs(folder, exist_ok=True)
    # The theme follows the browser: the pictures of the window may have left another one
    settings = os.path.join(os.environ["XDG_CONFIG_HOME"], "xdraft")
    os.makedirs(settings, exist_ok=True)
    with open(os.path.join(settings, "settings.toml"), "w", encoding="utf-8") as file:
        file.write('theme = "system"\n')
    empty = os.path.join(work, "empty", "empty.xdraft")
    subprocess.run([program, "new", os.path.dirname(empty), "--name", "empty", "--packs", "object"], check=True,
                   stdout=subprocess.DEVNULL)

    with sync_playwright() as playwright:
        browser = playwright.chromium.launch(executable_path=chromium)
        server, lines = serve(os.path.join(work, "demo", "shop.xdraft"), PORT)
        first = browser.new_context()
        page = first.new_page()
        page.goto(link(lines))
        time.sleep(1.5)
        session = first.storage_state()
        first.close()

        for name, width, height, theme in RUNS:
            prefix = f"{name}-{theme}"
            touch = name == "phone"
            context = browser.new_context(storage_state=session, viewport={"width": width, "height": height},
                                          color_scheme=theme, has_touch=touch, is_mobile=touch)
            page = context.new_page()
            errors: list[str] = []
            page.on("pageerror", lambda error: errors.append(str(error)))
            page.on("console", lambda message: errors.append(message.text) if message.type == "error" else None)
            page.goto(f"http://127.0.0.1:{PORT}/")
            time.sleep(1.5)
            walk(page, prefix)
            failed.extend(f"{prefix}: script: {error}" for error in errors)
            context.close()

        # The editor goes away: what the page says, with the text of a field kept
        context = browser.new_context(storage_state=session, viewport={"width": 1440, "height": 900})
        page = context.new_page()
        page.goto(f"http://127.0.0.1:{PORT}/")
        time.sleep(1.5)
        element(page, "core/Store")
        button(page, "#panel", "Summary")
        page.keyboard.type(" typed before the cut")
        stop(server)
        time.sleep(4)
        take(page, "desktop-light", "21-cut-dialog")
        close(page)
        take(page, "desktop-light", "22-cut")
        server, lines = serve(os.path.join(work, "demo", "shop.xdraft"), PORT)
        time.sleep(12)
        take(page, "desktop-light", "23-restarted")
        context.close()
        context = browser.new_context(viewport={"width": 390, "height": 844})
        page = context.new_page()
        take(page, "phone-light", "24-no-link", lambda: page.goto(f"http://127.0.0.1:{PORT}/"))
        context.close()
        stop(server)

        server, lines = serve(empty, EMPTY_PORT)
        for theme in ("light", "dark"):
            context = browser.new_context(viewport={"width": 1440, "height": 900}, color_scheme=theme)
            page = context.new_page()
            if theme == "light":
                page.goto(link(lines))
                session = context.storage_state()
            else:
                context.add_cookies(session["cookies"])
                page.goto(f"http://127.0.0.1:{EMPTY_PORT}/")
            time.sleep(1.5)
            take(page, f"empty-{theme}", "01-start")
            context.close()
        stop(server)

        # The page a phone of the network sees first
        server, lines = serve(os.path.join(work, "demo", "shop.xdraft"), LAN_PORT, "--lan", "--no-confirm")
        time.sleep(2)
        address = subprocess.run(["hostname", "-I"], capture_output=True, text=True, check=False).stdout.split()
        context = browser.new_context(viewport={"width": 390, "height": 844}, ignore_https_errors=True)
        page = context.new_page()
        take(page, "phone-light", "25-pairing",
             lambda: page.goto(f"https://{address[0]}:{LAN_PORT}/", timeout=8000))
        context.close()
        stop(server)
        browser.close()

    with open(os.path.join(folder, "web-findings.json"), "w", encoding="utf-8") as file:
        json.dump(failed, file, indent=1)
    print("\n".join(failed) or "no finding")

if __name__ == "__main__":
    main()
