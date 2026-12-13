script "NotesPocketTest"
-- Beyond Remote: the Notes sample's app for a phone, driven as a user
-- would (tools/ci/remote_check.py runs it with a standalone engine and
-- -ui). REMOTE_CHECK_URL is the Notes server's page, REMOTE_CHECK_REPO
-- the checkout, REMOTE_CHECK_KIT the deployment (its client folder has
-- the app and its libraries) and REMOTE_CHECK_KEEP an empty folder for
-- what the app keeps. REMOTE_CHECK_DEAD is an address nothing listens at.

on startup
   local tError
   try
      start using stack ($REMOTE_CHECK_REPO & "/ide-support/revliburl.livecodescript")
      runChecks
   catch tError
      replace return with " / " in tError
      emit "FAIL pocket run:" && tError
   end try
   emit "DONE"
   quit 0
end startup

on errorDialog pError
   replace return with " / " in pError
   emit "FAIL pocket run:" && pError
   emit "DONE"
   quit 1
end errorDialog

command emit pLine
   write pLine & return to stdout
end emit

command check pName, pOk, pWhy
   if pOk is true then
      emit "PASS" && pName
   else
      emit "FAIL" && pName & ":" && pWhy
   end if
end check

-- waits until the status line is neither empty nor one of the "..." ones
command settle
   local tTries, tStatus
   repeat with tTries = 1 to 900
      wait 50 milliseconds with messages
      put field "status" of stack "NotesPocket" into tStatus
      if tStatus is not empty and not (tStatus ends with "...") and remotePending() is 0 then exit repeat
   end repeat
end settle

command press pButton
   put empty into field "status" of stack "NotesPocket"
   send "mouseUp" to button pButton of stack "NotesPocket"
end press

function said
   return field "status" of stack "NotesPocket"
end said

-- Three runs of the app, as three starts of it on a phone:
-- REMOTE_CHECK_PHASE is "first" (the server is there), "offline" (it is
-- not: the same address answers nothing) and "back" (it is there again).
command runChecks
   local tApp, tFile
   put "NotesPocket" into tApp
   put $REMOTE_CHECK_KIT & "/client/notes-pocket.livecodescript" into tFile
   check "pocket (" & $REMOTE_CHECK_PHASE & ") the stack file compiles", there is a stack tFile, the result
   if $REMOTE_CHECK_PHASE is "first" then
      check "pocket nothing but script before it opens", the number of controls of stack tApp is 0, the number of controls of stack tApp
   end if
   dispatch "npKeepIn" to stack tApp with $REMOTE_CHECK_KEEP
   go stack tApp
   switch $REMOTE_CHECK_PHASE
      case "first"
         runFirst tApp
         break
      case "offline"
         runOffline tApp
         break
      case "back"
         runBack tApp
         break
   end switch
end runChecks

command runFirst tApp
   local tKept, tControls, tData
   put $REMOTE_CHECK_KEEP & "/notes-pocket.txt" into tKept
   put the number of controls of stack tApp into tControls
   check "pocket builds its window when it is opened, the shape of a phone", tControls >= 20 and the width of stack tApp is 360 \
         and the height of stack tApp is 640 and there is a button "sync" of stack tApp, tControls && the rect of stack tApp
   send "npBuild" to stack tApp
   check "pocket builds it once", the number of controls of stack tApp is tControls, the number of controls of stack tApp
   check "pocket every control is inside the window", outside(tApp) is empty, outside(tApp)

   put $REMOTE_CHECK_URL into field "server" of stack tApp
   press "connect"
   settle
   check "pocket connected, nobody is signed in", said() is "Sign in to see your notes." and the visible of button "signIn" of stack tApp \
         and not the visible of field "notes" of stack tApp, said()

   put "pocket" into field "name" of stack tApp
   put "short" into field "password" of stack tApp
   press "signUp"
   settle
   check "pocket the server's refusal is shown in its words", said() contains "at least 8 characters" \
         and the textColor of field "status" of stack tApp is "179,38,30", said()
   put "pocket-pass-1" into field "password" of stack tApp
   press "signUp"
   settle
   check "pocket an account is made and the app is signed in", said() is "Up to date." and field "who" of stack tApp begins with "pocket  -  0 notes" \
         and the visible of field "notes" of stack tApp and not the visible of button "signIn" of stack tApp, said() && "/" && field "who" of stack tApp
   check "pocket the password is not left in its field", field "password" of stack tApp is empty, "left"
   put url ("binfile:" & tKept) into tData
   check "pocket what it keeps has a token and no password", tData begins with "NotesPocket 1" and the number of bytes of tData > 80 \
         and not (tData contains "pocket-pass-1"), the number of bytes of tData

   put "Buy brass hinges" into field "text" of stack tApp
   press "add"
   settle
   check "pocket a note is added", said() is "Up to date." and field "notes" of stack tApp is "Buy brass hinges" \
         and field "text" of stack tApp is empty and field "who" of stack tApp begins with "pocket  -  1 note", said() && "/" && field "notes" of stack tApp
   put "Zo" & numToCodepoint(235) & " " & numToCodepoint(26085) & numToCodepoint(26412) into field "text" of stack tApp
   press "add"
   settle
   check "pocket a note in any writing comes back as it was typed, the newest first", \
         line 1 of field "notes" of stack tApp is "Zo" & numToCodepoint(235) & " " & numToCodepoint(26085) & numToCodepoint(26412) \
         and line 2 of field "notes" of stack tApp is "Buy brass hinges", field "notes" of stack tApp
   press "add"
   check "pocket an empty note is not sent", said() is "Write something first.", said()

   -- another server is never sent this one's token: the app is signed
   -- out there, and its kept notes are not shown as that server's
   put $REMOTE_CHECK_OTHER into field "server" of stack tApp
   send "npConnect" to stack tApp
   settle
   check "pocket pointed at another server it is signed out, and that server is sent no token", \
         the visible of button "signIn" of stack tApp and field "notes" of stack tApp is empty, said()
   put $REMOTE_CHECK_URL into field "server" of stack tApp
   send "npConnect" to stack tApp
   settle
   put "pocket" into field "name" of stack tApp
   put "pocket-pass-1" into field "password" of stack tApp
   press "signIn"
   settle
   check "pocket back at its own server it signs in again", said() is "Up to date." and the number of lines of field "notes" of stack tApp is 2, \
         said() && "/" && field "notes" of stack tApp
end runFirst

command runOffline tApp
   local tKept, tData
   put $REMOTE_CHECK_KEEP & "/notes-pocket.txt" into tKept
   settle
   check "pocket opened with no network it shows who was signed in and the notes of the last sync", \
         said() contains "No network" and field "who" of stack tApp begins with "pocket  -  2 notes" \
         and line 2 of field "notes" of stack tApp is "Buy brass hinges" and field "server" of stack tApp is $REMOTE_CHECK_URL, \
         said() && "/" && field "who" of stack tApp && "/" && field "notes" of stack tApp
   put "Written on the train" into field "text" of stack tApp
   press "add"
   settle
   check "pocket with no network a note waits in the app", said() contains "No network" and said() contains "1 note will be sent" \
         and line 1 of field "notes" of stack tApp is "(waiting) Written on the train" and the number of lines of field "notes" of stack tApp is 3 \
         and field "who" of stack tApp contains "1 waiting", said() && "/" && field "notes" of stack tApp
   put "And a second" into field "text" of stack tApp
   press "add"
   settle
   check "pocket and a second behind it, in order", line 2 of field "notes" of stack tApp is "(waiting) And a second" \
         and field "who" of stack tApp contains "2 waiting", field "notes" of stack tApp
   put "A third" into field "text" of stack tApp
   press "add"
   settle
   put url ("binfile:" & tKept) into tData
   check "pocket what waits is in the kept file, so that closing the app loses nothing", tData contains "Written+on+the+train", the number of bytes of tData
   set the hilitedLine of field "notes" of stack tApp to 2
   press "delete"
   check "pocket a waiting note is deleted without a server", said() is "Deleted." and the number of lines of field "notes" of stack tApp is 4 \
         and not (field "notes" of stack tApp contains "And a second") and line 2 of field "notes" of stack tApp is "(waiting) A third", \
         said() && "/" && field "notes" of stack tApp
end runOffline

command runBack tApp
   local tKept
   put $REMOTE_CHECK_KEEP & "/notes-pocket.txt" into tKept
   settle
   check "pocket with the network back the kept token signs it in, no password asked", field "who" of stack tApp begins with "pocket  -  4 notes" \
         and not (field "who" of stack tApp contains "waiting"), said() && "/" && field "who" of stack tApp
   check "pocket and the notes that waited are on the server, once each and in the order written", said() is "Up to date." \
         and line 1 of field "notes" of stack tApp is "A third" and line 2 of field "notes" of stack tApp is "Written on the train" \
         and the number of lines of field "notes" of stack tApp is 4, said() && "/" && field "notes" of stack tApp
   press "sync"
   settle
   check "pocket a second sync sends nothing twice", the number of lines of field "notes" of stack tApp is 4 and said() is "Up to date.", field "notes" of stack tApp

   set the hilitedLine of field "notes" of stack tApp to 4
   press "delete"
   settle
   check "pocket a note is deleted on the server", the number of lines of field "notes" of stack tApp is 3 \
         and not (field "notes" of stack tApp contains "Buy brass hinges"), said() && "/" && field "notes" of stack tApp
   set the hilitedLine of field "notes" of stack tApp to 0
   press "delete"
   check "pocket deleting asks which", said() is "Choose a note to delete.", said()

   press "signOut"
   settle
   check "pocket signed out, the notes are gone from the window and the file", said() is "Signed out." and the visible of button "signIn" of stack tApp \
         and not (url ("binfile:" & tKept) contains "train"), said()
   put "pocket" into field "name" of stack tApp
   put "not-the-password" into field "password" of stack tApp
   press "signIn"
   settle
   check "pocket a wrong password is refused", said() is "That name and password do not match.", said()
   put "pocket" into field "name" of stack tApp
   put "pocket-pass-1" into field "password" of stack tApp
   press "signIn"
   settle
   check "pocket signing in again shows the same notes", said() is "Up to date." and the number of lines of field "notes" of stack tApp is 3 \
         and line 1 of field "notes" of stack tApp is "A third", said() && "/" && field "notes" of stack tApp
end runBack

-- the visible controls that reach outside the window, a line each
function outside pStack
   local tOut, tIndex, tRect
   repeat with tIndex = 1 to the number of controls of stack pStack
      put the rect of control tIndex of stack pStack into tRect
      if the short name of control tIndex of stack pStack is "keptToken" then next repeat
      if item 1 of tRect < 0 or item 2 of tRect < 0 or item 3 of tRect > the width of stack pStack or item 4 of tRect > the height of stack pStack then
         put the short name of control tIndex of stack pStack && tRect & return after tOut
      end if
   end repeat
   return tOut
end outside
