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

## MCP
1. Register `xdraft mcp` in an AI client, started in a project folder.
2. Ask it to design two classes that inherit from each other: the check reports the cycle.
3. At level `propose`, its writes wait in `xdraft proposals`; at `read`, they are refused.
4. `xdraft mcp --http`: a request without the printed token is refused.
