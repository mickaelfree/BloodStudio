#!/bin/sh
cd "$(dirname "$0")" || exit 1
export PATH="/opt/homebrew/bin:/usr/local/bin:$HOME/.rokit/bin:$HOME/.local/bin:$PATH"
if ! command -v node >/dev/null; then
  echo 'Install Node.js 24 or later from nodejs.org and open the launcher again.'
  exit 1
fi
exec node agents/bloodstudio.mjs ui
