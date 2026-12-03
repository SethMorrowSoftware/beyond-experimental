script "oxt_appimage_probe"

-- Run by tools/ci/appimage_check.py as "<AppImage> -ui <this file>":
-- the AppImage's runtime, its AppRun and the package's launcher in turn
-- start the engine with -ui, which runs this script and quits. It writes
-- where the engine runs from and what the runtime told it, one KEY value
-- per line, then DONE, which the check reads. Nothing here may fail to
-- compile: a script that does not compile prints nothing, and the check
-- then fails on the missing lines.

on startup
   write "ENGINE " & specialFolderPath("engine") & return to stdout
   write "VERSION " & the version & return to stdout
   write "PLATFORM " & the platform & return to stdout
   write "PROCESSOR " & the processor & return to stdout
   write "APPIMAGE " & $APPIMAGE & return to stdout
   write "APPDIR " & $APPDIR & return to stdout
   write "DONE" & return to stdout
   quit 0
end startup
