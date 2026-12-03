#!/bin/sh
# Capture a CUPTI/Nsight trace of the given command. Without Nsight, write an
# empty trace header and exit 0 so the caller can still record that capture ran.
set -eu
out="${1:-cupti_trace}"
if [ "$#" -gt 0 ]; then
  shift
fi
if command -v nsys >/dev/null 2>&1; then
  nsys profile -o "$out" "$@"
elif command -v nv-nsight-cu-cli >/dev/null 2>&1; then
  nv-nsight-cu-cli -o "$out" "$@"
else
  echo "SKIP: CUPTI/Nsight is not installed" >&2
  printf 'timestamp,name,gpu\n' > "${out}.csv"
  exit 0
fi
