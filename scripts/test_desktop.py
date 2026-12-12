"""End-to-end test of the desktop build over real sockets.

Starts the program, fakes an Art-Net node on 127.0.0.2:6454 and drives
the web API like the browser does. Standard Python only:

  python scripts/test_desktop.py .pio/build/windows/auto-artnet.exe
  python scripts/test_desktop.py wine auto-artnet.exe   (Linux + Wine)
"""

import json
import os
import socket
import subprocess
import sys
import tempfile
import threading
import time
import urllib.request

COMMAND = sys.argv[1:]
if not COMMAND:
    raise SystemExit("Usage: test_desktop.py [launcher] <executable>")

HTTP_PORT = int(os.environ.get("TEST_HTTP_PORT", "18731"))
NODE_IP = "127.0.0.2"
BASE = f"http://127.0.0.1:{HTTP_PORT}"


def poll_reply():
    packet = bytearray(239)
    packet[:8] = b"Art-Net\0"
    packet[8:10] = b"\x00\x21"
    packet[10:14] = socket.inet_aton(NODE_IP)
    packet[14:16] = (6454).to_bytes(2, "little")
    packet[26:33] = b"AIR2DMX"
    packet[44:58] = b"mock test node"
    packet[173] = 1
    packet[174] = 0x80
    return bytes(packet)


class MockNode(threading.Thread):
    """Answers ArtPoll and records ArtDmx like an AIR2DMX would."""

    def __init__(self):
        super().__init__(daemon=True)
        self.frames = []
        self.polls = 0
        self.sock = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
        self.sock.bind((NODE_IP, 6454))
        self.sock.settimeout(0.1)
        self.running = True

    def run(self):
        while self.running:
            try:
                data, sender = self.sock.recvfrom(1024)
            except socket.timeout:
                continue
            opcode = data[8] | data[9] << 8 if len(data) > 10 else 0
            if opcode == 0x2000:
                self.polls += 1
                self.sock.sendto(poll_reply(), sender)
            elif opcode == 0x5000:
                self.frames.append(data)


def http(method, path, body=None):
    data = None if body is None else json.dumps(body).encode()
    request = urllib.request.Request(BASE + path, data=data, method=method)
    request.add_header("Content-Type", "application/json")
    try:
        with urllib.request.urlopen(request, timeout=5) as response:
            return response.status, response.read()
    except urllib.error.HTTPError as error:
        return error.code, error.read()


def wait_for(condition, what, timeout=8.0):
    deadline = time.time() + timeout
    while time.time() < deadline:
        if condition():
            return
        time.sleep(0.1)
    raise AssertionError("timed out waiting for " + what)


def main():
    node = MockNode()
    node.start()
    config = os.path.join(tempfile.mkdtemp(), "auto-artnet.json")
    program = subprocess.Popen(
        COMMAND + ["--http-port", str(HTTP_PORT), "--bind", "127.0.0.1",
                   "--broadcast", NODE_IP, "--config", config],
        stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True)
    try:
        wait_for(lambda: _reachable(), "web UI")
        status, page = http("GET", "/")
        assert status == 200 and b"<title>auto-artnet" in page

        status, _ = http("PUT", "/api/config",
                         {"node": {"ip": NODE_IP, "universe": 0}})
        assert status == 200, status
        assert os.path.exists(config), "settings file not written"
        assert http("PUT", "/api/config",
                    {"node": {"ip": "bad"}})[0] == 400

        wait_for(lambda: node.polls > 0, "ArtPoll")
        http("POST", "/api/discover")

        def online():
            state = json.loads(http("GET", "/api/state")[1])
            return state["link"]["state"] == "online"
        wait_for(online, "node to show as online")
        state = json.loads(http("GET", "/api/state")[1])
        assert state["link"]["node"]["shortName"] == "AIR2DMX", state

        color = {"r": 11, "g": 22, "b": 33, "a": 44, "w": 55, "uv": 66}
        assert http("POST", "/api/color", color)[0] == 200
        # SePar Hex 6ch order on the wire: R G B W A UV.
        expected = bytes([11, 22, 33, 55, 44, 66])
        wait_for(lambda: node.frames and
                 node.frames[-1][18:24] == expected, "ArtDmx color")

        fade = {"name": "e2e", "from": {"r": 0}, "to": {"r": 250},
                "seconds": 2}
        assert http("POST", "/api/fade", fade)[0] == 200
        wait_for(lambda: node.frames[-1][18] == 250, "fade to finish")
        print("desktop end-to-end test passed "
              f"({len(node.frames)} ArtDmx frames, {node.polls} polls)")
    finally:
        program.terminate()
        try:
            output = program.communicate(timeout=5)[0]
        except subprocess.TimeoutExpired:
            program.kill()
            output = program.communicate()[0]
        node.running = False
        if sys.exc_info()[0]:
            print(output)


def _reachable():
    try:
        return http("GET", "/api/state")[0] == 200
    except OSError:
        return False


if __name__ == "__main__":
    main()
