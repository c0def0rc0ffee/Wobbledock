#!/usr/bin/env bash
# <summary>
# Configures and builds Wobbledock outside the project folder, then runs the
# unit tests.
#   dev/build.sh [--no-tests]
# </summary>
# <param name="--no-tests">Build only. For a quick rebuild while working; never before packaging.</param>
# <remarks>
# The build tree lives under the cache directory because the project folder
# is synced between machines and a build tree embeds absolute paths. Prints
# the build directory on the last line so other scripts can find the binary.
# </remarks>
set -euo pipefail

root="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
build="${XDG_CACHE_HOME:-$HOME/.cache}/wobbledock/build"

for tool in cmake ninja; do
    command -v "$tool" >/dev/null || { echo "ERROR: $tool is not installed. Run dev/install-build-deps.sh with sudo first." >&2; exit 1; }
done

cmake -S "$root" -B "$build" -G Ninja -DCMAKE_BUILD_TYPE=RelWithDebInfo -Wno-dev >/dev/null
cmake --build "$build"

if [ "${1:-}" != "--no-tests" ]; then
    ctest --test-dir "$build" --output-on-failure
fi

echo "$build"
