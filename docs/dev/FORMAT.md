# Model format

Format version: `1`. The model is a folder of text files, the single truth: every front-end (CLI, TTY, Qt, web,
MCP) reads and writes these files through the same core.

## Folder

```text
<project>.xdraft/
├── project.toml              name, packs, layers, rules, linked project, MCP level
├── design/<module>/...       your design: one TOML file per element, folders are modules
├── map/<module>/...          same shape, written by the scan of the linked project
├── layout/{design,map}.toml  node positions, apart so model diffs stay clean
├── packs/*.toml              custom node packs of this project
├── versions/*.json           saved versions (design and map)
├── scan.json                 what the last scan found beside the elements
├── proposals/*.json          edits proposed by an AI, waiting for you
└── history/*.jsonl           journal of the edits: who, what, when
```

Files are UTF-8. The folder can live in the project, apart, or in its own git repository. Comments you add to a
TOML file are kept when the file is edited.

## project.toml

```toml
format = 1
name = "shop"
packs = ["object"]            # node packs; "base" is always loaded
externals = ["QString"]       # type names declared outside of the model

[mcp]
level = "propose"             # none, read, propose, write

[link]                        # the scanned project, read only
path = "../.."                # relative to the .xdraft folder, or absolute
exclude = ["build/**"]
strip = ["include/shop", "src/shop"]   # folder prefixes removed from element ids, guessed when empty

[[layers]]
name = "ui"
modules = ["ui/**"]
denied = ["storage"]          # a `ui` element must not depend on a `storage` one

[[layers]]
name = "storage"
modules = ["storage/**"]

[[rules]]
id = "core-without-ui"
kind = "forbid"               # forbid, require, max, name, field, script
from = "core/**"
to = "ui/**"
severity = "error"            # error, warning, info
message = "the core has no interface"
```

## Ids and names

An element id is its path under `design/` without `.toml`: `core/model/Project` is the file
`design/core/model/Project.toml`, in the module `core/model`. A module is a folder; its own fields are in
`_module.toml` inside it (a folder without that file is a module with default values).

A name (one segment of an id) matches `[A-Za-z_][A-Za-z0-9_.+~-]{0,63}`. `_module`, a trailing dot and the
reserved names of Windows (`CON`, `NUL`, `COM1`...) are refused. Two names of a module must differ by more than
their case.

## Element

```toml
kind = "class"                # a node type of a pack
summary = "Stores the elements"
visibility = "public"         # public, internal (same top module), private (same module)
tags = ["core"]

[fields]                      # fields of the node type, declared by its pack
final = false

[[members]]
name = "load"
kind = "method"               # member kinds allowed by the node type
type = "Project"              # type of a field, return type of a method
visibility = "public"
params = [{ name = "folder", type = "Path" }]
abstract = false              # declared without a body
static = false
exit = ""                     # exit condition of a recursive function

[[links]]
kind = "uses"                 # a link type of a pack
to = "core/model/Element"     # id of the target
label = ""
```

Empty values and `false` are not written. Keys sit in alphabetical order in a new file.

A `map/` element also has `source` (`file`, `line`: where it was found) and `confidence` (`exact`, `likely`).

## layout/design.toml

```toml
[positions]
"core/model/Project" = [120, 80]
```

An element without a position is placed automatically.

## Rules

| kind | keys | finding when |
|---|---|---|
| `forbid` | `from`, `to`, `link` (optional) | an element of `from` depends on one of `to` |
| `require` | `from`, `to`, `link`, `type` (optional) | an element of `from` has no such link to `to` |
| `max` | `from`, `limit` | an element of `from` has more than `limit` dependencies |
| `name` | `from`, `type` (optional), `pattern` | the name does not match the regular expression |
| `field` | `from`, `type` (optional), `field` | the field (or `summary`) is empty |
| `script` | `script` | your script reports it |

`from` and `to` are globs on ids: `*` stays in one segment, `**` crosses them.

A `script` rule names a Python file of the project folder. Its first argument is a JSON file of the model
(`{id: element}`), it prints a JSON array of `{"element", "severity", "message"}`. It runs only after `xdraft trust`,
which records the hash of the file in your user folder: an edited script is not trusted any more. A pack can't
declare one. Nothing else of the model is ever executed.

## Operations

Every edit is a list of operations, the same for all front-ends. A list is applied as a whole or not at all.

```json
[
  {"op": "add", "id": "core/Store", "kind": "class", "summary": "Reads the files"},
  {"op": "set", "id": "core/Store", "visibility": "internal", "fields": {"final": true}},
  {"op": "member_put", "id": "core/Store", "member": {"name": "load", "kind": "method", "type": "bool"}},
  {"op": "member_remove", "id": "core/Store", "name": "load"},
  {"op": "link", "id": "core/Store", "kind": "uses", "to": "core/File"},
  {"op": "unlink", "id": "core/Store", "kind": "uses", "to": "core/File"},
  {"op": "rename", "id": "core/Store", "to": "storage/Store"},
  {"op": "remove", "id": "storage/Store"}
]
```

| op | effect |
|---|---|
| `add` | new element (any key of an element file); missing modules are created |
| `set` | replaces `kind`, `summary`, `visibility`, `tags`; merges `fields` (`null` removes one) |
| `member_put` | adds a member, or replaces the one with the same name and parameter types |
| `member_remove` | removes by `name`, and by `params` when there are overloads |
| `link` / `unlink` | a link from `id` to `to` |
| `rename` | moves an element or a module; the links follow |
| `remove` | removes an element or a module with its content, and the links to it |

Node positions are not operations of the model: they go to `layout/`.

## Scan

`xdraft link-project <path>` records the folder of an existing project in `[link]` and enables the packs of its
languages (C, C++, Python, Rust, JavaScript / TypeScript, and `react` for `.jsx` / `.tsx`). `--forget` drops the link,
the map stays. `xdraft scan` reads the linked folder and replaces `map/`; `design/` is never touched.

The scan parses, it never runs, builds or preprocesses anything of the project and uses no network. C and C++ are read
through libclang when a `compile_commands.json` is in the folder or in its `build/`, only its include folders, defines
and language standard being kept; tree-sitter reads everything else.

Left out: symbolic links, dot folders, `*.xdraft`, `node_modules`, `__pycache__`, `vendor`, build folders and virtual
environments, `*.min.js`, `*.d.ts`, what `exclude` matches, files over 1 MiB, and anything past 20000 files.

The id of a scanned element is its folder, without the `strip` prefix, and its name. When the map changes, the former
one is saved first as a version labelled `before scan`.

`scan.json` holds `{"cycles": [[file, ...]]}`, the include cycles, reported by `xdraft check` as `include-cycle`.

## Gaps

A gap is a difference between the design and the map. None is computed while the map is empty. `xdraft gaps` lists
them by id, `code:element` or `code:element:subject`; `xdraft accept <id>...` changes the design to match the code, as
one edit that can be undone.

| code | meaning | accepting it |
|---|---|---|
| `missing_in_code` | a designed element was not found | removes it from the design |
| `not_in_design` | a public or internal element of the code | adds it, with its links |
| `kind_differs` | not the same node type | takes the kind of the code |
| `member_missing`, `member_extra` | a member on one side only | removes or adds it |
| `member_differs` | same name, another signature | takes the one of the code |
| `link_missing`, `link_extra` | a link on one side only | removes or adds it |

## Versions and proposals

`versions/<id>.json`: `{"id", "label", "created", "author", "design": {id: element}, "map": {id: element}}`.
Restoring one is an edit like the others, so it can be undone.

`proposals/<id>.json`: `{"id", "author", "created", "summary", "ops": [...]}`. Accepting one applies its
operations to the design as it is now; rejecting deletes the file.

## Node packs

A pack is data only, one TOML file, named as the pack. Those of the project (`packs/`) are searched before those of
xdraft, so a project can add types or replace a whole pack.

| Command | Effect |
|---|---|
| `xdraft packs` | the packs the project loads |
| `xdraft packs new <name>` | writes `packs/<name>.toml`, a first custom pack, and loads it |
| `xdraft packs use <name>...` | adds packs to `project.toml` |
| `xdraft packs drop <name>` | removes one; elements of its types are then reported by `xdraft check` |
| `xdraft packs import <file>` | copies a pack file in the project (`--force` replaces) |
| `xdraft packs export <name> <file>` | writes a loaded pack to a new file |

```toml
name = "object"
title = "Object oriented"
version = "1"
requires = []
builtins = ["void", "bool", "int", "std::*"]

[[types]]
name = "class"
title = "Class"
tone = "accent"               # accent, info, ok, warn, muted, normal
members = ["field", "method"]
interface = false             # its methods must exist in what implements it
module = false                # holds other elements

[[types.fields]]
name = "final"
type = "bool"                 # bool, string, int
title = "Final"

[[links]]
name = "inherits"
title = "inherits"
from = ["class"]              # empty: any type
to = ["class"]
category = "inheritance"      # dependency, inheritance, implementation, call, note
single = false                # one such link per source
line = "solid"                # solid, dashed
head = "triangle"             # arrow, triangle, diamond, none ; diamond is drawn at the source

[[templates]]
type = "class"
path = "{{module}}/{{name}}.py"
content = """
class {{name}}:
{{#fields}}
    {{name}}: {{type}}
{{/fields}}
"""
```

A pack can also declare `[[rules]]`, the same as in `project.toml`. A link of category `note` is not a dependency.

### Templates

| Tag | Value |
|---|---|
| `{{name}}`, `{{module}}`, `{{id}}`, `{{kind}}`, `{{summary}}`, `{{project}}` | of the element; its `[fields]` by their name too |
| `{{snake}}`, `{{upper}}` | the name in `snake_case`, in `UPPER_CASE` |
| `{{scope}}`, `{{dotted}}` | the module as `a::b`, the element as `a.b.name` |
| `{{#members}}`, `{{#fields}}`, `{{#methods}}`, `{{#<kind>s}}` | per member, per member of that kind |
| `{{#public_fields}}`, `{{#private_methods}}`, `{{#<visibility>_<kind>s}}` | per member of that visibility and kind |
| `{{#params}}...{{/params}}` | per parameter of a method, per `param` member of an element |
| `{{#bases}}`, `{{#interfaces}}`, `{{#parents}}`, `{{#uses}}` | per linked element: inherited, implemented, both, depended on |
| `{{#has_<list>}}`, `{{#has_public}}`, `{{#has_protected}}`, `{{#has_private}}`, `{{#has_abstract}}` | once, when there is one |
| `{{#key}}...{{/key}}`, `{{^key}}...{{/key}}` | when `key` is set, when it is empty |

In a member: `name`, `type`, `summary`, `visibility`, `abstract`, `static`, `exit`, `owner` (the element) and
`returns` (its type is neither empty nor `void`). In a linked element: the tags of an element and `relative` (path
from the current module). In any list `{{#sep}}, {{/sep}}` is written between two items. A list block is repeated
for each item. A line that holds only a block tag is not written.
