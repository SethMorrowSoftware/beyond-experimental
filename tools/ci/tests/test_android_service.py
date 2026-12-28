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

"""The app's service (engine/src/java/com/runrev/android/LiveCodeService.java), in
which the Android Background Audio library plays: from Android 17 on it is in the
foreground while something sounds, as Android asks there, and on older Android, or
in an app whose manifest does not say that it plays sound, it never is. The class is
compiled here over stand-ins for the few classes of Android that it uses, which say
what they are asked for; that they have the names and the arguments of Android's own,
the "Android Java layer" workflow checks, which compiles it over those."""

import os
import re
import shutil
import subprocess
import tempfile
import unittest

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__)))))
JAVA = os.path.join(ROOT, 'engine', 'src', 'java', 'com', 'runrev', 'android')

STAND_INS = {
    'android/os/IBinder': 'public interface IBinder {}',
    'android/os/Looper': 'public class Looper { public static Looper getMainLooper() { return null; } }',
    'android/os/Build': 'public class Build { public static class VERSION { public static int SDK_INT; } }',
    # its time is the test's
    'android/os/Handler': '''public class Handler
{
    static long s_now, s_due; static Runnable s_task;
    public Handler(Looper p_looper) {}
    public boolean postDelayed(Runnable p_task, long p_delay) { s_task = p_task; s_due = s_now + p_delay; return true; }
    public void removeCallbacks(Runnable p_task) { if (s_task == p_task) s_task = null; }
    public static void later(int p_seconds)
    {
        long t_end = s_now + p_seconds * 1000L;
        while (s_task != null && s_due <= t_end) { Runnable t_task = s_task; s_now = s_due; s_task = null; t_task.run(); }
        s_now = t_end;
    }
}''',
    'android/util/Log': 'public class Log { public static int w(String p_tag, String p_text)'
                        ' { System.out.println("log"); return 0; } }',
    'android/content/Intent': 'public class Intent {}',
    'android/content/ComponentName': 'public class ComponentName'
                                     ' { public ComponentName(Context p_context, Class<?> p_class) {} }',
    'android/content/Context': '''public class Context
{
    public static final String AUDIO_SERVICE = "audio", NOTIFICATION_SERVICE = "notification";
    public Object getSystemService(String p_name)
    {
        return p_name == AUDIO_SERVICE ? new android.media.AudioManager() : new android.app.NotificationManager();
    }
    public android.content.pm.PackageManager getPackageManager() { return new android.content.pm.PackageManager(); }
    public android.content.res.Resources getResources() { return new android.content.res.Resources(); }
    public String getPackageName() { return "org.example.radio"; }
}''',
    'android/content/res/Resources': 'public class Resources { public int getIdentifier(String p_name, String p_type,'
                                     ' String p_package) { return 7; } }',
    'android/content/pm/ServiceInfo': '''public class ServiceInfo
{
    public static final int FOREGROUND_SERVICE_TYPE_MEDIA_PLAYBACK = 2;
    public static int s_type;
    public int getForegroundServiceType() { return s_type; }
}''',
    'android/content/pm/PackageManager': '''public class PackageManager
{
    public static class NameNotFoundException extends Exception {}
    public ServiceInfo getServiceInfo(android.content.ComponentName p_name, int p_flags) throws NameNotFoundException
    {
        if (ServiceInfo.s_type < 0) throw new NameNotFoundException();
        return new ServiceInfo();
    }
    public android.content.Intent getLaunchIntentForPackage(String p_name) { return new android.content.Intent(); }
}''',
    'android/media/AudioManager': 'public class AudioManager { public static boolean s_sounds;'
                                  ' public boolean isMusicActive() { return s_sounds; } }',
    'android/app/PendingIntent': 'public class PendingIntent { public static PendingIntent getActivity('
                                 'android.content.Context p_context, int p_code, android.content.Intent p_intent,'
                                 ' int p_flags) { return new PendingIntent(); } }',
    'android/app/NotificationChannel': '''public class NotificationChannel
{
    final String m_id;
    public NotificationChannel(String p_id, CharSequence p_name, int p_importance) { m_id = p_id; }
    public void setShowBadge(boolean p_show) {}
}''',
    'android/app/NotificationManager': '''public class NotificationManager
{
    public static final int IMPORTANCE_LOW = 2;
    static String s_channel;
    public void createNotificationChannel(NotificationChannel p_channel) { s_channel = p_channel.m_id; }
}''',
    # a notice names its channel, which must be there, and opens the app
    'android/app/Notification': '''public class Notification
{
    public String m_title; public PendingIntent m_opens;
    public static class Builder
    {
        final Notification m_notice = new Notification();
        public Builder(android.content.Context p_context, String p_channel)
        {
            if (!p_channel.equals(NotificationManager.s_channel)) throw new IllegalArgumentException(p_channel);
        }
        public Builder setSmallIcon(int p_icon) { return this; }
        public Builder setShowWhen(boolean p_show) { return this; }
        public Builder setContentTitle(CharSequence p_title) { m_notice.m_title = p_title.toString(); return this; }
        public Builder setContentIntent(PendingIntent p_intent) { m_notice.m_opens = p_intent; return this; }
        public Notification build() { return m_notice; }
    }
}''',
    'android/app/Service': '''public class Service extends android.content.Context
{
    public static final int START_STICKY = 1, START_NOT_STICKY = 2, STOP_FOREGROUND_REMOVE = 1;
    public static boolean s_refused;
    public android.os.IBinder onBind(android.content.Intent p_intent) { return null; }
    public int onStartCommand(android.content.Intent p_intent, int p_flags, int p_id) { return 0; }
    public void onDestroy() {}
    public final void stopSelf() { System.out.println("stops"); }
    public final void startForeground(int p_id, Notification p_notice, int p_type)
    {
        if (s_refused) throw new IllegalStateException("not allowed");
        System.out.println("foreground " + (p_id != 0) + " " + p_type + " " + p_notice.m_title + " " +
                           (p_notice.m_opens != null));
    }
    public final void stopForeground(int p_behavior) { System.out.println("background " + p_behavior); }
}''',
    'android/R': 'public class R { public static class drawable { public static final int ic_media_play = 1; } }',
    'com/runrev/android/Utils': '''class Utils
{
    static String getLabel(android.content.Context p_context) { return "Radio"; }
    static int immutablePendingIntentFlags(int p_flags) { return p_flags; }
}''',
    'com/runrev/android/Engine': '''class Engine
{
    static Engine s_engine; static int s_answer;
    static Engine getEngine() { return s_engine; }
    int handleStartService(android.content.Context p_service, android.content.Intent p_intent, int p_flags, int p_id)
        { return s_answer; }
    void handleFinishService(android.content.Context p_service) { System.out.println("finished"); }
}''',
    # what happens, a word each: see ServiceTest.run
    'com/runrev/android/Driver': '''class Driver
{
    public static void main(String[] args)
    {
        android.os.Build.VERSION.SDK_INT = Integer.parseInt(args[0]);
        android.content.pm.ServiceInfo.s_type = Integer.parseInt(args[1]);
        Engine.s_engine = new Engine(); Engine.s_answer = android.app.Service.START_STICKY;
        LiveCodeService t_service = new LiveCodeService();
        for (int i = 2; i < args.length; i++)
        {
            System.out.println("> " + args[i]);
            if (args[i].equals("start")) System.out.println(t_service.onStartCommand(null, 0, 1) == 1 ? "stays" : "goes");
            else if (args[i].equals("sound")) android.media.AudioManager.s_sounds = true;
            else if (args[i].equals("silence")) android.media.AudioManager.s_sounds = false;
            else if (args[i].equals("leave")) LiveCodeService.onAppPause();
            else if (args[i].equals("return")) LiveCodeService.onAppResume();
            else if (args[i].equals("end")) t_service.onDestroy();
            else if (args[i].equals("refuse")) android.app.Service.s_refused = true;
            else if (args[i].equals("nobody")) Engine.s_answer = android.app.Service.START_NOT_STICKY;
            else if (args[i].equals("no-app")) Engine.s_engine = null;
            else android.os.Handler.later(Integer.parseInt(args[i]));
        }
    }
}''',
}
FOREGROUND = 'foreground true 2 Radio true'
BACKGROUND = 'background 1'


@unittest.skipUnless(shutil.which('javac') and shutil.which('java'), 'no JDK')
class ServiceTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.folder = tempfile.mkdtemp()
        files = [os.path.join(JAVA, 'LiveCodeService.java')]
        for name, source in STAND_INS.items():
            path = os.path.join(cls.folder, 'src', *name.split('/')) + '.java'
            os.makedirs(os.path.dirname(path), exist_ok=True)
            with open(path, 'w', encoding='utf-8') as f:
                f.write('package %s;\n%s\n' % (name.rpartition('/')[0].replace('/', '.'), source))
            files.append(path)
        r = subprocess.run(['javac', '-encoding', 'UTF-8', '-nowarn', '-d', cls.folder] + files, stdout=subprocess.PIPE,
                           stderr=subprocess.STDOUT, text=True)
        if r.returncode:
            raise AssertionError(r.stdout)

    @classmethod
    def tearDownClass(cls):
        shutil.rmtree(cls.folder)

    def run_service(self, *words, sdk=37, plays=2):
        """what the service did at each word: [(word, what it said), ...]"""
        r = subprocess.run(['java', '-cp', self.folder, 'com.runrev.android.Driver', str(sdk), str(plays)] + list(words),
                           stdout=subprocess.PIPE, stderr=subprocess.PIPE, text=True)
        self.assertEqual(r.returncode, 0, r.stderr)
        return [(part.split('\n', 1)[0], part.split('\n')[1:-1]) for part in r.stdout.split('> ')[1:]]

    def did(self, *words, **options):
        """only the words at which it did something"""
        return [(word, said) for word, said in self.run_service(*words, **options) if said]

    def test_in_the_foreground_while_something_sounds(self):
        # an hour with the app away, a pause between two sounds, and the end
        self.assertEqual(self.did('sound', 'start', 'leave', '3600', 'silence', '100', 'sound', '30', 'silence', '100'),
                         [('start', [FOREGROUND, 'stays'])])
        self.assertEqual(self.did('sound', 'start', 'leave', '3600', 'silence', '121'),
                         [('start', [FOREGROUND, 'stays']), ('121', [BACKGROUND])])

    def test_there_again_with_the_next_sound(self):
        silent = ('sound', 'start', 'silence', '150')
        begin = [('start', [FOREGROUND, 'stays']), ('150', [BACKGROUND])]
        # while the app is shown, within half a minute, or as it leaves
        self.assertEqual(self.did(*silent + ('sound', '30')), begin + [('30', [FOREGROUND])])
        self.assertEqual(self.did(*silent + ('sound', 'leave', '30')), begin + [('leave', [FOREGROUND])])
        # not when it leaves in silence, nor for a sound that begins when it is away, which Android refuses
        self.assertEqual(self.did(*silent + ('leave', 'sound', '30', '600')), begin)
        self.assertEqual(self.did(*silent + ('leave', 'sound', '30', 'return', '31')), begin + [('31', [FOREGROUND])])

    def test_never_on_older_android_or_in_another_app(self):
        words = ('sound', 'start', 'leave', '3600', 'return', 'silence', '3600', 'end')
        for sdk, plays in ((36, 2), (34, 2), (21, 2), (37, 0), (37, 1), (37, -1)):
            self.assertEqual(self.did(*words, sdk=sdk, plays=plays), [('start', ['stays']), ('end', ['finished'])], (sdk, plays))
        self.assertEqual(self.did(*words, sdk=38), [('start', [FOREGROUND, 'stays']), ('3600', [BACKGROUND]),
                                                    ('end', ['finished'])])

    def test_what_android_refuses_is_said_and_no_more(self):
        self.assertEqual(self.did('refuse', 'sound', 'start', 'leave', '60', 'end'),
                         [('start', ['log', 'stays']), ('leave', ['log']), ('end', ['finished'])])

    def test_it_ends_with_nothing_to_do_and_without_its_app(self):
        # nothing listens any more once it has ended
        self.assertEqual(self.did('sound', 'start', 'end', 'leave', 'return', '600'),
                         [('start', [FOREGROUND, 'stays']), ('end', ['finished'])])
        self.assertEqual(self.did('sound', 'start', 'silence', '150', 'end', 'sound', '600'),
                         [('start', [FOREGROUND, 'stays']), ('150', [BACKGROUND]), ('end', ['finished'])])
        # nobody asked for it (any more)
        self.assertEqual(self.did('nobody', 'sound', 'start', 'leave', '600'), [('start', ['goes'])])
        # and Android started it again by itself, without the app
        self.assertEqual(self.did('no-app', 'sound', 'start', '600', 'end'), [('start', ['stops', 'goes'])])

    def test_the_activity_says_when_the_app_is_shown(self):
        with open(os.path.join(JAVA, 'LiveCodeActivity.java'), encoding='utf-8') as f:
            activity = f.read()
        for name in ('Resume', 'Pause'):
            self.assertRegex(activity, r'protected void on%s\(\)\s+\{\s+super\.on%s\(\);\s+if \(!m_engine_started\)\s+return;\s+'
                                       r'LiveCodeService\.onApp%s\(\);\s+s_main_view\.on%s\(\);' % ((name,) * 4))

    def test_the_library_brings_the_permissions(self):
        # Android refuses the foreground to an app without them; the builder
        # makes the service's type from the second (test_android_builder.py)
        path = os.path.join(ROOT, 'extensions', 'libraries', 'androidbgaudio', 'androidbgaudio.lcb')
        with open(path, encoding='utf-8') as f:
            library = f.read()
        self.assertEqual(re.findall(r'(?m)^metadata android\.permissions is "(.*)"$', library),
                         ['FOREGROUND_SERVICE,FOREGROUND_SERVICE_MEDIA_PLAYBACK'])


if __name__ == '__main__':
    unittest.main()
