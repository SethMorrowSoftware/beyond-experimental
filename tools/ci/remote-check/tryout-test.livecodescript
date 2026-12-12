script "TryOutTest"
-- Beyond Remote: the Try Out window (tools/remote/ide/remote-tryout
-- .livecodescript), used as a user would (tools/ci/remote_check.py runs
-- it with a standalone engine and -ui). REMOTE_CHECK_TRYOUT is a
-- deployment of the quote sample, REMOTE_CHECK_ENGINE the server engine,
-- REMOTE_CHECK_PYTHON the Python that runs the check, REMOTE_CHECK_KIT a
-- kit and REMOTE_CHECK_REPO the checkout.

constant kStack = "BeyondRemoteTryOut"

on startup
   local tError
   try
      start using stack ($REMOTE_CHECK_REPO & "/ide-support/revliburl.livecodescript")
      runChecks
   catch tError
      replace return with " / " in tError
      emit "FAIL tryout run:" && tError
   end try
   try
      dispatch "brtStop" to stack kStack
   catch tError
   end try
   emit "DONE"
   quit 0
end startup

on errorDialog pError
   replace return with " / " in pError
   emit "FAIL tryout run:" && pError
   try
      dispatch "brtStop" to stack kStack
   catch tError
   end try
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

-- the answer to the last call, once it came
function answered
   local tTries, tAnswer
   repeat with tTries = 1 to 600
      wait 50 milliseconds with messages
      dispatch function "brtAnswer" to stack kStack
      put the result into tAnswer
      if tAnswer is not empty and not (tAnswer begins with "Calling") then return tAnswer
   end repeat
   return "(no answer)"
end answered

command callIt pHandler, pParams
   put pHandler into field "handler" of stack kStack
   put pParams into field "params" of stack kStack
   send "mouseUp" to button "call" of stack kStack
end callIt

command runChecks
   local tFile, tUrl, tAnswer, tProcesses, tLog
   start using stack ($REMOTE_CHECK_KIT & "/client/jsoncodec.livecodescript")
   start using stack ($REMOTE_CHECK_KIT & "/client/beyond-remote-client.livecodescript")
   put $REMOTE_CHECK_REPO & "/tools/remote/ide/remote-tryout.livecodescript" into tFile
   check "tryout the stack file compiles", there is a stack tFile, the result
   go stack tFile
   check "tryout window: built on opening", there is a button "start" of stack kStack and there is a field "log" of stack kStack \
         and field "where" of stack kStack is "Not running." and not the enabled of button "call" of stack kStack, \
         the number of controls of stack kStack
   check "tryout window: the kit of a checkout is the folder with remote_kit.py", \
         (field "kit" of stack kStack & "/remote_kit.py") is ($REMOTE_CHECK_REPO & "/tools/remote/remote_kit.py"), field "kit" of stack kStack
   check "tryout window: the hint about parameters is shown whole", \
         field "hint" of stack kStack contains "JSON list" and not the dontWrap of field "hint" of stack kStack \
         and the formattedHeight of field "hint" of stack kStack <= the height of field "hint" of stack kStack + 2, \
         the formattedHeight of field "hint" of stack kStack && the height of field "hint" of stack kStack
   dispatch function "brtOwnKit" to stack kStack with "/x/kit/ide/remote-tryout.livecodescript"
   check "tryout window: no kit where there is no remote_kit.py", the result is empty, the result

   -- refusals, before anything runs
   put the openProcesses into tProcesses
   dispatch "brtSetUp" to stack kStack with $REMOTE_CHECK_WORK & "/nothing-here", empty
   send "mouseUp" to button "start" of stack kStack
   check "tryout refused: a folder that is no deployment", field "status" of stack kStack contains "no deployment" \
         and the openProcesses is tProcesses, field "status" of stack kStack
   dispatch "brtSetUp" to stack kStack with $REMOTE_CHECK_TRYOUT, empty
   put empty into field "engine" of stack kStack
   send "mouseUp" to button "start" of stack kStack
   check "tryout refused: no server engine", field "status" of stack kStack contains "server engine" \
         and the openProcesses is tProcesses, field "status" of stack kStack
   callIt "quoteFor", "250, gold"
   check "tryout refused: a call before the server runs", field "status" of stack kStack contains "Start the try-out server first", \
         field "status" of stack kStack

   -- the try-out server
   put $REMOTE_CHECK_ENGINE into field "engine" of stack kStack
   dispatch "brtSetPython" to stack kStack with quote & $REMOTE_CHECK_PYTHON & quote
   send "mouseUp" to button "start" of stack kStack
   dispatch function "brtUrl" to stack kStack
   put the result into tUrl
   check "tryout: Start runs the server on this computer", tUrl begins with "http://127.0.0.1:" and tUrl ends with "/remote.lc" \
         and field "where" of stack kStack begins with "Running at http://127.0.0.1:" and the label of button "start" of stack kStack is "Stop", \
         tUrl && "/" && field "status" of stack kStack && "/" && field "log" of stack kStack
   check "tryout: Open in browser is on only for a site with a page", \
         the enabled of button "browse" of stack kStack is (there is a file ($REMOTE_CHECK_TRYOUT & "/site/index.html")), \
         the enabled of button "browse" of stack kStack

   callIt "quoteFor", "250, gold"
   put answered() into tAnswer
   check "tryout: a call is answered", tAnswer contains (quote & "total" & quote & ":2374.24"), tAnswer
   callIt "quoteFor", "[10, " & quote & "plain" & quote & "]"
   put answered() into tAnswer
   check "tryout: parameters as a JSON list", tAnswer contains (quote & "total" & quote & ":"), tAnswer
   callIt "qaSecretFormula", empty
   put answered() into tAnswer
   check "tryout: a handler that is not exposed is refused", tAnswer begins with "Refused: no_such_call", tAnswer
   callIt "loyaltyQuote", "10, plain"
   put answered() into tAnswer
   check "tryout: a handler for signed-in users asks for a sign-in", tAnswer begins with "Refused: sign_in", tAnswer
   callIt "quoteFor; delete", "1"
   check "tryout refused: a name that is no handler's", field "status" of stack kStack contains "name of a handler", field "status" of stack kStack
   callIt "quoteFor", "1,2,3,4,5,6,7,8,9"
   check "tryout refused: more than 8 parameters", field "status" of stack kStack contains "at most 8", field "status" of stack kStack

   -- Stop
   send "mouseUp" to button "start" of stack kStack
   dispatch function "brtUrl" to stack kStack
   check "tryout: Stop ends the server", the result is empty and field "where" of stack kStack is "Not running." \
         and the label of button "start" of stack kStack is "Start" and the openProcesses is tProcesses, the openProcesses
   put url tUrl into tAnswer
   check "tryout: nothing answers at its address after", tAnswer is empty, tAnswer
   check "tryout: the window shows the server's own words", field "log" of stack kStack contains "http://127.0.0.1:", \
         field "log" of stack kStack

   -- closing the window ends a server it started
   send "mouseUp" to button "start" of stack kStack
   check "tryout: started again", field "where" of stack kStack begins with "Running", field "status" of stack kStack
   close stack kStack
   check "tryout: closing the window ends its server", the openProcesses is tProcesses, the openProcesses
end runChecks
