# Manual tests

What the unit tests cannot cover. Run on a scratch project.

## Terminal editor
1. `xdraft new demo && cd demo && xdraft --tty`: the tree, the details and the three tabs draw.
2. Resize the terminal small, then large: nothing overlaps.
3. `t` switches light and dark, both readable.
4. Edit the same project from a second terminal: the screen follows.

## Qt editor
1. `xdraft` outside a project: the welcome page creates one and opens an existing one, each in its own tab.
2. Add modules, elements and links; drag boxes, close, reopen: the positions are kept.
3. Edit from a terminal while the window is open: the canvas follows without losing the selection.
4. Theme switch in light and dark, then restart: the choice is kept.
5. Accept one proposal and reject another from the window.
6. The shortcuts listed by the help dialog all work.
7. Rectangle selection, `Shift`+click, arrows and group drag, then one undo per move; double click to create and rename.
8. Refuse a name or a rename (one that exists): the typed text stays.

## Web editor
1. `xdraft web`: the printed link opens the editor; the same link a second time is refused.
2. Drag an element and a module, reload the page: the positions are kept.
3. Every dialog and every shortcut of the help list works; `Ctrl+Z` in a field undoes the field only.
4. Edit from a terminal while the page is open: the canvas follows without losing the selection.
5. Light and dark: both readable, the choice is kept after a restart.
6. Stop `xdraft web` with `Ctrl+C`: the page shows the connection lost and retries. Start it again: the page says the session ended.
7. Put the computer or the phone to sleep, wake it: the page reconnects by itself, nothing is applied twice.
8. Open one dialog in two pages, send both: the second is refused and its text stays.
9. Touch screen: tap selects, a finger pans, two fingers zoom, a selected element is dragged.

## MCP
1. Register `xdraft mcp` in an AI client, started in a project folder.
2. Ask it to design two classes that inherit from each other: the check reports the cycle.
3. At level `propose`, its writes wait in `xdraft proposals`; at `read`, they are refused.
4. `xdraft mcp --http`: a request without the printed token is refused.

## Scan
1. `xdraft link-project <path>` on a real repository of each language, then `xdraft scan`: the map holds its classes and functions.
2. The same on a C++ project with and without `compile_commands.json`.
3. `xdraft gaps` after designing part of it: accept some from each editor, undo works.
4. Scan twice with a change between: the former map is listed by the versions.

## Skeletons and exports
1. `xdraft generate out` for a design of each pack: the files open in their language; a second run keeps every file.
2. Export every format: SVG and PNG show the boxes and links of the editor, in the window too.
3. `xdraft export mermaid --github owner/repository:docs/design.mmd` on a scratch repository, with `gh` signed in: asked first, one commit; again: the file is replaced.

## Phone and Android
1. `xdraft web --lan`, a phone of the network:
   - It opens the address, accepts the certificate, types the code and reads "Confirm on the PC".
   - The terminal shows its kind and address. `y` then Enter gives it the editor.
   - A new code typed on the same phone asks nothing.
   - Second phone: `n`, only Enter or 60 s without an answer refuses it.
   - Ctrl+C at the question stops the program.
   - Without a terminal (`< /dev/null`), a new phone is refused with a message.
   - With `--no-confirm`, nothing is asked.
2. From an address outside the local network and the tailnet, the page of `web --lan` gets no answer.
3. A wrong code five times: the code changes and the phone is refused for 10 minutes. A used code is refused. After 10 minutes a new code is shown.
4. Build the application (`build_apk.sh android/app.conf` of the libx shell), scan the QR code: it pairs with nothing typed.
5. After that pairing, the terminal shows a new QR code, link and code.
6. A second phone with the old QR code gets the pairing page; the new code works there.
7. In the application: drag boxes, pan, pinch to zoom; an export shows its text and `Copy` copies it.

## Windows
1. Window, browser and command line behave as on Linux.
2. `setup.exe` by double click: the Start menu entry opens the window.
3. `web --lan` there: Ctrl+C at the y/N question stops the program and gives the console back.

## Packages
1. RPM, DEB and Arch package on a desktop: the desktop entry opens the window, Tab completes `xdraft`.
2. On a clean Fedora, Debian and Arch: `setup.sh --install` adds the repository and installs.
3. Open `docs/index.html` and `docs/graph.html` in a browser: both themes, both languages, phone width.
