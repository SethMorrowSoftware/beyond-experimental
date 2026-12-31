#!/bin/bash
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

# Do `launch document` and `launch url` on a folder open THAT folder in the
# desktop's file manager? A Raspberry Pi OS user reported that
# `launch document "/home/pi/Images"` opened their home folder instead. On
# Linux both go through xdg-open (OXTLinuxOpenWithDesktop,
# engine/src/dsklnx.cpp), and xdg-open picks the file manager, so each case
# runs xdg-open itself on the same folder beside the engine:
#
#   - the engine opens the wrong folder (or none) and xdg-open the right
#     one: the engine's fault, an error;
#   - both do: the system's xdg-open or file manager, a warning;
#   - both open the right one: passed.
#
# The cases, each in a file manager whose window is titled by its folder
# (pcmanfm, Raspberry Pi OS's and LXDE's):
#
#   1. Images, with XDG_CURRENT_DESKTOP unset and as Raspberry Pi OS's
#      desktops set it (xdg-open chooses how to open by it);
#   2. a folder with a space (My Pictures) and one with accented letters
#      (Téléchargements): `launch url` writes such bytes as %XX;
#   3. two folders, one launch after the other, while the first window is
#      still open: up to 0.2.9 xdg-open was a process the engine kept a
#      record of, and it stays running while pcmanfm's window is open, so
#      the second launch did nothing ("process is already open") and the
#      first folder's window stayed in front, as the report described. The
#      second folder's window must be shown (pcmanfm may show it in the
#      first one's window, as it does for xdg-open);
#   4. `launch url` with a file:// URL.
#
#   tools/ci/launch_folder_check.sh <program folder> <output folder>
#
# Run as an ordinary user, whose home gets the folders. Needs xvfb-run,
# openbox, xwininfo (x11-utils), xdg-open (xdg-utils), dbus-run-session and
# pcmanfm. Writes launch-folder.txt in the output folder; exit status 0
# unless the engine was at fault (or the check could not run).

set -u

here=$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)

# The standalone engine of the program folder for this machine
standalone_engine() {
  local root=$1 arch
  case $(uname -m) in
    x86_64) arch=x86-64 ;;
    aarch64|arm64) arch=arm64 ;;
    i?86) arch=x86-32 ;;
    *) return 1 ;;
  esac
  [ -x "$root/Runtime/Linux/$arch/Standalone" ] || return 1
  echo "$root/Runtime/Linux/$arch/Standalone"
}

# The titles of the top-level windows, one a line, without quotes
window_titles() {
  xwininfo -root -tree 2>/dev/null | sed -n 's/^ *0x[0-9a-f]* "\([^"]*\)".*/\1/p' | sort -u
}

# Whether each name (arguments) is the title of a window in the titles
# (stdin)
shows_all() {
  local titles name
  titles=$(cat)
  for name in "$@"; do
    printf '%s\n' "$titles" | grep -qxF -e "$name" || return 1
  done
}

stop_openers() {
  pkill -u "$(id -u)" -x pcmanfm 2>/dev/null
  pkill -u "$(id -u)" -f 'xdg-open' 2>/dev/null
  sleep 1
}

# One case: run_case <engine-document|engine-url|xdg> <desktop> <target>...
# Prints "<last folder shown> <home shown> <titles> <engine log>"; the
# window of a target is titled by its last part
run_case() {
  local how=$1 desk=$2 log=$work/engine-log.txt
  shift 2
  local targets=("$@") names=() t pid i titles=""
  names=("$(basename "${targets[${#targets[@]}-1]}")")
  stop_openers
  : > "$log"
  case $how in
    engine-*)
      env XDG_CURRENT_DESKTOP="$desk" OXT_LAUNCH_LOG="$log" OXT_LAUNCH_HOW="${how#engine-}" \
          OXT_LAUNCH_TARGET="$(printf '%s\n' "${targets[@]}")" OXT_LAUNCH_WAIT=$((8 + 2 * ${#targets[@]})) \
          "$engine" "$here/launch-folder-check.livecodescript" >> "$work/engine-out.txt" 2>&1 &
      pid=$!
      ;;
    xdg)
      (
        for t in "${targets[@]}"; do
          env XDG_CURRENT_DESKTOP="$desk" xdg-open "$t" >> "$work/xdg-out.txt" 2>&1 &
          sleep 4
        done
        wait
      ) &
      pid=$!
      ;;
  esac
  # the file manager may take a while to start on a slow machine (QEMU);
  # wait for every window, or the home folder's, or the time
  for i in $(seq 1 $((10 + 4 * ${#targets[@]}))); do
    sleep 1
    titles=$(window_titles)
    if printf '%s\n' "$titles" | shows_all "${names[@]}" || printf '%s\n' "$titles" | shows_all "$home_name"; then
      sleep 1
      titles=$(window_titles)
      break
    fi
  done
  stop_openers
  [ "$how" = xdg ] && kill "$pid" 2>/dev/null
  wait "$pid" 2>/dev/null
  local shown=no home=no
  printf '%s\n' "$titles" | shows_all "${names[@]}" && shown=yes
  printf '%s\n' "$titles" | shows_all "$home_name" && home=yes
  echo "$shown $home $(printf '%s\n' "$titles" | grep -v '^OXTLaunchFolderCheck\|^Standalone$\|^Openbox$\|^pcmanfm$' | tr '\n' '|') $(tr '\n' ' ' < "$log")"
}

# The verdict of an engine case from what it showed and what xdg-open did
verdict() {
  local shown=$1 home=$2 control=$3
  if [ "$shown" = yes ] && [ "$home" = no ]; then
    echo passed
  elif [ "$control" = yes ]; then
    echo "FAILED: xdg-open opens it, the engine does not"
  else
    echo "as xdg-open does (the system's)"
  fi
}

# Runs xdg-open and then the engine's ways on the targets, and prints a
# line for each; answers 1 when the engine was at fault
compare() {
  local desk=$1 hows=$2 shown home rest control how v failed=0 label
  shift 2
  label="$(printf '%s + ' "$@")"
  label=${label% + }
  read -r shown home rest <<< "$(run_case xdg "$desk" "$@")"
  control=$shown
  [ "$home" = yes ] && control=no
  printf '%-16s [%s] %s: shown %s, home shown %s; %s\n' "xdg-open" "$desk" "$label" "$shown" "$home" "$rest"
  for how in $hows; do
    read -r shown home rest <<< "$(run_case "$how" "$desk" "$@")"
    v=$(verdict "$shown" "$home" "$control")
    case $v in FAILED*) failed=1 ;; esac
    printf '%-16s [%s] %s: shown %s, home shown %s: %s; %s\n' \
      "launch ${how#engine-}" "$desk" "$label" "$shown" "$home" "$v" "$rest"
  done
  return $failed
}

inner() {
  openbox > /dev/null 2>&1 &
  sleep 2
  home_name=$(basename "$HOME")
  local failed=0 desk
  # 1. Images, under each desktop name
  for desk in "" LXDE-pi labwc:wlroots; do
    compare "$desk" "engine-document engine-url" "$HOME/Images" || failed=1
  done
  # 2. a space and accented letters
  compare "" "engine-document engine-url" "$HOME/My Pictures" || failed=1
  compare "" "engine-document engine-url" "$HOME/Téléchargements" || failed=1
  # 3. a second launch while the first window is open
  compare "" "engine-document engine-url" "$HOME/Images" "$HOME/My Pictures" || failed=1
  # 4. a file:// URL (xdg-open takes it too)
  local shown home rest
  read -r shown home rest <<< "$(run_case engine-url "" "file://$HOME/Images")"
  if [ "$shown" = yes ] && [ "$home" = no ]; then
    printf '%-16s [] file://%s: passed; %s\n' "launch url" "$HOME/Images" "$rest"
  else
    printf '%-16s [] file://%s: FAILED: shown %s, home shown %s; %s\n' "launch url" "$HOME/Images" "$shown" "$home" "$rest"
    failed=1
  fi
  return $failed
}

main() {
  local root=$1 out=$2
  mkdir -p "$out"
  out=$(cd "$out" && pwd)
  work=$(mktemp -d)
  engine=$(standalone_engine "$root") || { echo "::error::no standalone engine for $(uname -m) in $root"; return 1; }
  for tool in xvfb-run openbox xwininfo xdg-open dbus-run-session pcmanfm; do
    command -v "$tool" > /dev/null || { echo "::error::launch folder check: $tool is not installed"; return 1; }
  done
  mkdir -p "$HOME/Images" "$HOME/My Pictures" "$HOME/Téléchargements"
  # the cases run in this script again, under their own screen and session
  # bus (xvfb-run is a POSIX sh script, which passes no bash functions on)
  (cd "$HOME" && LC_ALL=C.UTF-8 OXT_LAUNCH_ENGINE=$engine OXT_LAUNCH_WORK=$work \
     dbus-run-session -- xvfb-run -a -s "-screen 0 1280x1024x24 -nolisten tcp" \
     bash "$here/launch_folder_check.sh" --inner) > "$out/launch-folder.txt" 2> "$out/launch-folder-stderr.txt"
  local status=$?
  cat "$out/launch-folder.txt"
  cp "$work"/*.txt "$out/" 2>/dev/null
  rm -rf "$work"
  if [ $status -ne 0 ] && ! grep -q FAILED "$out/launch-folder.txt"; then
    echo "::error title=launch document on a folder::the check did not run (see launch-folder-stderr.txt)"
    tail -n 20 "$out/launch-folder-stderr.txt"
    return 1
  fi
  if [ $status -ne 0 ]; then
    echo "::error title=launch document on a folder::the engine did not open a folder that xdg-open opens (see above)"
    return 1
  fi
  if grep -q "the system's" "$out/launch-folder.txt"; then
    echo "::warning title=launch document on a folder::this system's xdg-open does not open a folder either (see above)"
  fi
  return 0
}

if [ "${BASH_SOURCE[0]}" = "$0" ]; then
  if [ "${1:-}" = --inner ]; then
    engine=$OXT_LAUNCH_ENGINE
    work=$OXT_LAUNCH_WORK
    inner
    exit $?
  fi
  [ $# -eq 2 ] || { echo "usage: $0 <program folder> <output folder>" >&2; exit 2; }
  main "$@"
  exit $?
fi
