/* Copyright (C) 2026 OXT-Beyond contributors.

This file is part of OXT-Beyond.

OXT-Beyond is free software; you can redistribute it and/or modify it under
the terms of the GNU General Public License v3 as published by the Free
Software Foundation.

OXT-Beyond is distributed in the hope that it will be useful, but WITHOUT ANY
WARRANTY; without even the implied warranty of MERCHANTABILITY or
FITNESS FOR A PARTICULAR PURPOSE.  See the GNU General Public License
for more details.

You should have received a copy of the GNU General Public License
along with OXT-Beyond.  If not see <http://www.gnu.org/licenses/>.  */

package com.runrev.android.nativecontrol;

import android.app.Activity;
import android.app.DownloadManager;
import android.content.*;
import android.content.pm.PackageManager;
import android.net.Uri;
import android.os.Build;
import android.os.Environment;
import android.os.ParcelFileDescriptor;
import android.provider.MediaStore;
import android.util.Log;
import android.webkit.*;
import android.widget.Toast;

import com.runrev.android.FileProvider;

import java.io.File;
import java.io.IOException;

/**
 * What a page in a browser control (mobileControlCreate "browser") asks of
 * the phone that a WebView does not do by itself: a file chosen for an
 * <input type="file">, and a file the page hands over to be downloaded.
 *
 * Before these a WebView with no WebChromeClient.onShowFileChooser and no
 * DownloadListener did nothing at all for either: a tap on "Choose a file"
 * or on a link to a PDF was lost. A browser control now does what the
 * phone's own browser does. Nothing a script sees changes: no message is
 * sent and no property read differs; a page that never asks for a file or a
 * download behaves exactly as before.
 *
 * One chooser is open at a time (the activity's result names it by
 * RESULT); every callback a WebView hands over is answered exactly once,
 * with the files or with null, because a WebView whose callback is never
 * answered never opens a chooser again.
 */
public final class BrowserFiles
{
    public static final String TAG = "revandroid.BrowserFiles";

    /** The activity result of a chooser opened for a page (Engine.onActivityResult). */
    public static final int RESULT = 16001;

    private static ValueCallback<Uri[]> s_callback;
    private static File s_camera_file;
    // pictures handed to pages, kept while a page may still send them: a form
    // with two picture inputs reads the first when it is sent, after the
    // second chooser has opened
    private static final java.util.ArrayList<File> s_taken_files = new java.util.ArrayList<File>();
    /** How long a picture handed to a page is kept: a day. */
    public static final long KEEP_TAKEN_MS = 24L * 60 * 60 * 1000;

    private BrowserFiles()
    {
    }

    ////////////////////////////////////////////////////////////////////////////
    // Choosing a file

    /**
     * WebChromeClient.onShowFileChooser: open the phone's chooser (its files,
     * and its camera when the page takes pictures). Returns false, leaving
     * the WebView to answer the page itself, only when no chooser could be
     * opened.
     */
    static boolean showChooser(ValueCallback<Uri[]> p_callback, WebChromeClient.FileChooserParams p_params)
    {
        // a chooser still open is answered with nothing first
        cancel();

        Activity t_activity = NativeControlModule.getActivity();
        if (t_activity == null || p_callback == null)
            return false;

        Intent t_content = contentIntent(p_params);
        Intent t_camera = acceptsPictures(p_params == null ? null : p_params.getAcceptTypes())
                ? cameraIntent(t_activity) : null;

        Intent t_launch;
        if (t_camera != null && p_params != null && p_params.isCaptureEnabled())
        {
            // <input capture>: the camera, as a phone's browser does
            t_launch = t_camera;
        }
        else
        {
            CharSequence t_title = p_params == null ? null : p_params.getTitle();
            t_launch = Intent.createChooser(t_content, t_title);
            if (t_camera != null)
                t_launch.putExtra(Intent.EXTRA_INITIAL_INTENTS, new Intent[] { t_camera });
        }

        try
        {
            try
            {
                t_activity.startActivityForResult(t_launch, RESULT);
            }
            catch (ActivityNotFoundException e)
            {
                if (t_launch != t_camera)
                    throw e;
                // the camera is asked for without looking for it first (an
                // app built for Android 11 or later sees no other app it
                // does not name in its manifest's <queries>): with none
                // there, the files, as for an input without capture
                Log.i(TAG, "no camera app; the files instead");
                forgetCamera(true);
                CharSequence t_title = p_params == null ? null : p_params.getTitle();
                t_activity.startActivityForResult(Intent.createChooser(t_content, t_title), RESULT);
            }
        }
        catch (Exception e)
        {
            Log.i(TAG, "no chooser: " + e.getMessage());
            forgetCamera(true);
            return false;
        }

        s_callback = p_callback;
        return true;
    }

    /** Engine.onActivityResult, for RESULT: hand the page what was chosen. */
    public static void onChooserResult(int p_result_code, Intent p_data)
    {
        ValueCallback<Uri[]> t_callback = s_callback;
        s_callback = null;
        if (t_callback == null)
        {
            forgetCamera(true);
            return;
        }

        Uri[] t_chosen = null;
        if (p_result_code == Activity.RESULT_OK)
        {
            t_chosen = chosenFiles(p_data);
            if (t_chosen == null && s_camera_file != null && s_camera_file.length() > 0)
            {
                // the camera wrote its picture where it was told to: tell
                // the provider its size now, so the page sees the whole file
                String t_path = s_camera_file.getPath();
                Uri t_uri = FileProvider.getProvider(NativeControlModule.getContext())
                        .addPath(s_camera_file.getName(), t_path, "image/jpeg", true, ParcelFileDescriptor.MODE_READ_ONLY);
                if (t_uri != null)
                    t_chosen = new Uri[] { t_uri };
            }
        }

        // a picture that was taken stays until the page has read it: it is
        // deleted when the next chooser opens
        forgetCamera(t_chosen == null);

        try
        {
            t_callback.onReceiveValue(t_chosen);
        }
        catch (Exception e)
        {
            Log.i(TAG, "the page's chooser was gone: " + e.getMessage());
        }
    }

    /** Answer a chooser left open with nothing (a new one, or the control deleted). */
    static void cancel()
    {
        ValueCallback<Uri[]> t_callback = s_callback;
        s_callback = null;
        if (t_callback != null)
        {
            try
            {
                t_callback.onReceiveValue(null);
            }
            catch (Exception e)
            {
            }
        }
    }

    private static Intent contentIntent(WebChromeClient.FileChooserParams p_params)
    {
        Intent t_intent = null;
        try
        {
            if (p_params != null)
                t_intent = p_params.createIntent();
        }
        catch (Exception e)
        {
            t_intent = null;
        }

        if (t_intent == null)
        {
            t_intent = new Intent(Intent.ACTION_GET_CONTENT);
            t_intent.addCategory(Intent.CATEGORY_OPENABLE);
            t_intent.setType("*/*");
        }

        if (p_params != null && p_params.getMode() == WebChromeClient.FileChooserParams.MODE_OPEN_MULTIPLE)
            t_intent.putExtra(Intent.EXTRA_ALLOW_MULTIPLE, true);

        return t_intent;
    }

    /**
     * Does a file input take pictures? With no accept list, or one that
     * names an image type, an image extension or anything at all, yes.
     */
    public static boolean acceptsPictures(String[] p_accept)
    {
        if (p_accept == null || p_accept.length == 0)
            return true;

        boolean t_any_named = false;
        for (String t_list : p_accept)
        {
            if (t_list == null)
                continue;
            // a WebView may hand the attribute over whole, commas and all
            for (String t_type : t_list.split(","))
            {
                String t_accept = t_type.trim().toLowerCase(java.util.Locale.ROOT);
                if (t_accept.length() == 0)
                    continue;
                t_any_named = true;
                if (t_accept.equals("*/*") || t_accept.startsWith("image/")
                        || t_accept.equals(".jpg") || t_accept.equals(".jpeg") || t_accept.equals(".png")
                        || t_accept.equals(".heic") || t_accept.equals(".heif") || t_accept.equals(".webp")
                        || t_accept.equals(".gif"))
                    return true;
            }
        }

        return !t_any_named;
    }

    /** The camera, writing to a file of the app's own cache that the provider shares; null without one. */
    private static Intent cameraIntent(Activity p_activity)
    {
        forgetCamera(true);
        forgetTakenBefore(System.currentTimeMillis() - KEEP_TAKEN_MS);

        Intent t_capture = new Intent(MediaStore.ACTION_IMAGE_CAPTURE);
        try
        {
            // no resolveActivity here: under Android 11's package visibility
            // it finds no camera app for an app that names none in <queries>,
            // so the camera would never be offered. A phone with a camera is
            // offered it; the chooser leaves out an initial intent nothing
            // answers, and a camera-only launch falls back to the files
            if (!p_activity.getPackageManager().hasSystemFeature(PackageManager.FEATURE_CAMERA_ANY))
                return null;

            // an app that declares CAMERA must hold it to start another
            // app's camera (Android 6 and later): without it, files only
            if (Build.VERSION.SDK_INT >= 23)
            {
                if (declaresCamera(p_activity)
                        && p_activity.checkSelfPermission(android.Manifest.permission.CAMERA) != PackageManager.PERMISSION_GRANTED)
                    return null;
            }

            File t_file = File.createTempFile("upload", ".jpg", p_activity.getCacheDir());
            Uri t_uri = FileProvider.getProvider(p_activity)
                    .addPath(t_file.getName(), t_file.getPath(), "image/jpeg", true, ParcelFileDescriptor.MODE_READ_WRITE);
            if (t_uri == null)
            {
                t_file.delete();
                return null;
            }

            s_camera_file = t_file;
            t_capture.putExtra(MediaStore.EXTRA_OUTPUT, t_uri);
            t_capture.addFlags(Intent.FLAG_GRANT_WRITE_URI_PERMISSION | Intent.FLAG_GRANT_READ_URI_PERMISSION);
            return t_capture;
        }
        catch (Exception e)
        {
            Log.i(TAG, "no camera for the page: " + e.getMessage());
            forgetCamera(true);
            return null;
        }
    }

    private static boolean declaresCamera(Activity p_activity)
    {
        try
        {
            String[] t_asked = p_activity.getPackageManager()
                    .getPackageInfo(p_activity.getPackageName(), PackageManager.GET_PERMISSIONS).requestedPermissions;
            if (t_asked != null)
                for (String t_permission : t_asked)
                    if (android.Manifest.permission.CAMERA.equals(t_permission))
                        return true;
        }
        catch (Exception e)
        {
        }
        return false;
    }

    /**
     * Let go of the camera's file: when p_delete, the file goes too (nothing
     * was taken); otherwise it is kept for the page, until forgetTakenBefore
     * finds it a day old.
     */
    private static void forgetCamera(boolean p_delete)
    {
        if (s_camera_file != null)
        {
            if (p_delete)
                removeFile(s_camera_file);
            else
                s_taken_files.add(s_camera_file);
        }
        s_camera_file = null;
    }

    /** Pictures handed to pages before p_time (by the file's time): read and sent long since. */
    private static void forgetTakenBefore(long p_time)
    {
        java.util.Iterator<File> t_files = s_taken_files.iterator();
        while (t_files.hasNext())
        {
            File t_file = t_files.next();
            if (t_file.lastModified() < p_time)
            {
                removeFile(t_file);
                t_files.remove();
            }
        }
    }

    private static void removeFile(File p_file)
    {
        try
        {
            FileProvider.getProvider(NativeControlModule.getContext()).removePath(p_file.getPath());
        }
        catch (Exception e)
        {
        }
        p_file.delete();
    }

    private static Uri[] chosenFiles(Intent p_data)
    {
        if (p_data == null)
            return null;

        ClipData t_clip = p_data.getClipData();
        if (t_clip != null && t_clip.getItemCount() > 0)
        {
            Uri[] t_uris = new Uri[t_clip.getItemCount()];
            for (int i = 0; i < t_uris.length; i++)
                t_uris[i] = t_clip.getItemAt(i).getUri();
            return t_uris;
        }

        Uri t_uri = p_data.getData();
        return t_uri == null ? null : new Uri[] { t_uri };
    }

    ////////////////////////////////////////////////////////////////////////////
    // Downloading a file

    /**
     * A WebView's DownloadListener: the file a page hands over (a PDF it
     * cannot show, a link marked as an attachment) is fetched by the phone's
     * DownloadManager with the page's own cookies, so a signed-in page's file
     * comes down as the person who asked for it, and is opened when it has.
     */
    static final class Downloads implements DownloadListener
    {
        @Override
        public void onDownloadStart(String p_url, String p_user_agent, String p_disposition, String p_mime_type, long p_length)
        {
            Context t_context = NativeControlModule.getContext();
            if (!isFetchable(p_url))
            {
                Log.i(TAG, "not a download the phone can fetch: " + p_url);
                return;
            }

            try
            {
                // a name not in the folder yet: Android 5 and 6 refuse a
                // download over a file that is there (a manual downloaded
                // twice), where later Android picks a free name itself
                String t_name = freeName(t_context.getExternalFilesDir(Environment.DIRECTORY_DOWNLOADS),
                        URLUtil.guessFileName(p_url, p_disposition, p_mime_type));
                DownloadManager.Request t_request = new DownloadManager.Request(Uri.parse(p_url));
                String t_cookies = CookieManager.getInstance().getCookie(p_url);
                if (t_cookies != null && t_cookies.length() > 0)
                    t_request.addRequestHeader("Cookie", t_cookies);
                if (p_user_agent != null && p_user_agent.length() > 0)
                    t_request.addRequestHeader("User-Agent", p_user_agent);
                if (p_mime_type != null && p_mime_type.length() > 0)
                    t_request.setMimeType(p_mime_type);
                t_request.setTitle(t_name);
                t_request.setNotificationVisibility(DownloadManager.Request.VISIBILITY_VISIBLE_NOTIFY_COMPLETED);
                // the app's own folder: no storage permission on any Android
                t_request.setDestinationInExternalFilesDir(t_context, Environment.DIRECTORY_DOWNLOADS, t_name);

                DownloadManager t_manager = (DownloadManager)t_context.getSystemService(Context.DOWNLOAD_SERVICE);
                long t_id = t_manager.enqueue(t_request);
                openWhenDone(t_context, t_manager, t_id);
                Toast.makeText(t_context, "Downloading " + t_name, Toast.LENGTH_SHORT).show();
            }
            catch (Exception e)
            {
                Log.i(TAG, "download refused: " + e.getMessage());
                Toast.makeText(t_context, "This file could not be downloaded.", Toast.LENGTH_SHORT).show();
            }
        }
    }

    /**
     * p_name, or "name-2.ext", "name-3.ext"... the first that p_folder does
     * not hold (p_name when there is no folder to look in).
     */
    public static String freeName(File p_folder, String p_name)
    {
        if (p_folder == null || p_name == null || !new File(p_folder, p_name).exists())
            return p_name;

        int t_dot = p_name.lastIndexOf('.');
        String t_stem = t_dot > 0 ? p_name.substring(0, t_dot) : p_name;
        String t_ext = t_dot > 0 ? p_name.substring(t_dot) : "";
        for (int i = 2; i < 10000; i++)
        {
            String t_try = t_stem + "-" + i + t_ext;
            if (!new File(p_folder, t_try).exists())
                return t_try;
        }
        return t_stem + "-" + System.currentTimeMillis() + t_ext;
    }

    /** Only http and https: DownloadManager fetches nothing else (no data:, blob: or file:). */
    public static boolean isFetchable(String p_url)
    {
        if (p_url == null)
            return false;
        String t_url = p_url.trim().toLowerCase(java.util.Locale.ROOT);
        return t_url.startsWith("http://") || t_url.startsWith("https://");
    }

    private static void openWhenDone(final Context p_context, final DownloadManager p_manager, final long p_id)
    {
        BroadcastReceiver t_receiver = new BroadcastReceiver() {
            @Override
            public void onReceive(Context p_from, Intent p_intent)
            {
                if (p_intent.getLongExtra(DownloadManager.EXTRA_DOWNLOAD_ID, -1) != p_id)
                    return;
                try
                {
                    p_context.unregisterReceiver(this);
                }
                catch (Exception e)
                {
                }
                openDownloaded(p_context, p_manager, p_id);
            }
        };

        IntentFilter t_filter = new IntentFilter(DownloadManager.ACTION_DOWNLOAD_COMPLETE);
        // the DownloadManager is another app: on Android 13 and later the
        // receiver must say it may hear it
        if (Build.VERSION.SDK_INT >= 33)
            p_context.registerReceiver(t_receiver, t_filter, Context.RECEIVER_EXPORTED);
        else
            p_context.registerReceiver(t_receiver, t_filter);
    }

    private static void openDownloaded(Context p_context, DownloadManager p_manager, long p_id)
    {
        Uri t_uri = null;
        String t_type = null;
        try
        {
            t_uri = p_manager.getUriForDownloadedFile(p_id);
            t_type = p_manager.getMimeTypeForDownloadedFile(p_id);
        }
        catch (Exception e)
        {
        }

        if (t_uri == null)
        {
            Toast.makeText(p_context, "The download did not finish.", Toast.LENGTH_SHORT).show();
            return;
        }

        Intent t_view = new Intent(Intent.ACTION_VIEW);
        t_view.setDataAndType(t_uri, t_type);
        t_view.addFlags(Intent.FLAG_GRANT_READ_URI_PERMISSION | Intent.FLAG_ACTIVITY_NEW_TASK);
        try
        {
            p_context.startActivity(t_view);
        }
        catch (ActivityNotFoundException e)
        {
            Toast.makeText(p_context, "Downloaded. No app on this phone opens it.", Toast.LENGTH_LONG).show();
        }
    }
}
