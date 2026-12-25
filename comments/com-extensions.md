# com: extensions

Commit `32f3b3b06daa7fc8c993139d8a6c023e09eecc94`. Overlapping claims are merged, so a line counts once. `net` is the agreed saving.

## `extensions/vscode/extension.js`

### 4-6  net 2, risk low, false-comment
- **Claim** (P433-1, C4-false-comment, 4-6): Header says the server is 'v1: hover only' with goto-def and diagnostics as future work, plus an issue number.
  - Evidence: tools/kai-lsp/main.kai:712-715 advertises definition, documentSymbol, completion and signatureHelp providers and builds publishDiagnostics (779-804).
  - Defence: False: tools/kai-lsp/main.kai advertises definition, documentSymbol, completion and signatureHelp providers, not hover only. The one true fact (capabilities are negotiated in initialize) is generic LSP behaviour. No script or test reads the header.
- **Second judge** (remove, net 2, risk low): kai-lsp also serves definition, completion and more. Keep one line: capabilities are negotiated through `initialize`.
