script "com.livecode.library.rpwebdriver"
-- Beyond Remote: the driver of the screen player in a web standalone
-- (tools/ci/remote_web_check.py). The standalone's stack is the player's
-- own script, as it is; this is a script library of the standalone, loaded
-- as the Standalone Builder loads the ones a standalone includes, which
-- uses the player as a user would and reports each case on a line:
--
--    PROBE <case> ok <what it saw>
--    PROBE <case> FAIL <what it saw>
-- and the last line is "PROBE done <failures>".

local sFailures, sPlayer

on extensionInitialize
   if the target is not me then pass extensionInitialize
   insert the script of me into back
   send "rpwBegin" to me in 600 milliseconds
end extensionInitialize

private command say pName, pOk, pDetail
   local tLine
   if pOk is true then
      put "PROBE" && pName && "ok" && pDetail into tLine
   else
      put "PROBE" && pName && "FAIL" && pDetail into tLine
      add 1 to sFailures
   end if
   replace return with "\n" in tLine
   write tLine & return to stdout
end say

on rpwBegin
   local tError
   put 0 into sFailures
   try
      rpwRun
   catch tError
      say "run", false, tError
   end try
   write "PROBE done" && sFailures & return to stdout
end rpwBegin

private function drawn
   dispatch function "rpControls" to stack sPlayer
   if it is not "handled" then return "(the stack is not the player)"
   return the result
end drawn

private function shown pName
   dispatch function "rpValue" to stack sPlayer with pName
   return the result
end shown

private function said
   return field "rp_status" of stack sPlayer
end said

private command settle
   local tTries
   repeat with tTries = 1 to 600
      wait 50 milliseconds with messages
      dispatch function "rpWaiting" to stack sPlayer
      if the result is false and remotePending() is 0 then exit repeat
   end repeat
end settle

private command press pButton
   send "mouseUp" to button pButton of stack sPlayer
   settle
end press

private command demand pCase
   local tValues
   if pCase is not empty then
      put pCase into tValues["which"]
      dispatch "rpAsk" to stack sPlayer with "hostile", tValues
   else
      dispatch "rpAsk" to stack sPlayer with "plain"
   end if
   settle
end demand

private function scripted
   local tIndex, tFound
   repeat with tIndex = 1 to the number of controls of stack sPlayer
      if the script of control tIndex of stack sPlayer is not empty or the behavior of control tIndex of stack sPlayer is not empty then
         put the name of control tIndex of stack sPlayer & return after tFound
      end if
   end repeat
   return tFound
end scripted

command rpwRun
   local tOrigin, tCase, tBefore
   put the short name of the topStack into sPlayer
   do "window.location.origin" as "JavaScript"
   put the result into tOrigin
   say "where", tOrigin begins with "http" and the platform is "HTML5", tOrigin && the platform && sPlayer

   -- the standalone opened its stack itself: the player drew its own
   -- first screen and found its libraries among the ones included
   say "opens", drawn() is ("top" & return & "server" & return & "start" & return & "open"), drawn()
   say "libraries", not (said() contains "needs"), said()

   dispatch "rpSetValue" to stack sPlayer with "server", tOrigin & "/screens.lc"
   press "open"
   say "first-screen", drawn() is ("top" & return & "quantity" & return & "finish" & return & "loyal" & return & "total" & return & "quote" & return & "details" & return & "shop") \
         and the title of stack sPlayer is "Order", drawn() && "/" && said()
   dispatch "rpSetValue" to stack sPlayer with "finish", "gold"
   press "quote"
   say "quote", shown("total") is "Total: 616.78" and said() is "Quoted for 250 pieces.", shown("total") && "/" && said()
   dispatch "rpSetValue" to stack sPlayer with "quantity", "none"
   press "quote"
   say "bad-value", said() contains "whole number", said()
   dispatch "rpSetValue" to stack sPlayer with "quantity", "1000"
   press "details"
   say "next-screen", drawn() is ("top" & return & "lines" & return & "note" & return & "back") \
         and line 3 of the text of field "lines" of stack sPlayer is "Total: 2067.90", drawn() && "/" && the text of field "lines" of stack sPlayer
   press "back"
   say "back", drawn() contains "quantity", drawn() && "/" && said()

   -- the hostile server, on the same site
   remoteConnect tOrigin & "/hostile.lc", "cookie", "BeyondRemotePlayer"
   demand empty
   say "hostile-plain", drawn() is ("one" & return & "go"), drawn() && "/" && said()
   put the number of controls of stack sPlayer into tBefore
   repeat for each item tCase in "script-key,behavior-key,html-key,kind,name-quote,name-own,call-words,many,set-stranger,not-a-screen,image-not-picture,table-tab,errors-on-label"
      demand tCase
      say "refused-" & tCase, said() begins with "The server sent a screen this player will not show:" \
            and drawn() is ("one" & return & "go") and the number of controls of stack sPlayer is tBefore, said() && "/" && drawn()
   end repeat
   demand "markup"
   say "markup", shown("one") is ("<a href=" & quote & "http://example.org/" & quote & ">click</a> <b>bold</b> &amp; <script>x</script>") \
         and the label of button "go" of stack sPlayer is "&Go/Q|quit", shown("one") && "/" && said()
   press "go"
   say "press-sends-values", shown("one") is ("pick=-;typed=<p>go stack " & quote & "x" & quote & "</p>;"), shown("one") && "/" && said()
   -- the newer kinds, in a browser: a radio control, a table, an image
   demand "kinds"
   say "kinds", drawn() is ("one" & return & "two" & return & "typed" & return & "finish" & return & "prices" & return & "pic" & return & "go") \
         and shown("finish") is "gold" and shown("prices") is 2 and the width of image "pic" of stack sPlayer is 4 \
         and field "rp_h_typed" of stack sPlayer is "From 1 to 10000.", drawn() && "/" && said()
   send "mouseUp" to button "rp_o_finish_1" of stack sPlayer
   dispatch "rpSetValue" to stack sPlayer with "typed", "0"
   press "go"
   say "kinds-press", shown("one") is "finish=plain;prices=2;typed=0;", shown("one") && "/" && said()
   demand "kinds"
   dispatch "rpSetValue" to stack sPlayer with "typed", "0"
   demand "errors"
   say "errors", field "rp_e_typed" of stack sPlayer is "Enter a number from 1 to 10000." and shown("typed") is "0" \
         and there is no field "rp_e_prices" of stack sPlayer, said()
   say "no-scripts", scripted() is empty, scripted()
end rpwRun
