"""Start the given server, and make sure it can handle all kinds of requests: python
tests.py <path to vns_server>"""

import json
import socket
import subprocess
import sys
import time
import urllib.error
import urllib.request
from concurrent.futures import ThreadPoolExecutor

SCRIPT = "[id]1\n[language]English\nAlice:\n- Hi"

with socket.socket() as s:
    s.bind(("127.0.0.1", 0))
    PORT: int = s.getsockname()[1]


# send a request and return the status, the reason of the error (if there is one) and
# the content
def send(path: str, body: str | None = None) -> tuple[int, str, str]:
    request = urllib.request.Request(
        f"http://127.0.0.1:{PORT}{path}",
        None if body is None else body.encode("utf-8"),
    )
    try:
        with urllib.request.urlopen(request, timeout=10) as response:
            return response.status, "", response.read().decode("utf-8")
    except urllib.error.HTTPError as e:
        return e.code, e.headers.get("EXCEPTION_WHAT", ""), e.read().decode("utf-8")


def compile_script(script: str) -> tuple[int, str, str]:
    return send("/post/compile", json.dumps({"data": script}))


def test_server() -> None:
    assert json.loads(send("/get/version")[2])["version"] >= 3
    schema = json.loads(send("/get/schema")[2])
    assert "head" in schema["properties"]["dialogues"]["required"]

    # the result should be valid
    status, _, compiled = compile_script(SCRIPT)
    assert status == 200
    assert json.loads(compiled)["dialogues"]["head"]["contents"] == ["Hi"]
    assert json.loads(send("/post/validate", compiled)[2]) == {"result": True}
    assert json.loads(send("/post/validate", "{}")[2]) == {"result": False}

    # broken scripts should be reported
    for line, reason in {
        "[jump]nowhere": "There is no dialogue with label",
        "[section]old": "The [section] tag is removed",
        # these used to read out of bounds, and the first two would even take down
        # the entire server
        "[bgi": "Missing ']'",
        "[": "Missing ']'",
        "= 1": "Missing variable name",
    }.items():
        status, error, _ = compile_script(SCRIPT + "\n" + line)
        assert status == 500 and "Line 5" in error and reason in error, (
            line,
            status,
            error,
        )

    # same for anything that is not even a script
    for body in ("", "{", '{"data": 1}', '{"data": ""}'):
        assert send("/post/compile", body)[0] == 500, body

    # namings should only affect the request that they are from, even if it failed
    script = SCRIPT.replace("Alice:", "[show]a.png\nAlice:")
    namings = {"alice": ["a.png"]}

    def get_images(with_namings: bool) -> list[str]:
        body = {"data": script, "namings": namings} if with_namings else {
            "data": script,
        }
        status, error, content = send("/post/compile", json.dumps(body))
        assert status == 200, error
        return json.loads(content)["dialogues"]["head"]["character_images"]

    assert get_images(True) == ["a.png"]
    assert get_images(False) == ["a.png&silent"]
    assert send(
        "/post/compile",
        json.dumps({"data": script + "\n[jump]nowhere", "namings": namings}),
    )[0] == 500
    assert get_images(False) == ["a.png&silent"]
    # same for requests at the same time, which used to take down the entire server
    with ThreadPoolExecutor(8) as executor:
        for i, images in enumerate(
                executor.map(get_images, [i % 2 == 0 for i in range(1000)]),
        ):
            assert images == (["a.png"] if i % 2 == 0 else ["a.png&silent"])

    # the server should still be working after all of them
    assert compile_script(SCRIPT)[0] == 200


if __name__ == "__main__":
    server = subprocess.Popen([sys.argv[1], "-a", "127.0.0.1", "-p", str(PORT)])
    try:
        # wait for the server to start
        for _ in range(100):
            try:
                send("/get/version")
                break
            except OSError:
                time.sleep(0.1)
        test_server()
        assert server.poll() is None, "The server is no longer running"
        print("> Done")
    finally:
        server.kill()
