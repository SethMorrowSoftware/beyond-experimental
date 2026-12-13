script "BeyondRemoteDeploy"
-- Beyond Remote: Deploy to Server (EXPERIMENTAL).
--
-- Open this stack in the IDE (File > Open Stack). It asks for three
-- things: your application script (a script-only stack whose handlers
-- are to stay on your server), a kit made by
-- "python3 tools/remote/remote_kit.py make --out DIR" (for the server
-- library, the JSON library and the web server settings), and an empty
-- folder to write to. It lists the script's handlers, you say for each
-- whether a client may call it, and Deploy writes a deployment:
--
--    site/remote.lc       the page clients call, with the handlers you chose
--    site/.htaccess, beyond-remote.js and its licence, from the kit
--    private/             your script, marked to stay on the server, and
--                         the two libraries
--    private/state/       empty, for the web server's user
--    webserver/           the kit's settings for Apache, nginx and Docker
--
-- Your script is read as text and never run. Nothing outside the output
-- folder is written, and a folder that holds anything is refused.
--
-- The handlers below (brd...) do the work without the window, so that
-- a script, or tools/ci/remote_check.py, can use them:
--
--    brdHandlers(pScript)      the handlers a client could be let call
--    brdPage(...)              the text of remote.lc
--    brdDeploy ...             writes the deployment; the result is empty
--                              or says what is wrong
--
-- This file is part of OXT-Beyond, under the GNU General Public License
-- version 3. What it writes for you is yours.

constant kMarkStart = "-- beyond-remote: "
constant kWindowWidth = 620
constant kWindowHeight = 520

local sHandlers     -- the handlers listed, a line each: kind, tab, name
local sAccess       -- [name] = "no" | "public" | "signedIn"

----------------------------------------------------------------------
-- The work

-- The mark, built here so that this file does not hold it on a line of
-- its own (it is given out with the kit).
function brdMark
   return kMarkStart & "server-only"
end brdMark

-- The handlers of a script that a client could be let call: a line
-- each, "function" or "command", a tab and the name, in the script's
-- order. Private handlers, and getProp and setProp, are left out; so
-- is anything inside a comment. The script is read, not compiled.
function brdHandlers pScript
   local tLine, tWord, tName, tKind, tOut, tInBlock, tSeen
   replace numToChar(13) & numToChar(10) with return in pScript
   replace numToChar(13) with return in pScript
   put false into tInBlock
   repeat for each line tLine in pScript
      if tInBlock then
         if tLine contains "*/" then put false into tInBlock
         next repeat
      end if
      put word 1 of tLine into tWord
      if tWord begins with "/*" then
         if not (tLine contains "*/") then put true into tInBlock
         next repeat
      end if
      if tWord is not among the items of "on,command,function" then next repeat
      put word 2 of tLine into tName
      -- "function f pA" and "function f(pA)" alike
      set the itemDelimiter to "("
      put item 1 of tName into tName
      set the itemDelimiter to comma
      put item 1 of tName into tName
      if not matchText(tName, "^[A-Za-z_][A-Za-z0-9_]{0,63}\z") then next repeat
      if tWord is "function" then
         put "function" into tKind
      else
         put "command" into tKind
      end if
      if tSeen[tName] is true then next repeat
      put true into tSeen[tName]
      put tKind & tab & tName & return after tOut
   end repeat
   delete the last char of tOut
   return tOut
end brdHandlers

-- The text of the page: where the application script is, and which of
-- its handlers a client may call. pPublic and pSignedIn are handler
-- names, one a line or with commas; pSignInLimit, when it names a
-- public handler, limits it to five tries in five minutes an address.
function brdPage pAppFileName, pPublic, pSignedIn, pSignInLimit
   local tText
   replace return with comma in pPublic
   replace return with comma in pSignedIn
   put "<?lc" & return & \
         "-- Written by Beyond Remote's Deploy to Server. The one page clients" & return & \
         "-- talk to: it says where the application script is and which of its" & return & \
         "-- handlers a client may call. Everything else in that script cannot" & return & \
         "-- be reached from outside." & return & \
         "set the errorMode to" && quote & "stderr" & quote & return & \
         "start using stack" && quote & "../private/jsoncodec.livecodescript" & quote & return & \
         "start using stack" && quote & "../private/beyond-remote-server.livecodescript" & quote & return & return & \
         "remoteApp" && quote & "../private/" & pAppFileName & quote & return into tText
   if pPublic is not empty then
      put "remoteExpose" && quote & pPublic & quote & return after tText
   end if
   if pSignedIn is not empty then
      put "remoteExpose" && quote & pSignedIn & quote & comma && quote & "signedIn" & quote & return after tText
   end if
   if pSignInLimit is not empty then
      put "-- five tries in five minutes from one address" & return & \
            "remoteLimit" && quote & pSignInLimit & quote & ", 5, 300" & return after tText
   end if
   put "remoteServe" & return & "?>" & return after tText
   return tText
end brdPage

private function brdTidyList pNames
   local tOut, tName
   replace return with comma in pNames
   repeat for each item tName in pNames
      put word 1 to -1 of tName into tName
      if tName is empty then next repeat
      if tOut is empty then
         put tName into tOut
      else
         put comma & tName after tOut
      end if
   end repeat
   return tOut
end brdTidyList

private function brdFileName pPath
   set the itemDelimiter to "/"
   return the last item of pPath
end brdFileName

private function brdHasMark pScript
   local tLine
   replace numToChar(13) & numToChar(10) with return in pScript
   replace numToChar(13) with return in pScript
   set the caseSensitive to true
   repeat for each line tLine in pScript
      if word 1 to -1 of tLine is brdMark() then return true
   end repeat
   return false
end brdHasMark

private function brdCopy pFrom, pTo
   local tData
   if there is no file pFrom then return "there is no file" && pFrom
   put url ("binfile:" & pFrom) into tData
   put tData into url ("binfile:" & pTo)
   if the result is not empty then return "cannot write" && pTo & ":" && the result
   return empty
end brdCopy

-- Writes a deployment of the application script pApp to the folder
-- pOut, with the libraries and settings of the kit folder pKit.
-- pPublic and pSignedIn name the handlers a client may call (a line
-- each, or with commas); pSignInLimit, a public handler to limit as a
-- sign-in. The result is empty, or says what is wrong, and then
-- nothing is left in pOut.
command brdDeploy pApp, pKit, pOut, pPublic, pSignedIn, pSignInLimit
   local tWhy
   put brdDeployInto(pApp, pKit, pOut, pPublic, pSignedIn, pSignInLimit) into tWhy
   if tWhy is not empty and item 1 of tWhy is "written" then
      -- something was written before the fault: take it away again
      delete item 1 of tWhy
      brdRemoveFolder pOut
   end if
   return tWhy
end brdDeploy

private function brdDeployInto pApp, pKit, pOut, pPublic, pSignedIn, pSignInLimit
   local tScript, tHandlers, tNames, tName, tLine, tAppName, tWhy, tFile, tMask, tCopy

   replace "\" with "/" in pApp
   replace "\" with "/" in pKit
   replace "\" with "/" in pOut
   if the last char of pKit is "/" then delete the last char of pKit
   if the last char of pOut is "/" then delete the last char of pOut

   -- the application script
   if pApp is empty or there is no file pApp then return "There is no application script at" && pApp & "."
   put url ("binfile:" & pApp) into tScript
   if byte 1 to 3 of tScript is numToByte(239) & numToByte(187) & numToByte(191) then delete byte 1 to 3 of tScript
   put textDecode(tScript, "UTF-8") into tScript
   if not (word 1 of line 1 of tScript is "script" and char 1 of word 2 of line 1 of tScript is quote) then
      return "The application script must be a script-only stack: a text file whose first line is script and a name in quotes. A stack file made of cards and controls cannot stay private on a server this way."
   end if
   put brdFileName(pApp) into tAppName
   if not matchText(tAppName, "^[A-Za-z0-9][A-Za-z0-9._-]*\z") then
      return "The application script's file name may hold letters, digits, dots, hyphens and underscores only:" && tAppName
   end if
   if tAppName is among the items of "beyond-remote-server.livecodescript,jsoncodec.livecodescript" then
      return "The application script cannot have a library's file name:" && tAppName
   end if

   -- what a client may call
   put brdTidyList(pPublic) into pPublic
   put brdTidyList(pSignedIn) into pSignedIn
   put brdHandlers(tScript) into tHandlers
   set the itemDelimiter to tab
   repeat for each line tLine in tHandlers
      put true into tNames[item 2 of tLine]
   end repeat
   set the itemDelimiter to comma
   if pPublic is empty and pSignedIn is empty then
      return "No handler was chosen: a client could call nothing."
   end if
   repeat for each item tName in pPublic & comma & pSignedIn
      if tName is empty then next repeat
      if tNames[tName] is not true then
         return quote & tName & quote && "is not a handler of the application script that a client could call (a private handler cannot be)."
      end if
      -- remoteSignIn, jsonEncode: the libraries' names
      if tName begins with "remote" or tName begins with "json" then
         return quote & tName & quote && "is a name the libraries use. Give your handler another name."
      end if
   end repeat
   repeat for each item tName in pPublic
      if tName is among the items of pSignedIn then
         return quote & tName & quote && "is chosen twice: for anyone, and for signed-in users only."
      end if
   end repeat
   if pSignInLimit is not empty and pSignInLimit is not among the items of pPublic then
      return "The handler to limit as a sign-in must be one anyone may call:" && pSignInLimit
   end if

   -- the kit
   repeat for each item tFile in "private/beyond-remote-server.livecodescript,private/jsoncodec.livecodescript,site/.htaccess,site/beyond-remote.js,webserver/apache-site.conf"
      if there is no file (pKit & "/" & tFile) then
         return "The kit folder has no" && tFile & ". It is the folder of the kit's zip, or one made with: python3 tools/remote/remote_kit.py make --out DIR"
      end if
   end repeat

   -- the folder to write to
   if pOut is empty then return "No folder to write to was given."
   if there is a file pOut then return pOut && "is a file."
   if there is a folder pOut then
      if files(pOut) is not empty or the number of lines of brdFolders(pOut) > 0 then
         return "The folder to write to must be empty:" && pOut
      end if
   else
      create folder pOut
      if there is no folder pOut then return "Cannot make the folder" && pOut & "."
   end if
   if (pOut & "/") begins with (pKit & "/") or (pKit & "/") begins with (pOut & "/") then
      return "written,The folder to write to cannot be the kit's folder or inside it."
   end if

   -- from here on something is written: a fault says so first
   repeat for each item tFile in "site,private,webserver"
      create folder (pOut & "/" & tFile)
      if there is no folder (pOut & "/" & tFile) then return "written,Cannot make the folder" && pOut & "/" & tFile & "."
   end repeat
   -- the state folder is the server's user's alone
   if the platform is not "win32" then
      put the umask into tMask
      set the umask to 63
   end if
   create folder (pOut & "/private/state")
   if tMask is not empty then set the umask to tMask
   if there is no folder (pOut & "/private/state") then return "written,Cannot make the folder" && pOut & "/private/state."

   -- the application script, marked to stay on the server
   put tScript into tCopy
   if not brdHasMark(tCopy) then
      put return & brdMark() after line 1 of tCopy
   end if
   put textEncode(tCopy, "UTF-8") into url ("binfile:" & pOut & "/private/" & tAppName)
   if the result is not empty then return "written,Cannot write the application script:" && the result

   repeat for each item tFile in "private/beyond-remote-server.livecodescript,private/jsoncodec.livecodescript,site/.htaccess,site/beyond-remote.js,site/beyond-remote.LICENSE.txt,webserver/apache-site.conf,webserver/nginx-site.conf,webserver/Dockerfile"
      if there is no file (pKit & "/" & tFile) then next repeat
      put brdCopy(pKit & "/" & tFile, pOut & "/" & tFile) into tWhy
      if tWhy is not empty then return "written," & tWhy
   end repeat

   put textEncode(brdPage(tAppName, pPublic, pSignedIn, pSignInLimit), "UTF-8") into url ("binfile:" & pOut & "/site/remote.lc")
   if the result is not empty then return "written,Cannot write remote.lc:" && the result

   -- and a last look: nothing given out holds the mark
   repeat for each line tFile in files(pOut & "/site")
      if brdHasMark(textDecode(url ("binfile:" & pOut & "/site/" & tFile), "UTF-8")) then
         return "written,A file of the site folder is marked to stay on the server:" && tFile
      end if
   end repeat
   return empty
end brdDeployInto

private function brdFolders pFolder
   local tOut, tName
   repeat for each line tName in folders(pFolder)
      if tName is "." or tName is ".." then next repeat
      put tName & return after tOut
   end repeat
   delete the last char of tOut
   return tOut
end brdFolders

-- Removes what brdDeploy wrote into pFolder, and the folder: files and
-- folders it makes itself, three levels at most, and nothing else.
private command brdRemoveFolder pFolder
   local tName, tSub, tInner
   if pFolder is empty or there is no folder pFolder then exit brdRemoveFolder
   repeat for each item tSub in "site,private/state,private,webserver"
      if there is no folder (pFolder & "/" & tSub) then next repeat
      repeat for each line tName in files(pFolder & "/" & tSub)
         delete file (pFolder & "/" & tSub & "/" & tName)
      end repeat
      delete folder (pFolder & "/" & tSub)
   end repeat
   if files(pFolder) is empty and brdFolders(pFolder) is empty then delete folder pFolder
end brdRemoveFolder

-- Empty, or what to tell the user when handlers are for signed-in users
-- only and the script at pApp signs nobody in (it may do so through a
-- library of its own, so this is said, not refused).
function brdSignInWarning pApp, pSignedIn
   local tScript
   put brdTidyList(pSignedIn) into pSignedIn
   if pSignedIn is empty or pApp is empty or there is no file pApp then return empty
   put textDecode(url ("binfile:" & pApp), "UTF-8") into tScript
   if brdSignsIn(tScript) then return empty
   return "Note:" && item 1 of pSignedIn && "is for signed-in users only, but the script never calls remoteSignIn, so nobody can sign in to call it." && \
         "Add a handler that checks a password and calls remoteSignIn, and let anyone call it; or let anyone call" && item 1 of pSignedIn & "."
end brdSignInWarning

-- True when a line of the script that is not a comment calls
-- remoteSignIn: without one, no user is ever signed in.
function brdSignsIn pScript
   local tLine, tAt
   repeat for each line tLine in pScript
      -- not in a quoted text, and not in a comment
      put replaceText(tLine, quote & "[^" & quote & "]*" & quote, "") into tLine
      put offset("--", tLine) into tAt
      if tAt > 0 then delete char tAt to -1 of tLine
      if word 1 of tLine is "#" or char 1 of word 1 of tLine is "#" then next repeat
      if matchText(tLine, "(?i)\bremoteSignIn\b") then return true
   end repeat
   return false
end brdSignsIn

----------------------------------------------------------------------
-- The window

local sUnchanged    -- true while the IDE's "changed" mark is one this
                    -- window caused itself (brdNotChanged)

on preOpenStack
   if the number of controls of me is 0 then brdBuild
end preOpenStack

on openStack
   if the short name of the owner of the target is not the short name of me then pass openStack
   try
      put not revIDEStackIsEdited(the short name of me) into sUnchanged
   catch tError
      put false into sUnchanged
   end try
   -- opened with File > Open Stack, a script-only stack opens hidden, in
   -- the Script Editor: this one is a window, so it shows itself
   show me
   if the left of me < 0 or the top of me < 0 then set the loc of me to the screenLoc
   if the environment is "development" and the tool is not "browse tool" and field "status" of me is empty then
      -- in Edit mode a click selects a button and does not press it
      put "Choose Run in the Tools palette to use the buttons of this window." into field "status" of me
   end if
   brdNotChanged
   pass openStack
end openStack

-- The IDE marks a stack as changed when the user types into one of its
-- fields. This file is a script alone, which builds the window: what is
-- typed is never saved, so the IDE should not ask to save it at the end.
-- The mark is taken off only while this window made all of it (a script
-- applied in the Script Editor empties sUnchanged, and the mark stays).
on openField
   brdNotChanged
   pass openField
end openField

private command brdNotChanged
   if sUnchanged is not true then exit brdNotChanged
   try
      revIDESetUnedited the short name of me
   catch tError
      -- not in the IDE: nothing marks it
   end try
end brdNotChanged

command brdBuild
   local tTop
   set the defaultStack to the short name of me
   lock screen
   set the title of me to "Beyond Remote: Deploy to Server"
   set the width of me to kWindowWidth
   set the height of me to kWindowHeight
   set the resizable of me to false

   put 16 into tTop
   brdRow "Application script", "app", tTop
   add 34 to tTop
   brdRow "Kit folder", "kit", tTop
   add 34 to tTop
   brdRow "Write to (an empty folder)", "out", tTop
   add 40 to tTop

   create field "handlersLabel"
   set the rect of field "handlersLabel" to 16, tTop, kWindowWidth - 16, tTop + 20
   brdLabel "handlersLabel", "Handlers of the script. Click one to change who may call it."
   add 24 to tTop

   create field "handlers"
   set the rect of field "handlers" to 16, tTop, kWindowWidth - 16, tTop + 180
   set the lockText of field "handlers" to true
   set the listBehavior of field "handlers" to true
   set the vScrollbar of field "handlers" to false
   set the tabStops of field "handlers" to 200
   set the dontWrap of field "handlers" to true
   brdWholeRows "handlers"
   -- (the rest is for the status box: what a deployment says is long)
   add 190 to tTop

   create field "signInLabel"
   set the rect of field "signInLabel" to 16, tTop, 330, tTop + 22
   brdLabel "signInLabel", "Name of your sign-in handler (5 tries in 5 minutes):"
   -- (on one line and as wide as its words in this system's font, so none
   -- are cut off)
   set the dontWrap of field "signInLabel" to true
   set the width of field "signInLabel" to \
         min(the formattedWidth of field "signInLabel" + 4, kWindowWidth - 200)
   set the left of field "signInLabel" to 16
   create field "signIn"
   set the rect of field "signIn" to the right of field "signInLabel" + 6, tTop, kWindowWidth - 16, tTop + 22
   add 34 to tTop

   create button "read"
   set the label of button "read" to "Read the script"
   set the rect of button "read" to 16, tTop, 150, tTop + 26
   create button "deploy"
   set the label of button "deploy" to "Deploy"
   set the rect of button "deploy" to kWindowWidth - 136, tTop, kWindowWidth - 16, tTop + 26
   create button "tryOut"
   set the label of button "tryOut" to "Try it here..."
   set the rect of button "tryOut" to kWindowWidth - 272, tTop, kWindowWidth - 144, tTop + 26
   add 34 to tTop

   create field "status"
   set the rect of field "status" to 16, tTop, kWindowWidth - 16, kWindowHeight - 12
   set the lockText of field "status" to true
   -- (the words after a deployment are longer than the box: brdFitScroll
   -- gives it a scroll bar then)
   set the vScrollbar of field "status" to false
   set the traversalOn of field "status" to false
   put brdOwnKit() into field "kit"
   unlock screen
end brdBuild

-- The kit this stack's file sits in (kit/ide/remote-deploy.livecodescript,
-- as "remote_kit.py make" and the kit's zip lay it out), or empty. pFile
-- is for the test: another place the file could be.
function brdOwnKit pFile
   local tFolder
   put pFile into tFolder
   if tFolder is empty then put the effective filename of me into tFolder
   replace "\" with "/" in tFolder
   set the itemDelimiter to "/"
   if the number of items of tFolder < 3 or item -2 of tFolder is not "ide" then return empty
   delete item -2 to -1 of tFolder
   if there is a file (tFolder & "/private/beyond-remote-server.livecodescript") \
         and there is a file (tFolder & "/webserver/apache-site.conf") then
      return tFolder
   end if
   return empty
end brdOwnKit

private command brdLabel pField, pText
   set the lockText of field pField to true
   set the traversalOn of field pField to false
   set the showBorder of field pField to false
   set the opaque of field pField to false
   put pText into field pField
end brdLabel

private command brdRow pLabel, pName, pTop
   create field (pName & "Label")
   set the rect of field (pName & "Label") to 16, pTop, 190, pTop + 22
   brdLabel pName & "Label", pLabel
   create field pName
   set the rect of field pName to 196, pTop, kWindowWidth - 106, pTop + 22
   set the dontWrap of field pName to true
   create button (pName & "Choose")
   set the label of button (pName & "Choose") to "Choose..."
   set the rect of button (pName & "Choose") to kWindowWidth - 100, pTop, kWindowWidth - 16, pTop + 22
end brdRow

on mouseUp
   local tName, tLine
   if the owner of the target is not the long id of this card of me and the short name of the owner of the target is not the short name of this card of me then pass mouseUp
   put the short name of the target into tName
   switch tName
      case "appChoose"
         answer file "The application script (a script-only stack):"
         if it is not empty then
            put it into field "app"
            brdRead
         end if
         break
      case "kitChoose"
         answer folder "The kit folder (the unzipped kit, or one made by remote_kit.py make):"
         if it is not empty then put it into field "kit"
         break
      case "outChoose"
         answer folder "An empty folder to write the deployment to:"
         if it is not empty then put it into field "out"
         break
      case "read"
         brdRead
         break
      case "deploy"
         brdDeployFromWindow
         break
      case "tryOut"
         brdTryOut
         break
      case "handlers"
         put the hilitedLine of field "handlers" into tLine
         if tLine is a number and tLine > 0 then brdCycle tLine
         break
      default
         pass mouseUp
   end switch
end mouseUp

-- Return (or Enter) in the script's path reads the script, as Read the
-- script does.
on returnInField
   if not brdReturnReads() then pass returnInField
end returnInField

on enterInField
   if not brdReturnReads() then pass enterInField
end enterInField

private function brdReturnReads
   if word 1 of the target is not "field" or the short name of the target is not "app" then return false
   if the long id of the target is not the long id of field "app" of me then return false
   brdRead
   return true
end brdReturnReads

-- Reads the application script named in the window and lists its
-- handlers, none of them callable until chosen.
command brdRead
   local tFile, tScript, tLine
   put line 1 of field "app" of me into tFile
   put empty into sHandlers
   put empty into sAccess
   if tFile is empty or there is no file tFile then
      put empty into field "handlers" of me
      put "There is no application script at" && tFile & "." into field "status" of me
      brdFitScroll "handlers"
      brdFitScroll "status"
      exit brdRead
   end if
   put textDecode(url ("binfile:" & tFile), "UTF-8") into tScript
   put brdHandlers(tScript) into sHandlers
   set the itemDelimiter to tab
   repeat for each line tLine in sHandlers
      put "no" into sAccess[item 2 of tLine]
   end repeat
   brdShowHandlers
   put the number of lines of sHandlers && "handlers. None can be called until you choose it." into field "status" of me
   brdFitScroll "status"
end brdRead

private function brdAccessWords pAccess
   switch pAccess
      case "public"
         return "anyone may call it"
      case "signedIn"
         return "signed-in users only"
   end switch
   return "not callable"
end brdAccessWords

private command brdShowHandlers
   local tLine, tText
   set the itemDelimiter to tab
   repeat for each line tLine in sHandlers
      put item 2 of tLine & tab & brdAccessWords(sAccess[item 2 of tLine]) & return after tText
   end repeat
   delete the last char of tText
   put tText into field "handlers" of me
   brdFitScroll "handlers"
end brdShowHandlers

-- A scroll bar on a field only when its text is taller than it.
command brdFitScroll pField
   set the vScrollbar of field pField of me to false
   if the formattedHeight of field pField of me > the height of field pField of me then
      set the vScrollbar of field pField of me to true
   end if
end brdFitScroll

-- Makes a list field no taller than it is, but a whole number of rows
-- tall in this system's font, so its last row is never cut in half.
-- Every row is made the same whole number of pixels high (fixedLineHeight,
-- with a textHeight measured from rows like the list's own, a tab in
-- them): left to the font, a row can be a fraction of a pixel taller on
-- one system (macOS) and the rows then drift off the field's edge. What
-- one line has more than its row is the space above and below the text;
-- the field keeps the space above, so the rows also end whole when it is
-- scrolled to the bottom.
command brdWholeRows pField
   local tOne, tRow, tTop, tRows, tRect, tSample
   lock screen
   put "Xy" & tab & "Xy" into tSample
   set the fixedLineHeight of field pField of me to false
   put tSample into field pField of me
   put the formattedHeight of field pField of me into tOne
   put tSample & return & tSample & return & tSample into field pField of me
   -- (the tallest the font makes a row, in whole pixels)
   put max(the effective textHeight of field pField of me, \
         ceiling((the formattedHeight of field pField of me - tOne) / 2)) into tRow
   if tRow >= 1 then
      set the textHeight of field pField of me to tRow
      set the fixedLineHeight of field pField of me to true
      put tSample into field pField of me
      put the formattedHeight of field pField of me into tOne
      put tSample & return & tSample into field pField of me
      put the formattedHeight of field pField of me - tOne into tRow
   end if
   put empty into field pField of me
   unlock screen
   if tRow < 1 then exit brdWholeRows
   put (tOne - tRow) div 2 + 2 * the borderWidth of field pField of me into tTop
   put (the height of field pField of me - tTop) div tRow into tRows
   if tRows < 1 then exit brdWholeRows
   put the rect of field pField of me into tRect
   put item 2 of tRect + tRows * tRow + tTop + brdMacPoint(pField) into item 4 of tRect
   set the rect of field pField of me to tRect
end brdWholeRows

-- In the Mac's own look the engine draws and scrolls the text of a field
-- with the default border one point lower (MCField::vscroll, in
-- engine/src/field.cpp: "drect.y++; drect.height--", where IsMacLFAM()
-- and MCaqua: the lookAndFeel is then "Appearance Manager"). That point
-- goes on the field's height, so the rows end whole there too.
private function brdMacPoint pField
   if the platform is "MacOS" and the lookAndFeel is "Appearance Manager" \
         and the borderWidth of field pField of me is 2 then return 1
   return 0
end brdMacPoint

-- The next of: not callable, anyone, signed-in users only.
command brdCycle pLine
   local tName
   set the itemDelimiter to tab
   put item 2 of line pLine of sHandlers into tName
   if tName is empty then exit brdCycle
   switch sAccess[tName]
      case "no"
         put "public" into sAccess[tName]
         break
      case "public"
         put "signedIn" into sAccess[tName]
         break
      default
         put "no" into sAccess[tName]
   end switch
   brdShowHandlers
   set the hilitedLine of field "handlers" of me to pLine
end brdCycle

-- The Try Out window, beside this one's file (in the kit's ide folder),
-- or empty.
function brdTryOutFile
   local tFolder
   put the effective filename of me into tFolder
   set the itemDelimiter to "/"
   put "remote-tryout.livecodescript" into item -1 of tFolder
   if there is a file tFolder then return tFolder
   return empty
end brdTryOutFile

-- Opens the Try Out window on the folder written to, which runs the
-- deployment on this computer and calls its handlers. (This window
-- still runs nothing of the application script: the try-out server is
-- another program, and the window a stack of its own.)
command brdTryOut
   local tFile
   put brdTryOutFile() into tFile
   if tFile is empty then
      put "The Try Out window (remote-tryout.livecodescript) is not beside this one." into field "status" of me
      exit brdTryOut
   end if
   go stack tFile
   dispatch "brtSetUp" to stack "BeyondRemoteTryOut" with line 1 of field "out" of me, line 1 of field "kit" of me
end brdTryOut

-- Sets who may call a handler listed in the window: "no", "public" or
-- "signedIn".
command brdSetAccess pName, pAccess
   if sAccess[pName] is empty then
      return "no such handler:" && pName
   end if
   if pAccess is not among the items of "no,public,signedIn" then
      return "no, public or signedIn"
   end if
   put pAccess into sAccess[pName]
   brdShowHandlers
   return empty
end brdSetAccess

command brdDeployFromWindow
   local tPublic, tSignedIn, tLine, tName, tWhy
   set the itemDelimiter to tab
   repeat for each line tLine in sHandlers
      put item 2 of tLine into tName
      if sAccess[tName] is "public" then put tName & comma after tPublic
      if sAccess[tName] is "signedIn" then put tName & comma after tSignedIn
   end repeat
   brdDeploy line 1 of field "app" of me, line 1 of field "kit" of me, line 1 of field "out" of me, \
         tPublic, tSignedIn, word 1 to -1 of line 1 of field "signIn" of me
   put the result into tWhy
   if tWhy is not empty then
      put "Not deployed." && tWhy into field "status" of me
   else
      put "Written to" && line 1 of field "out" of me & "." & return & \
            "Next: try it on this computer (Try it here...), or copy the folder to your server, point the web server at its site folder (webserver/ has the settings), give private/state to the web server's user, and look at it from outside with the remote_kit.py of the kit folder: python3 remote_kit.py probe URL" \
            into field "status" of me
      get brdSignInWarning(line 1 of field "app" of me, tSignedIn)
      if it is not empty then put it & return & return before field "status" of me
   end if
   brdFitScroll "status"
end brdDeployFromWindow
