#!/usr/bin/env bash
set -euo pipefail

# Se placer dans le dossier du script (tp_exam/)
SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
cd "$SCRIPT_DIR"

MODE="${1:-all}"

case "$MODE" in
  all|non-destructive)
    echo "=== Build & lancement : suite non destructive ==="
    make clean
    make ENABLE_TESTS=1
    nm kernel.elf | grep -iE 'run_all_tests|test_' || echo "ATTENTION : symboles introuvables"
    exec make qemu ENABLE_TESTS=1
    ;;
  pf)
    echo "=== Build & lancement : sonde pagination (#PF) ==="
    make clean
    make ENABLE_TESTS=1 TEST_DEFS="-DENABLE_CRASH_TESTS -DCRASH_TEST_PAGING"
    nm kernel.elf | grep -iE 'run_all_tests|test_paging_isolation_and_user_span' || echo "ATTENTION : symboles introuvables"
    exec make qemu ENABLE_TESTS=1 TEST_DEFS="-DENABLE_CRASH_TESTS -DCRASH_TEST_PAGING"
    ;;
  gp)
    echo "=== Build & lancement : sonde GDT (#GP) ==="
    make clean
    make ENABLE_TESTS=1 TEST_DEFS="-DENABLE_CRASH_TESTS -DCRASH_TEST_GDT"
    nm kernel.elf | grep -iE 'run_all_tests|test_gdt_invalid_selector_crash' || echo "ATTENTION : symboles introuvables"
    exec make qemu ENABLE_TESTS=1 TEST_DEFS="-DENABLE_CRASH_TESTS -DCRASH_TEST_GDT"
    ;;
  *)
    echo "Usage: $0 [all|pf|gp]"
    echo "  all : suite non destructive (par defaut)"
    echo "  pf  : sonde destructive pagination (#PF)"
    echo "  gp  : sonde destructive GDT (#GP)"
    exit 1
    ;;
esac
