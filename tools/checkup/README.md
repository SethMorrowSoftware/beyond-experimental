# Beyond Checkup

A stack that anybody can run to find out how OXT-Beyond does on their
computer, and to tell us. In about a minute it checks the installation,
runs the engine's own tests, looks at text and fonts, watches whether
messages come on time, and times scripts, drawing, files, SQLite and the
start of an engine. It ends in a report that the person reads, takes out of
it what they do not want to share, and saves as a file to attach to a post
on the [OpenXTalk forum](https://openxtalk.org/forum/).

When something is wrong, "Report on GitHub..." opens a new issue in the
browser that says what was found, in the repository of the program that runs.
The whole report is on the clipboard then, for the user to paste into it: it
is too long for an address. They read the issue there and create it, or do not.

**Nothing is sent anywhere** by the stack, and nothing of the user's is opened, changed
or read. What the checkup writes is in a folder of its own in the temporary
folder, which it takes away again.

| File | What it is |
| --- | --- |
| [checkup.livecodescript](checkup.livecodescript) | The stack's script: the checks and the report |
| [card.livecodescript](card.livecodescript) | The window, both of its cards |
| [runner.livecodescript](runner.livecodescript) | What the hidden engines run: the tests, and most benchmarks |
| [tests.txt](tests.txt) | The files of `tests/lcs` that run on people's computers |
| [benchmarks.txt](benchmarks.txt) | What is timed, and the times that count as 100 |
| [build_checkup.py](build_checkup.py), [build-checkup.livecodescript](build-checkup.livecodescript) | Make `Beyond Checkup.oxtstack` |
| [collect.py](collect.py) | Makes one table of many reports |

## Making the stack

```
python3 tools/checkup/build_checkup.py --engine <development engine> --out "Beyond Checkup.oxtstack"
```

The stack has the tests of one version of OXT-Beyond in it, and runs them in
that version only: in another it says so and does the rest. To make one for a
release, give its tests with `--tests-from` (a checkout of its tag). The
Linux build makes the stack for its own version and uploads it as
`beyond-checkup`.

In an IDE that runs from a checkout of the repository, whose folders have no
runtimes, the tests run in the standalone engine that was built with it.

## What it checks

| Part | How | Good, worth a look, or a problem |
| --- | --- | --- |
| Installation | Every script of the IDE is compiled in a second engine ([ide-compile-check](../ci/ide-compile-check.livecodescript)), and the folders are looked for | A problem when a script does not compile, or a folder is missing |
| Engine tests | The files of tests.txt, in up to four engines without windows. A test that fails is tried again in an engine of its own | A problem when a test fails both times, or an engine ends or hangs in it. The failures that the builds know are only counted |
| Text and fonts | A letter of each of 19 writing systems is drawn, and compared with the box that is drawn for a letter no font has. A line of text is drawn and its width compared with the width measured | A problem when Latin or Greek cannot be shown, or text is wider than measured. Worth a look when another writing system cannot be shown |
| Responsiveness | For three seconds, how late a message comes that was asked for in 20 ms, and whether another is overdue then | Worth a look when something is overdue 80% of the time (this stopped the mouse on Windows in 0.2.10-experimental.3), or messages are late |
| Speed | 24 benchmarks, each five times; the median counts | No verdict: an index, 100 being a desktop PC with a Ryzen 5 3500 |

The tests run in engines of their own so that one that ends the engine does
not end the IDE with somebody's work in it. Such an engine has no windows, and
sees no screen and few fonts, so the checks of text and of responsiveness run
in the IDE itself.

Put a file into tests.txt only when all of its tests leave the computer alone:
the list says what that means, and `tools/ci/tests/test_checkup.py` looks for
the words that would do otherwise.

## The report

Plain text: sections in brackets with their state, and lines of a name, a tab
and a value. It holds the versions of OXT-Beyond, the system, the processor,
the screens, how dates are written and how many fonts there are, and what each
check found.

It holds no name of the user or the computer, and a path in the home folder
begins with `~`. The names of stacks that keep the engine busy, the list of
fonts, a picture of the text sample, the user's own words and their name on
the forum go in only when they ask for that.

To read many of them, put them into a folder:

```
python3 tools/checkup/collect.py <folder> --csv reports.csv
```

or read them from the issues on GitHub (with `gh`), or both:

```
python3 tools/checkup/collect.py --github SethMorrowSoftware/beyond-experimental
```

It prints a line for each report, and below them each test that failed for
somebody, on how many computers and on which systems.

## Its own checks

- `tests/lcs/checkup` tests what a report and an issue say and do not say.
- `tools/ci/tests/test_checkup.py` checks the source, the check below and
  collect.py.
- `tools/ci/checkup_check.py` makes the stack and runs it from beginning to
  end, as the Windows, macOS and Linux builds do with the package they made. It
  starts it from a folder that nobody may write to, as an IDE that was started
  from its own folder in Program Files does.
  With a folder in `OXT_CHECKUP_OUT` the stack starts by itself, writes its
  report there and quits. Of the two Macs one is light and one is dark.

The checkup's scripts are plain LiveCode 9 script: the stack opens in LiveCode
Community 9 and OpenXTalk Lite too.
