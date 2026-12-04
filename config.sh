#!/bin/sh

# Modified from LiveCode Community. This copy, OpenXTalk-Beyond's
# (https://github.com/SethMorrowSoftware/OpenXTalk-Beyond), has changes by
# Seth Morrow (2026); its Git history and CHANGELOG.md say what changed.

set -e
base=$(dirname "$0")
# config.py and gyp need Python 3.8 or later (config.py says so if not):
# python3 where there is one, as on macOS and current Linux distributions,
# which often have no python at all
if command -v python3 >/dev/null 2>&1; then
	exec python3 "${base}/config.py" "$@"
fi
exec python "${base}/config.py" "$@"
