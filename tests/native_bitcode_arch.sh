#!/usr/bin/env bash
# tests/native_bitcode_arch.sh — a native build refuses runtime bitcode made
# for another architecture instead of merging it under its own triple.
set -u
cd "$(dirname "$0")/.."
KAI="${KAI:-$PWD/bin/kai}"
CLANG="${CLANG:-clang}"
W="$(mktemp -d)"
trap 'rm -rf "$W"' EXIT INT TERM

printf 'fn main() : Unit / Console = print("hi")\n' > "$W/hello.kai"
"$KAI" build --backend=native "$W/hello.kai" -o "$W/own" > "$W/own.log" 2>&1
if grep -q 'not built into this' "$W/own.log"; then
  echo "native-bitcode-arch SKIP (no libLLVM in this kaic2)"; exit 0
fi
[ "$("$W/own")" = hi ] || { echo "native-bitcode-arch FAIL (control build)"; cat "$W/own.log"; exit 1; }

case "$(uname -m)" in
  x86_64) other=aarch64-linux-gnu ;;
  *) other=x86_64-linux-gnu ;;
esac
mkdir "$W/inc"
cp -R stage2/runtime.h stage2/runtime stage0/runtime_llvm.c stage0/runtime_llvm.bc "$W/inc/"
printf 'int kai_probe(void) { return 1; }\n' > "$W/probe.c"
"$CLANG" -target "$other" -ffreestanding -O2 -emit-llvm -c "$W/probe.c" -o "$W/inc/runtime_inline.bc" \
  || { echo "native-bitcode-arch SKIP ($CLANG cannot target $other)"; exit 0; }

printf 'fn main() : Unit / Console = print("other")\n' > "$W/other.kai"
for jobs in 1 4; do
  if KAI_NATIVE_JOBS=$jobs KAI_INCLUDE="$W/inc" "$KAI" build --backend=native "$W/other.kai" -o "$W/foreign" \
      > "$W/foreign.log" 2>&1; then
    echo "native-bitcode-arch FAIL (built past bitcode for $other, $jobs emit jobs)"; cat "$W/foreign.log"; exit 1
  fi
  grep -q "but this build targets" "$W/foreign.log" \
    || { echo "native-bitcode-arch FAIL (refused for another reason, $jobs emit jobs)"; cat "$W/foreign.log"; exit 1; }
done
echo "native-bitcode-arch OK (bitcode for $other is refused)"
