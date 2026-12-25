#!/bin/sh
# tools/test-packages.sh — package-mode CI harness (issue #569).
#
# Exercises kaikai as a package consumer (manifest-driven builds,
# multi-package layouts, transitive imports, cross-package effects,
# stdlib visible across deps, auto-install). The compiler's
# selfhost path never touches this code path; without this harness
# the package-manager surface stays a CI blind spot, surfacing
# regressions only in downstream consumers (ahu, henua, …).
#
# Three fixture shapes recognised under examples/packages/:
#
#   (a) Positive: <fix>/{kai.toml,main.kai,main.out.expected}
#       or <fix>/<sub>/{main.kai,main.out.expected} (any depth).
#       Build the package, run, diff stdout against the golden.
#
#   (b) Negative: <fix>/<sub>/main.err.expected (single-line
#       substring). Build must FAIL with that substring in stderr.
#
#   (c) Driver-level: <fix>/check.sh. Hands off entirely to that
#       script — it owns its own assertions.
#
# Fixtures that require rendered manifests (git-source deps) are
# rendered via examples/packages/render-fixtures.sh once at the
# start. Bare repos under tests/fixtures/git-fixtures/ must exist
# (setup.sh regenerates them).
#
# BACKEND PARITY: the `run_parity` pass below builds + runs each positive
# fixture with `kai run .` under the C and native backends and compares
# stdout. tools/test-backend-parity.sh also builds every package fixture
# whose directory holds a kai.toml; this pass is the `kai run` path. It
# SKIPs when native is unavailable (C-only kaic2).

set -eu

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
KAI="$ROOT/bin/kai"
PKG_DIR="$ROOT/examples/packages"
PASS=0
FAIL=0
SKIP=0
FAILED_FIXTURES=""

err() { printf '  FAIL  %s\n' "$1"; FAIL=$((FAIL + 1)); FAILED_FIXTURES="$FAILED_FIXTURES $1"; }
ok()  { printf '  ok    %s\n' "$1"; PASS=$((PASS + 1)); }
skip(){ printf '  skip  %s (%s)\n' "$1" "$2"; SKIP=$((SKIP + 1)); }

# Ensure bare repos + rendered manifests exist for git-source
# fixtures. If the bare-repo setup script is missing or fails, we
# skip the git-source fixtures rather than fail the whole run.
if [ -x "$ROOT/tests/fixtures/git-fixtures/setup.sh" ]; then
  "$ROOT/tests/fixtures/git-fixtures/setup.sh" >/dev/null 2>&1 || true
fi
if [ -x "$PKG_DIR/render-fixtures.sh" ]; then
  "$PKG_DIR/render-fixtures.sh" >/dev/null 2>&1 || true
fi

# Positive: run the package and diff stdout against the golden.
# Args: <fixture-name> <run-dir-rel-to-PKG_DIR> <golden-file-rel>
run_positive() {
  name="$1"; dir="$2"; golden="$3"
  abs_dir="$PKG_DIR/$dir"
  abs_golden="$PKG_DIR/$golden"
  [ -d "$abs_dir" ]    || { skip "$name" "no dir $dir"; return; }
  [ -f "$abs_golden" ] || { skip "$name" "no golden $golden"; return; }
  out="$(cd "$abs_dir" && "$KAI" run . 2>&1)" || {
    err "$name"
    echo "    --- output ---" >&2
    echo "$out" | sed 's/^/    /' >&2
    return
  }
  # Drop the driver's "kai: building package …" preamble before
  # diffing — that line is informational, not part of the program
  # output. tail -n 1 keeps the last line, which matches the
  # single-line goldens our positive fixtures use.
  actual="$(echo "$out" | grep -v '^kai:' || true)"
  expected="$(cat "$abs_golden")"
  if [ "$actual" = "$expected" ]; then
    ok "$name"
  else
    err "$name"
    echo "    --- expected ---" >&2
    echo "$expected" | sed 's/^/    /' >&2
    echo "    --- actual ---" >&2
    echo "$actual" | sed 's/^/    /' >&2
  fi
}

# Negative: build must fail with the substring from .err.expected
# appearing in stderr.
# Args: <fixture-name> <build-dir-rel-to-PKG_DIR> <err-file-rel>
run_negative() {
  name="$1"; dir="$2"; err_file="$3"
  abs_dir="$PKG_DIR/$dir"
  abs_err="$PKG_DIR/$err_file"
  [ -d "$abs_dir" ] || { skip "$name" "no dir $dir"; return; }
  [ -f "$abs_err" ] || { skip "$name" "no err file $err_file"; return; }
  substr="$(head -n 1 "$abs_err")"
  if out="$(cd "$abs_dir" && "$KAI" build . 2>&1)"; then
    err "$name"
    echo "    the build succeeded; it must fail" >&2
  elif [ -n "$substr" ] && echo "$out" | grep -qF "$substr"; then
    ok "$name"
  else
    err "$name"
    echo "    --- expected substring ---" >&2
    echo "    $substr" >&2
    echo "    --- actual output ---" >&2
    echo "$out" | sed 's/^/    /' >&2
  fi
}

# Parity: build + run the package with the C and native backends and
# assert their stdout matches. This is the ONLY place package fixtures
# get native-vs-C parity coverage — the file-mode parity harness
# (tools/test-backend-parity.sh) cannot resolve a package's manifest
# deps, so package parity lives here, where the git-fixture setup +
# package-mode build already exist (decided 2026-05-27). `kai run .`
# honors KAI_BACKEND, verified on local_path + auto_install.
#
# The native backend needs a kaic2 built with libLLVM (KAI_LLVM=1). When
# it is absent (the C-only bootstrap that `tier1` uses), each fixture
# SKIPs its parity check — never a failure — so the native column runs
# only where libLLVM is present (tier1-native). $NATIVE_OK is probed once
# below, before the parity block.
# Args: <fixture-name> <run-dir-rel-to-PKG_DIR>
run_parity() {
  name="$1"; dir="$2"
  abs_dir="$PKG_DIR/$dir"
  [ -d "$abs_dir" ] || { skip "$name" "no dir $dir"; return; }
  [ "$NATIVE_OK" = "1" ] || { skip "$name" "native backend unavailable (build kaic2 with KAI_LLVM=1)"; return; }
  # Compare program STDOUT only. stderr carries the package-manager
  # preamble ("kai-pkg: resolving …", lockfile writes) and git-fixture
  # setup noise (awk warnings), which differs run-to-run (cache warm vs
  # cold) and is not program output. Drop stderr; filter any `kai:` /
  # `kai-pkg:` driver lines that reach stdout.
  c_rc=0; n_rc=0
  c_out="$(cd "$abs_dir" && KAI_BACKEND=c      "$KAI" run . 2>/dev/null)" || c_rc=$?
  n_out="$(cd "$abs_dir" && KAI_BACKEND=native "$KAI" run . 2>/dev/null)" || n_rc=$?
  c_out="$(echo "$c_out" | grep -vE '^kai(-pkg)?:' || true)"
  n_out="$(echo "$n_out" | grep -vE '^kai(-pkg)?:' || true)"
  if [ "$c_rc" -ne 0 ] || [ "$n_rc" -ne 0 ]; then
    err "$name"
    echo "    kai run failed (C exit $c_rc, native exit $n_rc)" >&2
  elif [ "$c_out" = "$n_out" ]; then
    ok "$name"
  else
    err "$name"
    echo "    --- C backend ---" >&2
    echo "$c_out" | sed 's/^/    /' >&2
    echo "    --- native backend ---" >&2
    echo "$n_out" | sed 's/^/    /' >&2
  fi
}

# Driver-level: hand off to a fixture-owned check.sh.
# Known failures: tools/test-packages-xfail.txt lists `<backend> <case> <issue>`.
# A listed case on the backend this run uses reports XFAIL while it fails and
# fails the gate as XPASS once it passes, so the entry leaves with the fix.
if "$ROOT/tools/kaic2-native-capable.sh" "$ROOT/stage2/kaic2" >/dev/null 2>&1; then
  RUN_BACKEND=native
else
  RUN_BACKEND=c
fi
xfail_issue() {
  awk -v b="$RUN_BACKEND" -v c="$1" '$1 !~ /^#/ && $1 == b && $2 == c { print $3; found = 1 } END { exit !found }' \
    "$ROOT/tools/test-packages-xfail.txt"
}

run_check_script() {
  name="$1"; rel="$2"
  abs="$PKG_DIR/$rel"
  [ -x "$abs" ] || { err "$name"; echo "    $rel is missing or not executable" >&2; return; }
  issue=$(xfail_issue "$name") || issue=""
  log=$(mktemp)
  if "$abs" >"$log" 2>&1; then
    if [ -n "$issue" ]; then
      err "$name"
      printf '    XPASS: passes on %s; drop it from tools/test-packages-xfail.txt (%s)\n' "$RUN_BACKEND" "$issue" >&2
    else
      ok "$name"
    fi
  elif [ -n "$issue" ]; then
    printf '  xfail %s (%s, %s)\n' "$name" "$RUN_BACKEND" "$issue"
    SKIP=$((SKIP + 1))
  else
    err "$name"
    sed 's/^/    /' "$log" >&2
  fi
  rm -f "$log"
}

printf '== package-mode harness (issue #569) ==\n'

# Issue's coverage matrix — each entry maps to a fixture under
# examples/packages/. Keep this list in sync with that issue.

# #1 — self-import (regression guard for #567)
run_positive  "1-self_import"         "self_import/examples/demo"  "self_import/examples/demo/main.out.expected"

# #2 — transitive privacy (regression guard for #565)
run_positive  "2-transitive_privacy"  "transitive_privacy/consumer" "transitive_privacy/consumer/main.out.expected"

# #3 — pub leak (negative companion to #2)
run_negative  "3-pub_leak"            "pub_leak/consumer"           "pub_leak/consumer/main.err.expected"

# #4 — local-path dep
run_positive  "4-local_path"          "local_path/app"              "local_path/app/main.out.expected"

# #5 — sibling examples + tests
run_positive  "5-sibling_pkg_entry"   "sibling_examples_tests"      "sibling_examples_tests/main.out.expected"
run_positive  "5-sibling_examples"    "sibling_examples_tests/examples/demo" "sibling_examples_tests/examples/demo/main.out.expected"

# #6 — cross-package effects
run_positive  "6-cross_pkg_effects"   "cross_package_effects/consumer" "cross_package_effects/consumer/main.out.expected"

# #7 — same-name shadowing
run_positive  "7-same_name_shadow"    "same_name_shadowing"         "same_name_shadowing/main.out.expected"

# #8 — stdlib visible across deps
run_positive  "8-stdlib_across_deps"  "stdlib_across_deps/consumer" "stdlib_across_deps/consumer/main.out.expected"

# #9 — auto-install on first compile (regression guard for #512)
run_check_script "9-auto_install"     "auto_install/check.sh"

# The other arm of the same check: a lock naming a cache dir that is
# gone must re-resolve. auto_install covers no-lock; this covers the
# lock walk, which fails open when the host awk rejects its regex.
run_check_script "stale_cache_detect" "stale_cache_detect/check.sh"

# Pre-existing driver-level checks — keep them green to confirm
# the broader package surface still works.
run_check_script "lockfile_repro"     "lockfile_reproducibility/check.sh"
run_check_script "add_failure"        "add_failure/check.sh"
run_check_script "fetch_failure"      "fetch_failure/check.sh"
run_check_script "init_invalid_names" "init_invalid_names/check.sh"
run_check_script "manifest_parse"     "manifest_parse_error/check.sh"
run_check_script "invalid_package_name" "invalid_package_name/check.sh"

# git/tag documented alias resolves; unrecognised dep table bails loudly.
run_check_script "git_tag_alias"      "git_tag_alias/check.sh"
run_check_script "unknown_dep_form"   "unknown_dep_form/check.sh"

# An edition newer than the compiler implements warns but still builds.
run_check_script "edition_ahead"      "edition_ahead/check.sh"

# Package-mode `kai test` runs *_test.kai files nothing imports and
# warns about test blocks its build cannot see.
run_check_script "orphan_test_discovery" "orphan_test_discovery/check.sh"

# The same discovery arms `kai check` and `kai bench`.
run_check_script "orphan_check_bench_discovery" "orphan_check_bench_discovery/check.sh"

# A package with no entry point still runs its tests: discovery does
# not need an entry, so a library is not locked out of package mode.
run_check_script "library_test_discovery" "library_test_discovery/check.sh"

# A module's blocks run once, in the package binary and under its own file,
# however many test files import it.
run_check_script "module_tests_once" "module_tests_once/check.sh"

# Under a `src/` layout the entry's imports resolve from src/, and an impl is not a test block.
run_check_script "src_layout_imports" "src_layout_imports/check.sh"

# The law checks of an impl in a non-root module read that module's names.
run_check_script "module_law_checks" "module_law_checks/check.sh"

# A handler inherits the kaikai-bodied default of its effect across an import
# cycle and from a library, and a `bench` or `check` entry installs one too.
run_check_script "default_inherit_cycle" "default_inherit_cycle/check.sh"
run_check_script "default_inherit_lib" "default_inherit_lib/check.sh"
run_check_script "default_bench_check" "default_bench_check/check.sh"

# A native frame walk ends on every stack the runtime enters.
run_check_script "native_backtrace" "native_backtrace/check.sh"

# A user file named like a core module is the user's module.
run_check_script "shadowed_core_names" "shadowed_core_names/check.sh"

# `kai test -j` builds test binaries in parallel yet reads exactly as -j 1.
run_check_script "parallel_test_builds" "parallel_test_builds/check.sh"

# One directory's test files build as one binary, each checked alone first.
run_check_script "grouped_test_builds" "grouped_test_builds/check.sh"

# The report-mode verbs reach the same package: a library is checked and
# linted module by module instead of dying on the entry it does not have.
run_check_script "library_report_modes" "library_report_modes/check.sh"

# `kai install <spec>` builds a package and installs its binary; the
# toolchain's own names are refused and a library is turned away.
run_check_script "install_binary"      "install_binary/check.sh"

# A package's [completions] land where each shell searches, and survive
# the upgrade wipe.
run_check_script "install_completions" "install_completions/check.sh"

# The shared bin/ means `kai upgrade` must carry user binaries across
# its wholesale replacement of bin/libexec/share.
run_check_script "upgrade_preserves_installed" "upgrade_preserves_installed/check.sh"

# `kai build` package layouts: root entry point, src/ entry override,
# nested sub-package with its own manifest, module-qualified sibling
# imports.
run_positive "build_hello"            "build_hello"            "build_hello/main.out.expected"
run_positive "build_entry_override"   "build_entry_override"   "build_entry_override/main.out.expected"
run_positive "build_sub_package"      "build_sub_package"      "build_sub_package/main.out.expected"
run_positive "build_sub_package-sub"  "build_sub_package/sub"  "build_sub_package/sub/main.out.expected"
run_positive "build_module_qualified" "build_module_qualified" "build_module_qualified/main.out.expected"
run_positive "nursery_imported_module" "nursery_imported_module/app" "nursery_imported_module/app/main.out.expected"
run_positive "nursery_same_package" "nursery_same_package" "nursery_same_package/main.out.expected"
run_negative "nursery_imported_module_mismatch" "nursery_imported_module_mismatch/app" "nursery_imported_module_mismatch/app/main.err.expected"
run_check_script "nursery_same_position_two_files" "nursery_same_position_two_files/check.sh"

# A library that spawns its argument is held to the spawn rule the same way
# for a one-file and a many-file caller, as a file or as a package.
run_check_script "spawn_in_fiber" "spawn_in_fiber/check.sh"

# A function value reaching a fiber through a record, list, closure or helper is
# judged by the row the caller instantiates, not by its shape.
run_check_script "spawn_by_types" "spawn_by_types/check.sh"

# A module reads the fields of a record its import-cycle partner declares, whichever sorts first.
run_check_script "cycle_field_read" "cycle_field_read/check.sh"

# A module's private helper spelled like a core builtin: the call reaches
# the module's own fn, on both backends.
run_positive "builtin_shadow"         "builtin_shadow"         "builtin_shadow/main.out.expected"
run_positive "builtin_pick"           "builtin_pick"           "builtin_pick/main.out.expected"
run_positive "builtin_import"         "builtin_import"         "builtin_import/main.out.expected"

# Modules `a` and `a__b` never join into one C symbol.
run_positive "symbol_join_injective"  "symbol_join_injective"  "symbol_join_injective/main.out.expected"

# An `extern "C"` fn from another module is a first-class value; an
# `extern "C" pub type` crosses modules, takes spread and qualified
# construction, and counts as a use of its import; a private one is
# refused in a `pub` signature.
run_positive     "extern_fn_value"      "extern_fn_value"      "extern_fn_value/main.out.expected"
run_positive     "extern_pub_type"      "extern_pub_type"      "extern_pub_type/main.out.expected"
run_negative     "extern_private_type"  "extern_private_type"  "extern_private_type/main.err.expected"
run_check_script "extern_sig_import"    "extern_sig_import/check.sh"

# A private type of one module never changes how another module reads a type of the same name.
run_positive     "private_type_scope_plain"  "private_type_scope_plain"  "private_type_scope_plain/main.out.expected"
run_negative     "private_type_scope_use"    "private_type_scope_use"    "private_type_scope_use/main.err.expected"
run_check_script "private_type_scope_struct"  "private_type_scope_struct/check.sh"
run_check_script "private_type_scope_reverse" "private_type_scope_reverse/check.sh"

# git-source dep chains (rendered manifests): direct dep and a
# transitive chain. SKIP when the manifest was not rendered, matching
# the git-fixture fail-open policy above. A silent warm-up build runs
# first: on a cold resolver `kai run` interleaves the kai-pkg fetch
# preamble into the captured output (lines the `^kai:` filter does not
# cover), so the golden diff must see a warm lock.
run_rendered() {
  if [ -f "$PKG_DIR/$2/kai.toml" ]; then
    (cd "$PKG_DIR/$2" && "$KAI" run . >/dev/null 2>&1) || true
    run_positive "$1" "$2" "$3"
  else
    skip "$1" "manifest not rendered (render-fixtures.sh unavailable?)"
  fi
}
run_rendered "simple_dep"             "simple_dep"             "simple_dep/main.out.expected"
# transitive's golden run is excluded: kai-pkg OOMs re-resolving a
# transitive chain from an existing lockfile on Linux (#1762). Its
# run_parity entry below still covers it where native kaic2 exists.

# [native] manifest table: a dep's vendored C shim reaches every verb
# through dependency resolution — build/run/test/install, plus the
# missing-cc and undeclared-shim diagnostics and the reversion switch.
run_positive     "native_shim"    "native_shim/app" "native_shim/app/main.out.expected"
run_check_script "native_shim_verbs" "native_shim/check.sh"

# An `extern "C" fn` with a body declared in a dependency is emitted and links.
run_positive     "export_from_module" "export_from_module/app" "export_from_module/app/main.out.expected"
run_positive     "export_same_package" "export_same_package/examples/app" "export_same_package/examples/app/main.out.expected"

# A/B → C diamond: the shared shim package resolves once, compiles
# once, links once — no duplicate symbols.
run_check_script "native_diamond" "native_diamond/check.sh"

# [native] libdirs / pkg-config: a library outside the default search
# path links with no flags from the consumer; unknown or absent
# pkg-config fails naming the package and the .pc.
run_check_script "native_libdirs" "native_libdirs/check.sh"

# [native.<module>] tables: a module's shim compiles and links only for
# a build that imports that module; a failing one names its table.
run_check_script "native_modules" "native_modules/check.sh"

# --- native-vs-C parity for package builds ---
# Each positive fixture above is also built + run under the C and native
# backends and their stdout compared. Covers the git-dep path
# (auto_install, local_path) end to end under native through `kai run`.
#
# On a C-only kaic2 (the bootstrap `tier1` uses) the parity fixtures SKIP
# rather than fail. The real native-vs-C run happens in tier1-native, where
# kaic2 is built with KAI_LLVM=1.
NATIVE_OK=0
[ "$RUN_BACKEND" != native ] || NATIVE_OK=1
if [ "$NATIVE_OK" = "1" ]; then
  printf '%s\n' "-- package parity (native vs C) --"
else
  printf '%s\n' "-- package parity (native vs C) — SKIPPED, native backend unavailable --"
fi
run_parity  "parity-self_import"        "self_import/examples/demo"
run_parity  "parity-transitive_privacy" "transitive_privacy/consumer"
run_parity  "parity-local_path"         "local_path/app"
run_parity  "parity-sibling_pkg_entry"  "sibling_examples_tests"
run_parity  "parity-sibling_examples"   "sibling_examples_tests/examples/demo"
run_parity  "parity-cross_pkg_effects"  "cross_package_effects/consumer"
run_parity  "parity-same_name_shadow"   "same_name_shadowing"
run_parity  "parity-nursery_imported_module" "nursery_imported_module/app"
run_parity  "parity-nursery_same_package" "nursery_same_package"
run_parity  "parity-stdlib_across_deps" "stdlib_across_deps/consumer"
run_parity  "parity-auto_install"       "auto_install"
run_parity  "parity-git_tag_alias"      "git_tag_alias"
run_parity  "parity-native_shim"        "native_shim/app"
run_parity  "parity-export_from_module" "export_from_module/app"
run_parity  "parity-simple_dep"         "simple_dep"
run_parity  "parity-transitive"         "transitive"
run_parity  "parity-builtin_shadow"     "builtin_shadow"
run_parity  "parity-builtin_pick"       "builtin_pick"
run_parity  "parity-builtin_import"     "builtin_import"
run_parity  "parity-extern_fn_value"    "extern_fn_value"
run_parity  "parity-extern_pub_type"    "extern_pub_type"

printf '== summary: %d ok, %d fail, %d skip ==\n' "$PASS" "$FAIL" "$SKIP"
if [ "$FAIL" -gt 0 ]; then
  printf 'failed:%s\n' "$FAILED_FIXTURES" >&2
  exit 1
fi
exit 0
