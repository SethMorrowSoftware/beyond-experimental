script "oxt_academy_pictures"
-- Takes the "what you should see" pictures of the xTalk Academy's game
-- lessons by running each lesson's code with the Academy's own runner
-- (revAcademyRun) and saving its stage: so each picture is what a
-- learner's run shows, made by the engine, never drawn by hand.
--
--    oxt-beyond -ui tools/ci/academy-pictures.livecodescript
--
-- (on Linux, under xvfb-run where there is no display). Environment
-- variables, as for tools/ci/academy-check.livecodescript:
--    OXT_ACADEMY_TOOLSET  the Toolset folder whose Academy runs the code
--                         (required); the pictures are written to its
--                         palettes/academy/courses/pictures
--    OXT_ACADEMY_INSTALL  the install whose Extensions hold Box2Dxt,
--                         box3dxt, render3dxt and their Kits (the
--                         Toolset's folder when not set)
--
-- picturesToTake says what each picture is: the picture's file, the course
-- file, the lesson's id, which <code> block of the lesson runs (counted
-- from 1), how long the game plays before the picture is taken, in
-- milliseconds, the keys held down while it plays (b2kInputInject or
-- b3kInputInject: "right,space", say), and a statement run when the code has run, to
-- set the scene (b2kPlayerRespawn 1180, 150 puts the hero further along
-- a level), each part after a bar.
--
-- tools/ci/academy-check.livecodescript checks that every picture a
-- course names is there; run this after changing a game lesson's code,
-- and look at the pictures before committing them.

function picturesToTake
   return "games-world.png|04-games.txt|world|1|1500|" & return & \
         "games-platforms.png|04-games.txt|platforms|2|3500|" & return & \
         "games-hero.png|04-games.txt|hero|1|1200|" & return & \
         "games-hero-jump.png|04-games.txt|hero|1|1500|right,space" & return & \
         "games-costume.png|04-games.txt|costume|1|1500|" & return & \
         "games-coins.png|04-games.txt|coins|3|1500||b2kPlayerRespawn 380, 200" & return & \
         "games-spikes.png|04-games.txt|spikes|2|1500|" & return & \
         "games-camera.png|04-games.txt|camera|3|1500|" & return & \
         "games-camera-run.png|04-games.txt|camera|3|1500||b2kPlayerRespawn 980, 200" & return & \
         "games-flag.png|04-games.txt|flag|2|1500||b2kPlayerRespawn 1520, 280" & return & \
         "games-3d-world.png|04-games.txt|3d-world|1|2000|" & return & \
         "games-3d-platforms.png|04-games.txt|3d-platforms|1|1000|" & return & \
         "games-3d-hero.png|04-games.txt|3d-hero|1|1200|" & return & \
         "games-3d-hero-run.png|04-games.txt|3d-hero|1|2500|up" & return & \
         "games-3d-costume.png|04-games.txt|3d-costume|1|1200|" & return & \
         "games-3d-orbs.png|04-games.txt|3d-orbs|1|1200|" & return & \
         "games-3d-orbs-got.png|04-games.txt|3d-orbs|1|1200||b3kPlayerRespawn 0, 1.6, -8" & return & \
         "games-3d-falling.png|04-games.txt|3d-falling|1|1000||b3kPlayerRespawn 2.6, 3, -10.3" & return & \
         "games-3d-flag.png|04-games.txt|3d-flag|1|1200||b3kPlayerRespawn 3, 3, -16.5" & return & \
         "games-3d-win.png|04-games.txt|3d-flag|1|1500||b3kPlayerRespawn 3, 3, -20" & return & \
         "games-3d-scenery.png|04-games.txt|3d-scenery|1|1500|"
end picturesToTake

on startup
   local tToolset, tAcademy, tKit, tCourses, tError, tLine, tCount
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
      loadGameKit tToolset
      dispatch function "revAcademyCourses" to stack "revAcademy"
      put the result into tCourses
   catch tError
      write "ERROR could not load the Academy:" && line 1 of tError & return to stdout
      quit 2
   end try
   put 0 into tCount
   repeat for each line tLine in picturesToTake()
      try
         takePicture tCourses, tLine, tToolset & "/palettes/academy/courses/pictures"
         add 1 to tCount
      catch tError
         write "FAIL" && item 1 of tLine & ":" && line 1 of tError & return to stdout
         quit 1
      end try
   end repeat
   write "DONE" && tCount && "pictures" & return to stdout
   quit 0
end startup

command takePicture pCourses, pSpec, pFolder
   local tFile, tCourseFile, tLessonId, tBlockNo, tWait, tKeys, tDo, tCourse, tLesson, tBlocks, tCode, tRun, tSeen, tIndex
   local tStage
   set the itemDelimiter to "|"
   put item 1 of pSpec into tFile
   put item 2 of pSpec into tCourseFile
   put item 3 of pSpec into tLessonId
   put item 4 of pSpec into tBlockNo
   put item 5 of pSpec into tWait
   put item 6 of pSpec into tKeys
   put item 7 of pSpec into tDo
   set the itemDelimiter to comma
   repeat with tCourse = 1 to pCourses["count"]
      if pCourses[tCourse]["file"] ends with ("/" & tCourseFile) then
         repeat with tLesson = 1 to pCourses[tCourse]["lessons"]
            if pCourses[tCourse]["lesson"][tLesson]["id"] is tLessonId then
               dispatch function "acBlocks" to stack "revAcademy" with pCourses[tCourse]["lesson"][tLesson]["body"]
               put the result into tBlocks
               put pCourses[tCourse]["lesson"][tLesson]["stage"] into tStage
               exit repeat
            end if
         end repeat
      end if
   end repeat
   if tBlocks is empty then
      throw "no lesson" && tLessonId && "in" && tCourseFile
   end if
   put 0 into tSeen
   repeat with tIndex = 1 to tBlocks["count"]
      if tBlocks[tIndex]["kind"] is "code" then
         add 1 to tSeen
         if tSeen is tBlockNo then
            put tBlocks[tIndex]["lines"] into tCode
            exit repeat
         end if
      end if
   end repeat
   if tCode is empty then
      throw "no code block" && tBlockNo && "in" && tLessonId
   end if
   dispatch function "revAcademyRun" to stack "revAcademy" with tCode, tStage
   put the result into tRun
   if not tRun["ok"] then
      throw "the code stopped:" && tRun["error"]
   end if
   if tDo is not empty then
      wait 300 milliseconds with messages
      do tDo
   end if
   if tKeys is not empty then
      if tStage is "box3d" then
         b3kInputInject tKeys
      else
         b2kInputInject tKeys
      end if
   end if
   wait tWait milliseconds with messages
   if tKeys is not empty then
      if tStage is "box3d" then
         b3kInputInjectOff
      else
         b2kInputInjectOff
      end if
   end if
   if tStage is "box3d" and b3kFrameError() is not empty then
      throw "the game stopped:" && b3kFrameError()
   end if
   export snapshot from card 1 of stack "revAcademyStage" to file (pFolder & "/" & tFile) as PNG
   write "PICTURE" && tFile & return to stdout
end takePicture

-- Box2Dxt and its Kit, as tools/ci/academy-check.livecodescript loads them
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
      set the itemDelimiter to slash
      put item 1 to -2 of pToolset into tInstall
      set the itemDelimiter to comma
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
   set the revLibraryMapping["box2dxt"] to tLibrary
   load extension from file (tFolder & "/module.lcm") with resource path tFolder
   start using stack (tInstall & "/Extensions/box2dxt-kit/box2dxt-kit.livecodescript")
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
