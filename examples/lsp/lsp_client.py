"""What the `kai lsp` drivers share: the server process and its JSON-RPC framing."""
import json, os, subprocess, sys

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
KAILSP_BIN = os.path.join(ROOT, "tools", "kai-lsp", "kai-lsp")
KAIC2 = os.path.join(ROOT, "stage2", "kaic2")


def fixture(name):
    """The text of a source file beside the drivers."""
    with open(os.path.join(ROOT, "examples", "lsp", name)) as f:
        return f.read()


class Server:
    def __init__(self, argv=None, env=None):
        if argv is None:
            argv, env = [KAILSP_BIN], dict(os.environ, KAILSP_KAIC2=KAIC2)
            if not os.path.exists(KAILSP_BIN):
                sys.stderr.write(f"kai-lsp binary not found at {KAILSP_BIN}; build with 'make' first\n")
                sys.exit(2)
        self.proc = subprocess.Popen(argv, stdin=subprocess.PIPE, stdout=subprocess.PIPE,
                                     stderr=subprocess.PIPE, env=env)

    def send(self, msg):
        body = json.dumps(msg).encode("utf-8")
        self.proc.stdin.write(f"Content-Length: {len(body)}\r\n\r\n".encode() + body)
        self.proc.stdin.flush()

    def recv(self):
        head = b""
        while b"\r\n\r\n" not in head:
            b = self.proc.stdout.read(1)
            if not b:
                return None
            head += b
        n = int(head.decode().split("\r\n")[0].split(":", 1)[1].strip())
        return json.loads(self.proc.stdout.read(n))
