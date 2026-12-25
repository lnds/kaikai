# Language Server (`kai lsp`)

Hover, goto-definition, publishDiagnostics, documentSymbol,
completion and signatureHelp ship.

`kai lsp` is the kaikai Language Server. It speaks LSP JSON-RPC
over stdio and is the integration point for every editor — VS
Code, Helix, Neovim, Emacs (eglot/lsp-mode), Sublime LSP, Zed,
etc.

```
$ kai lsp        # block on stdio; reads JSON-RPC frames
```

## What v3 does

| LSP method                        | v3 support |
| --------------------------------- | ---------- |
| `initialize` / `initialized`      | ✅          |
| `shutdown` / `exit`               | ✅          |
| `textDocument/didOpen`            | ✅          |
| `textDocument/didChange` (Full)   | ✅          |
| `textDocument/didClose`           | ✅          |
| `textDocument/hover`              | ✅          |
| `textDocument/definition`         | ✅          |
| `textDocument/publishDiagnostics` | ✅          |
| `textDocument/documentSymbol`     | ✅          |
| `textDocument/completion`         | ✅          |
| `textDocument/signatureHelp`      | ✅          |

* **Hover** returns the inferred kaikai type for the AST node under
  the cursor, formatted as a markdown fenced block. Driven by the
  `type_at` query in `--library-mode` (issue #454).
* **Goto-definition** points at the source line of the resolved
  identifier. User-authored decls always win over preloaded
  core / stdlib decls — `find_decl_def` prefers
  `module_origin = None` matches.
* **publishDiagnostics** fires on `didOpen` and `didChange`. Driven
  by `--diags-json` for compile errors and by `--holes-json` for
  unfilled typed holes. Each hole becomes one Warning-severity
  diagnostic carrying the inferred type — e.g.
  `unfilled hole ?conversion: expected Real<F>` — so editors can
  underline the `?` and agents can read the expected type without
  shelling out. `--diags-json` runs the same front-end as
  `kai typecheck` and stops where it stops; a diagnostic reaches the
  editor once the pass that raises it collects it (lexer, parser,
  resolver, typer mismatches, post-typer and monomorphisation
  checks). `tools/diags-json-parity-baseline.txt` lists the negative
  fixtures whose errors still print to stderr only; it is empty. An empty array
  publishes on a clean buffer so previous markers clear.
  When the compiler itself fails, the markers stay as they are and a
  `window/showMessage` error says so.
* **documentSymbol** walks the file's own declarations and emits the
  outline panel content: functions, constants, types, effects,
  protocols, units, tests and benches.

## Architecture

```
┌──────────┐     stdio JSON-RPC    ┌────────────────┐
│ Editor   │ ◄───────────────────► │ kai-lsp        │
└──────────┘                       │ (kaikai)       │
                                   └───────┬────────┘
                                           │ fork+exec per hover
                                           ▼
                                   ┌────────────────┐
                                   │ kaic2          │
                                   │ --library-mode │
                                   └────────────────┘
```

Each hover writes the current in-memory text plus a synthetic
`# @probe type L:C` comment to a tempfile and invokes
`kaic2 --library-mode <tmp>` as a child process. The compiler
returns JSON with the AST type at that probe; the LSP wraps it in
a `Hover` response and writes it back.

Per-hover cost on macOS is roughly 5–15 ms. The subprocess model
is intentional: the alternative is linking the ~160 kLOC of stage 2
into the LSP binary, which would double its size and couple LSP
releases to compiler internals. Issue #447 sketches a long-term
in-process daemon mode; v1 ships the subprocess wrapper.

The LSP itself is written in kaikai (`tools/kai-lsp/main.kai`,
~1500 lines) and uses the `Stdin`, `Stdout`, `Stderr`, `File`,
`Process` and `Env` capabilities.

## Editor configuration

### VS Code

A minimal extension lives at `extensions/vscode/`:

```bash
cd extensions/vscode
npm install
npx vsce package          # produces kaikai-lsp-0.1.0.vsix
code --install-extension kaikai-lsp-0.1.0.vsix
```

The extension activates on `.kai` files and spawns `kai lsp` from
your PATH. Override the binary with the `kaikai.lspPath` setting.

### Helix

Add to `~/.config/helix/languages.toml`:

```toml
[language-server.kaikai]
command = "kai"
args = ["lsp"]

[[language]]
name = "kaikai"
scope = "source.kaikai"
file-types = ["kai"]
language-servers = ["kaikai"]
```

### Neovim (nvim-lspconfig)

```lua
local lspconfig = require("lspconfig")
local configs = require("lspconfig.configs")

if not configs.kaikai then
  configs.kaikai = {
    default_config = {
      cmd = { "kai", "lsp" },
      filetypes = { "kaikai" },
      root_dir = lspconfig.util.root_pattern("kai.toml", ".git"),
      single_file_support = true,
    },
  }
end
lspconfig.kaikai.setup({})
```

### Emacs (eglot, ≥ 29)

```elisp
(add-to-list 'eglot-server-programs '(kaikai-mode . ("kai" "lsp")))
```

## Known v3 limitations

The limitations that remain:

* **ASCII-only positions.** LSP uses UTF-16 code units for line
  characters; kaikai uses byte offsets. Files with non-ASCII
  content will misalign for multi-byte characters.
* **No cross-file resolution.** A hover on an imported symbol
  resolves only if its definition is part of the open document.
  Goto-definition follows user-authored decls in the current file
  (prefers `module_origin = None` matches) but cross-module
  resolution is LSP v4 work.
* **No incremental sync.** Every `didChange` ships the full text.
  Acceptable for files under a few hundred KB.
* **One probe per request.** No caching between hovers /
  completions / signature lookups; each request re-types the
  file.
* **Completion is top-level only.** User fns + stdlib + core
  builtins (~840 items for a minimal file). Locals, params, and field
  completion after `.` are not yet wired — `.` is announced as a
  trigger but the server returns the same top-level set.
* **`activeParameter` is static in signature help.** Hardcoded to
  index 0; the dynamic tracking that highlights the current
  argument is not yet implemented.
* **No references, rename, workspace symbols, or inlay hints.**
  All deferred to LSP v4.

## Environment variables

| Variable        | Purpose                                                 |
| --------------- | ------------------------------------------------------- |
| `KAILSP_KAIC2`  | Override the `kaic2` binary path used for probes.       |

Unset, the server uses `KAI_KAIC2`, which `kai lsp` exports as
`kai env` reports it — the matching companion compiler. Set
`KAILSP_KAIC2` only to point the server at another compiler, or when
running it outside the wrapper (CI, embedded scenarios).

## Troubleshooting

**The editor hangs on connect.** Ensure `kai lsp` is on your
`$PATH` and that `which kai` resolves to the same version as the
compiler that built your project. The LSP writes nothing to stdout
between requests; that is normal.

**Hover returns nothing.** The probe failed to type-check the
file. Check stderr for the LSP — it forwards `kaic2 --library-mode`
errors there. Common cause: an unsaved edit introduced a parse
error.

**The wrapper says `kai-lsp binary missing at .../libexec/kaikai/kai-lsp`.**
You are on an installed layout (brew, packaged release) that did
not ship the LSP. Rebuild from a dev checkout or install a newer
release.

## Roadmap

v1 (hover) → v2 (goto-def + publishDiagnostics + documentSymbol,
shipped 2026-05-09) → v3 (completion + signatureHelp + hole
warning diagnostics, shipped 2026-05-11 → 2026-05-20). Next
candidates for v4: cross-file resolution, locals/params in
completion scope, field completion after `.`, references,
rename, workspace symbols, inlay hints.
