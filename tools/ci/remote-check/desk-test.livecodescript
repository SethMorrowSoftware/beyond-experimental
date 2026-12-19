script "QuoteDeskTest"
-- Beyond Remote: the sample stack front end, driven as a user would
-- (tools/ci/remote_check.py runs it with a standalone engine and -ui).
-- REMOTE_CHECK_URL is the server's page, REMOTE_CHECK_REPO the checkout
-- and REMOTE_CHECK_KIT a kit laid out by remote_kit.py make.

on startup
   local tError
   try
      start using stack ($REMOTE_CHECK_REPO & "/ide-support/revliburl.livecodescript")
      runChecks
   catch tError
      replace return with " / " in tError
      emit "FAIL desk run:" && tError
   end try
   emit "DONE"
   quit 0
end startup

on errorDialog pError
   replace return with " / " in pError
   emit "FAIL desk run:" && pError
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
   repeat with tTries = 1 to 600
      wait 50 milliseconds with messages
      put field "status" of stack "QuoteDesk" into tStatus
      if tStatus is not empty and not (tStatus ends with "...") and remotePending() is 0 then exit repeat
   end repeat
end settle

command press pButton
   put empty into field "status" of stack "QuoteDesk"
   send "mouseUp" to button pButton of stack "QuoteDesk"
end press

-- The price ladder, the account and the saved quotes, on a server that has
-- them; on an older one, what the desk says instead (the ladder is of
-- gold, asked for when it connected; the desk is signed
-- in as ada, and its last quote was 10 plain)
command deskSaved pDesk
   local tLadder
   if field "ladder" of stack pDesk begins with "This server has no price ladder" then
      check "desk (older server) the ladder says it is missing, politely", field "ladder" of stack pDesk contains "The quotes work as before", field "ladder" of stack pDesk
      check "desk (older server) nothing can be saved", field "savedNote" of stack pDesk contains "keeps no saved quotes" \
            and not the enabled of button "save" of stack pDesk, field "savedNote" of stack pDesk
      exit deskSaved
   end if
   put field "ladder" of stack pDesk into tLadder
   set the itemDelimiter to tab
   check "desk the price ladder of the finish chosen", the number of lines of tLadder is 7 and item 1 of line 1 of tLadder is 1 \
         and item 1 of line 7 of tLadder is 5000 and item 2 of line 4 of tLadder is 2374.24 and field "ladderHead" of stack pDesk contains "gold", tLadder
   check "desk the account", field "who" of stack pDesk contains "% off every quote" and the enabled of button "save" of stack pDesk, \
         field "who" of stack pDesk && "/" && field "savedNote" of stack pDesk
   press "save"
   settle
   check "desk a quote is saved on the server", field "status" of stack pDesk is "Saved." and line 1 of field "saved" of stack pDesk begins with "10 plain" \
         and item 2 of line 1 of field "saved" of stack pDesk is 51.81 and the enabled of button "forget" of stack pDesk, \
         field "status" of stack pDesk && "/" && field "saved" of stack pDesk
   set the hilitedLine of field "saved" of stack pDesk to 0
   press "forget"
   check "desk forgetting asks which", field "status" of stack pDesk is "Choose a saved quote to forget." \
         and the textColor of field "status" of stack pDesk is "179,38,30", field "status" of stack pDesk
   set the hilitedLine of field "saved" of stack pDesk to 1
   press "forget"
   settle
   check "desk a saved quote is forgotten", field "status" of stack pDesk is "Forgotten." and field "saved" of stack pDesk is empty \
         and the textColor of field "status" of stack pDesk is "10,110,100", field "status" of stack pDesk && "/" && field "saved" of stack pDesk
end deskSaved

command runChecks
   local tDesk, tFile, tControls
   put $REMOTE_CHECK_KIT & "/client/quote-desk.livecodescript" into tFile
   check "desk the stack file compiles", there is a stack tFile, the result
   put "QuoteDesk" into tDesk
   -- the script is the whole file: no control is saved with it
   check "desk nothing but script before it opens", the number of controls of stack tDesk is 0, \
         the number of controls of stack tDesk

   put "http://127.0.0.1:9/remote.lc" into tControls
   -- opened as a user opens it (before 2026-12-11 the stack waited for a
   -- message that never names it, and opened empty)
   go stack tDesk
   put the number of controls of stack tDesk into tControls
   check "desk builds its window when it is opened", tControls >= 17 and there is a button "ask" of stack tDesk \
         and the label of button "finish" of stack tDesk is "gold", tControls
   send "qdBuild" to stack tDesk
   check "desk builds it once", the number of controls of stack tDesk is tControls, the number of controls of stack tDesk

   put $REMOTE_CHECK_URL into field "server" of stack tDesk
   put empty into field "status" of stack tDesk
   send "qdStart" to stack tDesk
   check "desk does not wait for the server to open", field "status" of stack tDesk is empty, field "status" of stack tDesk
   settle
   check "desk connects", field "status" of stack tDesk is "Connected." \
         and field "who" of stack tDesk is "Nobody is signed in.", field "status" of stack tDesk
   check "desk libraries are those of the kit", "com.livecode.library.remoteclient" is among the lines of the stacksInUse, the stacksInUse
   -- another stack in the same engine (the Beyond Remote Player, say)
   -- names another server: the desk's calls keep to its own connection
   remoteConnect "http://127.0.0.1:9/remote.lc"
   check "desk keeps a connection of its own", "QuoteDesk" is among the lines of remoteConnections(), remoteConnections()

   press "ask"
   check "desk asking does not wait", field "status" of stack tDesk is "Asking...", field "status" of stack tDesk
   settle
   check "desk quote", field "total" of stack tDesk is 2374.24 \
         and field "status" of stack tDesk is "250 gold at 9.5 each.", \
         field "total" of stack tDesk && field "status" of stack tDesk

   put "0" into field "quantity" of stack tDesk
   press "ask"
   settle
   check "desk the server's refusal is shown", field "total" of stack tDesk is empty \
         and field "status" of stack tDesk contains "whole number", field "status" of stack tDesk

   -- two questions at once: the answer shown is the newer question's
   put "250" into field "quantity" of stack tDesk
   press "ask"
   put "10" into field "quantity" of stack tDesk
   set the label of button "finish" of stack tDesk to "plain"
   send "mouseUp" to button "ask" of stack tDesk
   settle
   check "desk an older answer does not replace a newer one", field "status" of stack tDesk begins with "10 plain at", \
         field "status" of stack tDesk

   -- the password field shows a dot for each character typed, and what
   -- was typed is what is sent (2026-12-11 hand test: it showed the
   -- password as typed)
   check "desk the password's label does not touch its field", \
         the right of field "passwordLabel" of stack tDesk < the left of field "password" of stack tDesk, \
         the rect of field "passwordLabel" of stack tDesk && "/" && the rect of field "password" of stack tDesk
   local tChar, tDots
   put empty into field "password" of stack tDesk
   repeat for each char tChar in "lovelace-1843x"
      send "keyDown" && tChar to field "password" of stack tDesk
   end repeat
   send "backspaceKey" to field "password" of stack tDesk
   repeat 13 times
      put numToCodepoint(8226) after tDots
   end repeat
   dispatch function "qdPassword" to stack tDesk
   check "desk a typed password shows as dots and is kept as typed", \
         field "password" of stack tDesk is tDots and the result is "lovelace-1843", \
         the number of chars of field "password" of stack tDesk && "/" && the result
   put empty into field "password" of stack tDesk

   put "wrong" into field "password" of stack tDesk
   press "signIn"
   settle
   check "desk wrong password", field "status" of stack tDesk is "That name and password do not match." \
         and the cUser of stack tDesk is empty and field "password" of stack tDesk is empty, field "status" of stack tDesk

   put "lovelace-1843" into field "password" of stack tDesk
   press "signIn"
   settle
   check "desk sign in", field "status" of stack tDesk is "Signed in as ada." and the cUser of stack tDesk is "ada" \
         and the enabled of button "signOut" of stack tDesk and not the enabled of button "signIn" of stack tDesk, \
         field "status" of stack tDesk

   press "ask"
   settle
   check "desk loyalty price for the signed-in", field "total" of stack tDesk is 51.81, field "total" of stack tDesk
   deskSaved tDesk

   press "signOut"
   settle
   check "desk sign out", field "status" of stack tDesk is "Signed out." and the cUser of stack tDesk is empty, \
         field "status" of stack tDesk
   press "ask"
   settle
   check "desk ordinary price again", field "total" of stack tDesk is 57.57, field "total" of stack tDesk
   put empty into field "total" of stack tDesk
   send "returnInField" to field "quantity" of stack tDesk
   settle
   check "desk Return in the quantity asks for the quote", field "total" of stack tDesk is 57.57, field "total" of stack tDesk

   put "http://127.0.0.1:9/remote.lc" into field "server" of stack tDesk
   press "connect"
   settle
   check "desk no server is said, not thrown", field "status" of stack tDesk begins with "The server could not be reached" \
         and field "status" of stack tDesk contains "choose Connect", field "status" of stack tDesk
   put empty into field "status" of stack tDesk
   send "returnInField" to field "server" of stack tDesk
   settle
   check "desk Return in the address connects", field "status" of stack tDesk begins with "The server could not be reached", \
         field "status" of stack tDesk

   check "desk the look the samples share", the backgroundColor of stack tDesk is "251,247,241" \
         and the backgroundColor of button "ask" of stack tDesk is "255,122,0" and the backgroundColor of button "signOut" of stack tDesk is empty, \
         the backgroundColor of button "ask" of stack tDesk
   check "desk says what it knows, and it is call names", field "knows" of stack tDesk contains "quoteFor, loyaltyQuote, priceLadder", field "knows" of stack tDesk
   check "desk the round trip is shown", field "trip" of stack tDesk begins with "Round trip" and field "trip" of stack tDesk ends with "ms", field "trip" of stack tDesk

   -- nothing of the application's rules is in what the user is given
   check "desk holds none of the server's script", not (the script of stack tDesk contains "kMargin") \
         and not (the script of stack tDesk contains "qaPrice"), "found"
end runChecks
