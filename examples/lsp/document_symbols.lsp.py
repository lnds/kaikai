#!/usr/bin/env python3
"""Smoke test for textDocument/documentSymbol (issue #447 v2)."""
from lsp_client import Server

server = Server()
proc, send, recv = server.proc, server.send, server.recv

src = """fn add(x: Int, y: Int) : Int = x + y

fn double(n: Int) : Int = n * 2

protocol Shape {
  area(self: Self) : Int
}

fn main() {
  let z = add(double(3), 4)
  z
}
"""

send({"jsonrpc":"2.0","id":1,"method":"initialize","params":{}})
init = recv()
assert init["result"]["capabilities"]["documentSymbolProvider"] is True, init

send({"jsonrpc":"2.0","method":"initialized","params":{}})
URI = "file:///tmp/symbols.kai"
send({"jsonrpc":"2.0","method":"textDocument/didOpen",
      "params":{"textDocument":{"uri":URI,"languageId":"kaikai","version":1,"text":src}}})
recv()  # publishDiagnostics

send({"jsonrpc":"2.0","id":2,"method":"textDocument/documentSymbol",
      "params":{"textDocument":{"uri":URI}}})
r = recv()
syms = r["result"]
names = [s["name"] for s in syms]
assert "add" in names, names
assert "double" in names, names
assert "main" in names, names
assert "__proto_area" not in names, names
shape = next(s for s in syms if s["name"] == "Shape")
assert shape["kind"] == 11, shape
assert [(c["name"], c["kind"]) for c in shape["children"]] == [("area", 6)], shape
assert all(s["kind"] == 12 for s in syms if s["name"] != "Shape"), syms

send({"jsonrpc":"2.0","id":3,"method":"shutdown","params":None})
recv()
send({"jsonrpc":"2.0","method":"exit"})
proc.stdin.close()
proc.wait(timeout=5)

print("document_symbols: OK")
print(f"  symbols: {names}")
