"""http and ws modules, built by both compilers and run against local servers."""
import base64
import hashlib
import shutil
import socket
import struct
import subprocess
import sys
import threading
import time
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer

import pytest

from conftest import ROOT

pytestmark = pytest.mark.skipif(shutil.which("curl-config") is None, reason="needs libcurl development files")


class HttpHandler(BaseHTTPRequestHandler):
    def log_message(self, *args):
        pass

    def reply(self, status, body, headers=()):
        self.send_response(status)
        for name, value in headers:
            self.send_header(name, value)
        self.send_header("Content-Length", str(len(body)))
        self.end_headers()
        self.wfile.write(body)

    def do_GET(self):
        if self.path == "/hello":
            self.reply(200, b"hello")
        elif self.path == "/big":
            self.reply(200, b"x" * 300_000)
        elif self.path == "/redirect":
            self.reply(302, b"", [("Location", "/hello")])
        elif self.path == "/to-file":
            self.reply(302, b"", [("Location", "file:///etc/hosts")])
        elif self.path == "/token":
            self.reply(200, (self.headers.get("X-Token") or "none").encode())
        elif self.path == "/slow":
            time.sleep(2)
            self.reply(200, b"late")
        else:
            self.reply(404, b"missing")

    def do_POST(self):
        body = self.rfile.read(int(self.headers["Content-Length"]))
        self.reply(201, self.headers.get("Content-Type", "").encode() + b"|" + body)


def ws_frame(opcode, payload, fin=True):
    head = bytes([(0x80 if fin else 0) | opcode])
    if len(payload) < 126:
        head += bytes([len(payload)])
    elif len(payload) < 65536:
        head += bytes([126]) + struct.pack(">H", len(payload))
    else:
        head += bytes([127]) + struct.pack(">Q", len(payload))
    return head + payload


def ws_read(f):
    first, second = f.read(2)
    n = second & 0x7F
    if n == 126:
        n = struct.unpack(">H", f.read(2))[0]
    elif n == 127:
        n = struct.unpack(">Q", f.read(8))[0]
    assert second & 0x80, "client frames must be masked"
    mask = f.read(4)
    data = f.read(n)
    key = (mask * (n // 4 + 1))[:n]
    return first & 0x0F, (int.from_bytes(data, "big") ^ int.from_bytes(key, "big")).to_bytes(n, "big")


class WsServer:
    """Minimal RFC 6455 server: echoes text, with commands for the odd cases."""

    def __init__(self):
        self.sock = socket.create_server(("127.0.0.1", 0))
        self.url = f"ws://127.0.0.1:{self.sock.getsockname()[1]}/"
        self.received = []
        threading.Thread(target=self.accept, daemon=True).start()

    def accept(self):
        while True:
            try:
                conn, _ = self.sock.accept()
            except OSError:
                return
            threading.Thread(target=self.serve, args=(conn,), daemon=True).start()

    def serve(self, conn):
        with conn, conn.makefile("rb") as f:
            headers = {}
            f.readline()
            while (line := f.readline().strip()):
                name, _, value = line.decode().partition(":")
                headers[name.lower()] = value.strip()
            accept = base64.b64encode(
                hashlib.sha1((headers["sec-websocket-key"] + "258EAFA5-E914-47DA-95CA-C5AB0DC85B11").encode()).digest()
            ).decode()
            conn.sendall(
                "HTTP/1.1 101 Switching Protocols\r\nUpgrade: websocket\r\nConnection: Upgrade\r\n"
                f"Sec-WebSocket-Accept: {accept}\r\n\r\n".encode()
            )
            while True:
                try:
                    opcode, data = ws_read(f)
                except (ValueError, OSError):
                    return
                self.received.append((opcode, data))
                if opcode == 8:
                    return
                if opcode != 1:
                    continue
                if data == b"fragments":
                    conn.sendall(ws_frame(1, b"one ", fin=False) + ws_frame(9, b"ping"))
                    conn.sendall(ws_frame(0, b"two ", fin=False) + ws_frame(0, b"three"))
                elif data == b"half":
                    conn.sendall(ws_frame(1, b"first ", fin=False))
                    time.sleep(0.6)
                    conn.sendall(ws_frame(0, b"second"))
                elif data == b"token":
                    conn.sendall(ws_frame(1, headers.get("x-token", "none").encode()))
                elif data == b"binary":
                    conn.sendall(ws_frame(2, b"\x00\x01"))
                elif data == b"bye":
                    conn.sendall(ws_frame(8, struct.pack(">H", 1000)))
                    return
                else:
                    conn.sendall(ws_frame(1, data))


@pytest.fixture(scope="module")
def http_url():
    server = ThreadingHTTPServer(("127.0.0.1", 0), HttpHandler)
    threading.Thread(target=server.serve_forever, daemon=True).start()
    yield f"http://127.0.0.1:{server.server_port}"
    server.shutdown()


@pytest.fixture
def ws_server():
    server = WsServer()
    yield server
    server.sock.close()


@pytest.fixture(params=["python", "self-hosted"])
def run(request, seed, tmp_path):
    def _run(code):
        if request.param == "python":
            source, binary = tmp_path / "t.stkt", tmp_path / "t"
            source.write_text(code)
            built = subprocess.run(
                [sys.executable, str(ROOT / "src/stkt.py"), str(source), "-o", str(binary)],
                cwd=tmp_path, capture_output=True, text=True,
            )
            assert built.returncode == 0, built.stdout + built.stderr
        else:
            (seed.work / "net.stkt").write_text(code)
            binary = seed("net.stkt")
        done = subprocess.run([str(binary)], capture_output=True, text=True, timeout=30)
        assert done.returncode == 0, (done.returncode, done.stdout, done.stderr)
        return done.stdout.splitlines()

    return _run


def test_get(run, http_url):
    assert run(f'''
incl "http" as http
let res: i32 = http.get("{http_url}/hello")
let body: str = http.body(res)
onscreen http.status(res)
onscreen http.body(res)
http.close(res)
onscreen "after close: {{body}}"
let missing: i32 = http.get("{http_url}/nope")
onscreen http.status(missing)
let moved: i32 = http.get("{http_url}/redirect")
let text: str = http.body(moved)
onscreen text
let big: i32 = http.get("{http_url}/big")
let big_text: str = http.body(big)
onscreen len(big_text)
''') == ["200", "hello", "after close: hello", "404", "hello", "300000"]


def test_post(run, http_url):
    assert run(f'''
incl "http" as h
let res: i32 = h.post("{http_url}/items", "a=1&b=2", "text/x-demo")
onscreen h.status(res)
let body: str = h.body(res)
onscreen body
let empty: i32 = h.post("{http_url}/items", "", "text/plain")
let empty_body: str = h.body(empty)
onscreen empty_body
''') == ["201", "text/x-demo|a=1&b=2", "text/plain|"]


def test_headers(run, http_url):
    assert run(f'''
incl "http"
let ok: bool = http.set_header("X-Token", "abc")
let a: str = http.body(http.get("{http_url}/token"))
onscreen a
let bad: bool = http.set_header("X-Evil", "1\\r\\nX-Token: stolen")
onscreen bad
http.clear_headers()
let b: str = http.body(http.get("{http_url}/token"))
onscreen b
''') == ["abc", "false", "none"]


def test_http_failures(run, http_url):
    out = run(f'''
incl "http" as http
let refused: i32 = http.get("http://127.0.0.1:1/").or(-1)
onscreen refused
let why: str = http.error()
onscreen why
let body: str = http.body(http.get("http://127.0.0.1:1/")).or("fallback")
onscreen body
let file: i32 = http.get("file:///etc/hosts").or(-1)
onscreen file
let sneaky: i32 = http.get("{http_url}/to-file").or(-1)
onscreen sneaky
http.set_timeout(300)
let slow: i32 = http.get("{http_url}/slow").or(-1)
onscreen slow
http.set_timeout(5000)
let fine: i32 = http.get("{http_url}/hello").or(-1)
onscreen http.status(fine)
let no_error: str = http.error()
onscreen "[{{no_error}}]"
''')
    assert out[0] == "-1" and out[1] != ""
    assert out[2:] == ["fallback", "-1", "-1", "-1", "200", "[]"]


def test_ws_messages(run, ws_server):
    assert run(f'''
incl "ws" as ws
let sock: i32 = ws.connect("{ws_server.url}")
let sent: bool = ws.send(sock, "hello")
let a: str = ws.recv(sock, 5000)
onscreen a
sent = ws.send(sock, "fragments")
let b: str = ws.recv(sock, 5000)
onscreen b
sent = ws.send(sock, "")
let c: str = ws.recv(sock, 5000)
onscreen "[{{c}}]"
let err: str = ws.error()
onscreen "[{{err}}]"
ws.close(sock)
onscreen ws.is_open(sock)
''') == ["hello", "one two three", "[]", "[]", "false"]
    deadline = time.time() + 5
    while time.time() < deadline and not any(op == 8 for op, _ in ws_server.received):
        time.sleep(0.02)
    assert (10, b"ping") in ws_server.received, "ping was not answered"
    assert (8, b"\x03\xe8") in ws_server.received, "no close frame"


def test_ws_large_message(run, ws_server):
    assert run(f'''
incl "ws" as ws
let text: str = "0123456789abcdef"
let i: i32 = 0
while i < 17 {{
    text = text + text
    i = i + 1
}}
let sock: i32 = ws.connect("{ws_server.url}")
let sent: bool = ws.send(sock, text)
let back: str = ws.recv(sock, 10000)
onscreen len(back)
onscreen back == text
sent = ws.send(sock, "still fine")
let after: str = ws.recv(sock, 5000)
onscreen after
''')[0::2] == ["2097152", "still fine"]


def test_ws_timeout_and_close(run, ws_server):
    assert run(f'''
incl "ws" as ws
let sock: i32 = ws.connect("{ws_server.url}")
let none: str = ws.recv(sock, 100).or("timeout")
onscreen none
onscreen ws.is_open(sock)
let sent: bool = ws.send(sock, "half")
let early: str = ws.recv(sock, 200).or("timeout")
onscreen early
let whole: str = ws.recv(sock, 5000)
onscreen whole
sent = ws.send(sock, "bye")
let gone: str = ws.recv(sock, 5000).or("closed")
onscreen gone
onscreen ws.is_open(sock)
let late: bool = ws.send(sock, "x").or(false)
onscreen late
''') == ["timeout", "true", "timeout", "first second", "closed", "false", "false"]


def test_ws_failures(run, ws_server):
    out = run(f'''
incl "ws" as ws
let bad: i32 = ws.connect("ws://127.0.0.1:1/").or(-1)
onscreen bad
let wrong: i32 = ws.connect("http://127.0.0.1:1/").or(-1)
onscreen wrong
let sock: i32 = ws.connect("{ws_server.url}")
let sent: bool = ws.send(sock, "binary")
let b: str = ws.recv(sock, 5000).or("refused")
onscreen b
let err: str = ws.error()
onscreen err
''')
    assert out == ["-1", "-1", "refused", "binary WebSocket messages are not supported"]


def test_http_and_ws_together(run, http_url, ws_server):
    """Both modules export close() and error(); headers apply to the handshake too."""
    assert run(f'''
incl "http"
incl "ws"
let ok: bool = http.set_header("X-Token", "abc")
let res: i32 = http.get("{http_url}/token")
let sock: i32 = ws.connect("{ws_server.url}")
ok = ws.send(sock, "token")
let body: str = http.body(res)
let msg: str = ws.recv(sock, 5000)
onscreen "{{body}} {{msg}}"
http.close(res)
ws.close(sock)
''') == ["abc abc"]


def test_programs_without_net_do_not_need_libcurl(seed):
    seed("examples/hello.stkt")
    assert "curl" not in (seed.work / "compiler/generated_output.c").read_text()
    assert "#include <curl" not in (ROOT / "bootstrap/stkt.c").read_text()
