#!/usr/bin/env bash
set -euo pipefail
source "$GITHUB_ACTION_PATH/snapshot.env"
archive="$RUNNER_TEMP/sdcc-aarch64.tar.bz2"
if [[ ! -f "$archive" ]]; then
  curl --fail --location --retry 3 --max-time 180 \
    "https://downloads.sourceforge.net/project/sdcc/snapshot_builds/aarch64-linux-gnu/$ARCHIVE" \
    --output "$archive"
fi
printf '%s  %s\n' "$SHA256" "$archive" | sha256sum --check
tar --no-same-owner -xjf "$archive" -C "$RUNNER_TEMP"
bin="$RUNNER_TEMP/sdcc/bin"
# Check the compiler revision and flags used by CI.
"$bin/sdcc" --version | grep -E "(^|[^0-9])${REVISION}([^0-9]|$)"
"$bin/sdcc" --help > "$RUNNER_TEMP/sdcc-help.txt"
grep -E "^[[:space:]]+--strictaliasing([[:space:]]|$)" "$RUNNER_TEMP/sdcc-help.txt"
probe=$(mktemp -d)
trap 'rm -rf "$probe"' EXIT
printf 'int *probe(void) { return 0; }\n' > "$probe/probe.c"
"$bin/sdcc" -mz80 --strictaliasing --enable-warning 378 -S "$probe/probe.c" -o "$probe/probe.asm" > "$probe/diagnostics" 2>&1 || { cat "$probe/diagnostics"; exit 1; }
grep -F 'warning 378:' "$probe/diagnostics"
echo "$bin" >> "$GITHUB_PATH"
