"""Compare the CLI's class report against four independently decoded fixtures.

Run with Python 3 and a checkout of rojo-rbx/rbx-test-files at
59479fdb7ab62996ab5510060329346f6ccee61f. Arguments following the executable
are passed to the CLI before the file name.
"""
from hashlib import sha256
import json
from pathlib import Path
import subprocess
import sys

# These canonical report digests were generated with Python's struct and the
# system LZ4_decompress_safe implementation, separate from the Blood decoder.
EXPECTED = {
    "models/default-inserted-folder/binary.rbxm": "f972d4e970a04edd73fccefbe40d7a27137e549f6d1bc0422333470d11d0c2d0",
    "models/three-nested-folders/binary.rbxm": "e2caf3df1c60293eaf443f7f8f05d849079f3cc46eb9843b91a4c3c5b583eeca",
    "places/baseplate-413/binary.rbxl": "84b90b8bcf54e29bd5cfcd9c206aaf1c50534190bf4fe39d6e3e195da6f01a99",
    "places/baseplate-566/binary.rbxl": "0bec15803781397e1fa1a57b6cc8b63221f2ee56f61427817975b3983cf2f086",
}


def main():
    if len(sys.argv) < 3:
        raise SystemExit("usage: check_classes.py FIXTURES EXECUTABLE [OPTIONS ...]")
    fixtures = Path(sys.argv[1])
    for name, digest in EXPECTED.items():
        raw = subprocess.check_output([*sys.argv[2:], fixtures / name], timeout=15)
        result = json.loads(raw)
        canonical = json.dumps(result, sort_keys=True, separators=(",", ":")).encode()
        if sha256(canonical).hexdigest() != digest:
            raise SystemExit(f"{name}: class summary differs from the reference")
        print(f"{name}: {result['classes']} types and {result['instances']} instances matched")


if __name__ == "__main__":
    main()
