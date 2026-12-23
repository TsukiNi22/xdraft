# Manual tests

What the unit tests cannot cover. Run on a scratch project.

## Terminal editor
1. `xdraft new demo && cd demo && xdraft --tty`: the tree, the details and the three tabs draw.
2. Resize the terminal small, then large: nothing overlaps.
3. `t` switches light and dark, both readable.
4. Edit the same project from a second terminal: the screen follows.

## MCP
1. Register `xdraft mcp` in an AI client, started in a project folder.
2. Ask it to design two classes that inherit from each other: the check reports the cycle.
3. At level `propose`, its writes wait in `xdraft proposals`; at `read`, they are refused.
4. `xdraft mcp --http`: a request without the printed token is refused.
