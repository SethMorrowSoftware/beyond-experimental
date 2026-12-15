script "com.livecode.library.worker"
/*
Copyright (C) 2026 OXT-Beyond contributors.

This file is part of OXT-Beyond.

OXT-Beyond is free software; you can redistribute it and/or modify it under
the terms of the GNU General Public License v3 as published by the Free
Software Foundation.

OXT-Beyond is distributed in the hope that it will be useful, but WITHOUT ANY
WARRANTY; without even the implied warranty of MERCHANTABILITY or
FITNESS FOR A PARTICULAR PURPOSE.  See the GNU General Public License
for more details.

You should have received a copy of the GNU General Public License
along with OXT-Beyond.  If not see <http://www.gnu.org/licenses/>.

The stack is named com.livecode.library.worker, though LiveCode Ltd did not
write it, because the build names every script library's package
com.livecode.library.<file name> (extensions/extensions.gyp, and the tools
that read it), and the package must be named as its stack is.

HOW IT WORKS. The engine runs scripts on one thread, and nothing of a script
can be run on another: a handler that takes ten seconds stops the window for
ten seconds. What can run beside it is another engine. A worker is this same
engine started again as a process of its own, without a window ("-ui"), which
is given a script and then asked to call its handlers one after the other;
the stack that asked goes on, and is sent a message with each result.

This library is both halves. In the stack that starts workers it is an
ordinary library. In the process it starts it is the program: the engine
is started with the environment variable OXT_WORKER set, and either

 - with this file as the stack to run, when the engine is one that takes a
   stack on its command line (the IDE's engine, and a standalone engine with
   no application in it): the library is then the main stack and gets
   "startup"; or
 - with nothing, when the engine is a built application, which always opens
   its own stack: the application's startup script loads the libraries it
   was built with before its stack's "startup" is sent, this one puts itself
   among the front scripts when it finds OXT_WORKER set, and so gets
   "startup" first and never passes it. The application's own stack is never
   opened in that process.

Either way "startup" runs the worker (__workerMain) until its input ends,
and then quits.

The two talk through the worker's standard input and output, which the
Background Jobs library gives this one as a job (asyncProcessOpen). Each
thing said is an array (arrayEncode), in base64 so that no byte of it means
anything to a text stream:

 - to the worker: the count of base64 characters, a line feed, the base64
   (with the line breaks base64Encode puts in it) and a line feed. The worker waits for its input, so it uses no
   processor while it has nothing to do, and reads the base64 in one piece.
   Where it can (Linux and macOS) it reads it as the file /dev/stdin, which
   the engine reads as fast as it comes. "read from stdin" is slower: when
   less has come than it was asked for, it waits a quarter of a second
   before it looks again, so a request of megabytes took many seconds. On
   Windows nothing else reads the input, so there the worker takes what
   has come without waiting and looks again after a pause of 1 to
   kWorkerIdlePauseLimit milliseconds (__workerReadStdin). A request of
   more than kWorkerInlineLimit bytes is written to a private folder of the
   worker's own (until 2026-12 on Windows and macOS only). The worker
   receives the line "file " and the file's path in UTF-8 instead of
   reading the whole request from the pipe.
 - from the worker: a line feed, "OXT-WORKER ", the base64 and a line feed.
   A reply of more than kWorkerInlineLimit bytes is written to the same
   folder instead, as the file "r" and a number, and the line says
   "OXT-WORKER file r" and the number. Base64 makes a value a third larger
   and takes time to make and to read, both ways: a reply of 50 MB spent
   over a second in it. The stack tells the worker the folder, and the
   limit, with the script (in __workerSay's first request); a stack that
   could make no folder tells it none, and every reply comes as base64.
   Anything else the worker's script writes to its output ("put" with no
   window) is on other lines, and is passed on as it is (workerOutput).

On Linux the engine's output is held back when it is a pipe until there is
a lot of it, so the worker writes to /dev/stdout as a file there, which the
engine writes at once.

IN A BROWSER. A web standalone can start no process, so there a worker is a
web worker of the page (a thread of the browser's) that loads the engine
again, with the standalone's files. The page's half of this library makes
it with JavaScript of its own (__workerWebInstall): the web worker begins
with a short script that loads the engine, and the engine, which finds no
page to draw in there, starts without a user interface, as "-ui" starts it
on the desktop. The worker's engine is then taken over as a built
application's is on the desktop: this library's extensionInitialize finds
that it is in such a worker (the short script made oxtWorkerBridge), and
its "startup" runs the worker (__workerWebMain).

The two say the same things as on the desktop, arrays in base64, as
messages between the page and the worker (postMessage). The page posts each
request's base64, which the worker's script hands to its engine through
this library's javascriptHandlers (__workerWebRequest); the worker waits
for the next with "wait for messages". The worker posts what it says as
the lines that it writes on the desktop ("OXT-WORKER " and the base64),
which the page's JavaScript hands to this library through its
javascriptHandlers (__workerWebEvent), as the Background Jobs library
hands it a process's output; then its end. Each side's JavaScript calls
its engine a little after the event (setTimeout), so that no script runs
inside one of the browser's event handlers.

A worker in a browser has a file system of its own: the standalone's
files, and none that the page's engine has written (the home folder that
the browser keeps for the site is not loaded there). In the web IDE there
is no standalone for a worker to load: a worker started there fails with
"not supported", as on Android.
*/

on extensionInitialize
   if the target is not me then
      pass extensionInitialize
   end if

   -- A built application started again as a worker: this library is the
   -- program from here. It goes in front so that the application's own
   -- "startup" never runs.
   if __workerIsWorkerProcess() then
      insert the script of me into front
      exit extensionInitialize
   end if

   insert the script of me into back

   if the environment contains "development" then
      set the _ideoverride of me to true
   end if
end extensionInitialize

on extensionFinalize
   if the target is not me then
      pass extensionFinalize
   end if

   remove the script of me from back
end extensionFinalize

/**

Title: Background Workers

Summary: Runs a script's long handlers in another copy of the engine, while the stack goes on.

Author: OXT-Beyond contributors

Type: library

Version: 1.0.0

Description:

A handler that takes a long time stops the stack while it runs: the window
does not redraw, buttons do not answer, and no message is delivered. With
this library such handlers run in a **worker**, a second copy of the
engine with no window, while the stack goes on. The stack is sent a
message with each handler's result.

Start a worker with <workerStart>, giving it the script that holds the
handlers. Call one of them with <workerCall>, which returns at once; the
object that called is sent the message it named when the handler has
returned. Stop the worker with <workerStop>. A worker runs one call at a
time, in the order they were made; start more than one worker to do more
than one thing at once. (On Windows a worker that has had nothing to do
for a while looks for its next call about thirty times a second, so a call
can start a few hundredths of a second after it is made.)

A worker is another process. It shares nothing with the stack that
started it (no objects, no globals, no script local variables, no open
files). What its handlers need they are given as parameters, and what they
find out they return. Parameters and results can be text, numbers, binary
data and arrays, which are copied across. The worker's script is the only
script it has. The stack's own handlers, and libraries that were loaded
with `start using`, are not there unless the script loads them.

Three other messages may be sent to the object that started a worker or
made a call. Handle the ones that are wanted:

- `workerProgress pCall, pValue`: the handler being run called
  `workerSendProgress pValue`.
- `workerOutput pWorker, pText`: the worker's script used `put` with no
  destination, which in the stack would show `pText` in the message box.
  (A line the script writes to its standard output arrives the same way,
  though not always at once: on Linux the engine writes its output when
  enough has gathered.)
- `workerStopped pWorker, pWhy, pErrors`: the worker has ended. `pWhy` is
  "stopped" after <workerStop>, "exit" if the worker ended by itself, or
  "failed" if it could not be started. `pErrors` is what it last wrote to
  its error output, where the engine reports an error it could not send
  back.

Workers need the Background Jobs library, which starts their processes; a
standalone must include both. In a standalone the worker is the
application itself, started again without a window; this library takes
that process over before the application's own `startup` handler runs,
so it must be one of the application's inclusions, not a stack loaded
later.

In a browser a web standalone can start no process, so there a worker is a
web worker of the page, which loads the engine again with the standalone's
files (the Background Jobs library is not needed there). It has a file
system of its own, without the files that the stack has written: what a
handler needs is given to it as parameters. Each is a whole engine, with
as much of the browser's memory as the page's engine takes, so start a few
workers, not many. On Android no process can be started, so a worker
started there ends at once (`workerStopped` with "failed"), and the calls
made to it before that end with the error "worker failed: not supported";
so does a worker started in the web IDE.

Example:
local sWorker

on mouseUp
   if sWorker is empty then
      put workerStart(the script of button "Sums") into sWorker
   end if
   get workerCall(sWorker, "countPrimes", "primesCounted", 5000000)
   put "Counting..." into field "Status"
end mouseUp

on primesCounted pCall, pResult, pError
   if pError is not empty then
      put "Failed:" && pError into field "Status"
   else
      put pResult && "primes" into field "Status"
   end if
end primesCounted

Tags: Library, Worker

*/

-- The line a worker begins each thing it says with
constant kWorkerMarker = "OXT-WORKER "

-- How much of a worker's error output is kept for workerStopped
constant kWorkerErrorLimit = 4000

-- The largest request or reply (encoded with arrayEncode) sent through a
-- worker's input or output; a larger one is sent as a file (see above)
constant kWorkerInlineLimit = 32768

-- Where a worker reads stdin (Windows): the most it takes at once, and the
-- longest it pauses before it looks again, in milliseconds, when nothing
-- has come for a while
constant kWorkerStdinChunk = 1048576
constant kWorkerIdlePauseLimit = 32

-- This library's stack, as the browser's JavaScript finds it
-- (document.liveCode.findStackWithName)
constant kWorkerLibrary = "com.livecode.library.worker"

-- IN THE STACK THAT STARTS WORKERS
-- The workers that have not ended, by number (which is the number of the
-- Background Jobs job that runs the worker's process):
--   ["owner"]    the object that started it
--   ["pieces"]   how many pieces of what it has written are not yet a
--                whole line, and ["piece"][1] on, those pieces in order
--   ["errors"]   the end of what it has written to its error output
--   ["calls"]    the calls it has not answered, as the keys
--   ["stopping"] workerStop was called for it
--   ["folder"]   the folder for requests and replies sent as files, once it
--                has one
--   ["files"]    how many requests have been
local sWorkers
-- For the library's tests: the largest request or reply sent through a
-- worker's input or output, "none" for no limit, or empty for
-- kWorkerInlineLimit (see __workerInlineLimit)
local sInlineLimit
-- For the library's tests: true to have the workers started from here read
-- their input from stdin as they do on Windows, on any system
local sTestStdin
-- The calls that have not been answered, by number: ["worker"], ["target"]
-- (the object to tell) and ["message"]
local sCalls
local sLastCall
-- What is to be sent to the stack's objects, each from a message of its own
-- (see __workerQueue), by number, and the first and last numbers in use
local sDeliveries
local sFirstDelivery
local sLastDelivery

-- IN A WORKER
local sIsWorker
-- The long id of the stack that has the script the worker was given
local sScriptStack
-- Why the script could not be used, if it could not
local sScriptError
-- The call being run
local sCurrentCall
-- The file the worker writes to instead of stdout, where it has to
local sReplyFile
-- The folder the stack gave the worker for replies sent as files, the
-- largest reply that is not, and how many have been
local sReplyFolder
local sReplyLimit
local sReplyFiles
-- The file the worker reads its input from instead of stdin, where it can
local sInputFile
-- Where it cannot: what has come on stdin and has not been taken yet
local sStdinBuffer

-- IN A BROWSER
-- The page's half: the number of the last web worker started
local sWebLastJob
-- The worker's half: whether this engine is a web worker that a page
-- started (empty until it is asked), and the requests that the page has
-- sent and the worker has not yet run, by number, with the first and last
-- numbers in use
local sInBrowserWorker
local sWebRequests
local sWebFirst
local sWebLast

--------------------------------------------------------------------------------
--
-- STARTING AND STOPPING
--

/**
Summary: Starts a worker: another engine, with no window, that runs the handlers of a script.

Syntax: workerStart(<pScript>)

Parameters:
pScript: The script whose handlers the worker is to run, as text: for example `the script of button "Sums"`, or the contents of a script file.

Returns: The number of the worker.

Description:
Use the <workerStart> function to start a worker for handlers that would
otherwise stop the stack while they run.

<workerStart> returns at once, while the worker is still starting. Calls
can be made straight away with <workerCall>: they wait in a queue until
the worker is ready. Starting a worker takes about as long as starting a
small application, so start it once and keep it, rather than one for each
call. In a browser a worker is a web worker of the page, which starts the
engine again from the files that the page has loaded (see the library's
description).

The script is the worker's own copy: changing the object it came from
later changes nothing in the worker. If the script does not compile, every
call ends with an error that says so.

The object whose script called <workerStart> is sent `workerStopped` when
the worker ends, and `workerOutput` for what the worker's script writes
to its output (see the library's description).

A worker cannot start workers of its own.

Example:
put workerStart(the script of stack "Number Crunching") into sWorker

Example:
-- a script kept in a file
put workerStart(url ("file:" & specialFolderPath("resources") & "/sums.livecodescript")) into sWorker

Tags: Library, Worker

References: workerCall (function), workerStop (command), workers (function)
*/
function workerStart pScript
   if __workerIsWorkerProcess() then
      throw "workerStart: a worker cannot start workers"
   end if

   local tOwner, tJob, tWeb
   put __workerCaller() into tOwner

   if the platform is "HTML5" then
      put __workerWebStart() into tJob
      put true into tWeb
   else
      put __workerProcessStart() into tJob
      put false into tWeb
   end if

   put tOwner into sWorkers[tJob]["owner"]
   put 0 into sWorkers[tJob]["pieces"]
   put tWeb into sWorkers[tJob]["web"]

   local tRequest, tLimit, tFolder
   put __workerScriptText(pScript) into tRequest["script"]
   -- Where the worker puts a large reply, and how large (see the top of
   -- the script)
   if not tWeb then
      put __workerInlineLimit() into tLimit
      if tLimit is not empty then
         put __workerFolder(tJob) into tFolder
      end if
      if tFolder is not empty then
         put tFolder into tRequest["folder"]
         put tLimit into tRequest["limit"]
      end if
   end if
   __workerSay tJob, tRequest
   return tJob
end workerStart

-- A worker's process (on the desktop): the number of its job
private function __workerProcessStart
   -- The engine that is running, which the address names after the host
   local tEngine
   set the itemDelimiter to ":"
   put item 2 to -1 of the address into tEngine
   if tEngine is empty then
      -- (Nowhere a process can be started: the job fails, and says why)
      put the address into tEngine
   end if

   -- For an engine that takes a stack on its command line, this library is
   -- the stack. A built application takes no notice of it: there the
   -- library must have been built in, which gives it no file of its own
   -- (and a copy loaded from a file would leave the application's own
   -- "startup" to run in the worker, which would never answer).
   local tArguments, tLibrary
   put "-ui" into tArguments[1]
   put the effective filename of me into tLibrary
   if tLibrary is not empty and tLibrary is not tEngine and there is a file tLibrary then
      if the environment is "standalone application" then
         throw "workerStart: the Background Workers library must be one of the application's inclusions"
      end if
      put tLibrary into tArguments[2]
   end if

   -- The worker is told what it is by its environment, which it gets from
   -- this process as it is when the worker is started
   local tHide, tJob, tError
   put the hideConsoleWindows into tHide
   set the hideConsoleWindows to true
   put "1" into $OXT_WORKER
   -- and which process to end with, if this one ends without stopping it
   -- (see __workerMain)
   put the processID into $OXT_WORKER_PARENT
   if sTestStdin is true then
      put "1" into $OXT_WORKER_STDIN
   end if
   try
      put asyncProcessOpen(tEngine, tArguments, "__workerEvent") into tJob
   catch tError
   end try
   put empty into $OXT_WORKER
   put empty into $OXT_WORKER_PARENT
   put empty into $OXT_WORKER_STDIN
   set the hideConsoleWindows to tHide
   if tError is not empty then
      throw tError
   end if
   return tJob
end __workerProcessStart

/**
Summary: Stops a worker, and the call it is running.

Syntax: workerStop <pWorker>

Parameters:
pWorker: The number of the worker, as <workerStart> returned it.

Description:
Use the <workerStop> command to end a worker that is no longer needed, or
to stop a call that is taking too long: a call cannot be stopped by
itself, because the handler is running in another process, but its worker
can.

The worker's process is ended at once, with any process it started. Each
call it had not answered ends with the error "worker stopped", and the
object that started the worker is sent `workerStopped` with "stopped".

Workers that are still running when the application quits are stopped
then.

The result: Empty, or "no such worker".

Example:
workerStop sWorker
put empty into sWorker

Tags: Library, Worker

References: workerStart (function), workerCall (function)
*/
command workerStop pWorker
   if not __workerExists(pWorker) then
      return "no such worker"
   end if
   put true into sWorkers[pWorker]["stopping"]
   -- Its last event tidies up after it (__workerEnded)
   if sWorkers[pWorker]["web"] is true then
      get __workerJS("__oxtWorkers.stop(" & pWorker & ");")
   else
      asyncCancel pWorker
   end if
   return empty
end workerStop

/**
Summary: Lists the workers that are running.

Syntax: workers()

Returns: The numbers of the workers that have been started and have not ended, one to a line, oldest first.

Example:
repeat for each line tWorker in workers()
   workerStop tWorker
end repeat

Tags: Library, Worker

References: workerStart (function), workerStop (command), workerPending (function)
*/
function workers
   local tWorkers
   put the keys of sWorkers into tWorkers
   sort lines of tWorkers ascending numeric
   return tWorkers
end workers

/**
Summary: Returns how many calls a worker has not yet answered.

Syntax: workerPending(<pWorker>)

Parameters:
pWorker: The number of the worker.

Returns: The number of calls made to the worker with <workerCall> whose message has not been sent yet, counting the one being run. Empty if there is no such worker.

Example:
if workerPending(sWorker) is 0 then
   workerStop sWorker
end if

Tags: Library, Worker

References: workerCall (function), workers (function)
*/
function workerPending pWorker
   if not __workerExists(pWorker) then
      return empty
   end if
   return the number of elements of sWorkers[pWorker]["calls"]
end workerPending

--------------------------------------------------------------------------------
--
-- CALLS
--

/**
Summary: Calls a handler of a worker's script, without waiting for it.

Syntax: workerCall(<pWorker>, <pHandler>, <pMessage> [, <pParameter>, ...])

Parameters:
pWorker: The number of the worker, as <workerStart> returned it.
pHandler: The name of the handler to call: a function or a command of the script the worker was started with.
pMessage: The name of the message to send to this object when the handler has returned.
pParameter: The handler's parameters, as many as it takes. Each can be text, a number, binary data or an array.

Returns: The number of the call.

Description:
Use the <workerCall> function to run a handler in a worker while the
stack goes on.

<workerCall> returns at once. When the handler has returned, the object
whose script called <workerCall> is sent <pMessage> with three parameters
(the number of the call, the handler's result, and an error).

- The result is what a function returned, or what a command returned
  with `return` (which a script that calls the command directly finds in
  `the result`). It can be text, a number, binary data or an array.
- The error is empty if the handler ran to its end. Otherwise it is what
  the handler threw, or the engine's error for the statement that failed,
  or one of: "no such handler" (the script has no handler of that name),
  a line beginning "script error" (the worker's script did not compile),
  "worker stopped" (the worker ended before it answered, whether
  <workerStop> was called or the process ended by itself), or a line
  beginning "worker failed" (the worker could not be started).

The message arrives as one sent `in 0 seconds` would: when the handlers
that are running have finished, or while one of them waits `with
messages`.

A worker runs one call at a time, in the order they were made. The
parameters are copied to the worker and the result is copied back, so a
change the handler makes to a parameter is not seen here.

While it runs, the handler can report how far it has got with
`workerSendProgress`. This object is then sent `workerProgress` with the
number of the call and the value.

Example:
get workerCall(sWorker, "thumbnailOf", "thumbnailMade", tImageData, 128)

on thumbnailMade pCall, pResult, pError
   if pError is empty then
      set the text of image "Thumbnail" to pResult
   end if
end thumbnailMade

Tags: Library, Worker

References: workerStart (function), workerStop (command), workerSendProgress (command), workerPending (function)
*/
function workerCall pWorker, pHandler, pMessage
   if not __workerExists(pWorker) then
      throw "workerCall: no such worker"
   end if
   if not __workerIsName(pHandler) then
      throw "workerCall: not the name of a handler"
   end if
   if pMessage is empty then
      throw "workerCall: no message to send when the handler has returned"
   end if
   if sWorkers[pWorker]["stopping"] then
      throw "workerCall: the worker has been stopped"
   end if

   local tRequest
   add 1 to sLastCall
   put sLastCall into tRequest["id"]
   put pHandler into tRequest["handler"]
   put the paramCount - 3 into tRequest["count"]
   local i
   repeat with i = 4 to the paramCount
      put param(i) into tRequest["params"][i - 3]
   end repeat

   put pWorker into sCalls[sLastCall]["worker"]
   put __workerCaller() into sCalls[sLastCall]["target"]
   put pMessage into sCalls[sLastCall]["message"]
   put true into sWorkers[pWorker]["calls"][sLastCall]

   -- (If the process has just ended, its last event is on its way, and
   -- ends this call with the others)
   __workerSay pWorker, tRequest
   return sLastCall
end workerCall

/**
Summary: In a worker, reports the progress of the call being run.

Syntax: workerSendProgress <pValue>

Parameters:
pValue: What to report: text, a number, binary data or an array.

Description:
Use the <workerSendProgress> command in a handler that a worker runs, to
tell the stack how far it has got.

The object that made the call with <workerCall> is sent the message
`workerProgress pCall, pValue`, with the number of the call and the
value. Each report is copied to the stack, so report every so often, not
every time round a loop.

Outside a worker, and in a worker that is not running a call, the command
does nothing.

Example:
function countPrimes pLimit
   local tCount
   repeat with i = 2 to pLimit
      if isPrime(i) then add 1 to tCount
      if i mod 100000 is 0 then workerSendProgress round(100 * i / pLimit)
   end repeat
   return tCount
end countPrimes

Example:
-- in the stack
on workerProgress pCall, pPercent
   set the thumbPosition of scrollbar "Progress" to pPercent
end workerProgress

Tags: Library, Worker

References: workerCall (function)
*/
command workerSendProgress pValue
   if sIsWorker is not true or sCurrentCall is empty then
      exit workerSendProgress
   end if
   local tReply
   put sCurrentCall into tReply["id"]
   put true into tReply["progress"]
   put pValue into tReply["value"]
   __workerReply tReply
end workerSendProgress

--------------------------------------------------------------------------------
--
-- THE STACK'S SIDE
--

-- The object whose script called the library: the one to send messages to
private function __workerCaller
   local tLine, tObject
   put -1 into tLine
   repeat while item 1 to -3 of line tLine of the executionContexts is the long id of me \
         or item 1 to -4 of line tLine of the executionContexts is the long id of me
      subtract 1 from tLine
      if line tLine of the executionContexts is empty then
         exit repeat
      end if
   end repeat
   put item 1 to -3 of line tLine of the executionContexts into tObject
   -- (a handler of a behavior has the behavior's object as one more item)
   if not exists(tObject) then
      delete item -1 of tObject
   end if
   if tObject is empty or not exists(tObject) then
      return the long id of the target
   end if
   return tObject
end __workerCaller

-- Whether pWorker is a worker that has not ended. It asks for one element
-- of the worker's array, its owner, which every worker has, and not for the
-- worker's whole array: to give the whole of it (as "is an array" asks)
-- the engine makes a fixed copy of it, its calls included, and the next
-- call added to it makes it changeable again, a copy of each in turn. With
-- many calls waiting, each call took longer than the last.
private function __workerExists pWorker
   return pWorker is not empty and sWorkers[pWorker]["owner"] is not empty
end __workerExists

private function __workerIsName pName
   return matchText(pName, "^[A-Za-z_][A-Za-z0-9_.]*$")
end __workerIsName

-- A script as a worker takes it: without the line that names a script-only
-- stack, which is not part of its script. The line is left empty, so that
-- the lines an error names are the lines of the file.
private function __workerScriptText pScript
   if word 1 of line 1 of pScript is "script" and char 1 of word 2 of line 1 of pScript is quote then
      put empty into line 1 of pScript
   end if
   return pScript
end __workerScriptText

-- An array as the base64 it is sent as, with no line breaks
private function __workerEncode pArray
   local tText
   put base64Encode(arrayEncode(pArray)) into tText
   replace return with empty in tText
   replace numToChar(13) with empty in tText
   return tText
end __workerEncode

-- Say something to a worker: the length, the base64, each with a line feed;
-- or a request that is large as a file, and the line "file <path>"
private command __workerSay pWorker, pRequest
   local tData, tFile
   -- To a web worker: the base64, as a message of its own
   if sWorkers[pWorker]["web"] is true then
      get __workerJS("__oxtWorkers.say(" & pWorker & ",'" & __workerEncode(pRequest) & "');")
      exit __workerSay
   end if
   local tLimit
   put __workerInlineLimit() into tLimit
   if tLimit is not empty then
      put arrayEncode(pRequest) into tData
      if the number of bytes of tData > tLimit then
         put __workerRequestFile(pWorker) into tFile
      end if
   end if
   if tFile is not empty then
      put tData into url ("binfile:" & tFile)
      if the result is empty then
         asyncProcessWrite pWorker, "file " & textEncode(tFile, "UTF-8") & numToChar(10)
         exit __workerSay
      end if
      -- (If it cannot be written, the request goes the slow way)
      delete file tFile
   end if

   -- The base64 keeps the line breaks base64Encode puts in it: the worker
   -- reads it by its count, not as a line, and base64Decode passes over
   -- them. Taking them out cost as long as the encoding itself.
   local tText
   if tData is empty then
      put arrayEncode(pRequest) into tData
   end if
   put base64Encode(tData) into tText
   asyncProcessWrite pWorker, the number of chars of tText & numToChar(10) & tText & numToChar(10)
end __workerSay

-- The largest request or reply sent through the pipe, or empty for no limit
private function __workerInlineLimit
   if sInlineLimit is "none" then
      return empty
   end if
   if sInlineLimit is empty then
      return kWorkerInlineLimit
   end if
   return sInlineLimit
end __workerInlineLimit

-- A new file for a request to a worker, in its folder; empty if there
-- cannot be one
private function __workerRequestFile pWorker
   local tFolder
   put __workerFolder(pWorker) into tFolder
   if tFolder is empty then
      return empty
   end if
   add 1 to sWorkers[pWorker]["files"]
   return tFolder & "/" & sWorkers[pWorker]["files"]
end __workerRequestFile

-- The folder of a worker's own for its requests and replies sent as files,
-- which only this user can read (it may hold anything a script passes),
-- made the first time it is asked for; empty if there cannot be one
private function __workerFolder pWorker
   local tFolder, tMask
   put sWorkers[pWorker]["folder"] into tFolder
   if tFolder is empty or there is not a folder tFolder then
      put specialFolderPath("temporary") into tFolder
      if tFolder is empty or there is not a folder tFolder then
         return empty
      end if
      put "/oxt-worker-" & the processID & "-" & pWorker & "-" & random(1000000000) after tFolder
      if the platform is not "Win32" then
         put the umask into tMask
         -- 63 is octal 077: none for the group or others
         set the umask to 63
      end if
      create folder tFolder
      if tMask is not empty then
         set the umask to tMask
      end if
      if there is not a folder tFolder then
         return empty
      end if
      put tFolder into sWorkers[pWorker]["folder"]
   end if
   return tFolder
end __workerFolder

-- A reply the worker sent as the file pName of its folder, which is then
-- deleted; empty if there is no such reply. Only a name the library gives
-- ("r" and a number) is taken, and only from the worker's own folder.
private function __workerReplyFile pWorker, pName
   local tFile, tData, tReply, tError
   if sWorkers[pWorker]["folder"] is empty or not matchText(pName, "^r[0-9]+$") then
      return empty
   end if
   put sWorkers[pWorker]["folder"] & "/" & pName into tFile
   if there is not a file tFile then
      return empty
   end if
   put url ("binfile:" & tFile) into tData
   delete file tFile
   try
      put arrayDecode(tData) into tReply
   catch tError
   end try
   return tReply
end __workerReplyFile

-- A worker's folder, and the requests it had not read yet
private command __workerRemoveFolder pFolder
   if pFolder is empty or there is not a folder pFolder then
      exit __workerRemoveFolder
   end if
   local tFile
   repeat for each line tFile in files(pFolder)
      delete file (pFolder & "/" & tFile)
   end repeat
   delete folder pFolder
end __workerRemoveFolder

-- For the library's tests: the largest request to send through a worker's
-- input (an integer), "none" for no limit, or empty for the platform's own
on __workerTestInlineLimit pLimit
   put pLimit into sInlineLimit
end __workerTestInlineLimit

-- For the library's tests: true to have the workers started from now on
-- read their input from stdin, as on Windows, so that that way is tested
-- on every system; false for each system's own way
on __workerTestStdin pStdin
   put pStdin is true into sTestStdin
end __workerTestStdin

-- An event of a worker's process, from the Background Jobs library
on __workerEvent pJob, pEvent, pData, pCode
   if not __workerExists(pJob) then
      exit __workerEvent
   end if

   switch pEvent
      case "output"
         __workerHeard pJob, pData
         break
      case "error"
         put pData after sWorkers[pJob]["errors"]
         if the number of chars of sWorkers[pJob]["errors"] > kWorkerErrorLimit then
            put char -kWorkerErrorLimit to -1 of sWorkers[pJob]["errors"] into sWorkers[pJob]["errors"]
         end if
         break
      default
         __workerEnded pJob, pEvent, pData
         break
   end switch
end __workerEvent

--------------------------------------------------------------------------------
--
-- THE PAGE'S SIDE, IN A BROWSER
--

-- A web worker of the page: the number of the new worker. Its events come
-- to __workerWebEvent, as a process's come to __workerEvent.
private function __workerWebStart
   local tJob, tStarted
   __workerWebInstall
   if sWebLastJob is empty then
      put 0 into sWebLastJob
   end if
   add 1 to sWebLastJob
   put sWebLastJob into tJob
   if the environment is "development" then
      -- The web IDE: there is no standalone for a worker to load
      put __workerJS("__oxtWorkers.fail(" & tJob & ",'not supported'); return 'no';") into tStarted
   else
      put __workerJS("return __oxtWorkers.start(" & tJob & ");") into tStarted
   end if
   -- (The JavaScript says "no" when it has sent the worker's failure
   -- itself. Anything else, it did not run.)
   if tStarted is not "yes" and tStarted is not "no" then
      __workerQueue the long id of me, "__workerEvent", tJob, "failed", "not supported"
   end if
   return tJob
end __workerWebStart

-- An event of a web worker, from the page's JavaScript: "output" (what the
-- worker said, as the lines a process writes), "error" (an error of the
-- worker's), and then one of "exit", "failed" and "cancelled", as a
-- process's events are
on __workerWebEvent pJob, pEvent, pData
   if pJob is empty or sWorkers[pJob]["web"] is not true then
      exit __workerWebEvent
   end if
   __workerEvent pJob, pEvent, pData
end __workerWebEvent

-- JavaScript's result, as text (empty after an error). Only in a browser:
-- on a Mac, "do ... as JavaScript" runs AppleScript's JavaScript.
private function __workerJS pScript
   local tResult, tError
   try
      do "(function(){" & pScript & "})()" as "JavaScript"
      put the result into tResult
   catch tError
      put empty into tResult
   end try
   return tResult
end __workerJS

-- The page's JavaScript for web workers, window.__oxtWorkers, made once
private command __workerWebInstall
   if __workerJS("return window.__oxtWorkers ? 'yes' : 'no';") is "yes" then
      exit __workerWebInstall
   end if
   -- The handler that the JavaScript calls
   set the cJavascriptHandlers of me to "__workerWebEvent"
   get __workerJS(__workerWebScript())
end __workerWebInstall

-- One line a statement: a single "put" of every line joined with "&" is an
-- expression as deep as the script is long, which used more of the
-- thread's stack than an iPhone gives a page (the Mobile Web library
-- found it)
private function __workerWebScript
   local tScript
   put "var lib = '" & kWorkerLibrary & "';" & return after tScript
   put "var ww = {workers: {}, ready: {}, urls: {}, queue: [], timer: null};" & return after tScript
   -- To the library, a little after the browser's event
   put "function call(job, ev, data) {" & return after tScript
   put "  ww.queue.push([job, ev, data]);" & return after tScript
   put "  if (ww.timer === null) ww.timer = setTimeout(flush, 0);" & return after tScript
   put "}" & return after tScript
   put "function flush() {" & return after tScript
   put "  ww.timer = null;" & return after tScript
   put "  var q = ww.queue; ww.queue = [];" & return after tScript
   put "  var h = document.liveCode && document.liveCode.findStackWithName(lib);" & return after tScript
   put "  if (!h || !h.__workerWebEvent) return;" & return after tScript
   put "  for (var i = 0; i < q.length; i++) h.__workerWebEvent(q[i][0], q[i][1], q[i][2]);" & return after tScript
   put "}" & return after tScript
   -- Where the engine is: its script (the engine records it as it loads,
   -- or the page's script element), its WebAssembly next to it unless the
   -- page puts it elsewhere (locateFile), and the standalone's files
   put "function where() {" & return after tScript
   put "  var engine = Module['livecodeEngineURL'] || '', zip = Module['livecodeStandaloneUrl'] || '', i, s, wasm;" & return after tScript
   put "  if (!engine) {" & return after tScript
   put "    s = document.getElementsByTagName('script');" & return after tScript
   put "    for (i = 0; i < s.length; i++) if (/-community-[^\/]*\.js([?#].*)?$/.test(s[i].src || '')) engine = s[i].src;" & return after tScript
   put "  }" & return after tScript
   put "  if (!engine || !zip) return null;" & return after tScript
   put "  engine = new URL(engine, document.baseURI).href;" & return after tScript
   put "  wasm = engine.replace(/\.js([?#].*)?$/, '.wasm');" & return after tScript
   put "  if (typeof Module['locateFile'] === 'function') {" & return after tScript
   put "    try { wasm = new URL(Module['locateFile'](wasm.replace(/^.*\//, ''), engine.replace(/[^\/]*$/, '')), document.baseURI).href; } catch (e) {}" & return after tScript
   put "  }" & return after tScript
   put "  return {lib: lib, engine: engine, wasm: wasm, zip: new URL(zip, document.baseURI).href};" & return after tScript
   put "}" & return after tScript
   -- The web worker's own script, which loads the engine there
   put "function workerMain(at) {" & return after tScript
   put "  var oxt = {ready: false, done: false, inbox: [], timer: null};" & return after tScript
   put "  function say(type, text) { postMessage({type: type, text: text}); }" & return after tScript
   -- The worker's end, said once. The engine is kept alive as a page's is,
   -- so its exit() calls no onExit: the library says it when the worker's
   -- script quits (shutdown), and exit() throws an ExitStatus out of what
   -- had resumed the engine.
   put "  function over(type, text) { if (!oxt.done) { oxt.done = true; say(type, text); } }" & return after tScript
   put "  function exited(e) { if (!e || e.name !== 'ExitStatus') return false; over('exit', String(e.status)); return true; }" & return after tScript
   put "  function flush() {" & return after tScript
   put "    oxt.timer = null;" & return after tScript
   put "    if (oxt.done || !oxt.ready || !oxt.inbox.length) return;" & return after tScript
   put "    try {" & return after tScript
   put "      var h = self.liveCode && self.liveCode.findStackWithName(at.lib);" & return after tScript
   put "      if (!h || !h.__workerWebRequest) return;" & return after tScript
   put "      while (oxt.inbox.length && !oxt.done) h.__workerWebRequest(oxt.inbox.shift());" & return after tScript
   put "    } catch (e) { if (!exited(e)) throw e; }" & return after tScript
   put "  }" & return after tScript
   put "  function schedule() { if (oxt.timer === null) oxt.timer = setTimeout(flush, 0); }" & return after tScript
   put "  self.oxtWorkerBridge = {" & return after tScript
   put "    ready: function() { oxt.ready = true; say('ready', ''); schedule(); }," & return after tScript
   put "    reply: function(text) { say('out', '\nOXT-WORKER ' + text + '\n'); }," & return after tScript
   put "    exit: function() { over('exit', ''); }" & return after tScript
   put "  };" & return after tScript
   put "  self.onmessage = function(e) { oxt.inbox.push(String(e.data)); schedule(); };" & return after tScript
   put "  self.addEventListener('error', function(e) { if (exited(e.error) || oxt.done) e.preventDefault(); });" & return after tScript
   -- The engine starts in a promise (once its WebAssembly is loaded): what
   -- goes wrong there is a rejection, which the page is not told of
   put "  self.addEventListener('unhandledrejection', function(e) {" & return after tScript
   put "    var r = e.reason;" & return after tScript
   put "    e.preventDefault();" & return after tScript
   put "    if (exited(r) || oxt.done) return;" & return after tScript
   put "    var text = String((r && r.message) || r);" & return after tScript
   put "    if (oxt.ready) say('err', text + '\n'); else over('failed', 'the engine could not start: ' + text);" & return after tScript
   put "  });" & return after tScript
   put "  self.Module = {" & return after tScript
   put "    livecodeStandalone: at.zip," & return after tScript
   -- (the home folder that the browser keeps is the page's)
   put "    livecodePersistent: false," & return after tScript
   put "    locateFile: function(path) { return /\.wasm$/.test(path) ? at.wasm : new URL(path, at.engine).href; }," & return after tScript
   put "    print: function(text) { say('out', text + '\n'); }," & return after tScript
   put "    printErr: function(text) { say('err', text + '\n'); }," & return after tScript
   put "    onExit: function(code) { over('exit', String(code)); }," & return after tScript
   put "    onAbort: function(what) { say('err', 'the engine stopped: ' + what + '\n'); over('exit', '1'); }," & return after tScript
   -- The engine's run has gone as far as its first wait: the library has
   -- said that it is ready by then, unless the engine could not start
   put "    postRun: [function() { if (!oxt.ready) over('failed', 'the engine did not start'); }]" & return after tScript
   put "  };" & return after tScript
   put "  try { importScripts(at.engine); } catch (e) { over('failed', 'cannot load the engine: ' + ((e && e.message) || e)); }" & return after tScript
   put "}" & return after tScript
   put "function end(job) {" & return after tScript
   put "  var w = ww.workers[job];" & return after tScript
   put "  delete ww.workers[job]; delete ww.ready[job];" & return after tScript
   put "  if (ww.urls[job]) { URL.revokeObjectURL(ww.urls[job]); delete ww.urls[job]; }" & return after tScript
   put "  if (w) w.terminate();" & return after tScript
   put "}" & return after tScript
   -- "yes", or "no" when it has sent the worker's failure
   put "ww.start = function(job) {" & return after tScript
   put "  var at = where(), url = null, w;" & return after tScript
   put "  if (!at || typeof Worker !== 'function' || typeof Blob !== 'function') { call(job, 'failed', 'not supported'); return 'no'; }" & return after tScript
   put "  try {" & return after tScript
   put "    url = URL.createObjectURL(new Blob(['(' + workerMain.toString() + ')(' + JSON.stringify(at) + ');'], {type: 'text/javascript'}));" & return after tScript
   put "    w = new Worker(url);" & return after tScript
   put "  } catch (e) {" & return after tScript
   put "    if (url) URL.revokeObjectURL(url);" & return after tScript
   put "    call(job, 'failed', String((e && e.message) || e));" & return after tScript
   put "    return 'no';" & return after tScript
   put "  }" & return after tScript
   put "  ww.workers[job] = w; ww.urls[job] = url;" & return after tScript
   put "  w.onmessage = function(e) {" & return after tScript
   put "    var m = e.data || {};" & return after tScript
   put "    if (ww.workers[job] !== w) return;" & return after tScript
   put "    if (ww.urls[job]) { URL.revokeObjectURL(ww.urls[job]); delete ww.urls[job]; }" & return after tScript
   put "    if (m.type === 'ready') ww.ready[job] = true;" & return after tScript
   put "    else if (m.type === 'out') call(job, 'output', m.text);" & return after tScript
   put "    else if (m.type === 'err') call(job, 'error', m.text);" & return after tScript
   put "    else if (m.type === 'exit') { end(job); call(job, 'exit', ''); }" & return after tScript
   put "    else if (m.type === 'failed') { end(job); call(job, 'failed', m.text); }" & return after tScript
   put "  };" & return after tScript
   -- An error that the worker did not catch: before it is ready, the
   -- engine could not start there
   put "  w.onerror = function(e) {" & return after tScript
   put "    if (e && e.preventDefault) e.preventDefault();" & return after tScript
   put "    if (ww.workers[job] !== w) return;" & return after tScript
   put "    var text = (e && e.message) || 'the worker failed';" & return after tScript
   put "    if (ww.ready[job]) { call(job, 'error', text + '\n'); return; }" & return after tScript
   put "    end(job); call(job, 'failed', text);" & return after tScript
   put "  };" & return after tScript
   put "  return 'yes';" & return after tScript
   put "};" & return after tScript
   put "ww.say = function(job, text) { var w = ww.workers[job]; if (w) w.postMessage(text); };" & return after tScript
   put "ww.stop = function(job) { if (ww.workers[job]) { end(job); call(job, 'cancelled', ''); } };" & return after tScript
   put "ww.fail = function(job, why) { call(job, 'failed', why); };" & return after tScript
   put "window.__oxtWorkers = ww;" & return after tScript
   return tScript
end __workerWebScript

-- What a worker has written: whole lines are taken, the rest waits
private command __workerHeard pWorker, pData
   local tLineFeed
   put numToChar(10) into tLineFeed

   -- A piece with no line feed in it is kept as it came, beside those
   -- before it, until a line feed comes. Adding each piece to the end of
   -- one buffer kept in sWorkers copied the whole buffer every time (to
   -- add to an element of an array the engine copies the element), so a
   -- reply of 50 MB, which comes in hundreds of pieces of 64 KB, took
   -- seconds to put together. The pieces are put together once, in a
   -- variable of the handler's own.
   if tLineFeed is not in pData then
      add 1 to sWorkers[pWorker]["pieces"]
      put pData into sWorkers[pWorker]["piece"][sWorkers[pWorker]["pieces"]]
      exit __workerHeard
   end if

   local tWhole, tTail, i
   repeat with i = 1 to sWorkers[pWorker]["pieces"]
      put sWorkers[pWorker]["piece"][i] after tWhole
   end repeat
   delete variable sWorkers[pWorker]["piece"]
   put 0 into sWorkers[pWorker]["pieces"]
   put pData after tWhole

   -- Everything up to the last line feed is whole lines. What follows it
   -- in this piece is the start of the next.
   set the lineDelimiter to tLineFeed
   if the last char of pData is tLineFeed then
      put 0 into tTail
   else
      put the number of chars of line -1 of pData into tTail
   end if
   if tTail > 0 then
      put 1 into sWorkers[pWorker]["pieces"]
      put char -tTail to -1 of tWhole into sWorkers[pWorker]["piece"][1]
      delete char -tTail to -1 of tWhole
   end if

   local tLine, tStart, tSaid, tReply, tError
   repeat for each line tLine in tWhole
      if the last char of tLine is numToChar(13) then
         delete the last char of tLine
      end if
      if tLine is empty then
         next repeat
      end if

      put offset(kWorkerMarker, tLine) into tStart
      if tStart is 0 then
         __workerQueue sWorkers[pWorker]["owner"], "workerOutput", pWorker, tLine
         next repeat
      end if
      if tStart > 1 then
         __workerQueue sWorkers[pWorker]["owner"], "workerOutput", pWorker, char 1 to tStart - 1 of tLine
      end if

      -- The base64 of the reply, or "file" and the name of the file it is
      -- in (base64 has no spaces)
      put char tStart + the number of chars of kWorkerMarker to -1 of tLine into tSaid
      put empty into tReply
      if word 1 of tSaid is "file" and the number of words of tSaid is 2 then
         put __workerReplyFile(pWorker, word 2 of tSaid) into tReply
      else
         try
            put arrayDecode(base64Decode(tSaid)) into tReply
         catch tError
         end try
      end if
      if tReply is an array then
         __workerAnswered pWorker, tReply
      else
         -- A line of the worker's script's own that only begins as the
         -- library's do (it wrote "OXT-WORKER " itself): it is output like
         -- any other, not something to drop
         __workerQueue sWorkers[pWorker]["owner"], "workerOutput", pWorker, char tStart to -1 of tLine
      end if
   end repeat
end __workerHeard

-- Something a worker said
private command __workerAnswered pWorker, pReply
   if pReply["output"] is true then
      __workerQueue sWorkers[pWorker]["owner"], "workerOutput", pWorker, pReply["value"]
      exit __workerAnswered
   end if

   local tCall
   put pReply["id"] into tCall
   if tCall is empty or sCalls[tCall] is not an array or sCalls[tCall]["worker"] is not pWorker then
      exit __workerAnswered
   end if

   if pReply["progress"] is true then
      __workerQueue sCalls[tCall]["target"], "workerProgress", tCall, pReply["value"]
      exit __workerAnswered
   end if

   local tTarget, tMessage
   put sCalls[tCall]["target"] into tTarget
   put sCalls[tCall]["message"] into tMessage
   delete variable sCalls[tCall]
   delete variable sWorkers[pWorker]["calls"][tCall]
   __workerQueue tTarget, tMessage, tCall, pReply["result"], pReply["error"]
end __workerAnswered

-- A worker's process has ended: every call it had not answered ends too
private command __workerEnded pWorker, pEvent, pData
   local tError, tWhy
   switch pEvent
      case "failed"
         put "worker failed:" && pData into tError
         put "failed" into tWhy
         break
      case "cancelled"
         put "worker stopped" into tError
         put "stopped" into tWhy
         break
      default
         put "worker stopped" into tError
         put "exit" into tWhy
         break
   end switch
   if sWorkers[pWorker]["stopping"] then
      put "stopped" into tWhy
   end if

   local tCalls, tCall
   put the keys of sWorkers[pWorker]["calls"] into tCalls
   sort lines of tCalls ascending numeric
   repeat for each line tCall in tCalls
      __workerQueue sCalls[tCall]["target"], sCalls[tCall]["message"], tCall, empty, tError
      delete variable sCalls[tCall]
   end repeat

   local tOwner, tErrors
   put sWorkers[pWorker]["owner"] into tOwner
   put sWorkers[pWorker]["errors"] into tErrors
   __workerRemoveFolder sWorkers[pWorker]["folder"]
   delete variable sWorkers[pWorker]
   __workerQueue tOwner, "workerStopped", pWorker, tWhy, tErrors
end __workerEnded

-- Send a message to one of the stack's objects, from a message of its own:
-- a handler of the stack's that fails, or that calls this library, then
-- does so with nothing of this library's half done. They are sent in the
-- order they were queued.
private command __workerQueue pTarget, pMessage, pFirst, pSecond, pThird
   if sLastDelivery is empty then
      put 0 into sLastDelivery
      put 1 into sFirstDelivery
   end if
   add 1 to sLastDelivery
   put pTarget into sDeliveries[sLastDelivery]["target"]
   put pMessage into sDeliveries[sLastDelivery]["message"]
   put pFirst into sDeliveries[sLastDelivery]["first"]
   put pSecond into sDeliveries[sLastDelivery]["second"]
   put pThird into sDeliveries[sLastDelivery]["third"]
   send "__workerDeliver" to me in 0 milliseconds
end __workerQueue

on __workerDeliver
   if sFirstDelivery is empty or sFirstDelivery > sLastDelivery then
      exit __workerDeliver
   end if

   local tDelivery
   put sDeliveries[sFirstDelivery] into tDelivery
   delete variable sDeliveries[sFirstDelivery]
   add 1 to sFirstDelivery

   -- An object that has been deleted has no messages coming
   if not exists(tDelivery["target"]) then
      exit __workerDeliver
   end if
   dispatch tDelivery["message"] to tDelivery["target"] with \
         tDelivery["first"], tDelivery["second"], tDelivery["third"]
end __workerDeliver

--------------------------------------------------------------------------------
--
-- THE WORKER'S SIDE
--

private function __workerIsWorkerProcess
   return sIsWorker is true or $OXT_WORKER is not empty or __workerInBrowserWorker()
end __workerIsWorkerProcess

-- Whether this engine is a web worker that a page started: the worker's
-- script makes oxtWorkerBridge before it loads the engine
private function __workerInBrowserWorker
   if the platform is not "HTML5" then
      return false
   end if
   if sInBrowserWorker is empty then
      put (__workerJS("return typeof oxtWorkerBridge === 'object' && typeof WorkerGlobalScope !== 'undefined';") is "true") \
            into sInBrowserWorker
   end if
   return sInBrowserWorker
end __workerInBrowserWorker

-- The first message of an engine. In a worker it is the whole run: as the
-- main stack of an engine started with this file, or from the front of a
-- built application's message path (see extensionInitialize).
on startup
   if not __workerIsWorkerProcess() then
      pass startup
   end if
   __workerMain
end startup

-- The worker's script has quit. In a browser the page hears it from here:
-- the engine's end is not told to the page, which keeps its engine alive
-- after its run, and the worker's engine is the page's.
on shutdown
   if sIsWorker is true and the platform is "HTML5" then
      get __workerJS("oxtWorkerBridge.exit();")
   end if
   pass shutdown
end shutdown

private command __workerMain
   local tFile, tLine, tLength, tText, tRequest, tError
   put true into sIsWorker
   -- A stack that crashes, or is killed, stops none of its workers, and a
   -- worker that is running a call does not read its input, so would not
   -- see it end: it ends with the stack's process instead, whatever ends
   -- that. An engine of this version or later has seen to it as it
   -- started, from the environment this library gave the worker, since a
   -- worker on the desktop has not loaded the Background Jobs library; one
   -- that has (a standalone that includes it) asks again, which is no
   -- harm. An older engine and library leave it to the input's end.
   local tParent
   put $OXT_WORKER_PARENT into tParent
   if tParent is not empty and the platform is not "HTML5" then
      try
         get asyncEndWithParent(tParent)
      catch tError
      end try
   end if
   -- What this process starts is not a worker: a program that the script
   -- runs gets the environment without the mark
   put empty into $OXT_WORKER
   put empty into $OXT_WORKER_PARENT

   -- The script the worker is given calls this library's handlers
   -- (workerSendProgress), so the library has to be in its message path
   if the long id of me is not among the lines of the frontScripts and \
         the long id of me is not among the lines of the backScripts then
      insert the script of me into back
   end if

   -- In a browser the requests come as messages from the page
   if the platform is "HTML5" then
      __workerWebMain
      quit 0
   end if

   -- The engine holds back what it writes to a pipe on Linux until there is
   -- a lot of it; a file is written at once
   if the platform is "Linux" then
      repeat for each item tFile in "/dev/stdout,/proc/self/fd/1"
         open file tFile for binary append
         if the result is empty then
            put tFile into sReplyFile
            exit repeat
         end if
      end repeat
   end if

   -- And it reads its input faster as a file (see the top of the script),
   -- unless the library's tests ask for stdin, as on Windows
   local tStdin
   put $OXT_WORKER_STDIN is "1" into tStdin
   put empty into $OXT_WORKER_STDIN
   if the platform is not "Win32" and not tStdin then
      repeat for each item tFile in "/dev/stdin,/proc/self/fd/0"
         open file tFile for binary read
         if the result is empty then
            put tFile into sInputFile
            exit repeat
         end if
      end repeat
   end if

   repeat forever
      -- The length, and then that many characters and a line feed; or a
      -- file
      put empty into tRequest
      if not __workerRead(empty, tLine) then
         -- The input has ended: the stack closed it, or has gone
         exit repeat
      end if
      if word 1 of tLine is "file" then
         put textDecode(char 6 to -1 of tLine, "UTF-8") into tFile
         if the last char of tFile is numToChar(10) then
            delete the last char of tFile
         end if
         try
            put arrayDecode(url ("binfile:" & tFile)) into tRequest
         catch tError
         end try
         delete file tFile
      else
         put word 1 of tLine into tLength
         if tLength is not an integer or tLength < 1 then
            next repeat
         end if
         if not __workerRead(tLength, tText) or not __workerRead(empty, tLine) then
            exit repeat
         end if
         try
            put arrayDecode(base64Decode(tText)) into tRequest
         catch tError
         end try
      end if

      if tRequest is an array then
         __workerDo tRequest
      end if
   end repeat

   quit 0
end __workerMain

-- Read pCount characters of the worker's input, or with no count a line.
-- False when the input has ended first.
private function __workerRead pCount, @rText
   local tResult
   if sInputFile is not empty then
      if pCount is empty then
         read from file sInputFile until linefeed
      else
         read from file sInputFile for pCount
      end if
      -- (the result has to be taken at once)
      put the result into tResult
      put it into rText
      return tResult is empty
   end if
   return __workerReadStdin(pCount, rText)
end __workerRead

-- The same from stdin, where the input cannot be read as a file (Windows).
-- The engine's "read from stdin" that waits for more than has come looks
-- again only four times a second, so a call waited up to a quarter of a
-- second to begin, and a large request took seconds. This takes what has
-- come without waiting ("in 0 milliseconds"), keeps it, and looks again
-- after a pause that is short while requests are coming and grows while
-- none do, to kWorkerIdlePauseLimit: an idle worker wakes a few times a
-- second and uses no more than that.
private function __workerReadStdin pCount, @rText
   local tLineFeed, tAt, tResult, tPause
   put numToChar(10) into tLineFeed
   put 1 into tPause
   repeat forever
      if pCount is empty then
         put offset(tLineFeed, sStdinBuffer) into tAt
         if tAt > 0 then
            put char 1 to tAt of sStdinBuffer into rText
            delete char 1 to tAt of sStdinBuffer
            return true
         end if
      else if the number of chars of sStdinBuffer >= pCount then
         put char 1 to pCount of sStdinBuffer into rText
         delete char 1 to pCount of sStdinBuffer
         return true
      end if

      read from stdin for kWorkerStdinChunk in 0 milliseconds
      put the result into tResult
      if it is not empty then
         put it after sStdinBuffer
         put 1 into tPause
         next repeat
      end if
      if tResult is not empty and tResult is not "timed out" then
         -- The input has ended (or failed): what is left is not enough
         put sStdinBuffer into rText
         put empty into sStdinBuffer
         return false
      end if
      wait tPause milliseconds
      if tPause < kWorkerIdlePauseLimit then
         put min(tPause * 2, kWorkerIdlePauseLimit) into tPause
      end if
   end repeat
end __workerReadStdin

-- A web worker's run: the page's requests come to __workerWebRequest, and
-- are run one after the other. It ends when the page ends the worker.
private command __workerWebMain
   local tText, tRequest, tError
   set the cJavascriptHandlers of me to "__workerWebRequest"
   get __workerJS("oxtWorkerBridge.ready();")
   repeat forever
      if sWebFirst is empty or sWebFirst > sWebLast then
         wait for messages
         next repeat
      end if
      put sWebRequests[sWebFirst] into tText
      delete variable sWebRequests[sWebFirst]
      add 1 to sWebFirst
      put empty into tRequest
      try
         put arrayDecode(base64Decode(tText)) into tRequest
      catch tError
      end try
      if tRequest is an array then
         __workerDo tRequest
      end if
   end repeat
end __workerWebMain

-- A request from the page, from the worker's JavaScript: it waits to be
-- run, as a request in a process's input does
on __workerWebRequest pText
   if sIsWorker is not true or the platform is not "HTML5" then
      exit __workerWebRequest
   end if
   if sWebLast is empty then
      put 0 into sWebLast
      put 1 into sWebFirst
   end if
   add 1 to sWebLast
   put pText into sWebRequests[sWebLast]
end __workerWebRequest

-- Say something to the stack
private command __workerReply pReply
   local tText, tData, tFile
   if the platform is "HTML5" then
      get __workerJS("oxtWorkerBridge.reply('" & __workerEncode(pReply) & "');")
      exit __workerReply
   end if
   -- A large reply as a file of the folder the stack gave (see the top of
   -- the script), written whole before the line that names it
   put arrayEncode(pReply) into tData
   if sReplyFolder is not empty and the number of bytes of tData > sReplyLimit then
      add 1 to sReplyFiles
      put sReplyFolder & "/r" & sReplyFiles into tFile
      put tData into url ("binfile:" & tFile)
      if the result is empty then
         put numToChar(10) & kWorkerMarker & "file r" & sReplyFiles & numToChar(10) into tText
      else if there is a file tFile then
         -- (If it cannot be written, the reply goes the slow way)
         delete file tFile
      end if
   end if
   if tText is empty then
      put base64Encode(tData) into tText
      replace return with empty in tText
      replace numToChar(13) with empty in tText
      put numToChar(10) & kWorkerMarker & tText & numToChar(10) into tText
   end if
   if sReplyFile is not empty then
      write tText to file sReplyFile
   else
      write tText to stdout
   end if
end __workerReply

-- "put" with no destination, in a worker's script. The engine asks the
-- object first with this message, and writes to its output only if nobody
-- takes it: here it is said to the stack like everything else, so it
-- arrives when it is put and not when the engine next empties its output.
on msgChanged pHandler, pLine
   if sIsWorker is not true then
      pass msgChanged
   end if
   local tReply
   put true into tReply["output"]
   put msg into tReply["value"]
   __workerReply tReply
end msgChanged

private command __workerDo pRequest
   if "script" is among the keys of pRequest then
      -- Where to put a large reply, if the stack gave a folder that is
      -- there (see the top of the script)
      put empty into sReplyFolder
      if pRequest["folder"] is not empty and there is a folder pRequest["folder"] \
            and pRequest["limit"] is an integer and pRequest["limit"] >= 0 then
         put pRequest["folder"] into sReplyFolder
         put pRequest["limit"] into sReplyLimit
      end if
      __workerLoad pRequest["script"]
   else if pRequest["handler"] is not empty then
      __workerRun pRequest
   end if
end __workerDo

-- Take the script whose handlers are to be run
private command __workerLoad pScript
   local tResult
   if sScriptStack is empty or not exists(sScriptStack) then
      create invisible stack "Worker Script"
      put it into sScriptStack
   end if
   set the script of sScriptStack to pScript
   put the result into tResult
   if tResult is not empty or the scriptStatus of sScriptStack is "error" then
      put "script error" & return & tResult into sScriptError
   else
      put empty into sScriptError
   end if
end __workerLoad

-- An error as the stack is told it. The engine's own has a line for each
-- place it passed through, the last of them in this library ("dispatch",
-- and the "do" it is in): those, and the line that names the stack the
-- script is kept in here, are no part of what went wrong in the script.
private function __workerErrorOf pError
   if pError is empty then
      return "error"
   end if
   if not matchText(line 1 of pError, "^[0-9]+,[0-9]+,[0-9]+") then
      return pError
   end if
   local tLast, tLine
   put 0 into tLast
   repeat with tLine = the number of lines of pError down to 1
      if line tLine of pError begins with "353," then
         put tLine into tLast
         exit repeat
      end if
   end repeat
   if tLast > 1 then
      return line 1 to tLast - 1 of pError
   end if
   return pError
end __workerErrorOf

-- Run a handler of the script and say what it returned
private command __workerRun pRequest
   local tReply
   put pRequest["id"] into tReply["id"]

   if sScriptError is not empty then
      put sScriptError into tReply["error"]
      __workerReply tReply
      exit __workerRun
   end if
   if sScriptStack is empty or not __workerIsName(pRequest["handler"]) then
      put "no such handler" into tReply["error"]
      __workerReply tReply
      exit __workerRun
   end if

   -- "with tParams[1],tParams[2]...": the parameters as the statement
   -- that passes them names them
   local tParams, tWith, i
   put pRequest["params"] into tParams
   repeat with i = 1 to pRequest["count"]
      if i is 1 then
         put " with tParams[1]" into tWith
      else
         put ",tParams[" & i & "]" after tWith
      end if
   end repeat

   -- A function first, and if the script has none of that name, a command
   local tHandled, tValue, tError, tKind
   put pRequest["id"] into sCurrentCall
   try
      set the defaultStack to the short name of sScriptStack
      repeat for each item tKind in "function,command"
         do "dispatch" && tKind && quote & pRequest["handler"] & quote && "to sScriptStack" & tWith
         put the result into tValue
         put it into tHandled
         if tHandled is not "unhandled" then
            exit repeat
         end if
      end repeat
      if tHandled is "unhandled" then
         put "no such handler" into tReply["error"]
      else
         put tValue into tReply["result"]
      end if
   catch tError
      put __workerErrorOf(tError) into tReply["error"]
   end try
   put empty into sCurrentCall

   __workerReply tReply
end __workerRun
