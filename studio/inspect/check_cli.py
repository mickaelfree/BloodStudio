"""Check the real Blood executable, with optional upstream fixtures.

Usage: python3 check_cli.py /path/to/bloodstudio [/path/to/rbx-test-files]
The optional checkout must be at 59479fdb7ab62996ab5510060329346f6ccee61f.
No network access or third-party Python packages needed.
"""
from hashlib import sha256
import json
from pathlib import Path
import struct
import subprocess
import sys
import tempfile


def run(cli, *args, status=0):
    proc = subprocess.run(
        [cli, "--inspect", *args], stdout=subprocess.PIPE, stderr=subprocess.PIPE, timeout=15
    )
    if proc.returncode != status or (status and proc.stdout):
        raise AssertionError((args, proc.returncode, proc.stderr[:250]))
    return proc.stdout


def reference(data):
    """Independently walk the framing using Python struct, without decoding payloads."""
    magic, version, classes, instances, reserved = struct.unpack_from("<14sHIIQ", data)
    assert magic == b"<roblox!\x89\xff\r\n\x1a\n" and version == 0 and reserved == 0
    at = 32
    chunks = []
    while True:
        tag, compressed, length, reserved = struct.unpack_from("<4sIII", data, at)
        stored = compressed or length
        start = at + 16
        end = start + stored
        assert end <= len(data) and reserved == 0
        codec = "none"
        if compressed:
            codec = "zstd" if data[start:min(start+4, end)] == b"\x28\xb5\x2f\xfd" else "lz4"
        name = "END" if tag == b"END\0" else tag.decode("ascii")
        chunks.append(dict(offset=at, name=name, tag_le=int.from_bytes(tag, "little"),
                           compression_hint=codec, stored_bytes=stored, uncompressed_bytes=length))
        at = end
        if tag == b"END\0":
            break
    return dict(version=version, classes=classes, instances=instances,
                chunks=chunks, trailing_bytes=len(data) - at)


def local_cases(cli):
    run(cli, status=2)
    with tempfile.TemporaryDirectory() as tmp:
        path = Path(tmp) / "test model.rbxm"
        run(cli, path, status=1)
        header = struct.pack("<14sHIIQ", b"<roblox!\x89\xff\r\n\x1a\n", 0, 0, 0, 0)
        end = struct.pack("<4sIII9s", b"END\0", 0, 9, 0, b"</roblox>")
        path.write_bytes(header + end)
        assert json.loads(run(cli, path)) == reference(path.read_bytes())
        for data in (b"<roblox></roblox>", header + end[:-1], header + b"META" + bytes(12),
                     header + (b"META" + bytes(12)) * 65536 + end):
            path.write_bytes(data)
            run(cli, path, status=1)
        with path.open("wb") as file:
            file.truncate(256 * 1024 * 1024 + 1)
        run(cli, path, status=1)
        print("CLI usage, file errors, malformed inputs and both size limits passed")


FIXTURES = {
    "models/default-inserted-folder/binary.rbxm": "b534d38f53fa8a7e6395cab1adf5d401a1b4217b0ce878c82309be2712a1ed6b",
    "models/three-nested-folders/binary.rbxm": "c4d4b7a0a3cf58750fbf8c3dc5d129223c591696e1478392b6c0c20ca9d7cebb",
    "places/baseplate-413/binary.rbxl": "fd5ca2bf40c08765a3a2129000385f175d7223d4aa7adccf97b5924ab2f6959a",
    "places/baseplate-566/binary.rbxl": "fdaf482b77838c46bcc8e787e80392e3d0a840ec99de19344decd99f7d0146dd",
}


if __name__ == "__main__":
    if not __debug__:
        raise SystemExit("Run checks without Python optimization flags")
    if len(sys.argv) not in (2, 3):
        raise SystemExit(__doc__)
    executable = Path(sys.argv[1]).resolve()
    local_cases(executable)
    if len(sys.argv) == 3:
        for relative, digest in FIXTURES.items():
            source = Path(sys.argv[2]) / relative
            data = source.read_bytes()
            assert sha256(data).hexdigest() == digest, relative
            expected = reference(data)
            assert json.loads(run(executable, source)) == expected, relative
            print(f"{relative}: {len(expected['chunks'])} chunks matched")
