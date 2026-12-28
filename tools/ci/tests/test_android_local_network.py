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

"""Which hosts are on the local network, that Android 17 lets an app reach only
once its user allows it (engine/src/java/com/runrev/android/LocalAddress.java): the
class knows nothing of Android, so it is compiled and asked here, with addresses
alone, for which no name server is asked. And when the app asks its user, and what
waits for the answer (LocalNetwork.java): compiled here over stand-ins for the few
classes of Android that it uses, which say what they are asked for; that they have
the names and the arguments of Android's own, the "Android Java layer" workflow
checks, which compiles it over those."""

import os
import shutil
import subprocess
import tempfile
import unittest

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__)))))
JAVA = os.path.join(ROOT, 'engine', 'src', 'java', 'com', 'runrev', 'android')

DRIVER = '''package com.runrev.android;
class LocalAddressDriver
{
    public static void main(String[] args)
    {
        for (String t_host : args)
            System.out.println(LocalAddress.isLocalHost(t_host));
        System.out.println(LocalAddress.isLocalHost(null));
    }
}
'''


@unittest.skipUnless(shutil.which('javac') and shutil.which('java'), 'no JDK')
class LocalAddresses(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.folder = tempfile.mkdtemp()
        driver = os.path.join(cls.folder, 'LocalAddressDriver.java')
        with open(driver, 'w', encoding='utf-8') as f:
            f.write(DRIVER)
        subprocess.run(['javac', '-encoding', 'UTF-8', '-d', cls.folder, os.path.join(JAVA, 'LocalAddress.java'), driver],
                       check=True, stdout=subprocess.PIPE, stderr=subprocess.STDOUT)

    @classmethod
    def tearDownClass(cls):
        shutil.rmtree(cls.folder)

    def local(self, *hosts):
        """The hosts that are local; and none (null) is not"""
        out = subprocess.run(['java', '-cp', self.folder, 'com.runrev.android.LocalAddressDriver'] + list(hosts),
                             stdout=subprocess.PIPE, universal_newlines=True, check=True).stdout.split()
        self.assertEqual(len(out), len(hosts) + 1)
        self.assertEqual(out[-1], 'false')
        return [h for h, answer in zip(hosts, out) if answer == 'true']

    def test_addresses_of_a_network(self):
        # each range by its first and last address, and the ones beside it
        inside = ('10.0.0.0', '10.255.255.255', '172.16.0.0', '172.31.255.255', '192.168.0.0', '192.168.255.255',
                  '169.254.0.0', '169.254.255.255', '100.64.0.0', '100.127.255.255', '224.0.0.0', '224.0.0.251',
                  '239.255.255.250', '255.255.255.255', 'fe80::1', 'febf::1', 'fc00::1', 'fdff::1', 'ff02::fb',
                  '::ffff:192.168.1.1')
        outside = ('9.255.255.255', '11.0.0.0', '172.15.255.255', '172.32.0.0', '192.167.255.255', '192.169.0.0',
                   '169.253.255.255', '169.255.0.0', '100.63.255.255', '100.128.0.0', '223.255.255.255', '8.8.8.8',
                   '240.0.0.1', '255.255.255.254', '2001:db8::1', 'fe00::1', 'fbff::1', '::ffff:8.8.8.8')
        self.assertEqual(self.local(*(inside + outside)), list(inside))

    def test_the_device_itself_is_not(self):
        self.assertEqual(self.local('127.0.0.1', '127.1.2.3', '::1', '0.0.0.0', '::', 'localhost', ''), [])

    def test_names_that_the_network_answers_to_itself(self):
        # with no name server asked: none is reached here
        names = ['printer.local', 'Printer.LOCAL', 'a.b.local.']
        self.assertEqual(self.local(*names), names)


STAND_INS = {
    'android/app/Activity': '''public class Activity extends android.content.Context
{
    public void requestPermissions(String[] p_names, int p_code) { System.out.println("asks " + p_names[0] + " " + p_code); }
}''',
    'android/content/Context': '''public class Context
{
    public static boolean s_allowed;
    public android.content.pm.ApplicationInfo getApplicationInfo() { return new android.content.pm.ApplicationInfo(); }
    public int checkSelfPermission(String p_name) { return s_allowed ? 0 : -1; }
}''',
    'android/content/pm/ApplicationInfo': 'public class ApplicationInfo'
                                          ' { public static int s_target; public int targetSdkVersion = s_target; }',
    'android/content/pm/PackageManager': 'public class PackageManager'
                                         ' { public static final int PERMISSION_GRANTED = 0; }',
    'android/net/Uri': '''public class Uri
{
    java.net.URI m_uri;
    public static Uri parse(String p_url) { Uri t_uri = new Uri(); t_uri.m_uri = java.net.URI.create(p_url); return t_uri; }
    public String getHost() { return m_uri.getHost(); }
}''',
    'android/os/Build': 'public class Build { public static class VERSION { public static int SDK_INT; } }',
    'android/os/Looper': 'public class Looper { public static Looper getMainLooper() { return null; } }',
    # Android's thread is the test's, and its time too
    'android/os/Handler': '''public class Handler
{
    static long s_now;
    static final java.util.TreeMap<Long, Runnable> s_tasks = new java.util.TreeMap<Long, Runnable>();
    // the thread of the pages and videos (see Driver)
    public static java.util.concurrent.ThreadPoolExecutor s_views;
    public Handler(Looper p_looper) {}
    public boolean post(Runnable p_task) { return postDelayed(p_task, 0); }
    public boolean postDelayed(Runnable p_task, long p_delay)
    {
        synchronized (s_tasks)
        {
            long t_due = (s_now + p_delay) * 1000;
            while (s_tasks.containsKey(t_due)) t_due++;
            s_tasks.put(t_due, p_task);
        }
        return true;
    }
    public static void later(long p_milliseconds) throws Exception
    {
        long t_end = s_now + p_milliseconds;
        for (Runnable t_task = null; ; t_task.run())
        {
            settle();
            synchronized (s_tasks)
            {
                if (s_tasks.isEmpty() || s_tasks.firstKey() / 1000 > t_end) break;
                s_now = s_tasks.firstKey() / 1000;
                t_task = s_tasks.pollFirstEntry().getValue();
            }
        }
        s_now = t_end;
    }
    // until every other thread waits, or has ended. One that is given something to do
    // still counts as waiting until a processor is free for it, so the pages and videos
    // that nobody has begun with are looked at too
    static void settle() throws Exception
    {
        for (int t_calm = 0; t_calm < 3; t_calm++)
        {
            Thread.sleep(1);
            Thread[] t_threads = new Thread[64];
            for (int i = Thread.enumerate(t_threads) - 1; i >= 0; i--)
                if (t_threads[i] != Thread.currentThread() && t_threads[i].getState() != Thread.State.WAITING) t_calm = -1;
            if (s_views != null && s_views.getActiveCount() == 0 && !s_views.getQueue().isEmpty()) t_calm = -1;
        }
    }
}''',
    'android/text/TextUtils': 'public class TextUtils { public static boolean isEmpty(CharSequence p_text)'
                              ' { return p_text == null || p_text.length() == 0; } }',
    'android/util/Log': 'public class Log { public static int w(String p_tag, String p_text)'
                        ' { System.out.println("log: " + p_text); return 0; } }',
    'android/webkit/WebView': '''public class WebView
{
    // whether it is told to by loadPage itself, or later
    public static boolean s_at_once;
    public android.content.Context getContext() { return new android.app.Activity(); }
    public void loadUrl(String p_url) { System.out.println((s_at_once ? "shows at once " : "shows ") + p_url); }
}''',
    'com/runrev/android/Engine': '''class Engine
{
    static final int LOCAL_NETWORK_REQUEST_CODE = 3;
    static Engine s_engine = new Engine();
    static Engine getEngine() { return s_engine; }
    android.content.Context getContext() { return new android.app.Activity(); }
}''',
    'com/runrev/android/Utils': '''class Utils
{
    static boolean s_declares;
    static boolean declaresPermission(android.content.Context p_context, String p_name) { return s_declares; }
}''',
    # what happens, a word each: see Asking.run_app
    'com/runrev/android/Driver': '''class Driver
{
    public static void main(String[] args) throws Exception
    {
        android.os.Build.VERSION.SDK_INT = Integer.parseInt(args[0]);
        android.content.pm.ApplicationInfo.s_target = Integer.parseInt(args[1]);
        Utils.s_declares = args[2].equals("true");
        for (int i = 3; i < args.length; i++)
        {
            System.out.println("> " + args[i]);
            final String t_what = args[i].substring(args[i].indexOf(' ') + 1);
            if (args[i].startsWith("get "))
                new Thread(new Runnable() { public void run() {
                    LocalNetwork.askFor(t_what); System.out.println("connects to " + t_what); } }).start();
            else if (args[i].startsWith("page "))
            {
                android.webkit.WebView.s_at_once = true;
                LocalNetwork.loadPage(new android.webkit.WebView(), t_what);
                android.webkit.WebView.s_at_once = false;
            }
            else if (args[i].startsWith("video "))
                LocalNetwork.show(new android.app.Activity(), t_what, new Runnable() { public void run() {
                    System.out.println("plays " + t_what); } });
            else if (args[i].startsWith("time-out ")) LocalNetwork.explain(t_what);
            else if (args[i].equals("yes")) { android.content.Context.s_allowed = true; LocalNetwork.onAnswer(new int[] {0}); }
            else if (args[i].equals("no")) LocalNetwork.onAnswer(new int[] {-1});
            else if (args[i].equals("nothing")) LocalNetwork.onAnswer(new int[] {});
            else if (args[i].equals("the engine ends")) Engine.s_engine = null;
            else android.os.Handler.later(Integer.parseInt(t_what));
            android.os.Handler.later(0);
            // once the thread of the pages and videos has nothing to do, one that says what
            // is given to it takes its place
            if (LocalNetwork.s_views != null && LocalNetwork.s_waiting_views == 0 && android.os.Handler.s_views == null)
            {
                LocalNetwork.s_views.shutdown();
                LocalNetwork.s_views = android.os.Handler.s_views = new java.util.concurrent.ThreadPoolExecutor(1, 1, 0,
                    java.util.concurrent.TimeUnit.SECONDS, new java.util.concurrent.LinkedBlockingQueue<Runnable>());
            }
        }
        System.out.flush();
        Runtime.getRuntime().halt(0);
    }
}''',
}
ASKS = 'asks android.permission.ACCESS_LOCAL_NETWORK 3'


@unittest.skipUnless(shutil.which('javac') and shutil.which('java'), 'no JDK')
class Asking(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.folder = tempfile.mkdtemp()
        files = [os.path.join(JAVA, name + '.java') for name in ('LocalAddress', 'LocalNetwork')]
        for name, source in STAND_INS.items():
            path = os.path.join(cls.folder, 'src', *name.split('/')) + '.java'
            os.makedirs(os.path.dirname(path), exist_ok=True)
            with open(path, 'w', encoding='utf-8') as f:
                f.write('package %s;\n%s\n' % (name.rpartition('/')[0].replace('/', '.'), source))
            files.append(path)
        r = subprocess.run(['javac', '-encoding', 'UTF-8', '-nowarn', '-d', cls.folder] + files, stdout=subprocess.PIPE,
                           stderr=subprocess.STDOUT, universal_newlines=True)
        if r.returncode:
            raise AssertionError(r.stdout)

    @classmethod
    def tearDownClass(cls):
        shutil.rmtree(cls.folder)

    def run_app(self, *words, sdk=37, target=37, declares=True):
        """what an app did at each word: [(word, [what it said, ...]), ...]"""
        r = subprocess.run(['java', '-cp', self.folder, 'com.runrev.android.Driver', str(sdk), str(target),
                            str(declares).lower()] + list(words),
                           stdout=subprocess.PIPE, stderr=subprocess.PIPE, universal_newlines=True, timeout=60)
        self.assertEqual(r.returncode, 0, r.stderr)
        self.assertNotIn('Exception', r.stderr)     # of a thread, which ends nothing else
        return [(part.split('\n', 1)[0], part.split('\n')[1:-1]) for part in r.stdout.split('> ')[1:]]

    def test_connections_wait_for_one_answer(self):
        for answer in 'yes', 'no':
            said = self.run_app('get 192.168.1.20', 'get 8.8.8.8', 'get printer.local', '60000', answer, 'get 10.0.0.7')
            # whichever thread is the first to go on
            said[4][1].sort()
            self.assertEqual(said, [('get 192.168.1.20', [ASKS]), ('get 8.8.8.8', ['connects to 8.8.8.8']),
                                    ('get printer.local', []), ('60000', []),
                                    (answer, ['connects to 192.168.1.20', 'connects to printer.local']),
                                    # not asked again in this run
                                    ('get 10.0.0.7', ['connects to 10.0.0.7'])])

    def test_asked_again_when_another_question_was_out(self):
        self.assertEqual(self.run_app('get 192.168.1.20', 'nothing', '499', '1', 'nothing', '500', 'yes', '60000'),
                         [('get 192.168.1.20', [ASKS]), ('nothing', []), ('499', []), ('1', [ASKS]), ('nothing', []),
                          ('500', [ASKS]), ('yes', ['connects to 192.168.1.20']), ('60000', [])])
        # for two minutes, and then the connection goes on
        said = self.run_app('get 192.168.1.20', *['nothing', '500'] * 240)
        self.assertEqual([x for x in said[1:-2] if x[1] not in ([], [ASKS])], [])
        self.assertEqual(sum(ASKS in x[1] for x in said), 240)
        self.assertEqual(said[-2:], [('nothing', ['connects to 192.168.1.20']), ('500', [])])

    def test_never_asked(self):
        # older Android, an app for less than 37, and one that does not declare it
        for sdk, target, declares in ((36, 37, True), (21, 37, True), (37, 36, True), (37, 37, False)):
            self.assertEqual(self.run_app('get 192.168.1.20', 'page http://192.168.1.20/', sdk=sdk, target=target,
                                          declares=declares),
                             [('get 192.168.1.20', ['connects to 192.168.1.20']),
                              ('page http://192.168.1.20/', ['shows at once http://192.168.1.20/'])], (sdk, target, declares))

    def test_pages_wait_and_keep_their_order(self):
        first, second = 'http://192.168.1.20/setup', 'file:///android_asset/help.html'
        video = 'rtsp://192.168.1.21:554/live'
        for answer in 'yes', 'no':
            self.assertEqual(self.run_app('page ' + second, 'page http://8.8.8.8/', 'page ' + first, 'page ' + second,
                                          'video ' + video, answer, 'page ' + first),
                             [('page ' + second, ['shows at once ' + second]),
                              ('page http://8.8.8.8/', ['shows http://8.8.8.8/']),
                              ('page ' + first, [ASKS]), ('page ' + second, []), ('video ' + video, []),
                              (answer, ['shows ' + first, 'shows ' + second, 'plays ' + video]),
                              ('page ' + first, ['shows at once ' + first])])
        self.assertEqual(self.run_app('video ' + video, 'yes'), [('video ' + video, [ASKS]), ('yes', ['plays ' + video])])

    def test_the_log_says_why_nothing_was_reached(self):
        why = 'log: Android keeps this app from 10.0.0.7, on the local network: '
        self.assertEqual(self.run_app('get 10.0.0.7', 'no', 'time-out 10.0.0.7', 'time-out 8.8.8.8')[2:],
                         [('time-out 10.0.0.7', [why + 'its user has not allowed it']), ('time-out 8.8.8.8', [])])
        said = dict(self.run_app('time-out 10.0.0.7', declares=False))['time-out 10.0.0.7']
        self.assertEqual([x.split(' (')[0] for x in said],
                         [why + 'its manifest does not declare android.permission.ACCESS_LOCAL_NETWORK'])
        for options in dict(sdk=36), dict(target=36):
            self.assertEqual(self.run_app('time-out 10.0.0.7', **options), [('time-out 10.0.0.7', [])])
        self.assertEqual(self.run_app('get 10.0.0.7', 'yes', 'time-out 10.0.0.7')[2], ('time-out 10.0.0.7', []))

    def test_a_connection_that_outlasts_the_engine(self):
        # an app that is not on the screen can lose its window while a URL loads
        for sdk in 37, 36, 21:
            self.assertEqual(self.run_app('the engine ends', 'get 192.168.1.20', 'time-out 192.168.1.20', sdk=sdk),
                             [('the engine ends', []), ('get 192.168.1.20', ['connects to 192.168.1.20']),
                              ('time-out 192.168.1.20', [])])


class LocalNetworkIsBuilt(unittest.TestCase):
    def test_it_is_built(self):
        with open(os.path.join(ROOT, 'engine', 'engine-sources.gypi'), encoding='utf-8') as f:
            sources = f.read()
        for name in 'LocalAddress', 'LocalNetwork':
            self.assertIn("'src/java/com/runrev/android/%s.java'," % name, sources)


if __name__ == '__main__':
    unittest.main()
