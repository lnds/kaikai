#!/usr/bin/env python3
"""Smoke test for goto-definition (issue #447 v2).

Drives the language server through initialize + didOpen + definition
and asserts the response points at the function's `fn` line.
"""
from lsp_client import Server, fixture

src = fixture("hover_basic.kai")

server = Server()
proc, send, recv = server.proc, server.send, server.recv

send({"jsonrpc":"2.0","id":1,"method":"initialize","params":{}})
init = recv()
assert init["result"]["capabilities"]["definitionProvider"] is True, init

send({"jsonrpc":"2.0","method":"initialized","params":{}})
URI = "file:///tmp/goto_def.kai"
send({"jsonrpc":"2.0","method":"textDocument/didOpen",
      "params":{"textDocument":{"uri":URI,"languageId":"kaikai","version":1,"text":src}}})
recv()  # publishDiagnostics

# `add` call at source line 4 col 11 (1-indexed): "  let z = add(3, 4)"
# 0-indexed LSP position: line=3, character=10
send({"jsonrpc":"2.0","id":2,"method":"textDocument/definition",
      "params":{"textDocument":{"uri":URI}, "position":{"line":3,"character":10}}})
r = recv()
result = r["result"]
assert isinstance(result, list) and len(result) == 1, r
loc = result[0]
assert loc["uri"] == URI, loc
# `add` is defined at source line 1 col 1 (1-indexed) -> 0:0 in LSP.
assert loc["range"]["start"]["line"] == 0, loc
assert loc["range"]["start"]["character"] == 0, loc

send({"jsonrpc":"2.0","id":3,"method":"shutdown","params":None})
recv()
send({"jsonrpc":"2.0","method":"exit"})
proc.stdin.close()
proc.wait(timeout=5)

print("goto_def: OK")
print(f"  add call @ 3:10 -> {loc['uri']} line {loc['range']['start']['line']}")
