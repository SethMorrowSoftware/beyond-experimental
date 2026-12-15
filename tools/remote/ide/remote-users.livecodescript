script "BeyondRemoteUsers"
-- Beyond Remote: Users (EXPERIMENTAL).
--
-- The users of a deployment, without a line of code: the accounts the
-- server library keeps (remoteUserAdd and the rest) in the deployment's
-- private/state folder. Open it from the Try Out window (Users...) or
-- with File > Open Stack, and choose a folder Deploy to Server wrote.
--
-- It is how the first user of an application is made, before anyone can
-- sign in: an admin, say, for the handlers Deploy made for "role:admin".
-- It lists the users and their roles; adds one (the password is asked
-- for twice and never shown or kept, only what remotePasswordHash makes
-- of it); gives a user other roles or another password; disables,
-- enables and removes one. A new password, a disabled user and a removed
-- one are signed out everywhere, as the library does on a server.
--
-- The work is the server library's own, the copy in the deployment's
-- private folder, so what it writes is what that server reads. Nothing
-- of the application script is run. Made here, the files belong to you:
-- when the folder goes to a server, give private/state to the web
-- server's user, as for the rest of it.
--
-- The handlers below (bru...) work without the window too; each command
-- leaves empty in the result, or a sentence that says what is wrong:
--
--    bruSetUp pDeployment               the deployment to work on
--    bruUsers()                         a line a user: name, tab, roles,
--                                       tab, "disabled" or empty
--    bruAdd pName, pPassword, pRoles    roles with commas, or empty
--    bruSetRoles pName, pRoles
--    bruSetPassword pName, pPassword
--    bruSetDisabled pName, pDisabled    true or false
--    bruRemove pName
--
-- This file is part of OXT-Beyond, under the GNU General Public License
-- version 3.

constant kWindowWidth = 580
constant kWindowHeight = 440
constant kLibrary = "BeyondRemoteServer"

local sUnchanged
local sUsers      -- the users listed, as bruUsers() had them

----------------------------------------------------------------------
-- The work

-- The deployment to work on: a folder Deploy to Server wrote.
command bruSetUp pDeployment
   set the defaultStack to the short name of me
   replace "\" with "/" in pDeployment
   if the last char of pDeployment is "/" then delete the last char of pDeployment
   put pDeployment into field "deployment" of me
   bruRead
end bruSetUp

-- Empty, and the server library loaded and pointed at the deployment's
-- state folder; or a sentence that says why it cannot be.
private function bruReady
   local tFolder, tLibrary, tPage, tState, tWhy
   put word 1 to -1 of line 1 of field "deployment" of me into tFolder
   replace "\" with "/" in tFolder
   if the last char of tFolder is "/" then delete the last char of tFolder
   if tFolder is empty then return "Choose a folder Deploy to Server wrote."
   put tFolder & "/private/beyond-remote-server.livecodescript" into tLibrary
   if there is no file (tFolder & "/site/remote.lc") or there is no file tLibrary then
      return "There is no deployment in" && tFolder & ": a folder Deploy to Server wrote has site/remote.lc and private/beyond-remote-server.livecodescript."
   end if
   put textDecode(url ("binfile:" & tFolder & "/site/remote.lc"), "UTF-8") into tPage

   -- where the page keeps its state, and what it asks of a password
   put bruPageOption(tPage, "statePath") into tState
   if tState is empty then
      put tFolder & "/private/state" into tState
   else if char 1 of tState is not "/" and char 2 of tState is not ":" then
      put tFolder & "/site/" & tState into tState
   end if
   if there is no folder tState then
      return "The deployment has no state folder (" & tState & "). Deploy to Server makes private/state; make it again, for the web server's user alone."
   end if

   -- the deployment's own copy of the library, and no other
   if there is a stack kLibrary then
      if the effective filename of stack kLibrary is not tLibrary then
         if kLibrary is among the lines of the stacksInUse then
            return "Another copy of the server library is in use here (" & the effective filename of stack kLibrary & "): close what uses it first."
         end if
         delete stack kLibrary
      end if
   end if
   if there is no stack kLibrary then
      get there is a stack tLibrary
      if there is no stack kLibrary or the effective filename of stack kLibrary is not tLibrary then
         return "The deployment's server library could not be loaded:" && tLibrary
      end if
   end if
   try
      dispatch "remoteSetOption" to stack kLibrary with "statePath", tState
      dispatch "remoteSetOption" to stack kLibrary with "passwordMinLength", bruPageOption(tPage, "passwordMinLength")
      dispatch "remoteSetOption" to stack kLibrary with "passwordRounds", bruPageOption(tPage, "passwordRounds")
   catch tWhy
      return "The deployment's server library does not keep users (it is older than this window):" && line 1 of tWhy
   end try
   return empty
end bruReady

-- What the page sets an option to, when it sets it to a text or a
-- number written out; else empty (the library's default).
function bruPageOption pPage, pName
   local tValue
   if matchText(pPage, "(?m)^[ \t]*remoteSetOption[ \t]+" & quote & pName & quote & "[ \t]*,[ \t]*" & quote & "([^" & quote & "]*)" & quote, tValue) then return tValue
   if matchText(pPage, "(?m)^[ \t]*remoteSetOption[ \t]+" & quote & pName & quote & "[ \t]*,[ \t]*([0-9]+)[ \t]*(--.*)?$", tValue) then return tValue
   return empty
end bruPageOption

-- Runs a command of the server library: the result is empty, or a
-- sentence for the user.
private function bruRun pCommand, pA, pB, pC
   local tWhy, tCode
   put bruReady() into tWhy
   if tWhy is not empty then return tWhy
   try
      switch the paramCount
         case 2
            dispatch pCommand to stack kLibrary with pA
            break
         case 3
            dispatch pCommand to stack kLibrary with pA, pB
            break
         default
            dispatch pCommand to stack kLibrary with pA, pB, pC
      end switch
      put the result into tCode
   catch tWhy
      return "Not done:" && line 1 of tWhy
   end try
   if tCode is empty then return empty
   dispatch function "remoteUserProblem" to stack kLibrary with tCode
   return the result
end bruRun

-- The users: a line each, the name, a tab, the roles (with commas), a
-- tab and "disabled" or empty. Empty when there are none, or when the
-- deployment cannot be read (the result then says why).
function bruUsers
   local tWhy, tNames, tName, tInfo, tOut
   put bruReady() into tWhy
   if tWhy is not empty then return empty
   try
      dispatch function "remoteUserNames" to stack kLibrary
      put the result into tNames
      repeat for each line tName in tNames
         dispatch function "remoteUserInfo" to stack kLibrary with tName
         put the result into tInfo
         if tInfo is not an array then next repeat
         put tInfo["name"] & tab & tInfo["roles"] & tab after tOut
         if tInfo["disabled"] is true then put "disabled" after tOut
         put return after tOut
      end repeat
   catch tWhy
      return empty
   end try
   delete the last char of tOut
   return tOut
end bruUsers

command bruAdd pName, pPassword, pRoles
   return bruRun("remoteUserAdd", pName, pPassword, pRoles)
end bruAdd

command bruSetRoles pName, pRoles
   return bruRun("remoteUserSetRoles", pName, pRoles)
end bruSetRoles

command bruSetPassword pName, pPassword
   return bruRun("remoteUserSetPassword", pName, pPassword)
end bruSetPassword

command bruSetDisabled pName, pDisabled
   if pDisabled is true then return bruRun("remoteUserDisable", pName)
   return bruRun("remoteUserEnable", pName)
end bruSetDisabled

command bruRemove pName
   return bruRun("remoteUserRemove", pName)
end bruRemove

----------------------------------------------------------------------
-- The window

on preOpenStack
   if the number of controls of me is 0 then bruBuild
end preOpenStack

on openStack
   if the short name of the owner of the target is not the short name of me then pass openStack
   try
      put not revIDEStackIsEdited(the short name of me) into sUnchanged
   catch tError
      put false into sUnchanged
   end try
   show me
   if the left of me < 0 or the top of me < 0 then set the loc of me to the screenLoc
   if the environment is "development" and the tool is not "browse tool" and the mode of me < 3 and field "status" of me is empty then
      put "Choose Run in the Tools palette to use the buttons of this window." into field "status" of me
   end if
   bruNotChanged
   pass openStack
end openStack

-- (what is typed here is never saved: see the Deploy window's openField)
on openField
   bruNotChanged
   pass openField
end openField

private command bruNotChanged
   if sUnchanged is not true then exit bruNotChanged
   try
      revIDESetUnedited the short name of me
   catch tError
   end try
end bruNotChanged

command bruBuild
   local tTop
   set the defaultStack to the short name of me
   lock screen
   set the title of me to "Beyond Remote: Users"
   set the width of me to kWindowWidth
   set the height of me to kWindowHeight
   set the resizable of me to false

   put 16 into tTop
   create field "deploymentLabel"
   set the rect of field "deploymentLabel" to 16, tTop, 110, tTop + 22
   bruLabel "deploymentLabel", "Deployment"
   create field "deployment"
   set the rect of field "deployment" to 116, tTop, kWindowWidth - 106, tTop + 22
   set the dontWrap of field "deployment" to true
   create button "deploymentChoose"
   set the label of button "deploymentChoose" to "Choose..."
   set the rect of button "deploymentChoose" to kWindowWidth - 100, tTop, kWindowWidth - 16, tTop + 22
   add 36 to tTop

   create field "usersLabel"
   set the rect of field "usersLabel" to 16, tTop, kWindowWidth - 16, tTop + 20
   bruLabel "usersLabel", "Users who can sign in (kept in the deployment's private/state):"
   add 22 to tTop
   create field "users"
   set the rect of field "users" to 16, tTop, kWindowWidth - 16, tTop + 170
   set the lockText of field "users" to true
   set the listBehavior of field "users" to true
   set the dontWrap of field "users" to true
   set the vScrollbar of field "users" to true
   set the tabStops of field "users" to "190,450"
   add 182 to tTop

   create field "nameLabel"
   set the rect of field "nameLabel" to 16, tTop, 70, tTop + 22
   bruLabel "nameLabel", "Name"
   create field "name"
   set the rect of field "name" to 72, tTop, 250, tTop + 22
   set the dontWrap of field "name" to true
   create field "rolesLabel"
   set the rect of field "rolesLabel" to 262, tTop, 310, tTop + 22
   bruLabel "rolesLabel", "Roles"
   create field "roles"
   set the rect of field "roles" to 312, tTop, kWindowWidth - 16, tTop + 22
   set the dontWrap of field "roles" to true
   set the toolTip of field "roles" to "With commas between them, such as admin,staff; empty for none"
   add 34 to tTop

   create button "add"
   set the label of button "add" to "Add..."
   set the rect of button "add" to 16, tTop, 106, tTop + 26
   create button "setRoles"
   set the label of button "setRoles" to "Set roles"
   set the rect of button "setRoles" to 114, tTop, 214, tTop + 26
   create button "password"
   set the label of button "password" to "Password..."
   set the rect of button "password" to 222, tTop, 332, tTop + 26
   create button "disable"
   set the label of button "disable" to "Disable"
   set the rect of button "disable" to 340, tTop, 450, tTop + 26
   create button "remove"
   set the label of button "remove" to "Remove..."
   set the rect of button "remove" to 458, tTop, kWindowWidth - 16, tTop + 26
   add 38 to tTop

   create field "status"
   set the rect of field "status" to 16, tTop, kWindowWidth - 16, kWindowHeight - 12
   set the lockText of field "status" to true
   set the traversalOn of field "status" to false
   unlock screen
end bruBuild

private command bruLabel pField, pText
   set the lockText of field pField to true
   set the traversalOn of field pField to false
   set the showBorder of field pField to false
   set the opaque of field pField to false
   put pText into field pField
end bruLabel

private command bruSay pText
   put pText into field "status" of me
end bruSay

-- Lists the users of the deployment named in the window.
command bruRead
   local tLine, tText, tWhy
   set the defaultStack to the short name of me
   put bruReady() into tWhy
   if tWhy is not empty then
      put empty into sUsers
      put empty into field "users" of me
      bruSay tWhy
      exit bruRead
   end if
   put bruUsers() into sUsers
   set the itemDelimiter to tab
   repeat for each line tLine in sUsers
      put item 1 of tLine & tab & bruRolesWords(item 2 of tLine) & tab & item 3 of tLine & return after tText
   end repeat
   delete the last char of tText
   put tText into field "users" of me
   if sUsers is empty then
      bruSay "No users yet. Type a name (and roles, such as admin) and choose Add..."
   else if the number of lines of sUsers is 1 then
      bruSay "1 user."
   else
      bruSay the number of lines of sUsers && "users."
   end if
end bruRead

private function bruRolesWords pRoles
   if pRoles is empty then return "no roles"
   replace comma with ", " in pRoles
   return pRoles
end bruRolesWords

-- The user chosen in the list, or the name typed.
private function bruChosen
   local tName
   put word 1 to -1 of line 1 of field "name" of me into tName
   if tName is empty then bruSay "Choose a user in the list, or type a name."
   return tName
end bruChosen

-- After a change: the list again, the user still chosen, and what was
-- done (or why not).
private command bruDone pName, pWhy, pDone
   local tLine
   bruRead
   if pWhy is not empty then
      bruSay "Not done." && pWhy
   else
      bruSay pDone
   end if
   set the itemDelimiter to tab
   repeat with tLine = 1 to the number of lines of sUsers
      if item 1 of line tLine of sUsers is the toLower of pName then
         set the hilitedLine of field "users" of me to tLine
         bruShowChosen
         exit repeat
      end if
   end repeat
end bruDone

-- The name and roles of the user chosen in the list, in the fields.
private command bruShowChosen
   local tLine
   put the hilitedLine of field "users" of me into tLine
   if tLine is not a number or tLine < 1 then exit bruShowChosen
   set the itemDelimiter to tab
   put item 1 of line tLine of sUsers into field "name" of me
   put item 2 of line tLine of sUsers into field "roles" of me
   if item 3 of line tLine of sUsers is "disabled" then
      set the label of button "disable" of me to "Enable"
   else
      set the label of button "disable" of me to "Disable"
   end if
end bruShowChosen

-- A password asked for twice; empty when it was not given or the two
-- were not the same (the status then says so).
private function bruAskPassword pName
   local tOne
   ask password "A password for" && pName & ":"
   if the result is "Cancel" or it is empty then return empty
   put it into tOne
   ask password "The password for" && pName && "once more:"
   if the result is "Cancel" then return empty
   if it is not tOne then
      bruSay "The two passwords were not the same: nothing was changed."
      return empty
   end if
   return tOne
end bruAskPassword

on mouseUp
   local tName, tPassword, tWhy
   if the long id of the owner of the target is not the long id of this card of me then pass mouseUp
   switch the short name of the target
      case "deploymentChoose"
         answer folder "A folder Deploy to Server wrote:"
         if it is not empty then bruSetUp it
         break
      case "users"
         bruShowChosen
         break
      case "add"
         put bruChosen() into tName
         if tName is empty then break
         put bruAskPassword(tName) into tPassword
         if tPassword is empty then break
         bruSay "Adding" && tName & "..."
         lock cursor
         set the cursor to watch
         bruAdd tName, tPassword, field "roles" of me
         put the result into tWhy
         unlock cursor
         bruDone tName, tWhy, tName && "can sign in now."
         break
      case "setRoles"
         put bruChosen() into tName
         if tName is empty then break
         bruSetRoles tName, field "roles" of me
         bruDone tName, the result, "The roles of" && tName && "are now:" && bruRolesWords(word 1 to -1 of field "roles" of me) & ". They hold from the next call."
         break
      case "password"
         put bruChosen() into tName
         if tName is empty then break
         put bruAskPassword(tName) into tPassword
         if tPassword is empty then break
         lock cursor
         set the cursor to watch
         bruSetPassword tName, tPassword
         put the result into tWhy
         unlock cursor
         bruDone tName, tWhy, tName && "has a new password, and is signed out everywhere."
         break
      case "disable"
         put bruChosen() into tName
         if tName is empty then break
         if the label of button "disable" of me is "Enable" then
            bruSetDisabled tName, false
            bruDone tName, the result, tName && "can sign in again."
         else
            bruSetDisabled tName, true
            bruDone tName, the result, tName && "cannot sign in now, and is signed out everywhere."
         end if
         break
      case "remove"
         put bruChosen() into tName
         if tName is empty then break
         answer warning "Remove the user" && tName & "? They are signed out everywhere. What the application kept for them stays." with "Cancel" or "Remove"
         if it is not "Remove" then break
         bruRemove tName
         put the result into tWhy
         if tWhy is empty then
            put empty into field "name" of me
            put empty into field "roles" of me
         end if
         bruDone empty, tWhy, tName && "was removed."
         break
      default
         pass mouseUp
   end switch
end mouseUp

-- Return in the deployment's path reads it.
on returnInField
   if the short name of the target is not "deployment" then pass returnInField
   bruRead
end returnInField

on enterInField
   if the short name of the target is not "deployment" then pass enterInField
   bruRead
end enterInField
