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

"""The Linux package extracted onto a folder that does not tell upper from
lower case and has no hard links (FAT, exFAT: a USB stick).

The engine OXT-Beyond and the launcher oxt-beyond differ only in case, so
such a folder keeps one of them, the last that tar extracts; and tar cannot
make the copies the package stores as hard links. 0.2.9 then left the
launcher alone, which refused to start (forum topic 2418), and the
standalone runtimes without 137 of their files (x86_64). Here
tools/oxt/package_dist.py writes the Linux tarball of a small stage that
has the package's shape (the engine twice, package.LINUX_SPARE_ENGINE; the
real launcher, Installer/linux/oxt-beyond; runtime copies of libraries), and
the tests check

  - the order and kinds of its entries: the engine's bytes stored under
    .oxt-beyond-engine, OXT-Beyond a hard link to it, the launcher after
    both, and linux/hard-links.txt listing every hard link;
  - extracted as on exFAT (each name over any earlier one that differs only
    in case, hard links not made), that the launcher starts the engine,
    copies the runtime files once, with their bytes and modes, and says
    so; and that a copy it cannot make is named and the engine starts
    anyway;
  - extracted as on ext4, that nothing changes: OXT-Beyond is the engine,
    the launcher starts it, and no file is copied;
  - that packaging refuses a stage whose engine would not survive.

A real exFAT volume needs root (or FUSE) to mount, which CI's unit tests do
not have; the extraction is modelled on what GNU tar does there, which was
observed on an exFAT volume (exfat-fuse) with the 0.2.9 nightly of
2026-12-23: "Cannot hard link to ...: Operation not permitted" for each
hard link, and the launcher in place of the engine.
"""

import collections
import os
import shutil
import stat
import subprocess
import sys
import tarfile
import tempfile
import unittest

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.normpath(os.path.join(HERE, '..', '..', '..'))
sys.path.insert(0, os.path.join(REPO, 'tools', 'oxt'))

import package  # noqa: E402
import package_dist  # noqa: E402

LAUNCHER = os.path.join(REPO, 'Installer', 'linux', 'oxt-beyond')
ROOT = 'OXT-Beyond-1.0'
BIG = package_dist.HARDLINK_MIN_SIZE + 100

# A stand-in engine: a shell script padded past HARDLINK_MIN_SIZE, so that
# the package stores it once, as the real engine is
ENGINE = ('#!/bin/sh\nprintf "ENGINE RAN: %s\\n" "$0"\nexit 0\n'
          + '#' * BIG + '\n')


def write(path, data, mode=0o644):
    os.makedirs(os.path.dirname(path), exist_ok=True)
    with open(path, 'wb') as f:
        f.write(data.encode('utf-8') if isinstance(data, str) else data)
    os.chmod(path, mode)


def base_env(**extra):
    env = {k: v for k, v in os.environ.items()
           if k not in ('LIVECODE_USE_CEF', 'OXT_BEYOND_SKIP_LIBRARY_CHECK', 'DISPLAY', 'WAYLAND_DISPLAY')}
    env['OXT_BEYOND_SKIP_LIBRARY_CHECK'] = '1'
    env.update(extra)
    return env


def run(cmd, **extra):
    proc = subprocess.run(cmd, env=base_env(**extra), stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
                          timeout=60)
    return proc.returncode, proc.stdout.decode('utf-8', 'replace')


@unittest.skipUnless(os.name == 'posix' and shutil.which('sh'), 'the launcher is a POSIX shell script')
class CaseInsensitiveFolder(unittest.TestCase):

    def setUp(self):
        # realpath: macOS's temporary folder is under a link (/var ->
        # /private/var), and the launcher reports the path with it followed
        self.tmp = os.path.realpath(tempfile.mkdtemp())
        self.addCleanup(shutil.rmtree, self.tmp)
        # A Linux stage holds OXT-Beyond and oxt-beyond side by side, which
        # a folder that does not tell case apart cannot (macOS's APFS by
        # default); package.py refuses to stage one there too
        # (unix_tree_problem)
        probe = os.path.join(self.tmp, 'Case')
        open(probe, 'w').close()
        insensitive = os.path.exists(os.path.join(self.tmp, 'case'))
        os.remove(probe)
        if insensitive:
            self.skipTest('the temporary folder does not tell upper from lower case, so it cannot hold a Linux stage')

    def stage(self, spare=True):
        stage = os.path.join(self.tmp, 'stage', ROOT)
        with open(LAUNCHER, encoding='utf-8') as f:
            launcher = f.read()
        files = {
            package.PRODUCT: (ENGINE, 0o755),
            'oxt-beyond': (launcher, 0o755),
            'linux/libraries.txt': ('# none\n', 0o644),
            'revsecurity.so': ('s' * BIG, 0o755),
            'Externals/CEF/libcef.so': ('c' * BIG, 0o755),
            'Runtime/Linux/x86-64/Support/revsecurity.so': ('s' * BIG, 0o755),
            'Runtime/Linux/x86-64/Externals/CEF/libcef.so': ('c' * BIG, 0o755),
            'Documentation/guides/images/a copy.png': ('p' * BIG, 0o644),
            'Documentation/guides/images/a.png': ('p' * BIG, 0o644),
            'Toolset/home.livecodescript': ('script "home"\n', 0o644),
        }
        if spare:
            files[package.LINUX_SPARE_ENGINE] = (ENGINE, 0o755)
        for rel, (data, mode) in files.items():
            write(os.path.join(stage, *rel.split('/')), data, mode)
        return stage

    def package(self, stage, hardlinks=True):
        out = os.path.join(self.tmp, 'p-%d.tar.xz' % len(os.listdir(self.tmp)))
        package_dist.write_package(package.PLATFORMS['linux-x86_64'], stage, out,
                                   package_dist.Levels(zip=1, xz=0), hardlinks, lambda *a: None)
        with tarfile.open(out) as tf:
            members = tf.getmembers()
            data = {m.name: tf.extractfile(m).read() for m in members if m.isfile()}
        return out, members, data

    def extract_case_insensitive(self, members, data):
        """What GNU tar leaves on exFAT: in member order, a file replaces
        any earlier one whose name differs only in case and keeps its own
        name; a hard link is not made. Returns the folder, in which every
        case variant of a surviving name is then made a hard link to it, so
        that a path in any case finds the same file, as there."""
        top = os.path.join(self.tmp, 'exfat')
        kept = {}
        for m in members:
            key = m.name.lower()
            if m.isdir():
                os.makedirs(os.path.join(top, *kept.get(key, m.name).split('/')), exist_ok=True)
                kept.setdefault(key, m.name)
                continue
            if m.islnk():
                continue
            old = kept.get(key)
            if old is not None:
                os.remove(os.path.join(top, *old.split('/')))
            kept[key] = m.name
            write(os.path.join(top, *m.name.split('/')), data[m.name], m.mode)
        for m in members:
            name = kept.get(m.name.lower())
            if name and name != m.name and not m.isdir():
                os.link(os.path.join(top, *name.split('/')), os.path.join(top, *m.name.split('/')))
        return os.path.join(top, ROOT)

    def test_entries(self):
        out, members, data = self.package(self.stage())
        names = [m.name[len(ROOT) + 1:] for m in members if m.name != ROOT]
        by_name = {m.name[len(ROOT) + 1:]: m for m in members}
        spare, engine = by_name[package.LINUX_SPARE_ENGINE], by_name[package.PRODUCT]
        self.assertTrue(spare.isfile())
        self.assertEqual(spare.size, len(ENGINE))
        self.assertTrue(engine.islnk())
        self.assertEqual(engine.linkname, ROOT + '/' + package.LINUX_SPARE_ENGINE)
        # the bytes first, then the link, then the launcher that a
        # case-insensitive folder writes over the link's name
        self.assertLess(names.index(package.LINUX_SPARE_ENGINE), names.index(package.PRODUCT))
        self.assertLess(names.index(package.PRODUCT), names.index('oxt-beyond'))
        # no other name differs from another only in case
        lower = collections.Counter(n.lower() for n in names)
        self.assertEqual([n for n, c in lower.items() if c > 1], ['oxt-beyond'])
        links = data[ROOT + '/' + package_dist.LINUX_HARD_LINKS].decode('utf-8').splitlines()
        self.assertEqual(sorted(links), sorted('%s\t%s' % (m.name[len(ROOT) + 1:], m.linkname[len(ROOT) + 1:])
                                               for m in members if m.islnk()))
        self.assertIn('%s\t%s' % (package.PRODUCT, package.LINUX_SPARE_ENGINE), links)
        self.assertIn('Runtime/Linux/x86-64/Externals/CEF/libcef.so\tExternals/CEF/libcef.so', links)
        self.assertIn('Documentation/guides/images/a.png\tDocumentation/guides/images/a copy.png', links)
        # the same stage packaged again is the same tarball
        again, _, _ = self.package(os.path.join(self.tmp, 'stage', ROOT))
        with open(out, 'rb') as a, open(again, 'rb') as b:
            self.assertEqual(a.read(), b.read())

    def test_exfat_starts_the_engine_and_copies_the_links(self):
        _, members, data = self.package(self.stage())
        app = self.extract_case_insensitive(members, data)
        launcher = os.path.join(app, 'oxt-beyond')
        # what the forum post met: OXT-Beyond is the launcher
        self.assertTrue(os.path.samefile(os.path.join(app, package.PRODUCT), launcher))
        missing = [m.name[len(ROOT) + 1:] for m in members if m.islnk()
                   and not os.path.exists(os.path.join(self.tmp, 'exfat', *m.name.split('/')))]
        self.assertIn('Runtime/Linux/x86-64/Support/revsecurity.so', missing)

        code, out = run([launcher, '-ui', 'x.livecodescript'])
        self.assertEqual(code, 0, out)
        self.assertIn('ENGINE RAN: %s/%s' % (app, package.LINUX_SPARE_ENGINE), out)
        self.assertIn('could not get as hard links', out)
        self.assertIn('copied %d files' % len(missing), out)
        for rel in missing:
            m = next(x for x in members if x.name == ROOT + '/' + rel)
            path = os.path.join(app, *rel.split('/'))
            with open(path, 'rb') as f:
                self.assertEqual(f.read(), data[m.linkname], rel)
            self.assertEqual(stat.S_IMODE(os.stat(path).st_mode), m.mode, rel)
        leftovers = [n for _, _, fs in os.walk(app) for n in fs if '.oxt-part' in n]
        self.assertEqual(leftovers, [])

        # once: the next start copies nothing
        code, out = run([launcher])
        self.assertEqual(code, 0, out)
        self.assertIn('ENGINE RAN', out)
        self.assertNotIn('cop', out)

    def test_a_copy_that_fails_is_named_and_the_engine_starts(self):
        _, members, data = self.package(self.stage())
        app = self.extract_case_insensitive(members, data)
        # a file where the copy's folder should be: the copy fails, for
        # root too (a read-only folder would not stop root)
        support = os.path.join(app, 'Runtime', 'Linux', 'x86-64', 'Support')
        self.assertEqual(os.listdir(support), [])
        os.rmdir(support)
        write(support, 'not a folder')
        code, out = run([os.path.join(app, 'oxt-beyond')])
        self.assertEqual(code, 0, out)
        self.assertIn('ENGINE RAN', out)
        self.assertIn('could not be copied', out)
        self.assertIn('Runtime/Linux/x86-64/Support/revsecurity.so', out)
        self.assertTrue(os.path.exists(os.path.join(app, 'Runtime', 'Linux', 'x86-64', 'Externals', 'CEF',
                                                    'libcef.so')))

    def test_ext4_is_as_before(self):
        out, _, _ = self.package(self.stage())
        top = os.path.join(self.tmp, 'ext4')
        os.makedirs(top)
        subprocess.run(['tar', '-xJf', out, '-C', top], check=True)
        app = os.path.join(top, ROOT)
        self.assertFalse(os.path.samefile(os.path.join(app, package.PRODUCT), os.path.join(app, 'oxt-beyond')))
        self.assertTrue(os.path.samefile(os.path.join(app, package.PRODUCT),
                                         os.path.join(app, package.LINUX_SPARE_ENGINE)))
        code, out = run([os.path.join(app, 'oxt-beyond')])
        self.assertEqual(code, 0, out)
        self.assertIn('ENGINE RAN: %s/%s\n' % (app, package.PRODUCT), out)
        self.assertNotIn('cop', out)

    def test_without_hard_links(self):
        _, members, data = self.package(self.stage(), hardlinks=False)
        self.assertFalse(any(m.islnk() for m in members))
        self.assertNotIn(ROOT + '/' + package_dist.LINUX_HARD_LINKS, data)
        app = self.extract_case_insensitive(members, data)
        code, out = run([os.path.join(app, 'oxt-beyond')])
        self.assertEqual(code, 0, out)
        self.assertIn('ENGINE RAN: %s/%s' % (app, package.LINUX_SPARE_ENGINE), out)

    def test_a_stage_without_the_spare_engine_is_refused(self):
        with self.assertRaises(package_dist.DistError) as cm:
            self.package(self.stage(spare=False))
        self.assertIn(package.LINUX_SPARE_ENGINE, str(cm.exception))


class Staged(unittest.TestCase):
    """package.py stages the engine under both names on Linux, and the
    other platforms' engines as before."""

    def test_windows_engine_as_before(self):
        for name in [n for n, p in package.PLATFORMS.items() if p.family == 'windows']:
            p = package.PLATFORMS[name]
            tmp = tempfile.mkdtemp()
            self.addCleanup(shutil.rmtree, tmp)
            pl = package.Planner(p, tmp)
            pl.repo = REPO
            write(os.path.join(tmp, *p.dev_engine.split('/')), 'engine', 0o755)
            for _, rel in p.engine_support:
                write(os.path.join(tmp, *rel.split('/')), 'support', 0o755)
            package.plan_engine(pl)
            targets = [it.target for it in pl.items]
            self.assertIn(p.engine, targets, name)
            self.assertNotIn(package.LINUX_SPARE_ENGINE, targets, name)
            self.assertFalse([t for t in targets if '/Contents/' in t], name)
            self.assertFalse([e for e in pl.problems if 'Contents' in e or 'Info.plist' in e], (name, pl.problems))

    def test_spare_engine_on_linux_only(self):
        linux = [n for n, p in package.PLATFORMS.items() if p.family == 'linux']
        self.assertIn('linux-arm64', linux)
        for name in linux:
            p = package.PLATFORMS[name]
            tmp = tempfile.mkdtemp()
            self.addCleanup(shutil.rmtree, tmp)
            pl = package.Planner(p, tmp)
            write(os.path.join(tmp, *p.dev_engine.split('/')), 'engine', 0o755)
            package.plan_engine(pl)
            engines = [it for it in pl.items if it.target in (p.engine, package.LINUX_SPARE_ENGINE)]
            self.assertEqual(sorted(it.target for it in engines), sorted([p.engine, package.LINUX_SPARE_ENGINE]),
                             name)
            self.assertEqual({it.source for it in engines}, {os.path.join(tmp, p.dev_engine)}, name)


if __name__ == '__main__':
    unittest.main()
