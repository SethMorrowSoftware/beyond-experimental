script "RemoteDeployTest"
-- Beyond Remote: the Deploy to Server stack, its handlers and then its
-- window used as a user would (tools/ci/remote_check.py runs it with a
-- standalone engine and -ui). REMOTE_CHECK_REPO is the checkout,
-- REMOTE_CHECK_KIT a kit laid out by remote_kit.py make and
-- REMOTE_CHECK_WORK a folder to write in. What it deploys is then
-- checked and served by remote_check.py.

local sWork, sKit, sApp

on startup
   local tError
   try
      runChecks
   catch tError
      replace return with " / " in tError
      emit "FAIL deploy run:" && tError
   end try
   emit "DONE"
   quit 0
end startup

on errorDialog pError
   replace return with " / " in pError
   emit "FAIL deploy run:" && pError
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

function refusal pApp, pKit, pOut, pPublic, pSignedIn, pLimit
   brdDeploy pApp, pKit, pOut, pPublic, pSignedIn, pLimit
   return the result
end refusal

function allUnder pFolder
   local tOut, tName
   repeat for each line tName in files(pFolder)
      put pFolder & "/" & tName & return after tOut
   end repeat
   repeat for each line tName in folders(pFolder)
      if tName is "." or tName is ".." then next repeat
      put allUnder(pFolder & "/" & tName) & return after tOut
   end repeat
   return word 1 to -1 of tOut
end allUnder

command wholeRowsCheck
   local tOne, tRow, tInner, tTop, tLines, tWas, tMacPoint
   put the defaultStack into tWas
   set the defaultStack to "BeyondRemoteDeploy"
   repeat with tLines = 1 to 30
      put "handler" & tLines & tab & "not callable" & return after tTop
   end repeat
   put "Xy" into field "handlers"
   put the formattedHeight of field "handlers" into tOne
   put "Xy" & return & "Xy" into field "handlers"
   put the formattedHeight of field "handlers" - tOne into tRow
   put the height of field "handlers" - 2 * the borderWidth of field "handlers" into tInner
   put tTop into field "handlers"
   set the vScroll of field "handlers" to 100000
   -- How far the list scrolls is its text's height less its own, to the
   -- point, so with rows of one whole height it ends on a row. In the
   -- Mac's own look a field with the default border scrolls one point
   -- further on every engine since LiveCode (MCField::vscroll,
   -- engine/src/field.cpp: "drect.y++; drect.height--"), which is said
   -- here and not left out: the list ends that one point past the row.
   put 0 into tMacPoint
   if the platform is "MacOS" and the lookAndFeel is "Appearance Manager" \
         and the borderWidth of field "handlers" is 2 then put 1 into tMacPoint
   check "deploy window: the list of handlers is whole rows tall, and ends whole when scrolled", \
         the fixedLineHeight of field "handlers" and tRow is the textHeight of field "handlers" \
         and the formattedHeight of field "handlers" is 31 * tRow + (tOne - tRow) \
         and tRow > 0 and (tInner - (tOne - tRow) div 2) mod tRow is 0 \
         and the vScroll of field "handlers" is the formattedHeight of field "handlers" - the height of field "handlers" + tMacPoint \
         and (the vScroll of field "handlers" - tMacPoint + 2 * the borderWidth of field "handlers" - (tOne - tRow) div 2) mod tRow is 0 \
         and the height of field "handlers" <= 180 and the height of field "handlers" > 180 - tRow, \
         "row" && tRow && "one line" && tOne && "inside" && tInner && "scrolled" && the vScroll of field "handlers" \
         && "mac point" && tMacPoint && the lookAndFeel \
         && "of" && the formattedHeight of field "handlers" && "high, field" && the height of field "handlers" \
         && "border" && the borderWidth of field "handlers" && "margins" && the margins of field "handlers" \
         && "scrollbar" && the scrollbarWidth of field "handlers" && the hScrollbar of field "handlers" \
         && the vScrollbar of field "handlers" && "textHeight" && the effective textHeight of field "handlers" \
         && "fixed" && the fixedLineHeight of field "handlers" && "focus" && the showFocusBorder of field "handlers" \
         && "3D" && the threeD of field "handlers" && "style" && the style of field "handlers"
   set the vScroll of field "handlers" to 0
   put empty into field "handlers"
   set the defaultStack to tWas
end wholeRowsCheck

command runChecks
   local tFile, tHandlers, tWhy, tScript, tPage, tOut, tMarked, tNames, tLine

   put $REMOTE_CHECK_WORK into sWork
   put $REMOTE_CHECK_KIT into sKit
   put sKit & "/private/quote-app.livecodescript" into sApp
   put $REMOTE_CHECK_REPO & "/tools/remote/ide/remote-deploy.livecodescript" into tFile
   check "deploy the stack file compiles", there is a stack tFile, the result
   start using stack "BeyondRemoteDeploy"

   -- the handlers of a script, read as text
   put "script" && quote & "App" & quote & return & \
         "-- function notMe" & return & \
         "/* function norMe" & return & "command inBlock" & return & "*/" & return & \
         "function quote pA, pB" & return & "end quote" & return & \
         "command doIt" & return & "end doIt" & return & \
         "on message pX" & return & "end message" & return & \
         "private function hidden" & return & "end hidden" & return & \
         "private command hiddenToo" & return & "end hiddenToo" & return & \
         "   function indented(pA)" & return & "end indented" & return & \
         "getProp thing" & return & "end thing" & return & \
         "function quote" & return & "end quote" & return & \
         "put" && quote & "function inText" & quote && "into x" into tScript
   put brdHandlers(tScript) into tHandlers
   check "deploy handlers: functions, commands and messages, in order, once each", \
         tHandlers is ("function" & tab & "quote" & return & "command" & tab & "doIt" & return & "command" & tab & "message" & return & "function" & tab & "indented"), tHandlers
   replace return with numToChar(13) & numToChar(10) in tScript
   check "deploy handlers: the same with Windows line ends", the number of lines of brdHandlers(tScript) is 4, brdHandlers(tScript)
   put brdHandlers(url ("binfile:" & sApp)) into tHandlers
   set the itemDelimiter to tab
   repeat for each line tLine in tHandlers
      put item 2 of tLine & comma after tNames
   end repeat
   set the itemDelimiter to comma
   check "deploy handlers: the sample's, and none of its private ones", \
         "quoteFor" is among the items of tNames and "signIn" is among the items of tNames \
         and "qaSecretFormula" is among the items of tNames and "qaPrice" is not among the items of tNames \
         and "qaRound" is not among the items of tNames, tNames

   -- the page
   put brdPage("my-app.livecodescript", "a" & return & "b", "c", "a") into tPage
   check "deploy page: the application, the handlers, the limit and remoteServe last", \
         tPage contains ("remoteApp" && quote & "../private/my-app.livecodescript" & quote & return) \
         and tPage contains ("remoteExpose" && quote & "a,b" & quote & return) \
         and tPage contains ("remoteExpose" && quote & "c" & quote & comma && quote & "signedIn" & quote & return) \
         and tPage contains ("remoteLimit" && quote & "a" & quote & ", 5, 300" & return) \
         and tPage ends with ("remoteServe" & return & "?>" & return) and line 1 of tPage is "<?lc", tPage
   put brdPage("x.livecodescript", "a", empty, empty) into tPage
   check "deploy page: nothing signed in and no limit, when none was chosen", \
         not (tPage contains "signedIn") and not (tPage contains "remoteLimit"), tPage

   -- what is refused, each leaving nothing behind
   put sWork & "/out-refused" into tOut
   put refusal(sWork & "/none.livecodescript", sKit, tOut, "quoteFor") into tWhy
   check "deploy refused: no application script", tWhy contains "no application script" and there is no folder tOut, tWhy
   put "REVO7000" & numToChar(0) & "binary" into url ("binfile:" & sWork & "/binary.livecode")
   put refusal(sWork & "/binary.livecode", sKit, tOut, "quoteFor") into tWhy
   check "deploy refused: a stack that is not script-only", tWhy contains "script-only" and there is no folder tOut, tWhy
   put refusal(sApp, sKit, tOut, empty, empty) into tWhy
   check "deploy refused: no handler chosen", tWhy contains "No handler" and there is no folder tOut, tWhy
   put refusal(sApp, sKit, tOut, "quoteFor,qaPrice") into tWhy
   check "deploy refused: a private handler", tWhy contains "qaPrice" and tWhy contains "private" and there is no folder tOut, tWhy
   put refusal(sApp, sKit, tOut, "quoteFor,noSuchHandler") into tWhy
   check "deploy refused: a name the script does not have", tWhy contains "noSuchHandler" and there is no folder tOut, tWhy
   put refusal(sApp, sKit, tOut, "quoteFor", "quoteFor") into tWhy
   check "deploy refused: a handler chosen twice", tWhy contains "twice" and there is no folder tOut, tWhy
   put refusal(sApp, sKit, tOut, "quoteFor", "loyaltyQuote", "loyaltyQuote") into tWhy
   check "deploy refused: a sign-in limit on a handler that is not public", tWhy contains "limit" and there is no folder tOut, tWhy
   -- a handler for signed-in users only, in a script that signs nobody in
   -- (2026-12-11 hand test: the window let it be chosen, and nobody could
   -- ever call it)
   put "script" && quote & "Tally" & quote & return & "function tallyDouble pN" & return & "return pN * 2" & return & "end tallyDouble" & return \
         & "function tallySquare pN" & return & "-- remoteSignIn is in a comment here" & return \
         & "put " & quote & "remoteSignIn" & quote & " into tNot" & return & "return pN * pN" & return & "end tallySquare" \
         into url ("binfile:" & sWork & "/tally.livecodescript")
   check "deploy signed-in only with no remoteSignIn in the script: the window says so", \
         brdSignInWarning(sWork & "/tally.livecodescript", "tallySquare") contains "tallySquare is for signed-in users only" \
         and brdSignInWarning(sWork & "/tally.livecodescript", "tallySquare") contains "never calls remoteSignIn" \
         and brdSignInWarning(sWork & "/tally.livecodescript", empty) is empty and brdSignInWarning(sApp, "loyaltyQuote") is empty, \
         brdSignInWarning(sWork & "/tally.livecodescript", "tallySquare")
   check "deploy sign-in found: a call, not a comment or a text", \
         brdSignsIn("   remoteSignIn " & quote & "ada" & quote) and brdSignsIn("if tOk then remoteSignIn tName -- signed in") \
         and not brdSignsIn("-- remoteSignIn" & return & "put " & quote & "remoteSignIn" & quote & " into x") \
         and not brdSignsIn("put 1 into x -- then remoteSignIn"), "brdSignsIn"
   put "script" && quote & "Lib" & quote & return & "function remoteSignIn pUser" & return & "end remoteSignIn" \
         into url ("binfile:" & sWork & "/lib-names.livecodescript")
   put refusal(sWork & "/lib-names.livecodescript", sKit, tOut, "remoteSignIn") into tWhy
   check "deploy refused: a handler with a library's name", tWhy contains "libraries use" and there is no folder tOut, tWhy
   put refusal(sApp, sWork, tOut, "quoteFor") into tWhy
   check "deploy refused: a kit folder that is none", tWhy contains "kit folder has no" and there is no folder tOut, tWhy
   create folder (sWork & "/full")
   put "mine" into url ("file:" & sWork & "/full/keep.txt")
   put refusal(sApp, sKit, sWork & "/full", "quoteFor") into tWhy
   check "deploy refused: a folder that holds something, which is left as it was", \
         tWhy contains "must be empty" and url ("file:" & sWork & "/full/keep.txt") is "mine" \
         and the number of lines of files(sWork & "/full") is 1, tWhy && files(sWork & "/full")
   put refusal(sApp, sKit, sKit & "/inside", "quoteFor") into tWhy
   check "deploy refused: a folder inside the kit, and nothing is left there", \
         tWhy contains "kit's folder" and there is no folder (sKit & "/inside") and there is a file sApp, tWhy
   put "script" && quote & "Odd" & quote & return & "function f" & return & "end f" into url ("binfile:" & sWork & "/odd name.livecodescript")
   put refusal(sWork & "/odd name.livecodescript", sKit, tOut, "f") into tWhy
   check "deploy refused: a file name a page could not name safely", tWhy contains "file name" and there is no folder tOut, tWhy

   -- an application of its own, not marked: the copy is
   put "script" && quote & "TimesApp" & quote & return & \
         "constant kSecretFactor = 7" & return & \
         "function times pA" & return & "   return hiddenTimes(pA)" & return & "end times" & return & \
         "private function hiddenTimes pA" & return & "   return pA * kSecretFactor" & return & "end hiddenTimes" & return & \
         "function whoAmI" & return & "   return remoteUser()" & return & "end whoAmI" & return \
         into url ("binfile:" & sWork & "/times-app.livecodescript")
   put sWork & "/out-times" into tOut
   put refusal(sWork & "/times-app.livecodescript", sKit, tOut, "times", "whoAmI") into tWhy
   check "deploy: an application of its own is written", tWhy is empty, tWhy
   put url ("binfile:" & tOut & "/private/times-app.livecodescript") into tMarked
   check "deploy: its copy is marked to stay on the server, after its first line", \
         line 2 of tMarked is brdMark() and line 1 of tMarked is ("script" && quote & "TimesApp" & quote) \
         and tMarked contains "kSecretFactor", line 1 to 3 of tMarked
   check "deploy: the script it was made from is not changed", \
         not (url ("binfile:" & sWork & "/times-app.livecodescript") contains brdMark()), "marked"
   check "deploy: the site, the libraries, the settings and an empty state folder", \
         there is a file (tOut & "/site/remote.lc") and there is a file (tOut & "/site/.htaccess") \
         and there is a file (tOut & "/site/beyond-remote.js") \
         and there is a file (tOut & "/private/beyond-remote-server.livecodescript") \
         and there is a file (tOut & "/private/jsoncodec.livecodescript") \
         and there is a file (tOut & "/webserver/apache-site.conf") and there is a file (tOut & "/webserver/nginx-site.conf") \
         and there is a folder (tOut & "/private/state") and files(tOut & "/private/state") is empty, allUnder(tOut)
   check "deploy: nothing of the kit's sample comes along", \
         there is no file (tOut & "/private/quote-app.livecodescript") and there is no file (tOut & "/site/index.html"), allUnder(tOut)
   check "deploy: nothing in the site folder holds the script", \
         not (url ("binfile:" & tOut & "/site/remote.lc") contains "kSecretFactor") \
         and not (url ("binfile:" & tOut & "/site/remote.lc") contains "hiddenTimes"), "held"

   -- the sample through the window, as a user would
   go stack "BeyondRemoteDeploy"
   check "deploy window: built on opening", there is a field "handlers" of stack "BeyondRemoteDeploy" \
         and there is a button "deploy" of stack "BeyondRemoteDeploy", the number of controls of stack "BeyondRemoteDeploy"
   -- the list of handlers is a whole number of rows tall, at the top and
   -- scrolled to the bottom, so no row is cut in half
   wholeRowsCheck
   -- opened from the checkout it sits in no kit; from a kit, it finds it
   check "deploy window: no kit named when its file is in none", field "kit" of stack "BeyondRemoteDeploy" is empty, field "kit" of stack "BeyondRemoteDeploy"
   dispatch function "brdOwnKit" to stack "BeyondRemoteDeploy" with (sKit & "/ide/remote-deploy.livecodescript")
   check "deploy window: the kit its file sits in is found", the result is sKit, the result
   dispatch function "brdOwnKit" to stack "BeyondRemoteDeploy" with (sKit & "/site/remote-deploy.livecodescript")
   check "deploy window: only from the kit's ide folder", the result is empty, the result
   dispatch function "brdOwnKit" to stack "BeyondRemoteDeploy" with (sWork & "/ide/remote-deploy.livecodescript")
   check "deploy window: a folder that is no kit is not taken for one", the result is empty, the result
   put sApp into field "app" of stack "BeyondRemoteDeploy"
   put sKit into field "kit" of stack "BeyondRemoteDeploy"
   put sWork & "/out-quote" into field "out" of stack "BeyondRemoteDeploy"
   send "mouseUp" to button "read" of stack "BeyondRemoteDeploy"
   check "deploy window: the handlers listed, none callable", \
         the number of lines of field "handlers" of stack "BeyondRemoteDeploy" >= 6 \
         and not (field "handlers" of stack "BeyondRemoteDeploy" contains "anyone") \
         and field "handlers" of stack "BeyondRemoteDeploy" contains ("quoteFor" & tab & "not callable"), field "handlers" of stack "BeyondRemoteDeploy"
   put empty into field "handlers" of stack "BeyondRemoteDeploy"
   send "returnInField" to field "app" of stack "BeyondRemoteDeploy"
   check "deploy window: Return in the script's path reads it", \
         the number of lines of field "handlers" of stack "BeyondRemoteDeploy" >= 6, field "handlers" of stack "BeyondRemoteDeploy"
   send "mouseUp" to button "deploy" of stack "BeyondRemoteDeploy"
   check "deploy window: with nothing chosen it says so and writes nothing", \
         field "status" of stack "BeyondRemoteDeploy" contains "Not deployed" and there is no folder (sWork & "/out-quote"), field "status" of stack "BeyondRemoteDeploy"
   -- a click on a line: once for anyone, twice for signed-in users
   set the itemDelimiter to tab
   repeat with tLine = 1 to the number of lines of field "handlers" of stack "BeyondRemoteDeploy"
      get item 1 of line tLine of field "handlers" of stack "BeyondRemoteDeploy"
      if it is among the words of "quoteFor signIn brokenCall loyaltyQuote signOut" then
         set the hilitedLine of field "handlers" of stack "BeyondRemoteDeploy" to tLine
         send "mouseUp" to field "handlers" of stack "BeyondRemoteDeploy"
         if it is among the words of "loyaltyQuote signOut" then
            set the hilitedLine of field "handlers" of stack "BeyondRemoteDeploy" to tLine
            send "mouseUp" to field "handlers" of stack "BeyondRemoteDeploy"
         end if
      end if
   end repeat
   check "deploy window: a click chooses anyone, a second one signed-in users", \
         field "handlers" of stack "BeyondRemoteDeploy" contains ("quoteFor" & tab & "anyone may call it") \
         and field "handlers" of stack "BeyondRemoteDeploy" contains ("loyaltyQuote" & tab & "signed-in users only") \
         and field "handlers" of stack "BeyondRemoteDeploy" contains ("qaSecretFormula" & tab & "not callable"), field "handlers" of stack "BeyondRemoteDeploy"
   put "signIn" into field "signIn" of stack "BeyondRemoteDeploy"
   send "mouseUp" to button "deploy" of stack "BeyondRemoteDeploy"
   check "deploy window: Deploy writes the deployment and says what is next", \
         field "status" of stack "BeyondRemoteDeploy" begins with "Written to" and there is a file (sWork & "/out-quote/site/remote.lc"), \
         field "status" of stack "BeyondRemoteDeploy"
   check "deploy window: the long words after a deployment get a scroll bar", \
         the vScrollbar of field "status" of stack "BeyondRemoteDeploy" is (the formattedHeight of field "status" of stack "BeyondRemoteDeploy" > the height of field "status" of stack "BeyondRemoteDeploy"), \
         the formattedHeight of field "status" of stack "BeyondRemoteDeploy"
   check "deploy window: the sign-in label is whole and does not touch its field", \
         the dontWrap of field "signInLabel" of stack "BeyondRemoteDeploy" \
         and the formattedWidth of field "signInLabel" of stack "BeyondRemoteDeploy" <= the width of field "signInLabel" of stack "BeyondRemoteDeploy" \
         and the right of field "signInLabel" of stack "BeyondRemoteDeploy" < the left of field "signIn" of stack "BeyondRemoteDeploy", \
         the formattedWidth of field "signInLabel" of stack "BeyondRemoteDeploy" && the rect of field "signInLabel" of stack "BeyondRemoteDeploy" && the rect of field "signIn" of stack "BeyondRemoteDeploy"
   put empty into field "status" of stack "BeyondRemoteDeploy"
   dispatch "brdFitScroll" to stack "BeyondRemoteDeploy" with "status"
   check "deploy window: a status that fits has no scroll bar", \
         not the vScrollbar of field "status" of stack "BeyondRemoteDeploy", the vScrollbar of field "status" of stack "BeyondRemoteDeploy"
   check "deploy window: the handlers list scrolls only when its lines do not fit", \
         the vScrollbar of field "handlers" of stack "BeyondRemoteDeploy" is (the formattedHeight of field "handlers" of stack "BeyondRemoteDeploy" > the height of field "handlers" of stack "BeyondRemoteDeploy"), \
         the formattedHeight of field "handlers" of stack "BeyondRemoteDeploy"
   put url ("binfile:" & sWork & "/out-quote/site/remote.lc") into tPage
   check "deploy window: the page it wrote names what was chosen", \
         tPage contains ("remoteExpose" && quote & "quoteFor,signIn,brokenCall" & quote & return) \
         and tPage contains ("remoteExpose" && quote & "signOut,loyaltyQuote" & quote & comma && quote & "signedIn" & quote) \
         and tPage contains ("remoteLimit" && quote & "signIn" & quote) and not (tPage contains "qaSecretFormula"), tPage
   send "mouseUp" to button "deploy" of stack "BeyondRemoteDeploy"
   check "deploy window: a second Deploy into the same folder is refused", \
         field "status" of stack "BeyondRemoteDeploy" contains "must be empty", field "status" of stack "BeyondRemoteDeploy"
   -- Try it here: the Try Out window, on what was written (the check of
   -- the window itself is tryout-test.livecodescript)
   send "mouseUp" to button "tryOut" of stack "BeyondRemoteDeploy"
   check "deploy window: Try it here opens the Try Out window on the deployment", \
         there is a stack "BeyondRemoteTryOut" and the visible of stack "BeyondRemoteTryOut" \
         and field "deployment" of stack "BeyondRemoteTryOut" is field "out" of stack "BeyondRemoteDeploy" \
         and field "kit" of stack "BeyondRemoteTryOut" is field "kit" of stack "BeyondRemoteDeploy", \
         the openStacks
   if there is a stack "BeyondRemoteTryOut" then close stack "BeyondRemoteTryOut"
   close stack "BeyondRemoteDeploy"
end runChecks
