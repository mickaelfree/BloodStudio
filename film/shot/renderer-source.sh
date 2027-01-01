#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-3.0-only
# Run with Blood 0.0.29. Only the generated Bloodshot source goes to stdout.
# Compile the result separately with Bloodshot's own pinned compiler.
set -euo pipefail
root="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
stage="$(mktemp -d "${TMPDIR:-/tmp}/studio-render.XXXXXXXX")"
trap 'rm -rf -- "$stage"' EXIT
mkdir "$stage/native" "$stage/scene"
cp "$root"/studio/native/shot{,_tests}.blood "$stage/native/"
cp "$root"/studio/scene/*.blood "$stage/scene/"
cd "$stage"
cat >workspace.blood <<'EOF'
Workspace {
    members: ["native", "scene"]
    toolchain: "0.0.29"
}
EOF
cat >native/package.blood <<'EOF'
Package {
    name: "native_editor"
    deps: [Dep { name: "scene" }]
    caps: [.Stdio]
}
EOF
cat >native/main.blood <<'EOF'
// SPDX-License-Identifier: GPL-3.0-only
namespace native_editor

pub fn main() -> u8 needs { std.sys.Stdio } {
    std.sys.Stdio.write_out(shot_renderer_source()) catch {
        std.sys.IoError { .. } => {
            std.sys.Stdio.eprintln("Cannot write Bloodshot renderer source")
            return 1
        }
    }
    0
}
EOF
blood test native_editor --engine native --release >&2
blood build --release native_editor.main --opt 3 -o "$PWD/generate" >&2
./generate
