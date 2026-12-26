#!/usr/bin/env python3
"""Smoke test for textDocument/completion ."""
import json

from lsp_client import Server

server = Server()
proc, send, recv = server.proc, server.send, server.recv

src = "fn greet(name: String) : Unit / Stdout = print(string_concat(\"hi \", name))\n"
src += "fn twice[e](f: () -> Unit / e) : Unit / e = { f(); f() }\n"
src += "\n"

send({"jsonrpc":"2.0","id":1,"method":"initialize","params":{}})
init = recv()
caps = init["result"]["capabilities"]
assert "completionProvider" in caps, caps

send({"jsonrpc":"2.0","method":"initialized","params":{}})
URI = "file:///tmp/completion.kai"
send({"jsonrpc":"2.0","method":"textDocument/didOpen",
      "params":{"textDocument":{"uri":URI,"languageId":"kaikai","version":1,"text":src}}})
recv()  # publishDiagnostics

send({"jsonrpc":"2.0","id":2,"method":"textDocument/completion",
      "params":{"textDocument":{"uri":URI},"position":{"line":2,"character":0}}})
r = recv()
items = r["result"]
full = len(json.dumps(items))
labels = {it["label"] for it in items}

# User-defined fn shows up
assert "greet" in labels, "greet missing"
# Prelude builtins
for needed in ("print", "string_concat", "int_to_string", "read_line"):
    assert needed in labels, f"prelude `{needed}` missing"
# Stdlib core fn
assert "map" in labels, "stdlib `map` missing"

# Detail strings must include the function arrow.
greet = next(it for it in items if it["label"] == "greet")
assert greet["detail"] == "(name: String) -> Unit / Stdout", greet
# A function-typed parameter keeps its own effect row.
twice = next(it for it in items if it["label"] == "twice")
assert twice["detail"] == "(f: () -> Unit / e) -> Unit / e", twice

# The typed prefix narrows the list, ignoring case.
typed = src + "# TWI"
send({"jsonrpc":"2.0","method":"textDocument/didChange",
      "params":{"textDocument":{"uri":URI,"version":2},"contentChanges":[{"text":typed}]}})
recv()
send({"jsonrpc":"2.0","id":4,"method":"textDocument/completion",
      "params":{"textDocument":{"uri":URI},"position":{"line":2,"character":5}}})
narrow = recv()["result"]
assert [it["label"] for it in narrow] == ["twice"], [it["label"] for it in narrow]
narrow_bytes = len(json.dumps(narrow))

send({"jsonrpc":"2.0","id":3,"method":"shutdown","params":None}); recv()
send({"jsonrpc":"2.0","method":"exit"})
proc.stdin.close(); proc.wait(timeout=5)

print("completion: OK")
print(f"  total candidates: {len(items)}")
print(f"  bytes: {full} unfiltered, {narrow_bytes} with prefix")
print(f"  greet detail: {greet['detail']}")
