#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Replay only the known synthetic GTK naval fixture in a disposable Rustudio."""
import argparse
import hashlib
import json
import os
from pathlib import Path
import subprocess
import tempfile

# Full document from --fusion-test. Pin before executing any place code.
EXPECTED = "b10c072e7b06f5927331ca9d82775c2f936fa62ca043ce89bd841ee6ad2ea0d6"
PROOF = """local seen = false
for _, entry in ipairs(game:GetService("LogService"):GetLogHistory()) do
    if entry.message == "175" or entry.Message == "175" then seen = true end
end
local count = 0
for _, child in ipairs(workspace:GetChildren()) do
    if child.ClassName == "Part" then count += 1 end
end
game:GetService("StudioTestService"):EndTest({seen, count})
"""


def verify(fixture, rustudio):
    with fixture.open("rb") as source:
        data = source.read(1024 * 1024)
    if hashlib.sha256(data).hexdigest() != EXPECTED:
        raise SystemExit("Unexpected naval test document. Refusing reference Play.")
    with tempfile.TemporaryDirectory(prefix="bloodstudio-naval-") as directory:
        root = Path(directory)
        (root / "trace.rbxlx").write_bytes(data)
        (root / "proof.luau").write_text(PROOF, encoding="utf-8")
        env = {name: os.environ[name] for name in ("PATH", "RUSTUDIO_API_DUMP") if name in os.environ}
        env.update(HOME=directory, RUSTUDIO_NO_NETWORK="1", RUSTUDIO_NO_STUDIO_FETCH="1",
                   RUSTUDIO_NO_UPDATE_CHECK="1", RUSTUDIO_OFFLINE="1",
                   RUSTUDIO_NO_AUTO_TELEMETRY="1", RUSTUDIO_DETERMINISTIC="1")
        for kind in ("CACHE", "CONFIG", "DATA", "STATE"):
            path = root / kind.lower()
            path.mkdir()
            env[f"XDG_{kind}_HOME"] = str(path)
        subprocess.run([rustudio.resolve(strict=True), "trace.rbxlx", "--no-render", "--no-ui",
                        "--no-plugins", "--no-addons", "--play", "--fixed-dt", "1/60", "--luau",
                        "server", "proof.luau@0.5", "--seconds", "2", "--result", "proof.json",
                        "--fail-on-error"], cwd=root, env=env, timeout=60, check=True)
        proof = json.loads((root / "proof.json").read_text())
        if (proof["ended"] != "EndTest" or proof["errors"] or proof["warnings"]
                or proof["end_test_value"] != [True, 36]):
            raise SystemExit("Rustudio did not confirm the expected naval result and 36 parts")
        print("Rustudio Play confirmed hull = 175, 36 Parts, 0 errors and 0 warnings")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("fixture", type=Path)
    parser.add_argument("--rustudio", type=Path, required=True)
    args = parser.parse_args()
    verify(args.fixture, args.rustudio)
