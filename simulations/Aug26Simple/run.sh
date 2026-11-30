#!/usr/bin/env bash
# run.sh — run one filament at a list of energies.
#
#   bash run.sh DSB1            # 1 3 5 7 9 11 GeV, 500 events each
#   bash run.sh LUAG 2000       # 2000 events each
#   ENERGIES="3 5" bash run.sh DSB1 1000
#   LIGHT=1e-2 ENERGIES="5" bash run.sh DSB1 20     # fast local check (thinned light)
#
# Output: build/rootfiles/<filament>/E<N>GeV.root     Log: build/logs/run.log
set -eu
HERE="$(cd "$(dirname "$0")" && pwd)"
MAT="$(echo "${1:-}" | tr '[:lower:]' '[:upper:]')"
NEV="${2:-500}"
case "$MAT" in
    DSB1|LUAG) ;;
    *) echo "usage: bash run.sh <DSB1|LUAG> [events-per-energy]" >&2; exit 1 ;;
esac
[ -x "$HERE/build/radsimple" ] || { echo "build it first: see README.md" >&2; exit 1; }

# Geant4 needs its data environment. Without it the run aborts seconds in with
# G4Exception PART70000 — AFTER printing its banner, so it reads like a physics
# crash. Fix it here rather than hand a doomed job to Geant4.
if [ -z "${G4ENSDFSTATEDATA:-}" ] || [ ! -f "${G4ENSDFSTATEDATA:-/nonexistent}/ENSDFSTATE.dat" ]; then
    echo "[SIM] sourcing the Geant4 environment"
    . "$HERE/setup_env.sh" >/dev/null 2>&1 || true
fi
if [ -z "${G4ENSDFSTATEDATA:-}" ]; then
    echo "ERROR: Geant4 data environment unset. Run 'conda activate g4' and retry." >&2
    exit 1
fi

OUT="$HERE/build/rootfiles/$(echo "$MAT" | tr '[:upper:]' '[:lower:]')"
mkdir -p "$OUT" "$HERE/build/logs"
LOG="$HERE/build/logs/run.log"
if [ -f "$LOG" ]; then mv "$LOG" "$LOG.prev"; fi   # not "&&": under set -e a false test would exit
exec > >(tee "$LOG") 2>&1

LIGHT="${LIGHT:-1.0}"
echo "filament $MAT, ${NEV} events at ${ENERGIES:=1 3 5 7 9 11} GeV, light scale $LIGHT -> $OUT"
if [ "$LIGHT" != "1.0" ]; then echo "  [!] thinned light: photon statistics are wrong by sqrt(1/f). Pipeline checks only."; fi
for E in $ENERGIES; do
    MAC="$HERE/build/sweep_E${E}.mac"
    { echo "/run/initialize"
      echo "/analysis/setFileName $OUT/E${E}GeV"
      echo "/gun/energy $E GeV"
      echo "/run/beamOn $NEV"; } > "$MAC"
    echo "=== $E GeV ==="
    ( cd "$HERE/build" && ./radsimple "$MAT" "$LIGHT" "$MAC" )
done
echo "done -> $OUT"
echo "next:  root -l -b -q 'analysis/tb26_emulate.C(\"build/rootfiles\", 1.0)'"
