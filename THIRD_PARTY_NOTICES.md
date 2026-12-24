# Third-party notices

xdraft is under the [MIT license](LICENSE). It uses:

| Project | Used for | License | How |
| ------- | -------- | ------- | --- |
| [libutils](https://github.com/TsukiNi22/libutils) | arguments, errors | MIT | static link |
| [libx](https://github.com/TsukiNi22/libx) | shared parts of the xsuite applications | MIT | static link |
| [tree-sitter](https://github.com/tree-sitter/tree-sitter) and its C, C++, Python, Rust, JavaScript, TypeScript grammars | code scan | MIT | static link, built from pinned sources |
| [libclang](https://clang.llvm.org) | C++ scan, source builds only | Apache-2.0 WITH LLVM-exception | dynamic link |
| [Qt 6](https://www.qt.io) | node editor | LGPL-3.0 | dynamic link |
| [OpenSSL](https://openssl.org) | TLS of the web editor | Apache-2.0 | dynamic link |
| [JSON for Modern C++](https://github.com/nlohmann/json) | model values | MIT | headers |
| [toml++](https://github.com/marzer/tomlplusplus) | model files, through libx | MIT | headers |

The license texts of tree-sitter and its grammars are installed with xdraft (`share/licenses/xdraft`, `licenses/`
in the Windows zip and setup, with those of the shipped DLLs).
