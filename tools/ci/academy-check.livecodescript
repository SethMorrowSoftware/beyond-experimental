script "oxt_academy_check"
-- Headless check of the xTalk Academy's courses: every lesson of every
-- course file is run as a learner would run it, with the Academy's own
-- runner (revAcademyRun and revAcademyCheck of
-- Toolset/palettes/academy/revacademy.livecodescript).
--
-- Run it with an engine, without the IDE (tools/ci/academy_check.py does
-- this and decides whether the check passed):
--
--    oxt-beyond -ui tools/ci/academy-check.livecodescript
--
-- Environment variables:
--    OXT_ACADEMY_TOOLSET  the Toolset folder whose Academy is checked
--                         (required)
--    OXT_ACADEMY_INSTALL  the install whose Extensions hold Box2Dxt,
--                         box3dxt, render3dxt and their Kits, for the game
--                         lessons ("stage: box2d", "stage: box3d"); the
--                         Toolset's folder when not set
--
-- For each course it checks that the course has an id, a title and
-- lessons, that the ids of its lessons are unique, and that the icons of
-- the course and its units are ones revLearnKit draws. For each lesson:
--    - every <code> block runs to its end (one marked "error" must stop
--      with an error instead; "dialog" and "text" blocks are not run);
--    - every <quiz> has a question, two or more answers, exactly one of
--      them right, and a sentence on why;
--    - a <challenge> has text and checks, its solution passes every check
--      and its starter code does not;
--    - a <picture> names a file that is in the folder "pictures" beside
--      the course file;
--    - in a game lesson ("stage: box2d" or "box3d"), each example also
--      runs for a second and a half afterwards, as a game does, without
--      an error (the 3D Kit keeps a frame's error, b3kFrameError);
--    - a <code text stack> block, a whole stack's script for the learner
--      to paste, compiles as one, and its game starts when the stack
--      opens (with the course's files beside it), runs, and takes its
--      level away when the stack closes.
-- The game extensions and Kits are loaded from the install for the game
-- lessons.
-- When they cannot be, those lessons fail: a game lesson is never passed
-- unrun.
--
-- Output on stdout: INFO lines, a PASS or FAIL line for each thing checked
-- and a SUMMARY line. The exit code is 0 when everything passed, 1 when
-- something failed and 2 when the check could not run.

local sPassed, sFailed

on startup
   local tToolset, tAcademy, tKit, tCourses, tError
   put 0 into sPassed
   put 0 into sFailed
   put $OXT_ACADEMY_TOOLSET into tToolset
   if tToolset is empty then
      write "ERROR OXT_ACADEMY_TOOLSET is not set" & return to stdout
      quit 2
   end if
   put tToolset & "/palettes/academy/revacademy.livecodescript" into tAcademy
   put tToolset & "/palettes/learn/revlearnkit.livecodescript" into tKit
   try
      get the short name of stack tAcademy
      get the short name of stack tKit
      dispatch function "revAcademyCourses" to stack "revAcademy"
      put the result into tCourses
   catch tError
      write "ERROR could not load the Academy:" && line 1 of tError & return to stdout
      quit 2
   end try
   loadGameKit tToolset
   write "INFO academy=" & tAcademy & return to stdout
   write "INFO courses=" & tCourses["count"] & return to stdout
   if tCourses["count"] is not an integer or tCourses["count"] < 1 then
      write "ERROR no courses found" & return to stdout
      quit 2
   end if
   repeat with tIndex = 1 to tCourses["count"]
      checkCourse tCourses[tIndex]
   end repeat
   write "SUMMARY passed=" & sPassed && "failed=" & sFailed & return to stdout
   if sFailed > 0 then
      quit 1
   end if
   quit 0
end startup

command checkCourse pCourse
   local tName, tIds, tLesson, tUnit
   set the itemDelimiter to slash
   put the last item of pCourse["file"] into tName
   set the itemDelimiter to comma
   write "INFO course" && tName && "(" & pCourse["lessons"] && "lessons)" & return to stdout
   expect pCourse["id"] is not empty and pCourse["title"] is not empty, tName, "has an id and a title"
   expect pCourse["lessons"] > 0, tName, "has lessons"
   expect isIcon(pCourse["icon"]), tName, "its icon" && pCourse["icon"] && "is one the kit draws"
   repeat with tUnit = 1 to pCourse["units"]
      expect isIcon(pCourse["unit"][tUnit]["icon"]), tName, "unit" && tUnit & "'s icon" && \
            pCourse["unit"][tUnit]["icon"] && "is one the kit draws"
   end repeat
   repeat with tLesson = 1 to pCourse["lessons"]
      expect pCourse["lesson"][tLesson]["id"] is not among the lines of tIds, tName, \
            "lesson" && tLesson & "'s id" && pCourse["lesson"][tLesson]["id"] && "is unique"
      put pCourse["lesson"][tLesson]["id"] & return after tIds
      checkLesson tName & "/" & pCourse["lesson"][tLesson]["id"], pCourse["lesson"][tLesson], folderOf(pCourse["file"])
   end repeat
end checkCourse

command checkLesson pWhere, pLesson, pFolder
   local tBlocks, tIndex, tBlock, tRun, tCheck, tStage, tLate
   dispatch function "acBlocks" to stack "revAcademy" with pLesson["body"]
   put the result into tBlocks
   put pLesson["stage"] into tStage
   expect tBlocks["count"] > 0, pWhere, "has a body"
   repeat with tIndex = 1 to tBlocks["count"]
      put tBlocks[tIndex] into tBlock
      switch tBlock["kind"]
         case "code"
            if tBlock["flags"] contains "stack" then
               checkStackScript pWhere, tIndex, tBlock["lines"], pFolder, tStage
               break
            end if
            if tBlock["flags"] contains "dialog" or tBlock["flags"] contains "text" then
               break
            end if
            put academyRun(tBlock["lines"], tStage) into tRun
            if tBlock["flags"] contains "error" then
               expect not tRun["ok"], pWhere, "code block" && tIndex && "stops with an error, as it says"
            else
               expect tRun["ok"], pWhere, "code block" && tIndex && "runs" & \
                     reason(tRun)
               if (tStage is "box2d" or tStage is "box3d") and tRun["ok"] then
                  -- (a game goes on after its code: its frames must run too)
                  get academyLateError()
                  wait 1500 milliseconds with messages
                  put academyLateError() into tLate
                  if tLate is empty and tStage is "box3d" then
                     put frameError3d() into tLate
                  end if
                  expect tLate is empty, pWhere, "code block" && tIndex && "plays for a moment without an error" & \
                        lateReason(tLate)
               end if
            end if
            break
         case "picture"
            expect there is a file (pFolder & "/pictures/" & word 1 to -1 of line 1 of tBlock["lines"]), pWhere, \
                  "picture" && word 1 to -1 of line 1 of tBlock["lines"] && "is in the course's folder pictures"
            break
         case "quiz"
            expect tBlock["question"] is not empty, pWhere, "quiz" && tIndex && "has a question"
            expect tBlock["optionCount"] >= 2, pWhere, "quiz" && tIndex && "has two or more answers"
            expect tBlock["right"] is an integer, pWhere, "quiz" && tIndex && "has a right answer"
            expect tBlock["explain"] is not empty, pWhere, "quiz" && tIndex && "says why"
            break
         case "challenge"
            expect tBlock["text"] is not empty, pWhere, "challenge has text"
            expect tBlock["checks"] is not empty, pWhere, "challenge has checks"
            expect tBlock["solution"] is not empty, pWhere, "challenge has a solution"
            put academyCheck(tBlock["solution"], tBlock["checks"], tStage) into tCheck
            expect tCheck["passed"], pWhere, "the challenge's solution passes its checks" & failures(tCheck)
            put academyCheck(tBlock["starter"], tBlock["checks"], tStage) into tCheck
            expect not tCheck["passed"], pWhere, "the challenge's starter does not pass"
            break
      end switch
   end repeat
   expect rightCount(pLesson["body"]), pWhere, "each quiz marks exactly one answer right"
end checkLesson

-- Whether every quiz in pBody marks one answer, and only one, with "* "
function rightCount pBody
   local tIn, tCount, tLine
   put false into tIn
   repeat for each line tLine in pBody
      if word 1 to -1 of tLine is "<quiz>" then
         put true into tIn
         put 0 into tCount
      else if word 1 to -1 of tLine is "</quiz>" then
         put false into tIn
         if tCount is not 1 then
            return false
         end if
      else if tIn and char 1 to 2 of tLine is "* " then
         add 1 to tCount
      end if
   end repeat
   return true
end rightCount

-- A stack's script, as a learner pastes it into a new stack saved beside
-- the course's files: it must compile, start a game as the stack opens
-- (a world with bodies in it, running) and leave the card empty when the
-- stack closes
command checkStackScript pWhere, pIndex, pScript, pFolder, pStage
   local tDir, tFile, tName, tResult, tError, tBodies, tRunning, tLeft
   put "Academy check stack" into tName
   put specialFolderPath("temporary") & "/oxt-academy-check-" & the milliseconds into tDir
   create folder tDir
   repeat for each line tFile in files(pFolder & "/files")
      put url ("binfile:" & pFolder & "/files/" & tFile) into url ("binfile:" & tDir & "/" & tFile)
   end repeat
   try
      create invisible stack tName
      set the filename of stack tName to tDir & "/game.oxtstack"
      set the script of stack tName to pScript
      put the result into tResult
      expect tResult is empty, pWhere, "code block" && pIndex && "compiles as a stack's script" & lateReason(tResult)
      if tResult is empty then
         save stack tName
         delete stack tName
         go stack (tDir & "/game.oxtstack")
         wait 1500 milliseconds with messages
         if pStage is "box3d" then
            put b3kThingCount() into tBodies
            put b3kIsRunning() and b3kFrameError() is empty into tRunning
         else
            put b2kBodyCount() into tBodies
            put b2kIsRunning() into tRunning
         end if
         close stack tName
         put the number of controls of card 1 of stack tName into tLeft
      end if
   catch tError
      put "the stack stopped:" && line 1 of tError into tResult
   end try
   if there is a stack tName then
      delete stack tName
   end if
   if tResult is not empty then
      expect false, pWhere, "code block" && pIndex && "runs as a stack" & lateReason(tResult)
      exit checkStackScript
   end if
   expect tBodies > 0 and tRunning, pWhere, "code block" && pIndex && "starts its game as the stack opens"
   expect tLeft is 0, pWhere, "code block" && pIndex && "takes its level away as the stack closes"
end checkStackScript

-- The folder of a file
function folderOf pFile
   set the itemDelimiter to slash
   return item 1 to -2 of pFile
end folderOf

-- Box2Dxt (its module, with its native library mapped by path) and the
-- Box2Dxt Kit, a script library, from the install's Extensions, as the
-- IDE loads them; nothing when they are loaded already. A failure is
-- said, and the game lessons then fail on it.
command loadGameKit pToolset
   local tInstall, tFolder, tLibrary, tError
   try
      if b2kVersion() is an integer then
         loadGameKit3d installOf(pToolset)
         exit loadGameKit
      end if
   catch tError
   end try
   put $OXT_ACADEMY_INSTALL into tInstall
   if tInstall is empty then
      put folderOf(pToolset) into tInstall
   end if
   put tInstall & "/Extensions/org.openxtalk.box2dxt" into tFolder
   -- (the folder for this processor, as Home finds an extension's code:
   -- x86_64-linux or arm64-linux, x86_64-win32 or x86-win32)
   switch the platform
      case "Linux"
         put tFolder & "/code/" & the processor & "-linux/box2dxt.so" into tLibrary
         break
      case "Win32"
         put tFolder & "/code/" & the processor & "-win32/box2dxt.dll" into tLibrary
         break
      default
         put tFolder & "/code/universal-mac/box2dxt.dylib" into tLibrary
   end switch
   try
      set the revLibraryMapping["box2dxt"] to tLibrary
      load extension from file (tFolder & "/module.lcm") with resource path tFolder
      start using stack (tInstall & "/Extensions/box2dxt-kit/box2dxt-kit.livecodescript")
      write "INFO game kit=" & b2kVersion() & return to stdout
   catch tError
      write "INFO no game kit in" && tInstall & ":" && line 1 of tError & return to stdout
   end try
   loadGameKit3d tInstall
end loadGameKit

-- The install the game extensions come from: OXT_ACADEMY_INSTALL, or
-- the folder the Toolset is in
function installOf pToolset
   if $OXT_ACADEMY_INSTALL is not empty then
      return $OXT_ACADEMY_INSTALL
   end if
   set the itemDelimiter to slash
   return item 1 to -2 of pToolset
end installOf

-- box3dxt and render3dxt (their modules, with their native libraries
-- mapped by path) and the Box3Dxt Kit, as loadGameKit loads Box2Dxt's
command loadGameKit3d pInstall
   local tError
   try
      if b3kHasPhysics() then
         exit loadGameKit3d
      end if
   catch tError
   end try
   try
      loadNativeModule pInstall, "org.openxtalk.library.boxthreed", "box3dxt"
      loadNativeModule pInstall, "org.openxtalk.library.renderthreed", "render3dxt"
      start using stack (pInstall & "/Extensions/box3dxt-kit/box3dxt-kit.livecodescript")
      write "INFO 3D game kit=" & b3kVersion() && "physics=" & b3kHasPhysics() && "render3d=" & b3kHasRender3d() & return to stdout
   catch tError
      write "INFO no 3D game kit in" && pInstall & ":" && line 1 of tError & return to stdout
   end try
end loadGameKit3d

-- An extension of the install with a native library: the library mapped
-- by its path for this platform, then the module loaded
command loadNativeModule pInstall, pId, pLibrary
   local tFolder, tLibrary
   put pInstall & "/Extensions/" & pId into tFolder
   switch the platform
      case "Linux"
         put tFolder & "/code/" & the processor & "-linux/" & pLibrary & ".so" into tLibrary
         break
      case "Win32"
         put tFolder & "/code/" & the processor & "-win32/" & pLibrary & ".dll" into tLibrary
         break
      default
         put tFolder & "/code/universal-mac/" & pLibrary & ".dylib" into tLibrary
   end switch
   set the revLibraryMapping[pLibrary] to tLibrary
   load extension from file (tFolder & "/module.lcm") with resource path tFolder
end loadNativeModule

-- The 3D Kit's error in a frame (it keeps it rather than throwing it),
-- or why it cannot be asked
function frameError3d
   local tError
   try
      return b3kFrameError()
   catch tError
      return "the 3D game Kit is not loaded:" && line 1 of tError
   end try
end frameError3d

function academyLateError
   dispatch function "revAcademyLateError" to stack "revAcademy"
   return the result
end academyLateError

-- A game's error after its code, for a FAIL line
function lateReason pError
   if pError is empty then
      return empty
   end if
   return " (" & line 1 of pError & ")"
end lateReason

function academyRun pCode, pStage
   dispatch function "revAcademyRun" to stack "revAcademy" with pCode, pStage
   return the result
end academyRun

function academyCheck pCode, pChecks, pStage
   dispatch function "revAcademyCheck" to stack "revAcademy" with pCode, pChecks, pStage
   return the result
end academyCheck

function isIcon pName
   if pName is empty then
      return false
   end if
   dispatch function "lkIconPaths" to stack "revLearnKit" with pName
   return the result is not empty
end isIcon

-- Why a run stopped, for a FAIL line
function reason pRun
   if pRun["ok"] then
      return empty
   end if
   return " (line" && pRun["line"] & ":" && pRun["error"] & ")"
end reason

-- The checks that failed, for a FAIL line
function failures pCheck
   local tText, tIndex
   if not pCheck["run"]["ok"] then
      return reason(pCheck["run"])
   end if
   repeat with tIndex = 1 to pCheck["count"]
      if not pCheck[tIndex]["ok"] then
         put "; failed:" && pCheck[tIndex]["text"] after tText
         if pCheck[tIndex]["why"] is not empty then
            put " (" & pCheck[tIndex]["why"] & ")" after tText
         end if
      end if
   end repeat
   return tText
end failures

command expect pOk, pWhere, pWhat
   if pOk is true then
      add 1 to sPassed
      write "PASS" && pWhere & ":" && pWhat & return to stdout
   else
      add 1 to sFailed
      write "FAIL" && pWhere & ":" && pWhat & return to stdout
   end if
end expect
