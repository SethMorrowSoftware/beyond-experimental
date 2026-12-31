# The engine's names

The classes, functions, constants and macros of the engine begin with
`OXT`. They began with `MC` until 0.2.10, for MetaCard, the program whose
engine this was in the 1990s:

| Before | Now |
| --- | --- |
| `MCStack`, `MCStringRef`, `MCStringCopy()` | `OXTStack`, `OXTStringRef`, `OXTStringCopy()` |
| `kMCTrue`, `__MCString`, `MC_DLLEXPORT` | `kOXTTrue`, `__OXTString`, `OXT_DLLEXPORT` |
| `MCscreen`, `MCS_open()`, `MCU_strtol()` | `OXTscreen`, `OXTS_open()`, `OXTU_strtol()` |
| the files `mcstring.h`, `mcio.cpp`, `MCBlock.h`, `revbuild.h` | `oxtstring.h`, `oxtio.cpp`, `OXTBlock.h`, `oxtbuild.h` |
| the Mac's Objective-C classes `com_runrev_livecode_MCWindow`, `com_livecode_MCObjcDelegate` | `OXTWindow`, `OXTObjcDelegate` |

The rule has no exceptions but those below, so a name in an old bug
report, a crash report or LiveCode Community's source is found by reading
`OXT` for its `MC`. Nothing else changed with it: the functions are the
same, and the machine code is.

## What keeps its old name

Other people's work knows some of the names, and it goes on working.

- **The functions that an extension can find by name.** A compiled xTalk
  Builder extension has `MCStringGetLength` and the like written in it.
  The engine and lc-run offer about 1,600 such functions by both names,
  on Linux, Windows, macOS and Android. `engine/old-names.txt` lists the
  old ones, and the linker makes them second names of the same functions
  (`engine/old-names.gyp`). A function that is new has one name, and is
  not added to the list. When one is removed, its line in the list goes
  too, or the linker stops with "undefined". In a browser it is the table
  in `engine/src/em-externals.cpp`, which has the old names only.
- **The handlers of the standard modules** (`engine/src/*.lcb`,
  `libscript/src/*.lcb`), `MCCanvasFillPath` for one. They are in every
  compiled extension that uses Builder's own syntax, so a widget compiled
  with new ones would not load in an engine from before, nor in
  HyperXTalk or LiveCode 9.6.3. `lc-compile` writes the C++ that calls the
  function by its new name (`FunctionOfBuiltin` in
  `toolchain/lc-compile/src/emit.cpp`). For the same reason an
  extension's source should bind to the old name of a function that has
  one: it then works in all of them.
- **What externals export**, `MCExternalInitialize` and its two fellows,
  and `MCCustomPrinterCreate` and `MCBrowserCefCreateFactory` of our own
  libraries.
- **Three types in `libexternal/include/revolution/external.h`**, which
  has both names of them.
- **The Mac's class of an application**, `com_runrev_livecode_MCApplication`,
  beside the new `OXTApplication`: the Info.plist of an application that was
  built before names it.
- **`com_runrev_livecode_nativeViewId`** and the three methods like it, by
  which an external's view and the window that it is in know each other on a
  Mac (`engine/src/mac-window.mm`, `revbrowser/src/osxbrowser.mm`).
- **Text that something outside the engine sees**: the names of the
  windows' classes on Windows, `MCPATH` and `MCNOFILES` in the
  environment, and what scripts can read.

A line with the words "an old name, kept" in a comment is left alone by
the script below.

## Words of the script language

The engine's own properties that begin with `rev` have a second word that
begins with `oxt`: `the oxtAvailableHandlers` is `the
revAvailableHandlers`. Both are in `engine/src/lextable.cpp`, with the
same number, and the old one stays for good. The Dictionary has the entry
under the new word, and the old one is its synonym.

- A script that is to run in an older version or another xTalk engine too
  has to use the old word. There the new one gives empty (`the
  oxtAvailableHandlers of me`), or the script does not compile (`the
  oxtLicenseInfo`).
- A widget has such a property as a custom one, or not at all, and it goes
  on having it by its old name (`lookup_name_for_prop` in
  `exec-interface-widget.cpp`).
- `mcEncrypt`, `revRelicense` and `revRuntimeBehaviour` do nothing any more
  and have no new word. `exit to metacard` has one from long ago, `exit to
  top`. The `mci` of `mciSendString` is Windows' Media Control Interface.
- A new word of the engine takes its name from scripts: they cannot declare
  a variable by it. So it begins with `oxt`, and `tests/lcs/core/engine/oxt-words`
  fails if a word for a command or a function begins like that, which would
  take the name of a handler.

## Merging source that has the old names

OXT-Beyond's main branch has the old names, and so has a branch that was
started before the change. `git merge` alone would find a conflict in every
line with a name in it that both sides changed, and new lines would bring
old names back. `tools/rename_engine_names.py` made the change, and makes
it on what is merged too:

```sh
git fetch beyond main
python3 tools/rename_engine_names.py --merge beyond/main
# settle the conflicts, if there are any
git commit
```

It gives the result and the conflicts that `git merge --no-commit` would
have given if both sides had had the new names from the start.
`tools/ci/sync_beyond_main.py`, which keeps `main` up to date with
OXT-Beyond's, merges this way.

A branch of your own from before the change gets the new names first:

```sh
git show origin/main:tools/rename_engine_names.py > ../rename.py
python3 ../rename.py .
git commit -am "Give the engine's names their new form"
python3 ../rename.py --merge origin/main .
git commit
```

For code taken from LiveCode Community or HyperXTalk, copy it in and run
`python3 tools/rename_engine_names.py`. It leaves what has the new names
as it is. CI fails if a source has old ones
(`tools/ci/tests/test_engine_names.py`).

## Who changed a line

The commits that only renamed are in `.git-blame-ignore-revs`. GitHub
leaves them out by itself; for your own clone:

```sh
git config blame.ignoreRevsFile .git-blame-ignore-revs
```
