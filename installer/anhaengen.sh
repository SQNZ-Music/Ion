#!/bin/bash
# Haengt Pakete an die Veroeffentlichung der aktuellen VERSION an (Tag 0.1.0 oder v0.1.0).
# Tut nichts, wenn es noch keine gibt oder wenn sich der Code seit dem Tag geaendert hat.
set -euo pipefail
V=$(cat VERSION)
for T in "v$V" "$V"; do
  gh release view "$T" >/dev/null 2>&1 || continue
  git fetch -q --depth 1 origin "refs/tags/$T:refs/tags/$T" --force
  if git diff --quiet "$T" HEAD -- src plugin dpf VERSION installer/windows.nsi; then
    gh release upload "$T" "$@" --clobber; echo "An $T angehaengt: $*"
  else echo "Code hat sich seit $T geaendert. Bitte VERSION erhoehen und neu veroeffentlichen."; fi
  exit 0
done
echo "Noch keine Veroeffentlichung fuer $V."
