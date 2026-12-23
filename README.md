# xdraft

Draws, checks and maps the architecture of a project, readable and writable by an AI.

## Usage
```bash
xdraft new shop --packs object        # create shop/shop.xdraft
xdraft add core/Store class           # an element in the module core
xdraft member core/Store "- count: int"
xdraft check                          # 1 when the model has errors
xdraft --tty                          # terminal editor
xdraft mcp                            # MCP server for an AI agent
```

## Documentation
- [Idea](docs/dev/IDEA.md)
- [Model format](docs/dev/FORMAT.md)
- [Architecture](docs/dev/ARCHITECTURE.md)
- [Roadmap](docs/dev/ROADMAP.md)

## License
[MIT](LICENSE)
