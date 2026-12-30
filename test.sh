#!/usr/bin/env bash
set -euo pipefail
root=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)
if [ "${1:-}" = --boot ]; then
  shift
  exec python3 "$root/edk2-msm/scripts/laurelctl.py" boot "$@"
fi
PYTHONPATH="$root/edk2-msm/scripts${PYTHONPATH:+:$PYTHONPATH}" \
  python3 -m unittest discover -s "$root/edk2-msm/scripts/tests" -v
exec python3 "$root/edk2-msm/scripts/laurelctl.py" validate "${1:-$root/artifacts/boot-laurel_sprout.img}"
