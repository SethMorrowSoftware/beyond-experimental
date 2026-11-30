#!/usr/bin/env python3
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

"""The Core download and the components of OXT-Beyond Experimental: what a
person can leave out when they install it, and add later from the IDE
(Tools > Components...).

A full download (what every release has had) carries the standalone
runtimes of every platform it can build for and the xTalk Suite
extensions. A Core download is the same program with only its own
platform's runtime and none of the xTalk Suite extensions: the IDE, the
dictionary, the guides, LiveCode's own extensions and externals are all
there, and it builds standalones for the computer it runs on. The rest is
on the release as components, each one file, which the Components window
downloads, checks and installs into the user's own folders:

  a runtime pack     the runtime of one build target, laid out as the
                     program's Runtime folder holds it, installed into
                     revEnvironmentUserRuntimePackPath() ("<user Runtime
                     folder>/<version>"), where the standalone builders
                     look after the program's Runtime folder
                     (ide-support/revsblibrary.livecodescript
                     revSBRuntimeRootFor);
  an extension pack  one xTalk Suite member's extensions, each an .lce
                     package, which the IDE installs as the Extension
                     Manager installs any .lce (revIDEExtensionInstall).

Subcommands:

  core --platform P --stage DIR --out DIR
      Writes the Core layout of the full layout DIR (package.py's
      OXT-Beyond-<version> folder of platform P, after it is staged and,
      on macOS, before or after it is signed: sign the Core again) as
      <out>/OXT-Beyond-<version>, replacing it. Every file is copied with
      its mode and links, except what CORE leaves out (core_keeps), and
      Extensions/XTALK-COMPONENTS.txt is written: what the missing
      extensions were and the handlers each one gives a script (CATALOG),
      so that the IDE can say which of them a stack uses.

  packs --version V --artifacts DIR --out DIR
      Writes every component of release V from the full packages in DIR,
      laid out as the release workflow downloads its artifacts (one
      folder an artifact, named after it: SOURCES), into --out with its
      SHA256SUMS: the runtime packs (RUNTIME_PACKS), the extension packs
      (one an xTalk member, from the Windows package, whose extensions
      carry every platform's libraries and, beside the Windows ones, the
      Visual C++ runtime: EXTENSIONS_FROM) and the index the Components
      window reads, <root>-components.txt (INDEX). Each pack is the
      bytes of a full package's files: a component installed is what a
      full download installs.

  names --version V
      Prints the names of the files packs writes, one a line (what
      tools/ci/release_assets.py lists for the artifact
      OXT-Beyond-components).

The index (format 1) is UTF-8 text with LF line endings: lines starting
with "#" are comments; "format<TAB>1" and "version<TAB><V>" come first;
then one line a component, its fields separated by tabs:

  kind      "runtime" or "extension"
  id        windows-x86-64, ..., or the member's name in lower case
  title     what the window shows
  file      the pack's file name on the release
  size      its size in bytes
  sha256    its SHA-256, 64 lower-case hex digits
  contents  runtime: the folder under a Runtime folder
            ("Windows/x86-64"); extension: the ids of its extensions in
            the order they are installed, separated by commas
  requires  extension: the other members (ids) it needs, separated by
            commas, or empty

Every pack holds PACK.txt (the same format: "format", "version", "kind",
"id", then for a runtime pack "folder<TAB><folder>" and "mode<TAB><octal>
<TAB><path>" for each file that is executable, which the IDE sets again
on macOS and Linux, as revZip keeps no modes; for an extension pack
"lce<TAB><file>.lce<TAB><extension id>", in install order) and its files:
a runtime pack the runtime folder's files under that folder, an extension
pack its .lce files. A pack holds no folder entries and no links (a link
in a runtime folder is refused), and its entries are sorted, so that it
is the same bytes from the same packages. An .lce holds the extension
folder's files at its root, as the IDE's extensionValidateLCEPackage
wants it (a first entry that is a folder is refused there).

Only the Python 3 standard library is used.
"""

import argparse
import collections
import hashlib
import io
import os
import re
import shutil
import stat
import sys
import tarfile
import time
import xml.etree.ElementTree as ET
import zipfile

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import package  # noqa: E402
import xtalk_extensions  # noqa: E402

FORMAT = 1
PACK_TXT = 'PACK.txt'
INDEX_SUFFIX = '-components.txt'
SUMS = 'SHA256SUMS'
ARTIFACT = 'OXT-Beyond-components'
# In a Core layout's tools folder: the xTalk Suite extensions it leaves
# out and the handlers each one gives a script (see catalog)
CATALOG = 'Extensions/XTALK-COMPONENTS.txt'
CATALOG_FORMAT = 1

# The full packages packs reads, by the platform of the release artifact
# OXT-Beyond-<platform> that holds it: the file after "<root>"
SOURCES = collections.OrderedDict([
    ('win-x86_64', '-win-x86_64-portable.zip'),
    ('linux-x86_64', '-linux-x86_64.tar.xz'),
    ('linux-arm64', '-linux-arm64.tar.xz'),
])

# The runtime packs: (id, title, the package it is taken from, its folder
# under the Runtime folder). Each is what a full download has for that
# target: the Windows ones from the Windows package (x86-64 built from
# the release's commit, x86-32 from the runtimes asset), the Linux x86
# ones, Android's and the web runtime from the Linux x86_64 package
# (x86-64 built from the commit, the others from the runtimes asset and
# web.yml, the same in every package), and Linux arm64's from the arm64
# package, the one full download that has it. macOS has none: only the
# macOS package has the Mac runtimes, and a Core for macOS keeps them.
RUNTIME_PACKS = (
    ('windows-x86-64', 'Windows (64-bit)', 'win-x86_64', 'Windows/x86-64'),
    ('windows-x86-32', 'Windows (32-bit)', 'win-x86_64', 'Windows/x86-32'),
    ('linux-x86-64', 'Linux (64-bit)', 'linux-x86_64', 'Linux/x86-64'),
    ('linux-x86-32', 'Linux (32-bit)', 'linux-x86_64', 'Linux/x86-32'),
    ('linux-arm64', 'Linux (ARM 64-bit)', 'linux-arm64', 'Linux/arm64'),
    ('android', 'Android', 'linux-x86_64', 'Android'),
    ('web', 'Web (HTML5)', 'linux-x86_64', 'Emscripten/js'),
)
# The package the extension packs are taken from: every package carries
# every platform's libraries of the xTalk Suite extensions, and only the
# Windows one adds the Visual C++ runtime DLLs that enetxt and box2dxt
# need beside their Windows libraries (code/x86_64-win32, code/x86-win32),
# so the Windows package's copy serves every computer: on Windows it is
# what the full download installs, and elsewhere it has those DLLs too,
# which only a Windows standalone built there uses
EXTENSIONS_FROM = 'win-x86_64'

# What a Core layout keeps of the tools folder's Runtime folder, besides
# its platform's own runtimes: the sample icons that the standalone
# builder gives a Windows application on any platform
# (revsaveasstandalone.livecodescript, "Sample Icons"), which every
# package has (package.py, WINDOWS_ONLY_IDE_FILES)
CORE_RUNTIME_KEEP = re.compile(r'^Runtime/Windows/[^/]+/Support/Sample Icons(/|$)')

# A component's id and an extension's id, as the IDE checks them too
ID_RE = re.compile(r'^[a-z0-9][a-z0-9-]*$')
EXTENSION_ID_RE = re.compile(r'^[A-Za-z0-9][A-Za-z0-9._-]*$')
HANDLER_RE = re.compile(r'^[A-Za-z_][A-Za-z0-9_]*$')
# A script library's handlers that a stack can call: not private, and not
# the messages the IDE sends it
LCS_HANDLER = re.compile(r'^[ \t]*(?:on|command|function|getProp|setProp)[ \t]+([A-Za-z_][A-Za-z0-9_]*)', re.M | re.I)
LCS_NOT_CALLED = frozenset(('extensioninitialize', 'extensionfinalize', 'librarystack', 'releasestack'))


class ComponentError(Exception):
    pass


def package_root(version):
    return '%s-%s' % (package.PRODUCT, version)


def runtime_pack_name(version, pack_id):
    return '%s-runtime-%s.zip' % (package_root(version), pack_id)


def extension_pack_name(version, pack_id):
    return '%s-extension-%s.zip' % (package_root(version), pack_id)


def index_name(version):
    return package_root(version) + INDEX_SUFFIX


def member_id(member):
    return member['name'].lower()


def members(manifest=None):
    """[(member, [its extensions in install order])], in manifest order."""
    data = xtalk_extensions.load_manifest(manifest or xtalk_extensions.DEFAULT_MANIFEST)
    order = [e['id'] for _, e in xtalk_extensions.dependency_order(data)]
    out = []
    for m in data['members']:
        exts = sorted(m['extensions'], key=lambda e: order.index(e['id']))
        out.append((m, exts))
    return out


def member_requires(groups):
    """{member id: [the other members its extensions require]}"""
    owner = {}
    for m, exts in groups:
        for e in exts:
            owner[e['id'].lower()] = member_id(m)
    out = {}
    for m, exts in groups:
        need = []
        for e in exts:
            for r in e.get('requires', []):
                o = owner.get(r.lower())
                if o and o != member_id(m) and o not in need:
                    need.append(o)
        out[member_id(m)] = need
    return out


def names(version, groups=None):
    """The files packs writes, in the order it lists them (SHA256SUMS
    last); groups as members() gives them (the default)."""
    out = [runtime_pack_name(version, p[0]) for p in RUNTIME_PACKS]
    out += [extension_pack_name(version, member_id(m)) for m, _ in (groups if groups is not None else members())]
    return out + [index_name(version), SUMS]


def suffixes(groups=None):
    """The names of names() after "<root>" ("-runtime-web.zip"), without
    SHA256SUMS: the row of tools/ci/release_assets.py's ASSETS for the
    artifact OXT-Beyond-components."""
    root = package_root('0')
    return tuple(n[len(root):] for n in names('0', groups)[:-1])


################################################################################
#
# The Core layout
#

def own_runtimes(plat):
    """The tools-relative Runtime folders a platform's own build makes
    ("Runtime/Windows/x86-64")."""
    return tuple(r['folder'] for r in plat.runtimes)


def core_keeps(rel, own, xtalk_folders):
    """Whether a Core layout keeps rel, a path relative to the tools
    folder (with "/"): everything but the Runtime folder's runtimes of
    other platforms (Windows, Linux, Android, the web) and the xTalk Suite
    extensions with their list, XTALK-EXTENSIONS.txt."""
    if rel == 'Runtime' or rel.startswith('Runtime/'):
        if rel == 'Runtime':
            return True
        for folder in own:
            if rel == folder or rel.startswith(folder + '/') or folder.startswith(rel + '/'):
                return True
        if CORE_RUNTIME_KEEP.match(rel):
            return True
        # a folder above a kept one ("Runtime/Windows", "Runtime/Windows/x86-32/Support")
        m = re.match(r'^(Runtime/Windows(/[^/]+(/Support)?)?)$', rel)
        return m is not None
    if rel == 'Extensions/' + xtalk_extensions.STAMP_NAME:
        return False
    parts = rel.split('/')
    if len(parts) >= 2 and parts[0] == 'Extensions' and parts[1] in xtalk_folders:
        return False
    return True


def lcb_handlers(manifest_xml):
    """The public handlers an LCB library's manifest.xml names."""
    root = ET.fromstring(manifest_xml)
    out = []
    for h in root.iter('handler'):
        n = h.get('name') or ''
        if HANDLER_RE.match(n) and n not in out:
            out.append(n)
    return out


def lcs_handlers(text):
    """The handlers of a script library that a stack can call."""
    out = []
    for n in LCS_HANDLER.findall(text):
        if n.lower() in LCS_NOT_CALLED or n in out:
            continue
        out.append(n)
    return out


def extension_handlers(folder, e):
    """The handlers extension e (an entry of the xTalk manifest) gives a
    script, read from its built folder."""
    if e['kind'] == 'lcb':
        with open(os.path.join(folder, 'manifest.xml'), 'rb') as f:
            return lcb_handlers(f.read())
    scripts = sorted(n for n in os.listdir(folder) if n.lower().endswith('.livecodescript'))
    if len(scripts) != 1:
        raise ComponentError('%s: expected one script library, found %s' % (folder, scripts or 'none'))
    with open(os.path.join(folder, scripts[0]), encoding='utf-8', errors='replace') as f:
        return lcs_handlers(f.read())


def catalog(tools_dir, groups):
    """The text of CATALOG for the extensions that tools_dir/Extensions
    has (the full layout's): format 1, then one line an extension:
    "extension<TAB>member id<TAB>member title<TAB>extension id<TAB>
    handler,handler,...". A stack that names one of the handlers uses
    the extension (the IDE checks every word of its scripts, as the
    standalone builder's search for inclusions does)."""
    lines = ['# The xTalk Suite extensions this Core download leaves out, and the handlers each one',
             '# gives a script (tools/oxt/components.py). Tools > Components... installs them.',
             'format\t%d' % CATALOG_FORMAT]
    for m, exts in groups:
        for e in exts:
            folder = os.path.join(tools_dir, 'Extensions', e['folder'])
            if not os.path.isdir(folder):
                raise ComponentError('the full layout has no Extensions/%s (%s)' % (e['folder'], m['name']))
            handlers = extension_handlers(folder, e)
            lines.append('\t'.join(('extension', member_id(m), m['name'], e['id'], ','.join(handlers))))
    return '\n'.join(lines) + '\n'


def _copy_entry(src, dst):
    st = os.lstat(src)
    if stat.S_ISLNK(st.st_mode):
        os.symlink(os.readlink(src), dst)
    else:
        shutil.copy2(src, dst)


def write_core(plat, stage, out_parent, groups=None, log=print):
    """Writes the Core layout of the full layout stage; returns its path."""
    stage = os.path.abspath(stage)
    root = os.path.basename(stage)
    if not re.match(r'^%s-[0-9A-Za-z][0-9A-Za-z.+_-]*$' % re.escape(package.PRODUCT), root):
        raise ComponentError('%s is not an %s-<version> folder' % (stage, package.PRODUCT))
    tools_rel = plat.tools.rstrip('/')
    tools_dir = os.path.join(stage, *tools_rel.split('/')) if tools_rel else stage
    if not os.path.isdir(os.path.join(tools_dir, 'Toolset')):
        raise ComponentError('%s has no %sToolset: not a %s layout' % (stage, plat.tools, plat.name))
    groups = groups if groups is not None else members()
    xtalk = {e['folder'] for _, exts in groups for e in exts}
    text = catalog(tools_dir, groups)
    own = own_runtimes(plat)
    out_parent = os.path.abspath(out_parent)
    dest = os.path.join(out_parent, root)
    if dest == stage or stage.startswith(dest + os.sep) or dest.startswith(stage + os.sep):
        raise ComponentError('--out %s must not be the full layout or a folder of it, or hold it' % out_parent)
    if os.path.lexists(dest):
        shutil.rmtree(dest)
    os.makedirs(out_parent, exist_ok=True)
    left = collections.Counter()
    kept = 0
    prefix = (tools_rel + '/') if tools_rel else ''
    for here, dirs, files in os.walk(stage):
        rel_here = os.path.relpath(here, stage).replace(os.sep, '/')
        rel_here = '' if rel_here == '.' else rel_here
        os.makedirs(os.path.join(dest, *rel_here.split('/')) if rel_here else dest, exist_ok=True)
        shutil.copystat(here, os.path.join(dest, *rel_here.split('/')) if rel_here else dest)
        keep_dirs = []
        for d in sorted(dirs):
            rel = (rel_here + '/' + d) if rel_here else d
            src = os.path.join(here, d)
            if os.path.islink(src):
                files.append(d)
                continue
            if rel.startswith(prefix) or rel == tools_rel:
                tr = rel[len(prefix):] if rel != tools_rel else ''
                if tr and not core_keeps(tr, own, xtalk):
                    left[tr + '/'] += 1
                    continue
            keep_dirs.append(d)
        dirs[:] = keep_dirs
        for n in sorted(files):
            rel = (rel_here + '/' + n) if rel_here else n
            if rel.startswith(prefix):
                tr = rel[len(prefix):]
                if not core_keeps(tr, own, xtalk):
                    left[tr] += 1
                    continue
            _copy_entry(os.path.join(here, n), os.path.join(dest, *rel.split('/')))
            kept += 1
    cat = os.path.join(dest, *(prefix + CATALOG).split('/'))
    with open(cat, 'w', encoding='utf-8', newline='\n') as f:
        f.write(text)
    # (the folders whose copy got files after copystat keep the date the
    # full layout has: the catalog's folder is the one that changed)
    log('Core layout: %s (%d files)' % (dest, kept + 1))
    for what in sorted(left):
        log('  left out: %s' % what)
    return dest


################################################################################
#
# Reading the full packages
#

class Package(object):
    """The files of a full package under one top folder, by their path
    below it: {rel: (mode, mtime, reader)}, links refused when read."""

    def __init__(self, path):
        self.path = path
        self.top = None
        self.entries = collections.OrderedDict()
        if path.endswith('.zip'):
            self._zip = zipfile.ZipFile(path)
            for zi in self._zip.infolist():
                name = zi.filename.replace('\\', '/')
                if name.endswith('/'):
                    continue
                top, _, rel = name.partition('/')
                self._top(top)
                mode = (zi.external_attr >> 16) & 0o177777
                if stat.S_ISLNK(mode):
                    self.entries[rel] = ('link', zi)
                else:
                    self.entries[rel] = ('file', zi)
            self._tar = None
        elif path.endswith('.tar.xz'):
            self._zip = None
            self._tar = tarfile.open(path, 'r:xz')
            for ti in self._tar.getmembers():
                if ti.isdir():
                    continue
                top, _, rel = ti.name.partition('/')
                self._top(top)
                if ti.issym():
                    self.entries[rel] = ('link', ti)
                elif ti.isfile() or ti.islnk():
                    self.entries[rel] = ('file', ti)
        else:
            raise ComponentError('%s: not a .zip or .tar.xz' % path)

    def _top(self, top):
        if self.top is None:
            self.top = top
        elif top != self.top:
            raise ComponentError('%s: more than one top folder (%s, %s)' % (self.path, self.top, top))

    def under(self, folder):
        """[(rel below folder, entry)] sorted, for the files under folder."""
        pre = folder.rstrip('/') + '/'
        return sorted(((rel[len(pre):], e) for rel, e in self.entries.items() if rel.startswith(pre)),
                      key=lambda x: x[0])

    def read(self, entry):
        return self.read_all([entry])[0]

    def read_all(self, entries):
        """The bytes of each of entries, in their order.

        A .tar.xz is read once, forward, in the archive's own order. Going
        back in one decodes it again from its start, and file by file in a
        pack's order it went back for most files: a pack lists its files
        by name with letter case apart, the archive by name with letter
        case alike (package_dist.py), and a hard link's bytes are at the
        file it links to, mostly the IDE's own copy of a runtime's library,
        far before the runtime. Read that way, the packs took 20 of the
        60 minutes the release's publishing job has (0.2.8-experimental.2);
        read this way, the Linux x86-64 package's four take 90 seconds."""
        for kind, info in entries:
            if kind == 'link':
                raise ComponentError('%s: %s is a link, which a pack cannot hold' % (self.path, _name(info)))
        if self._zip is not None:
            return [self._zip.read(info) for _, info in entries]
        holders = [self._holder(info) for _, info in entries]
        data = {}
        for ti in sorted({t.name: t for t in holders}.values(), key=lambda t: t.offset_data):
            f = self._tar.extractfile(ti)
            if f is None:
                raise ComponentError('%s: %s cannot be read' % (self.path, ti.name))
            data[ti.name] = f.read()
        return [data[t.name] for t in holders]

    def _holder(self, info):
        """The member whose bytes info's are: itself, or the file a hard
        link links to."""
        if not info.islnk():
            return info
        try:
            target = self._tar.getmember(info.linkname)
        except KeyError:
            target = None
        if target is None or not target.isfile():
            raise ComponentError('%s: %s links to %s, which is not a file in it'
                                 % (self.path, info.name, info.linkname))
        return target

    def mode(self, entry):
        kind, info = entry
        if self._zip is not None:
            return (info.external_attr >> 16) & 0o7777
        if info.islnk():
            try:
                return self._tar.getmember(info.linkname).mode & 0o7777
            except KeyError:
                return info.mode & 0o7777
        return info.mode & 0o7777

    def date(self, entry):
        kind, info = entry
        if self._zip is not None:
            return info.date_time
        t = max(info.mtime, 315532800)
        return time.gmtime(t)[:6]

    def close(self):
        if self._zip is not None:
            self._zip.close()
        if self._tar is not None:
            self._tar.close()


def _name(info):
    return getattr(info, 'filename', None) or getattr(info, 'name', '?')


def _zipinfo(name, date, mode):
    zi = zipfile.ZipInfo(name, date_time=date)
    zi.compress_type = zipfile.ZIP_DEFLATED
    zi.create_system = 3
    zi.external_attr = ((stat.S_IFREG | (mode or 0o644)) & 0xFFFF) << 16
    return zi


class PackWriter(object):
    """A pack: no folder entries, entries in the order they are added."""

    def __init__(self, path):
        self.path = path
        self.tmp = path + '.part'
        self.z = zipfile.ZipFile(self.tmp, 'w', zipfile.ZIP_DEFLATED, compresslevel=9)

    def add(self, name, data, date=(2026, 1, 1, 0, 0, 0), mode=0o644):
        if name.startswith('/') or '\\' in name or '..' in name.split('/') or name.endswith('/'):
            raise ComponentError('%s: not a name a pack can hold: %r' % (self.path, name))
        self.z.writestr(_zipinfo(name, date, mode), data)

    def close(self):
        self.z.close()
        os.replace(self.tmp, self.path)

    def discard(self):
        try:
            self.z.close()
        finally:
            if os.path.exists(self.tmp):
                os.remove(self.tmp)


def pack_txt(version, kind, pack_id, lines):
    out = ['format\t%d' % FORMAT, 'version\t%s' % version, 'kind\t%s' % kind, 'id\t%s' % pack_id]
    return ('\n'.join(out + list(lines)) + '\n').encode('utf-8')


def write_runtime_pack(pkg, version, pack_id, folder, out):
    """The runtime pack of folder (under the package's Runtime folder).
    Returns the number of files."""
    files = pkg.under('Runtime/' + folder)
    if not files:
        raise ComponentError('%s has no Runtime/%s' % (pkg.path, folder))
    modes = []
    for rel, entry in files:
        if pkg.mode(entry) & 0o111:
            modes.append('mode\t%o\t%s/%s' % (pkg.mode(entry) & 0o777, folder, rel))
    w = PackWriter(out)
    try:
        w.add(PACK_TXT, pack_txt(version, 'runtime', pack_id, ['folder\t%s' % folder] + modes))
        data = pkg.read_all([entry for _, entry in files])
        for (rel, entry), d in zip(files, data):
            w.add(folder + '/' + rel, d, pkg.date(entry), pkg.mode(entry))
    except BaseException:
        w.discard()
        raise
    w.close()
    return len(files)


def lce_bytes(pkg, folder):
    """An .lce of the package's Extensions/<folder>: its files at the root."""
    files = pkg.under('Extensions/' + folder)
    if not files:
        raise ComponentError('%s has no Extensions/%s' % (pkg.path, folder))
    names = [rel for rel, _ in files]
    if 'manifest.xml' not in names:
        raise ComponentError('%s: Extensions/%s has no manifest.xml' % (pkg.path, folder))
    buf = io.BytesIO()
    with zipfile.ZipFile(buf, 'w', zipfile.ZIP_DEFLATED, compresslevel=9) as z:
        # manifest.xml first, then the rest in name order
        files = sorted(files, key=lambda x: (x[0] != 'manifest.xml', x[0]))
        for (rel, entry), d in zip(files, pkg.read_all([entry for _, entry in files])):
            z.writestr(_zipinfo(rel, pkg.date(entry), pkg.mode(entry)), d)
    return buf.getvalue()


def write_extension_pack(pkg, version, m, exts, out):
    w = PackWriter(out)
    lines = []
    try:
        for e in exts:
            lines.append('lce\t%s.lce\t%s' % (e['id'], e['id']))
        w.add(PACK_TXT, pack_txt(version, 'extension', member_id(m), lines))
        for e in exts:
            w.add(e['id'] + '.lce', lce_bytes(pkg, e['folder']))
    except BaseException:
        w.discard()
        raise
    w.close()
    return len(exts)


def sha256(path):
    h = hashlib.sha256()
    with open(path, 'rb') as f:
        for chunk in iter(lambda: f.read(1 << 20), b''):
            h.update(chunk)
    return h.hexdigest()


def write_packs(version, artifacts, out, groups=None, log=print):
    """Every component of release version from the full packages under
    artifacts; returns the index's lines (without its header). groups as
    members() gives them (the default)."""
    if not re.match(r'^[0-9A-Za-z][0-9A-Za-z.+_-]*$', version):
        raise ComponentError('not a version: %r' % version)
    root = package_root(version)
    groups = groups if groups is not None else members()
    requires = member_requires(groups)
    os.makedirs(out, exist_ok=True)
    pkgs = {}
    try:
        for plat, suffix in SOURCES.items():
            path = os.path.join(artifacts, 'OXT-Beyond-' + plat, root + suffix)
            if not os.path.isfile(path):
                raise ComponentError('no %s (the full package the components are taken from)' % path)
            pkgs[plat] = Package(path)
            if pkgs[plat].top != root:
                raise ComponentError('%s holds %s/, not %s/' % (path, pkgs[plat].top, root))
        rows = []
        for pack_id, title, plat, folder in RUNTIME_PACKS:
            name = runtime_pack_name(version, pack_id)
            path = os.path.join(out, name)
            n = write_runtime_pack(pkgs[plat], version, pack_id, folder, path)
            log('  %s: %d files of Runtime/%s (%s)' % (name, n, folder, plat))
            rows.append(('runtime', pack_id, title, name, os.path.getsize(path), sha256(path), folder, ''))
        for m, exts in groups:
            pack_id = member_id(m)
            name = extension_pack_name(version, pack_id)
            path = os.path.join(out, name)
            write_extension_pack(pkgs[EXTENSIONS_FROM], version, m, exts, path)
            log('  %s: %s' % (name, ', '.join(e['id'] for e in exts)))
            rows.append(('extension', pack_id, m['name'], name, os.path.getsize(path), sha256(path),
                         ','.join(e['id'] for e in exts), ','.join(requires[pack_id])))
    finally:
        for p in pkgs.values():
            p.close()
    index = os.path.join(out, index_name(version))
    with open(index, 'w', encoding='utf-8', newline='\n') as f:
        f.write(index_text(version, rows))
    sums = []
    for name in names(version, groups)[:-1]:
        sums.append('%s  %s' % (sha256(os.path.join(out, name)), name))
    with open(os.path.join(out, SUMS), 'w', encoding='utf-8', newline='\n') as f:
        f.write('\n'.join(sums) + '\n')
    return rows


def index_text(version, rows):
    lines = ['# The components of OXT-Beyond Experimental %s, which Tools > Components... installs'
             % version, '# (tools/oxt/components.py)', 'format\t%d' % FORMAT, 'version\t%s' % version]
    for row in rows:
        fields = [str(x) for x in row]
        for x in fields:
            if '\t' in x or '\n' in x or '\r' in x:
                raise ComponentError('a field of the index has a tab or a line break: %r' % x)
        lines.append('\t'.join(fields))
    return '\n'.join(lines) + '\n'


def parse_index(text):
    """{'format', 'version', 'components': [dict]} of an index (as the IDE
    reads it: tools/ci/tests/test_components.py holds the two to one
    format)."""
    out = {'format': None, 'version': None, 'components': []}
    for line in text.split('\n'):
        if not line or line.startswith('#'):
            continue
        f = line.split('\t')
        if f[0] in ('format', 'version') and len(f) == 2:
            out[f[0]] = f[1]
            continue
        if len(f) != 8 or f[0] not in ('runtime', 'extension'):
            raise ComponentError('not a line of the index: %r' % line)
        out['components'].append(dict(zip(('kind', 'id', 'title', 'file', 'size', 'sha256', 'contents',
                                           'requires'), f)))
    return out


def main(argv=None):
    ap = argparse.ArgumentParser(description='The Core download and the components of OXT-Beyond Experimental.')
    sub = ap.add_subparsers(dest='cmd', required=True)
    c = sub.add_parser('core', help='write the Core layout of a full layout')
    c.add_argument('--platform', required=True, choices=list(package.PLATFORMS))
    c.add_argument('--stage', required=True, help='the full layout, package.py\'s OXT-Beyond-<version> folder')
    c.add_argument('--out', required=True, help='the folder to write the Core OXT-Beyond-<version> folder in')
    c.add_argument('--github-output', action='store_true', help='write core-stage=<path> to $GITHUB_OUTPUT')
    p = sub.add_parser('packs', help='write the components of a release from its full packages')
    p.add_argument('--version', required=True)
    p.add_argument('--artifacts', required=True, help='the folder of the release\'s artifact folders')
    p.add_argument('--out', required=True)
    n = sub.add_parser('names', help='print the names of the files packs writes')
    n.add_argument('--version', required=True)
    args = ap.parse_args(argv)
    try:
        if args.cmd == 'core':
            dest = write_core(package.PLATFORMS[args.platform], args.stage, args.out)
            if args.github_output and os.environ.get('GITHUB_OUTPUT'):
                with open(os.environ['GITHUB_OUTPUT'], 'a', encoding='utf-8', newline='\n') as f:
                    f.write('core-stage=%s\n' % dest)
        elif args.cmd == 'packs':
            print('Components of %s:' % args.version)
            write_packs(args.version, args.artifacts, args.out)
        else:
            for name in names(args.version):
                print(name)
    except (ComponentError, OSError, tarfile.TarError, zipfile.BadZipFile, ET.ParseError,
            xtalk_extensions.XtalkError) as e:
        sys.stderr.write('error: %s\n' % e)
        return 1
    return 0


if __name__ == '__main__':
    sys.exit(main())
