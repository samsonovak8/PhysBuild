#!/usr/bin/env bash
set -euo pipefail
samples="$(cd "$(dirname "$0")/../samples" && pwd)"

for name in good no_readme no_build; do
    rm -f "$samples/$name.zip"
    (cd "$samples/src/$name" && zip -q -X -r "$samples/$name.zip" .)
done

# Минимальный корректный пустой ZIP: 22 байта - сигнатура PK\x05\x06 и 18 нулевых байт.
printf 'PK\005\006\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000' \
    > "$samples/empty.zip"
printf 'this is not a zip archive\n' > "$samples/broken.zip"
