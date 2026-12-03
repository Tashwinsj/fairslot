#!/bin/sh
# git bisect run ci/bisect_leak.sh
cd "$(dirname "$0")/.."
exec python3 ci/gpu_leak_check.py "$@"
