#!/bin/bash
# Dictionary/engine tests now live in the vendored Funput crates
# (core/vendor/funput-{core,engine}); the old 22k/100k word-list harnesses
# were tied to the replaced hand-written engine and were removed with it.
set -e

ROOT="$(cd "$(dirname "$0")/../.." && pwd)"

cd "$ROOT/core/vendor/funput-engine" && cargo test --quiet
cd "$ROOT/core/vendor/funput-core" && cargo test --quiet

echo "✅ Funput engine + core tests passed"
