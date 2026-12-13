script "BeyondRemoteDeploy"
-- Beyond Remote: Deploy to Server (EXPERIMENTAL).
--
-- Open this stack in the IDE (File > Open Stack). It asks for three
-- things: your application script (a script-only stack whose handlers
-- are to stay on your server), a kit made by
-- "python3 tools/remote/remote_kit.py make --out DIR" (for the server
-- library, the JSON library and the web server settings), and an empty
-- folder to write to. It lists the script's handlers, you say for each
-- whether a client may call it (anyone, signed-in users, or only
-- users with a role), and, if you like, what each handler takes, so
-- that the server refuses anything else before your handler runs.
-- Deploy then writes a deployment:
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
local sAccess       -- [name] = "no" | "public" | "signedIn" | "role:" and a role
local sParams       -- [name] = what it takes, a line a parameter (as
                    -- remoteParams has them), "none", or empty: unchecked
constant kMaxParams = 8   -- as the server library has it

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
-- names, one a line or with commas; pSignInLimit, public handlers to
-- limit as sign-ins (one, or several with commas), to five tries in
-- five minutes an address, each.
-- pRoles (optional) is a line a handler: its name, a tab and the role a
-- user must have to call it. pParams (optional) is a line a handler:
-- its name and, after a tab each, what each of its parameters is
-- (remoteParams' words: "integer 1 100", "optional text 200"); a name
-- with nothing after it takes no parameters.
function brdPage pAppFileName, pPublic, pSignedIn, pSignInLimit, pRoles, pParams
   local tText, tLine, tName, tRoleNames, tByRole, tRole, tSpec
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
   -- the handlers of each role, the roles in the order they came
   set the itemDelimiter to tab
   repeat for each line tLine in pRoles
      put word 1 to -1 of item 1 of tLine into tName
      put brdRoleName(item 2 of tLine) into tRole
      if tName is empty or tRole is empty then next repeat
      if tByRole[tRole] is empty then
         put tRole & return after tRoleNames
         put tName into tByRole[tRole]
      else
         put comma & tName after tByRole[tRole]
      end if
   end repeat
   repeat for each line tRole in tRoleNames
      put "remoteExpose" && quote & tByRole[tRole] & quote & comma && quote & "role:" & tRole & quote & return after tText
   end repeat
   if pParams is not empty then
      put "-- what each handler takes: anything else is refused before it runs" & return after tText
      repeat for each line tLine in pParams
         if word 1 to -1 of item 1 of tLine is empty then next repeat
         put "remoteParams" && quote & word 1 to -1 of item 1 of tLine & quote after tText
         repeat with tSpec = 2 to the number of items of tLine
            put comma && quote & word 1 to -1 of item tSpec of tLine & quote after tText
         end repeat
         put return after tText
      end repeat
   end if
   set the itemDelimiter to comma
   put brdTidyList(pSignInLimit) into pSignInLimit
   if pSignInLimit is not empty then
      put "-- five tries in five minutes from one address" & return & \
            "remoteLimit" && quote & pSignInLimit & quote & ", 5, 300" & return after tText
   end if
   put "remoteServe" & return & "?>" & return after tText
   return tText
end brdPage

-- A role's name, without "role:" before it, or empty when it is not one
-- the server takes (letters, digits, _ and -).
function brdRoleName pRole
   put word 1 to -1 of pRole into pRole
   if pRole begins with "role:" then delete char 1 to 5 of pRole
   if matchText(pRole, "^[A-Za-z0-9_-]+\z") then return pRole
   return empty
end brdRoleName

-- Empty when the server takes pSpec as what a parameter is
-- (remoteParams), else a sentence that says why not.
function brdSpecProblem pSpec
   local tKind, tWords
   put word 1 to -1 of pSpec into pSpec
   if pSpec is empty then return "A parameter is described by a kind: integer, number, text, oneOf, boolean, array or any."
   if pSpec contains quote or pSpec contains return or pSpec contains tab then
      return "A parameter's description cannot hold quotes, tabs or line ends:" && pSpec
   end if
   if word 1 of pSpec is "optional" then delete word 1 of pSpec
   put word 1 of pSpec into tKind
   put word 2 to -1 of pSpec into tWords
   switch tKind
      case "integer"
      case "number"
         if the number of words of tWords > 2 or (word 1 of tWords is not empty and word 1 of tWords is not a number) \
               or (word 2 of tWords is not empty and word 2 of tWords is not a number) then
            return "After" && tKind && "come the least and the most, as numbers:" && pSpec
         end if
         if word 2 of tWords is not empty and word 2 of tWords < word 1 of tWords then
            return "The least comes before the most:" && pSpec
         end if
         return empty
      case "text"
         if tWords is not empty and (tWords is not an integer or tWords < 1) then
            return "After text comes the most characters, a whole number:" && pSpec
         end if
         return empty
      case "oneOf"
         if tWords is empty or tWords is comma then
            return "After oneOf come the texts it may be, with commas:" && pSpec
         end if
         return empty
      case "boolean"
      case "array"
      case "any"
         if tWords is not empty then return "Nothing comes after" && tKind & ":" && pSpec
         return empty
   end switch
   return "Not a kind of parameter (integer, number, text, oneOf, boolean, array or any):" && pSpec
end brdSpecProblem

-- Empty when pSpecs (a line a parameter, or "none") are what a handler
-- can be said to take, else a sentence that says why not.
function brdSpecsProblem pSpecs
   local tSpec, tWhy, tCount
   if word 1 to -1 of pSpecs is "none" then return empty
   repeat for each line tSpec in pSpecs
      if word 1 to -1 of tSpec is empty then next repeat
      add 1 to tCount
      put brdSpecProblem(tSpec) into tWhy
      if tWhy is not empty then return tWhy
   end repeat
   if tCount > kMaxParams then return "A call takes at most" && kMaxParams && "parameters."
   return empty
end brdSpecsProblem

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
-- sign-in. pRoles and pParams, both optional, are as brdPage has them:
-- handlers only users with a role may call, and what handlers take.
-- The result is empty, or says what is wrong, and then nothing is left
-- in pOut.
command brdDeploy pApp, pKit, pOut, pPublic, pSignedIn, pSignInLimit, pRoles, pParams
   local tWhy
   put brdDeployInto(pApp, pKit, pOut, pPublic, pSignedIn, pSignInLimit, pRoles, pParams) into tWhy
   if tWhy is not empty and item 1 of tWhy is "written" then
      -- something was written before the fault: take it away again
      delete item 1 of tWhy
      brdRemoveFolder pOut
   end if
   return tWhy
end brdDeploy

private function brdDeployInto pApp, pKit, pOut, pPublic, pSignedIn, pSignInLimit, pRoles, pParams
   local tScript, tHandlers, tNames, tName, tLine, tAppName, tWhy, tFile, tMask, tCopy
   local tRoled, tSpecs, tDescribed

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
   -- (the handlers for a role, and what handlers take, tidied too)
   set the itemDelimiter to tab
   repeat for each line tLine in pRoles
      if word 1 to -1 of tLine is empty then next repeat
      put word 1 to -1 of item 1 of tLine into tName
      if brdRoleName(item 2 of tLine) is empty then
         return "A role is letters, digits, _ and - (" & tName & ":" && word 1 to -1 of item 2 of tLine & ")."
      end if
      if tName is among the items of replaceText(tRoled, comma, tab) then
         return quote & tName & quote && "is given two roles. A handler is for one role; give the users who are to call it that role."
      end if
      if tName is not empty then put tName & comma after tRoled
   end repeat
   repeat for each line tLine in pParams
      if word 1 to -1 of tLine is empty then next repeat
      put word 1 to -1 of item 1 of tLine into tName
      if tDescribed[tName] is true then return "What" && tName && "takes is said twice."
      put true into tDescribed[tName]
      put item 2 to -1 of tLine into tSpecs
      replace tab with return in tSpecs
      if tSpecs is empty then put "none" into tSpecs
      put brdSpecsProblem(tSpecs) into tWhy
      if tWhy is not empty then return "What" && tName && "takes:" && tWhy
   end repeat
   set the itemDelimiter to comma
   if the last char of tRoled is comma then delete the last char of tRoled
   put brdHandlers(tScript) into tHandlers
   set the itemDelimiter to tab
   repeat for each line tLine in tHandlers
      put true into tNames[item 2 of tLine]
   end repeat
   set the itemDelimiter to comma
   if pPublic is empty and pSignedIn is empty and tRoled is empty then
      return "No handler was chosen: a client could call nothing."
   end if
   repeat for each item tName in pPublic & comma & pSignedIn & comma & tRoled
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
   repeat for each item tName in tRoled
      if tName is among the items of pPublic or tName is among the items of pSignedIn then
         return quote & tName & quote && "is chosen twice: for a role, and for anyone or for any signed-in user."
      end if
   end repeat
   repeat for each key tName in tDescribed
      if tName is not among the items of pPublic and tName is not among the items of pSignedIn and tName is not among the items of tRoled then
         return "What" && tName && "takes is said, but no client may call it: choose who may, or say nothing of it."
      end if
   end repeat
   put brdTidyList(pSignInLimit) into pSignInLimit
   repeat for each item tName in pSignInLimit
      if tName is not among the items of pPublic then
         return "The handler to limit as a sign-in must be one anyone may call:" && tName
      end if
   end repeat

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

   put textEncode(brdPage(tAppName, pPublic, pSignedIn, pSignInLimit, pRoles, pParams), "UTF-8") into url ("binfile:" & pOut & "/site/remote.lc")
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
-- remoteSignIn, or remoteUserSignIn (which calls it): without one, no
-- user is ever signed in.
function brdSignsIn pScript
   local tLine, tAt
   repeat for each line tLine in pScript
      -- not in a quoted text, and not in a comment
      put replaceText(tLine, quote & "[^" & quote & "]*" & quote, "") into tLine
      put offset("--", tLine) into tAt
      if tAt > 0 then delete char tAt to -1 of tLine
      if word 1 of tLine is "#" or char 1 of word 1 of tLine is "#" then next repeat
      if matchText(tLine, "(?i)\bremote(User)?SignIn\b") then return true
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
   -- (and a new one, made from a start that works)
   set the rect of field "app" to 196, tTop, kWindowWidth - 190, tTop + 22
   create button "appNew"
   set the label of button "appNew" to "New..."
   set the rect of button "appNew" to kWindowWidth - 184, tTop, kWindowWidth - 106, tTop + 22
   set the toolTip of button "appNew" to "Start a new application script: a simple one, or one with accounts, notes and an admin"
   add 34 to tTop
   brdRow "Kit folder", "kit", tTop
   add 34 to tTop
   brdRow "Write to (an empty folder)", "out", tTop
   add 40 to tTop

   create field "handlersLabel"
   set the rect of field "handlersLabel" to 16, tTop, kWindowWidth - 16, tTop + 20
   brdLabel "handlersLabel", "Handlers of the script. Click one to change who may call it; Role... and Takes... say more."
   set the dontWrap of field "handlersLabel" to true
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
   brdLabel "signInLabel", "Sign-in handlers, with commas (5 tries in 5 minutes):"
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
   -- for the handler chosen in the list: a role, and what it takes
   create button "role"
   set the label of button "role" to "Role..."
   set the rect of button "role" to 158, tTop, 232, tTop + 26
   set the toolTip of button "role" to "Only signed-in users with a role may call the handler chosen in the list"
   create button "params"
   set the label of button "params" to "Takes..."
   set the rect of button "params" to 240, tTop, 340, tTop + 26
   set the toolTip of button "params" to "What the handler chosen in the list takes: the server refuses anything else before it runs"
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
      case "appNew"
         brdAskNewApp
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
      case "role"
         brdAskRole
         break
      case "params"
         brdAskParams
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
   put empty into sParams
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
   if brdRecall() then
      brdShowHandlers
      put the number of lines of sHandlers && "handlers. Your choices for this script from last time are back." into field "status" of me
   else
      brdShowHandlers
      put the number of lines of sHandlers && "handlers. None can be called until you choose it." into field "status" of me
   end if
   brdFitScroll "status"
end brdRead

----------------------------------------------------------------------
-- What was chosen for each script, kept between times

local sMemoryFile   -- the file the choices are kept in (a test's own)

-- The file the window keeps its choices in: in the user's own folder of
-- settings, never beside the script (nothing is added to a project).
function brdMemoryFile
   local tFolder
   if sMemoryFile is not empty then return sMemoryFile
   put specialFolderPath("support") into tFolder
   if tFolder is empty then
      put specialFolderPath("home") into tFolder
      if tFolder is empty then return empty
      put "/.config" after tFolder
      if there is no folder tFolder then create folder tFolder
   end if
   put "/OXT-Beyond" after tFolder
   if there is no folder tFolder then create folder tFolder
   if there is no folder tFolder then return empty
   return tFolder & "/beyond-remote-deploy.dat"
end brdMemoryFile

-- For a test: keep the choices in pFile instead.
command brdSetMemoryFile pFile
   put pFile into sMemoryFile
end brdSetMemoryFile

private function brdMemory
   local tFile, tMemory
   put brdMemoryFile() into tFile
   if tFile is empty or there is no file tFile then return empty
   try
      put arrayDecode(url ("binfile:" & tFile)) into tMemory
   catch tError
      return empty
   end try
   if tMemory is not an array then return empty
   return tMemory
end brdMemory

-- Keeps what is chosen for the script named in the window: who may call
-- each handler, what each takes and the sign-in handlers. (At most 100
-- scripts are kept, the oldest forgotten.)
command brdRemember
   local tFile, tMemory, tApp, tKey, tOldest
   put line 1 of field "app" of me into tApp
   if tApp is empty or sHandlers is empty then exit brdRemember
   put brdMemoryFile() into tFile
   if tFile is empty then exit brdRemember
   put brdMemory() into tMemory
   put empty into tMemory[tApp]
   put sAccess into tMemory[tApp]["access"]
   put sParams into tMemory[tApp]["params"]
   put word 1 to -1 of line 1 of field "signIn" of me into tMemory[tApp]["signIn"]
   put the seconds into tMemory[tApp]["when"]
   repeat while the number of elements of tMemory > 100
      put empty into tOldest
      repeat for each key tKey in tMemory
         if tOldest is empty or tMemory[tKey]["when"] < tMemory[tOldest]["when"] then put tKey into tOldest
      end repeat
      delete variable tMemory[tOldest]
   end repeat
   put arrayEncode(tMemory) into url ("binfile:" & tFile)
end brdRemember

-- Puts back what was chosen for the script named in the window, for its
-- handlers that are still there; true when something was.
private function brdRecall
   local tMemory, tApp, tName, tLine, tFound
   put line 1 of field "app" of me into tApp
   put brdMemory() into tMemory
   if tApp is empty or tMemory[tApp] is not an array then return false
   set the itemDelimiter to tab
   repeat for each line tLine in sHandlers
      put item 2 of tLine into tName
      if tMemory[tApp]["access"][tName] is not empty then
         put tMemory[tApp]["access"][tName] into sAccess[tName]
         if sAccess[tName] is not "no" then put true into tFound
      end if
      if tMemory[tApp]["params"][tName] is not empty then put tMemory[tApp]["params"][tName] into sParams[tName]
   end repeat
   if tFound is not true then return false
   put tMemory[tApp]["signIn"] into field "signIn" of me
   return true
end brdRecall

----------------------------------------------------------------------
-- A new application script

-- New...: asks what kind and where, writes it and reads it, its
-- handlers already chosen as it means them to be called.
command brdAskNewApp
   local tKind, tFile, tWhy
   answer "A new application script: the half of your application that stays on the server." & return & return & \
         "Simple: two handlers anyone may call." & return & \
         "With accounts: sign-up (the first user is the admin), sign-in, notes each user keeps for themselves, and a list of the users for the admin." \
         with "Cancel" or "Simple" or "With accounts"
   if it is "Cancel" or it is empty then exit brdAskNewApp
   if it is "Simple" then put "simple" into tKind
   else put "accounts" into tKind
   ask file "Save the new application script as:" with "my-app.livecodescript"
   if the result is "Cancel" or it is empty then exit brdAskNewApp
   put it into tFile
   brdNewApp tFile, tKind
   put the result into tWhy
   if tWhy is not empty then
      put "Not made." && tWhy into field "status" of me
      brdFitScroll "status"
   end if
end brdAskNewApp

-- Writes a new application script to pFile ("simple" or "accounts"),
-- names it in the window and reads it, with its handlers chosen as the
-- kind means them to be called. The result is empty, or says what is
-- wrong. A file that is there is never written over.
command brdNewApp pFile, pKind
   local tName, tAppName, tLine, tChoice
   replace "\" with "/" in pFile
   if pKind is not among the items of "simple,accounts" then return "The kind is simple or accounts."
   set the itemDelimiter to "/"
   put the last item of pFile into tAppName
   set the itemDelimiter to comma
   if not (tAppName contains ".") then
      put ".livecodescript" after tAppName
      put ".livecodescript" after pFile
   end if
   if not matchText(tAppName, "^[A-Za-z0-9][A-Za-z0-9._-]*\z") or tAppName is among the items of "beyond-remote-server.livecodescript,jsoncodec.livecodescript" then
      return "The file name may hold letters, digits, dots, hyphens and underscores only:" && tAppName
   end if
   if there is a file pFile or there is a folder pFile then return "There is a file of that name already:" && pFile
   -- the stack's name, from the file's: MyApp of my-app.livecodescript
   set the itemDelimiter to "."
   repeat for each char tLine in item 1 of tAppName
      if tLine is among the chars of "-_ " then
         put true into tChoice
      else if matchText(tLine, "[A-Za-z0-9]") then
         if tChoice is true or tName is empty then put the toUpper of tLine after tName
         else put tLine after tName
         put false into tChoice
      end if
   end repeat
   set the itemDelimiter to comma
   if tName is empty or char 1 of tName is a number then put "App" before tName
   put textEncode(brdTemplate(pKind, tName), "UTF-8") into url ("binfile:" & pFile)
   if the result is not empty or there is no file pFile then return "Cannot write" && pFile & ":" && the result
   put pFile into field "app" of me
   brdRead
   -- the way this kind is meant to be called
   repeat for each line tLine in brdTemplateChoices(pKind)
      set the itemDelimiter to tab
      put item 2 of tLine into sAccess[item 1 of tLine]
      put item 3 of tLine into tChoice
      replace ";" with return in tChoice
      put tChoice into sParams[item 1 of tLine]
   end repeat
   set the itemDelimiter to comma
   if pKind is "accounts" then
      put "signIn,signUp" into field "signIn" of me
   else
      put empty into field "signIn" of me
   end if
   brdShowHandlers
   brdRemember
   put "Made" && pFile & "." && "Its handlers are chosen as it means them to be called: change them as you like, edit the script in the IDE, then Deploy, and try it with Try it here..." into field "status" of me
   brdFitScroll "status"
   return empty
end brdNewApp

-- How the handlers of a kind of new script are meant to be called: a
-- line each, the name, a tab, who may call it, a tab, what it takes.
function brdTemplateChoices pKind
   if pKind is "simple" then
      return "hello" & tab & "public" & tab & "optional text 100" & return & \
            "addUp" & tab & "public" & tab & "number;number"
   end if
   return "signUp" & tab & "public" & tab & "text 64;text 200" & return & \
         "signIn" & tab & "public" & tab & "text 64;text 200" & return & \
         "signOut" & tab & "signedIn" & tab & "none" & return & \
         "saveNote" & tab & "signedIn" & tab & "text 2000" & return & \
         "myNotes" & tab & "signedIn" & tab & "none" & return & \
         "forgetNote" & tab & "signedIn" & tab & "text 40" & return & \
         "userList" & tab & "role:admin" & tab & "none"
end brdTemplateChoices

-- The text of a new application script of a kind, its stack named pName.
function brdTemplate pKind, pName
   local tText
   put "script" && quote & pName & quote & return & \
         "-- " & pName & ": the half of your application that stays on the server." & return & \
         "-- Nothing in this file is sent to a client: a client calls the" & return & \
         "-- handlers chosen in Deploy to Server, by name, and is given what" & return & \
         "-- they return. The next line marks it as a script that stays on the" & return & \
         "-- server: the Standalone Builder will not build it into an app." & return & return & \
         brdMark() & return & return into tText
   if pKind is "simple" then
      put "-- hello: anyone may call it, with a name or with none." & return & \
            "function hello pName" & return & \
            "   if pName is empty then put " & quote & "world" & quote & " into pName" & return & \
            "   return " & quote & "Hello, " & quote & " & pName & " & quote & "!" & quote & return & \
            "end hello" & return & return & \
            "-- addUp: anyone may call it, with two numbers (the server refuses" & return & \
            "-- anything else before it runs)." & return & \
            "function addUp pA, pB" & return & \
            "   return pA + pB" & return & \
            "end addUp" & return after tText
      return tText
   end if
   put "-- signUp: anyone may. Makes an account and signs it in. The first" & return & \
         "-- account there is gets the role admin." & return & \
         "function signUp pName, pPassword" & return & \
         "   local tRoles, tWhy" & return & \
         "   -- (held, so that two first users at once are not both the admin)" & return & \
         "   remoteStoreLock " & quote & "app.signup" & quote & return & \
         "   if remoteUserNames() is empty then put " & quote & "admin" & quote & " into tRoles" & return & \
         "   remoteUserAdd pName, pPassword, tRoles" & return & \
         "   put the result into tWhy" & return & \
         "   remoteStoreUnlock " & quote & "app.signup" & quote & return & \
         "   if tWhy is not empty then remoteFail tWhy, remoteUserProblem(tWhy)" & return & \
         "   get remoteUserSignIn(pName, pPassword)" & return & \
         "   return remoteUser()" & return & \
         "end signUp" & return & return & \
         "-- signIn: anyone may; the name and password of an account." & return & \
         "function signIn pName, pPassword" & return & \
         "   if not remoteUserSignIn(pName, pPassword) then" & return & \
         "      remoteFail " & quote & "sign_in_failed" & quote & ", " & quote & "That name and password do not match." & quote & return & \
         "   end if" & return & \
         "   return remoteUser()" & return & \
         "end signIn" & return & return & \
         "command signOut" & return & \
         "   remoteSignOut" & return & \
         "   return true" & return & \
         "end signOut" & return & return & \
         "-- saveNote: signed-in users. Keeps a note that only they can read," & return & \
         "-- and returns its key." & return & \
         "function saveNote pText" & return & \
         "   return remoteStoreAdd(remoteMine(" & quote & "notes" & quote & "), pText)" & return & \
         "end saveNote" & return & return & \
         "-- myNotes: the signed-in user's notes, by their keys." & return & \
         "function myNotes" & return & \
         "   return remoteStoreAll(remoteMine(" & quote & "notes" & quote & "))" & return & \
         "end myNotes" & return & return & \
         "function forgetNote pKey" & return & \
         "   remoteStoreDelete remoteMine(" & quote & "notes" & quote & "), pKey" & return & \
         "   return true" & return & \
         "end forgetNote" & return & return & \
         "-- userList: users with the role admin only. The names, a line each." & return & \
         "function userList" & return & \
         "   return remoteUserNames()" & return & \
         "end userList" & return after tText
   return tText
end brdTemplate

private function brdAccessWords pAccess
   switch pAccess
      case "public"
         return "anyone may call it"
      case "signedIn"
         return "signed-in users only"
   end switch
   if pAccess begins with "role:" then return "users with the role" && char 6 to -1 of pAccess
   return "not callable"
end brdAccessWords

private command brdShowHandlers
   local tLine, tText
   set the itemDelimiter to tab
   repeat for each line tLine in sHandlers
      put item 2 of tLine & tab & brdAccessWords(sAccess[item 2 of tLine]) after tText
      if sParams[item 2 of tLine] is not empty then put tab & brdParamsWords(sParams[item 2 of tLine]) after tText
      put return after tText
   end repeat
   delete the last char of tText
   put tText into field "handlers" of me
   brdFitScroll "handlers"
end brdShowHandlers

-- What the list says of what a handler takes.
private function brdParamsWords pSpecs
   local tCount, tSpec
   if pSpecs is "none" then return "takes nothing"
   repeat for each line tSpec in pSpecs
      if word 1 to -1 of tSpec is not empty then add 1 to tCount
   end repeat
   if tCount is 1 then return "1 parameter checked"
   return tCount && "parameters checked"
end brdParamsWords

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
   brdRemember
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

-- Sets who may call a handler listed in the window: "no", "public",
-- "signedIn", or "role:" and a role's name ("role:admin").
command brdSetAccess pName, pAccess
   if sAccess[pName] is empty then
      return "no such handler:" && pName
   end if
   if pAccess begins with "role:" then
      if brdRoleName(pAccess) is empty then return "A role is letters, digits, _ and -."
      put "role:" & brdRoleName(pAccess) into pAccess
   else if pAccess is not among the items of "no,public,signedIn" then
      return "no, public, signedIn or role: and a role's name"
   end if
   put pAccess into sAccess[pName]
   brdShowHandlers
   brdRemember
   return empty
end brdSetAccess

-- Says what a handler listed in the window takes: a line a parameter,
-- in remoteParams' words ("integer 1 100", "optional text 200"), or
-- "none" for no parameters; empty takes it back (not checked). The
-- result is empty, or says what is wrong.
command brdSetParams pName, pSpecs
   local tWhy, tSpec, tTidy
   if sAccess[pName] is empty then
      return "no such handler:" && pName
   end if
   put brdSpecsProblem(pSpecs) into tWhy
   if tWhy is not empty then return tWhy
   if word 1 to -1 of pSpecs is "none" then
      put "none" into tTidy
   else
      repeat for each line tSpec in pSpecs
         if word 1 to -1 of tSpec is empty then next repeat
         put word 1 to -1 of tSpec & return after tTidy
      end repeat
      delete the last char of tTidy
   end if
   put tTidy into sParams[pName]
   brdShowHandlers
   brdRemember
   return empty
end brdSetParams

-- What a handler listed in the window takes, as brdSetParams has it.
function brdParams pName
   return sParams[pName]
end brdParams

-- The handler chosen in the list, or empty (and the status says to
-- choose one).
private function brdChosen
   local tLine
   put the hilitedLine of field "handlers" of me into tLine
   set the itemDelimiter to tab
   if tLine is a number and tLine > 0 and item 2 of line tLine of sHandlers is not empty then
      return item 2 of line tLine of sHandlers
   end if
   put "Choose a handler in the list first." into field "status" of me
   brdFitScroll "status"
   return empty
end brdChosen

-- Role...: only signed-in users with a role may call the chosen handler.
command brdAskRole
   local tName, tRole, tLine
   put brdChosen() into tName
   if tName is empty then exit brdAskRole
   put the hilitedLine of field "handlers" of me into tLine
   if sAccess[tName] begins with "role:" then put char 6 to -1 of sAccess[tName] into tRole
   ask "Which role must a signed-in user have to call" && tName & "? (Letters, digits, _ and -, such as admin. Give users roles with remoteUserAdd or remoteUserSetRoles.) Empty: any signed-in user." with tRole
   if the result is "Cancel" then exit brdAskRole
   if word 1 to -1 of it is empty then
      brdSetAccess tName, "signedIn"
   else
      brdSetAccess tName, "role:" & word 1 to -1 of it
   end if
   if the result is not empty then
      put "Not changed." && the result into field "status" of me
   else
      put tName && "is for" && brdAccessWords(sAccess[tName]) & "." into field "status" of me
   end if
   brdFitScroll "status"
   set the hilitedLine of field "handlers" of me to tLine
end brdAskRole

-- Takes...: what the chosen handler takes, with semicolons between the
-- parameters.
command brdAskParams
   local tName, tSpecs, tLine
   put brdChosen() into tName
   if tName is empty then exit brdAskParams
   put the hilitedLine of field "handlers" of me into tLine
   put sParams[tName] into tSpecs
   replace return with "; " in tSpecs
   ask "What does" && tName && "take? One description a parameter, in order, with semicolons between them: integer 1 100; text 2000; oneOf plain,gold; optional boolean. (Kinds: integer, number, text, oneOf, boolean, array, any.) none: it takes nothing. Empty: not checked." with tSpecs
   if the result is "Cancel" then exit brdAskParams
   put it into tSpecs
   replace ";" with return in tSpecs
   brdSetParams tName, tSpecs
   if the result is not empty then
      put "Not changed." && the result into field "status" of me
   else if sParams[tName] is empty then
      put "What" && tName && "takes is not checked." into field "status" of me
   else
      put "The server will refuse a call of" && tName && "that does not fit:" && brdParamsWords(sParams[tName]) & "." into field "status" of me
   end if
   brdFitScroll "status"
   set the hilitedLine of field "handlers" of me to tLine
end brdAskParams

command brdDeployFromWindow
   local tPublic, tSignedIn, tRoles, tParams, tLine, tName, tWhy, tSpecs
   set the itemDelimiter to tab
   repeat for each line tLine in sHandlers
      put item 2 of tLine into tName
      if sAccess[tName] is "public" then put tName & comma after tPublic
      if sAccess[tName] is "signedIn" then put tName & comma after tSignedIn
      if sAccess[tName] begins with "role:" then put tName & tab & char 6 to -1 of sAccess[tName] & return after tRoles
      if sAccess[tName] is not "no" and sParams[tName] is not empty then
         -- (said only of what a client may call)
         if sParams[tName] is "none" then
            put tName & return after tParams
         else
            put sParams[tName] into tSpecs
            replace return with tab in tSpecs
            put tName & tab & tSpecs & return after tParams
         end if
      end if
   end repeat
   brdDeploy line 1 of field "app" of me, line 1 of field "kit" of me, line 1 of field "out" of me, \
         tPublic, tSignedIn, word 1 to -1 of line 1 of field "signIn" of me, tRoles, tParams
   put the result into tWhy
   brdRemember
   if tWhy is not empty then
      put "Not deployed." && tWhy into field "status" of me
   else
      put "Written to" && line 1 of field "out" of me & "." & return & \
            "Next: try it on this computer (Try it here...), or copy the folder to your server, point the web server at its site folder (webserver/ has the settings), give private/state to the web server's user, and look at it from outside with the remote_kit.py of the kit folder: python3 remote_kit.py probe URL" \
            into field "status" of me
      repeat for each line tLine in tRoles
         put item 1 of tLine & comma after tSignedIn
      end repeat
      get brdSignInWarning(line 1 of field "app" of me, tSignedIn)
      if it is not empty then put it & return & return before field "status" of me
   end if
   brdFitScroll "status"
end brdDeployFromWindow
