#!/bin/sh
# An incremental build equals a clean one after any run of edits.
#
# The fixed cases first, then as many generated packages as the budget
# allows, small ones and ones wide enough to be typed on several threads; `tools/random-edits.py` says what is compared.

set -eu

ROOT="$(cd "$(dirname "$0")/../.." && pwd)"

"$ROOT/tools/random-edits.py" --cases
"$ROOT/tools/random-edits.py" --count 12 --steps 15 --budget "${KAI_RANDOM_EDITS_BUDGET:-40}"
"$ROOT/tools/random-edits.py" --wide --first 100 --count 4 --steps 8 --budget "${KAI_RANDOM_EDITS_BUDGET:-40}"
echo "typedc_random_edits: OK — incremental and clean builds agree"
