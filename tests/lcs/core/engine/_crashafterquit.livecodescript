script "_crashAfterQuit"
/*
Run by crashexit.livecodescript (TestCrashAfterQuitKillsNothing) in an
engine of its own, with -ui and lcs-input-files/crash-exit/kill_recorder.c
preloaded. It opens a process, so that the engine has one of its own to
kill as it quits, writes that process's id, and quits. The preloaded
library then crashes the engine while it ends.
*/

on startup
   open process "sleep 120" for read
   write "CHILD" && the last line of the openProcessIds & return to stdout
   quit 0
end startup
