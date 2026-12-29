#!/usr/bin/env bash
# Copyright (C) 2026 OXT-Beyond contributors.
#
# This file is part of OXT-Beyond.
#
# OXT-Beyond is free software; you can redistribute it and/or modify it under
# the terms of the GNU General Public License v3 as published by the Free
# Software Foundation.
#
# OXT-Beyond is distributed in the hope that it will be useful, but WITHOUT ANY
# WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS
# FOR A PARTICULAR PURPOSE.  See the GNU General Public License for more
# details.
#
# You should have received a copy of the GNU General Public License
# along with OXT-Beyond.  If not see <http://www.gnu.org/licenses/>.

# Dump the scripts of every binary IDE stack to text, for build_map.py.
#   bash make_dumps.sh <OpenXTalk-Beyond checkout> <LiveCode-Community engine> <out dir>
# Uses tools/oxt/ide-stack-dump.livecodescript headless (-ui): each stack is
# loaded with messages locked and never saved, so the checkout is not changed.
# A stack that could not be dumped is named with the reason, and the exit
# status is then 1; the others are dumped all the same.
set -u
if [ $# -ne 3 ]; then
  echo "usage: $0 <OpenXTalk-Beyond checkout> <LiveCode-Community engine> <out dir>" >&2
  exit 2
fi
if [ ! -f "$2" ] || [ ! -x "$2" ]; then
  echo "not an executable engine: $2" >&2
  exit 2
fi
repo=$(cd "$1" && pwd) || exit 2
engine=$(cd "$(dirname "$2")" && pwd)/$(basename "$2")
out=$(mkdir -p "$3" && cd "$3" && pwd) || exit 2
cd "$repo" || exit 2

# An engine that stops at a stack is ended after a minute, where there is a
# timeout command: macOS has none (Homebrew's coreutils brings one)
timeout_cmd=
if command -v timeout >/dev/null 2>&1; then
  timeout_cmd="timeout 60"
fi

count=0
failed=0
while IFS= read -r -d '' s; do
  case "$s" in *.livecode|*.rev|*.oxtstack) ;; *) continue ;; esac
  # Deleted here, but not yet in Git
  [ -f "$s" ] || continue
  count=$((count + 1))
  dst="$out/$(printf '%s' "$s" | tr '/ ' '__').txt"
  # </dev/null, because the loop's own input is the list of stacks
  status=0
  said=$(OXT_DUMP_FILE="$repo/$s" OXT_DUMP_OUT="$dst" \
    $timeout_cmd "$engine" -ui tools/oxt/ide-stack-dump.livecodescript </dev/null 2>&1) || status=$?
  if [ $status -ne 0 ]; then
    failed=$((failed + 1))
    echo "not dumped: $s (exit status $status) ${said##*$'\n'}"
  fi
done < <(git ls-files -z -- 'ide/*.livecode' 'ide/*.rev' 'ide/*.oxtstack' 'ide-support/*')

if [ $count -eq 0 ]; then
  echo "no binary stacks in $repo: is it a Git clone of OpenXTalk-Beyond?" >&2
  exit 1
fi
if [ $failed -ne 0 ]; then
  echo "$failed of $count stacks not dumped" >&2
  exit 1
fi
