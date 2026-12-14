script "NewAppClientTest"
-- Beyond Remote: the client half New... writes for a script with
-- accounts, used on its server (tools/ci/remote_check.py serves the
-- deployment and runs this with a standalone engine and -ui).
-- REMOTE_CHECK_CLIENT is the client stack's file, REMOTE_CHECK_URL the
-- server's remote.lc, REMOTE_CHECK_KIT a kit (for the client libraries)
-- and REMOTE_CHECK_REPO the checkout (for libURL). The users ada and bob
-- were made by the check before; ada is the admin and has a note.

local sStack

on startup
   local tError
   try
      start using stack ($REMOTE_CHECK_REPO & "/ide-support/revliburl.livecodescript")
      start using stack ($REMOTE_CHECK_KIT & "/client/jsoncodec.livecodescript")
      start using stack ($REMOTE_CHECK_KIT & "/client/beyond-remote-client.livecodescript")
      runChecks
   catch tError
      replace return with " / " in tError
      emit "FAIL new app client run:" && tError
   end try
   emit "DONE"
   quit 0
end startup

on errorDialog pError
   replace return with " / " in pError
   emit "FAIL new app client run:" && pError
   emit "DONE"
   quit 1
end errorDialog

command emit pLine
   write pLine & return to stdout
end emit

command check pName, pOk, pWhy
   replace return with " / " in pWhy
   if pOk is true then
      emit "PASS" && pName
   else
      emit "FAIL" && pName & ":" && pWhy
   end if
end check

function clientSays pFunction, pA, pB
   dispatch function pFunction to stack sStack with pA, pB
   return the result
end clientSays

-- Empty when no field of the client's window overlaps a button, else
-- the first that does (a field over a button takes its clicks).
function nothingCovers
   local tField, tButton
   repeat with tField = 1 to the number of fields of stack sStack
      repeat with tButton = 1 to the number of buttons of stack sStack
         if intersect(field tField of stack sStack, button tButton of stack sStack) then
            return the short name of field tField of stack sStack && "over" && the short name of button tButton of stack sStack
         end if
      end repeat
   end repeat
   return true
end nothingCovers

command runChecks
   local tWhy, tNotes
   check "new app client: the stack file compiles", there is a stack $REMOTE_CHECK_CLIENT, the result
   put the short name of stack $REMOTE_CHECK_CLIENT into sStack
   go stack sStack
   check "new app client: its window built on opening", there is a field "notes" of stack sStack \
         and there is a button "signIn" of stack sStack and the title of stack sStack is "MyNotes", the title of stack sStack
   check "new app client: no field lies over a button", nothingCovers(), nothingCovers()
   check "new app client: no address yet, nothing in its field", line 1 of field "server" of stack sStack is empty, field "server" of stack sStack
   put $REMOTE_CHECK_URL into field "server" of stack sStack
   send "mouseUp" to button "connect" of stack sStack
   check "new app client: Use it uses the address and keeps it beside the stack", \
         field "status" of stack sStack contains $REMOTE_CHECK_URL \
         and url ("file:" & char 1 to -16 of $REMOTE_CHECK_CLIENT & ".server.txt") is $REMOTE_CHECK_URL, \
         field "status" of stack sStack
   delete stack sStack
   go stack $REMOTE_CHECK_CLIENT
   check "new app client: opened again, the address is back and used", \
         field "server" of stack sStack is $REMOTE_CHECK_URL and field "status" of stack sStack begins with "Using", \
         field "server" of stack sStack
   check "new app client: nothing before a sign-in", clientSays("noteList") is empty \
         and clientSays("saveNoteText", "x") is not empty, clientSays("saveNoteText", "x")
   put clientSays("signInAs", "ada", "wrong-password-1") into tWhy
   check "new app client: a wrong password says so", tWhy contains "do not match", tWhy
   put clientSays("signInAs", "ada", "ada-password-1") into tWhy
   check "new app client: ada signs in", tWhy is empty, tWhy
   put clientSays("saveNoteText", "from the client") into tWhy
   check "new app client: a note saved", tWhy is empty, tWhy
   put clientSays("noteList") into tNotes
   check "new app client: ada's notes, oldest first", tNotes is ("for ada alone" & return & "from the client"), tNotes
   check "new app client: the admin lists the users", clientSays("userNames") is ("ada" & return & "bob"), clientSays("userNames")
   dispatch "showNotes" to stack sStack
   check "new app client: the window shows the notes", field "notes" of stack sStack is tNotes, field "notes" of stack sStack
   check "new app client: sign-out", clientSays("signOutNow") is empty, "signOutNow"
   check "new app client: signed out, the notes are not there", clientSays("noteList") is empty, "noteList"
   put clientSays("signInAs", "bob", "bob-password-1") into tWhy
   check "new app client: bob signs in, and has no notes", tWhy is empty and clientSays("noteList") is empty, tWhy
   get clientSays("userNames")
   check "new app client: bob is no admin", it is empty and remoteError() is "forbidden", remoteError()
   put clientSays("signUpAs", "ada", "another-password-1") into tWhy
   check "new app client: a name that is taken says so", tWhy contains "taken", tWhy
end runChecks
