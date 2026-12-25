#!/usr/bin/env python3
"""What a client and a compiler may legally send, and what they may fail to.

JSON escapes decode to the text they name; a message holding a brace reaches
the editor whole; a string request id comes back as it was sent; a compiler
that fails clears no marker; two servers never share a file.
"""
import json, os, subprocess, sys, tempfile

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
KAILSP_BIN = os.path.join(ROOT, "tools", "kai-lsp", "kai-lsp")
KAIC2 = os.path.join(ROOT, "stage2", "kaic2")

if not os.path.exists(KAILSP_BIN):
    sys.stderr.write(f"kai-lsp binary not found at {KAILSP_BIN}\n")
    sys.exit(2)


class Server:
    def __init__(self, kaic2=KAIC2):
        env = dict(os.environ, KAILSP_KAIC2=kaic2)
        self.proc = subprocess.Popen([KAILSP_BIN], stdin=subprocess.PIPE,
                                     stdout=subprocess.PIPE, env=env)
        self.send({"jsonrpc": "2.0", "id": 1, "method": "initialize", "params": {}})
        assert self.recv()["id"] == 1

    def send(self, msg):
        self.send_raw(json.dumps(msg))

    def send_raw(self, body):
        body = body.encode()
        self.proc.stdin.write(f"Content-Length: {len(body)}\r\n\r\n".encode() + body)
        self.proc.stdin.flush()

    def recv(self):
        head = b""
        while b"\r\n\r\n" not in head:
            b = self.proc.stdout.read(1)
            assert b, "the server closed its output"
            head += b
        n = int(head.decode().split("\r\n")[0].split(":", 1)[1].strip())
        return json.loads(self.proc.stdout.read(n))

    def open(self, text, uri="file:///tmp/edges.kai"):
        """didOpen with every character JSON lets a client escape written as \\uXXXX."""
        doc = json.dumps(text, ensure_ascii=True).replace("<", "\\u003c")
        self.send_raw('{"jsonrpc":"2.0","method":"textDocument/didOpen","params":{"textDocument":'
                      f'{{"uri":"{uri}","languageId":"kaikai","version":1,"text":{doc}}}}}}}')
        return self.recv()

    def close(self):
        self.send({"jsonrpc": "2.0", "method": "exit"})
        self.proc.stdin.close()
        assert self.proc.wait(timeout=5) == 0


def markers(msg):
    assert msg["method"] == "textDocument/publishDiagnostics", msg
    return msg["params"]["diagnostics"]


s = Server()

# `<` and text past ASCII, a pair of surrogates included.
clean = ('fn lt(a: Int) : Bool = a < 3\n\n'
         'fn main() : Unit / Stdout = Stdout.print("é 😀 #{lt(1)}")\n')
assert markers(s.open(clean)) == []
seen = markers(s.open('fn main() : Unit / Stdout = Stdout.print("é😀" + nope)\n'))
assert any("nope" in d["message"] for d in seen), seen

# A message whose text holds a brace.
seen = markers(s.open("type R = { a: Int\nfn main() = 1\n"))
assert [d["message"] for d in seen] == ["expected `,` or `}` in record type"], seen

# Request ids: a string, one that needs escaping, and none at all.
for rid in ["abc", 'q"}\\', 7]:
    s.send({"jsonrpc": "2.0", "id": rid, "method": "kaikai/unknown", "params": {"id": 99}})
    assert s.recv() == {"jsonrpc": "2.0", "id": rid, "result": None}
s.send_raw('{"jsonrpc":"2.0","params":{"id":5},"method":"shutdown","id":"end"}')
assert s.recv()["id"] == "end"
s.close()

# A compiler that is missing, crashes, or stops in the middle of its report.
with tempfile.TemporaryDirectory() as tmp:
    def tool(name, body):
        path = os.path.join(tmp, name)
        with open(path, "w") as f:
            f.write("#!/bin/sh\n" + body)
        os.chmod(path, 0o755)
        return path

    for bad in [os.path.join(tmp, "missing"), tool("crash", "kill -SEGV $$\n"),
                tool("cut", "printf '{\"status\": 0, \"diagnostics\": ['\n")]:
        s = Server(bad)
        reply = s.open(clean)
        assert reply["method"] == "window/showMessage", reply
        assert reply["params"]["type"] == 1 and bad in reply["params"]["message"], reply
        s.close()

    # The files two servers hand their compiler.
    log = os.path.join(tmp, "argv")
    spy = tool("spy", f'echo "$2" >> "{log}"\nexec "{KAIC2}" "$@"\n')
    pair = [Server(spy), Server(spy)]
    for s in pair:
        assert markers(s.open(clean)) == []
    with open(log) as f:
        paths = f.read().split()
    assert paths[0] != paths[-1], paths
    for s in pair:
        s.close()
    assert not any(os.path.exists(os.path.dirname(p)) for p in paths), paths

print("protocol_edges: OK")
