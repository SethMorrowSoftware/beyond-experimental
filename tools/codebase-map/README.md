# The codebase map

One page that shows how OXT-Beyond fits together, for anyone about to
change it: the engine layer by layer, with every source file, what it
uses and what uses it, the IDE's stacks and libraries and the order the
message path searches them, the IDE's message bus and globals, the
extensions and the xTalk Suite members built into it, the build and CI,
the project's history, and a "what breaks if I change..." search over all
of it. It is on the GitHub Pages site at
`<site>/map/`, and the page's own "How it was made" view says how each
number is counted. A view has an address of its own (`map/#engine`), and
so has a file (`map/#impact/engine/src/stack.cpp`).

The workflow [pages.yml](../../.github/workflows/pages.yml) makes it from
the commit it checks out every time it builds the site (each release, or
by hand), so it is as new as the site. Making it is allowed to fail: the
site then goes up without it and the run's summary says so.

| File | What it does |
| --- | --- |
| [build_map.py](build_map.py) | reads the repository and its git history, xtalk-suite and the stack dumps, and writes `map-data.json`, `index.html` (the page for any web host) and `codebase-map.html` (the same page for a claude.ai Artifact) |
| [engine_layers.py](engine_layers.py) | the engine's source files: what each is about, which systems compile it, the layer it stands in, what it uses of the others, and the hosts by which a layer asks something of a higher one |
| [lcs.py](lcs.py) | the xTalk Script scanner: handlers, the names a script calls, `send` and `dispatch` targets, stack references, globals, front and back inserts, `start using`, the IDE message bus |
| [template.html](template.html) | the page; `build_map.py` puts the data in it |
| [make_dumps.sh](make_dumps.sh) | writes out the scripts of every binary IDE stack with a released engine and [ide-stack-dump.livecodescript](../oxt/ide-stack-dump.livecodescript) (headless, messages locked, nothing saved) |

Everything but the engine's layers is read as text: nothing is run, so a
link made at run time (a `send` to a name put together in a variable,
say) is not on the map. Without the stack dumps the binary stacks' scripts are left
out, and the page says which.

With the dumps, `build_map.py` also writes every object script of the
binary stacks as a file of its own, `out/stack-scripts/<stack
file>.bst/scripts/<name>.livecodescript`, and all of them in
`out/stack-scripts.zip`: the same files the repository keeps in
[stack-scripts/](../../stack-scripts/README.md), made by the same code
([tools/oxt/stack_scripts.py](../oxt/stack_scripts.py)). The site puts
them beside the page, and the page links each stack's scripts from its
impact view. The map leaves `stack-scripts/` out of its own count of
scripts, since those are the binary stacks' scripts again. `--engine-label` names the release whose engine made the dumps.

## The engine's layers

What the engine's source files need of each other is measured in a build,
from its object files ([engine_links.py](../ci/engine_links.py)).
`build-linux.yml` uploads that as the artifact `engine-links`, and
`pages.yml` gives the one of main's newest Linux build to `build_map.py`
(`--links`, with `--links-commit`). Without it the page has the engine's
files and what they include, but no layers, and says so.

The layers are worked out from that: each is named by one file (`LAYERS`
in `engine_layers.py`), and a file stands in the layer of the highest of
these that it needs, by way of others too. So nothing has to be kept up
to date when a file is added, moved or taken apart. What is written by
hand is the name and the description of each layer, and the words by which
a file's name says what it is about (`SUBJECTS`). When two layers come to
need each other again they are one on the page, and `build_map.py` says
which.

`python3 tools/codebase-map/engine_layers.py engine-links.json button.cpp`
prints the layers of a build and where a file stands, as every Linux
build's log has them.

## Making it on your own computer

Linux, Python 3 (PyYAML adds the CI view), a released Linux engine, and
a clone with its history (`--filter=blob:none` is enough; in a shallow
clone the oldest commit's files are left out of the churn, because git
cannot tell what it changed). For OXT-Beyond Experimental's map put
`beyond-experimental` in place of `OpenXTalk-Beyond`:

```sh
git clone --filter=blob:none https://github.com/SethMorrowSoftware/OpenXTalk-Beyond.git
git clone --depth 1 https://github.com/SethMorrowSoftware/xtalk-suite.git
gh release download <tag> --repo SethMorrowSoftware/OpenXTalk-Beyond --pattern '*-linux-x86_64-binaries.tar.xz'
tar -xJf OXT-Beyond-*-linux-x86_64-binaries.tar.xz
npm pack d3@7.9.0 && tar -xzf d3-7.9.0.tgz   # dist/d3.min.js: sha256 f2094bbf...b86539
# for the layers: main's newest engine-links from the runs of build-linux.yml, or of your own build
python3 OpenXTalk-Beyond/tools/ci/engine_links.py report \
    --build OpenXTalk-Beyond/build-linux-x86_64/livecode --json engine-links.json
bash OpenXTalk-Beyond/tools/codebase-map/make_dumps.sh OpenXTalk-Beyond linux-x86_64-bin/LiveCode-Community dumps
python3 OpenXTalk-Beyond/tools/codebase-map/build_map.py --beyond OpenXTalk-Beyond \
    --suite xtalk-suite --dumps dumps --links engine-links.json \
    --d3 package/dist/d3.min.js --out out
```

`out/index.html` is the whole page in one file, d3 and its licence
included, so it can go on any web host as it is (cPanel's `public_html`,
for example). Without `--d3` it loads d3 from cdnjs instead. `--since`
(default 2026-05-01) sets where the history starts. Two runs on the same
commit give the same page but for the time it was made.
