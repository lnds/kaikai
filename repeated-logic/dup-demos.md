# dup: demos

Commit `32f3b3b06daa7fc8c993139d8a6c023e09eecc94`. Overlapping claims are merged, so a line counts once. `net` is the agreed saving.

## `demos/9d9l/weather/main.kai`

### 67-80  net 14, risk low, duplicate-logic
- **Claim** (P274-23, X1-duplicate, 67-80): url_encode_loop and url_encode reimplement string.replace(s, " ", "%20").
  - Evidence: The loop only substitutes spaces and copies every other character. pub fn replace(s, from, to) exists in core string.
  - Copy that stays: stdlib/core/string.kai:199
  - Defence: Ran both on 'São Paulo ñ x': identical output to string.replace(s, " ", "%20"). Keep the comment and url_encode, with its body calling string.replace.
- **Second judge** (remove, net 14, risk low): The loop copies the string byte by byte (char_at and string_slice are byte-based) and replaces only the space. string.replace(s, " ", "%20") gives the same bytes, and the only caller is fetch_report.

## `demos/log_stats/main.kai`

### 27-30  net 4, risk low, duplicate-logic
- **Claim** (P274-38, X1-duplicate, 27-30): has(line, needle) reimplements string.contains.
  - Evidence: It matches index_of to true/false. pub fn contains(s, needle) : Bool exists in core string.
  - Copy that stays: stdlib/core/string.kai:566
  - Defence: string.contains exists, and ran it: contains and index_of agree on the empty needle. Three local call sites rename in place; no other users.
- **Second judge** (remove, net 4, risk low): has() is index_of mapped to Bool, the same as string.contains, including for an empty needle. It has only three local callers.
