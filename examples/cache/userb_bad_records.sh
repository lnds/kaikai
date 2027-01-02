#!/bin/sh
# A stored module no reader can take is a miss and never stops a build: a blob
# cut short at any length, one of an older format version, and one whose
# checksum holds over a length that points past its end, as a record of another
# layout can.

set -eu

ROOT="$(cd "$(dirname "$0")/../.." && pwd)"
PROJ="$(mktemp -d)"
trap 'rm -rf "$PROJ"' EXIT INT TERM

fail() { echo "userb_bad_records FAIL — $1"; exit 1; }

printf 'pub fn base() : Int = 7\n' > "$PROJ/dep.kai"
cat > "$PROJ/main.kai" <<'K'
import dep

fn main() : Unit / Console = print("#{dep.base()}")
K
mkdir "$PROJ/cache"

# The whole program, which reads every body of the stored module.
run() {
  "$ROOT/stage2/kaic2" --edition "$(cat "$ROOT/EDITION")" --path "$PROJ" --path "$ROOT/stdlib" \
    --user-cache --user-cache-dir "$PROJ/cache" "$PROJ/main.kai" > "$PROJ/out.c" 2> "$PROJ/err"
}
same() { run && cmp -s "$PROJ/out.c" "$PROJ/ref.c"; }

run || fail "cold compile failed"
cp "$PROJ/out.c" "$PROJ/ref.c"
blob="$(ls "$PROJ"/cache/*.kab)"
[ -f "$blob" ] || fail "no blob was written"
cp "$blob" "$PROJ/good"

: > "$blob"
same || fail "an empty blob was not a miss"
for len in 1 3 8 40 91 92 95 96 120 $(($(wc -c < "$PROJ/good") - 1)); do
  head -c "$len" "$PROJ/good" > "$blob"
  same || fail "a blob cut to $len bytes was not a miss"
done

# The format version is the u32 at offset 4.
cp "$PROJ/good" "$blob"
printf '\032\000\000\000' | dd of="$blob" bs=1 seek=4 conv=notrunc 2>/dev/null
same || fail "a blob of an older format version was not a miss"

# The count of the declarations' bytes follows the table rows. Find it by
# trying each offset as that count, sealing the blob again every time.
python3 -I - "$PROJ/good" "$PROJ" <<'PY'
import struct, sys

def digest(data):
    h = 1469598103934665603
    for c in data:
        h = ((h ^ c) * 1099511628211) & 0xFFFFFFFFFFFFFFFF
    if h >= 1 << 63:
        h -= 1 << 64
    out = ""
    for _ in range(16):
        q = abs(h) // 16 * (1 if h >= 0 else -1)
        out = "0123456789abcdef"[(h - q * 16) % 16] + out
        h = q
    return out.encode()

blob = open(sys.argv[1], "rb").read()
size = struct.unpack_from("<I", blob, 92)[0]
assert digest(blob[92:96 + size]) == blob[76:92], "the checksum is not the one the compiler writes"
# The front ends with the bodies' checksum (20 bytes), after the declarations.
end = 96 + size - 20
at = next(i for i in range(96, end - 3) if struct.unpack_from("<I", blob, i)[0] == end - i - 4)
bad = bytearray(blob)
struct.pack_into("<I", bad, at, 0x7FFFFFFF)
bad[76:92] = digest(bytes(bad[92:96 + size]))
open(sys.argv[2] + "/long", "wb").write(bad)
PY
cp "$PROJ/long" "$blob"
same || fail "a blob whose length points past its end was not a miss"

echo "userb_bad_records OK — truncated, outdated and inconsistent blobs all missed"
