#!/usr/bin/env bash
set -euo pipefail

# Se placer dans le dossier du script (tp_exam/)
SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
cd "$SCRIPT_DIR"

echo "=== Build nominal SecOS (sans tests) ==="
make clean
make

echo "=== Verification des symboles de test (doit etre absent) ==="
if nm kernel.elf | grep -qE 'run_all_tests|test_'; then
  echo "ERREUR : des symboles de test sont presents dans kernel.elf !"
  exit 1
else
  echo "OK : build nominal propre."
fi

echo "=== Lancement QEMU (nominal) ==="
exec make qemu
