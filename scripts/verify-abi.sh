#!/usr/bin/env bash
# Offline LP64 ioctl and struct layout verification against the recovered
# Volla Phone Quintus (MT6635) MediaTek kernel declarations.
# Compiles and runs temporary host binaries in /tmp; leaves no artifacts in the repo.
set -euo pipefail

REPO_ROOT="$(cd "$(dirname "$0")/.." && pwd)"
CHECK_DIR="$REPO_ROOT/scripts/abi-check"

if ! command -v g++ >/dev/null 2>&1; then
    echo "Error: g++ is required on an LP64 host to run ABI verification." >&2
    exit 1
fi

tmpdir="$(mktemp -d /tmp/quintus-abi-XXXXXX)"
trap 'rm -rf "$tmpdir"' EXIT

echo "=== Legacy MediaTek ABI (QUINTUS_FM_ABI off) ==="
g++ -std=c++11 -I"$CHECK_DIR" "$CHECK_DIR/abi-check.cpp" -o "$tmpdir/abi-legacy"
"$tmpdir/abi-legacy"

echo
echo "=== Volla Phone Quintus LP64 ABI (QUINTUS_FM_ABI on) ==="
g++ -std=c++11 -DQUINTUS_FM_ABI -I"$CHECK_DIR" "$CHECK_DIR/abi-check.cpp" -o "$tmpdir/abi-quintus"
"$tmpdir/abi-quintus"
