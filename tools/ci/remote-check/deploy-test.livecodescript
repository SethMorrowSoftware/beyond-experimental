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

function refusal pApp, pKit, pOut, pPublic, pSignedIn, pLimit, pRoles, pParams
   brdDeploy pApp, pKit, pOut, pPublic, pSignedIn, pLimit, pRoles, pParams
   return the result
end refusal

-- Empty when the server library itself takes pSpec as what a parameter
-- is, else what it threw.
function serverTakes pSpec
   local tError
   try
      remoteParams "probeHandler", pSpec
   catch tError
      return tError & " "
   end try
   return empty
end serverTakes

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

-- The Users window on the deployment pOut (out-times): the users
-- remote_check.py then signs in as, to call its handler for admins.
command usersCheck pOut
   local tFile, tWhy, tUsers
   put $REMOTE_CHECK_REPO & "/tools/remote/ide/remote-users.livecodescript" into tFile
   check "users the stack file compiles", there is a stack tFile, the result
   go stack tFile
   check "users window: built on opening", there is a field "users" of stack "BeyondRemoteUsers" \
         and there is a button "add" of stack "BeyondRemoteUsers", the number of controls of stack "BeyondRemoteUsers"
   dispatch "bruSetUp" to stack "BeyondRemoteUsers" with sWork & "/nothing-here"
   check "users refused: a folder that is no deployment", field "status" of stack "BeyondRemoteUsers" contains "no deployment", \
         field "status" of stack "BeyondRemoteUsers"
   -- another copy of the library in use here (this test's own, above)
   dispatch "bruSetUp" to stack "BeyondRemoteUsers" with pOut
   check "users refused: while another copy of the server library is in use", \
         field "status" of stack "BeyondRemoteUsers" contains "Another copy of the server library", field "status" of stack "BeyondRemoteUsers"
   stop using stack "BeyondRemoteServer"
   dispatch "bruSetUp" to stack "BeyondRemoteUsers" with pOut
   check "users window: a new deployment has no users, and says what to do", \
         field "users" of stack "BeyondRemoteUsers" is empty and field "status" of stack "BeyondRemoteUsers" contains "No users yet" \
         and the effective filename of stack "BeyondRemoteServer" is (pOut & "/private/beyond-remote-server.livecodescript"), \
         field "status" of stack "BeyondRemoteUsers"
   dispatch "bruAdd" to stack "BeyondRemoteUsers" with "Boss", "boss-password-1", "admin"
   put the result into tWhy
   check "users: one added, with a role", tWhy is empty, tWhy
   dispatch "bruAdd" to stack "BeyondRemoteUsers" with "pleb", "pleb-password-1", empty
   put the result into tWhy
   check "users: one added, with none", tWhy is empty, tWhy
   dispatch "bruAdd" to stack "BeyondRemoteUsers" with "boss", "another-password", empty
   put the result into tWhy
   check "users refused: a name that is taken, whatever its case", tWhy is "That name is taken.", tWhy
   dispatch "bruAdd" to stack "BeyondRemoteUsers" with "two words", "long-enough-1", empty
   put the result into tWhy
   check "users refused: a name that is none", tWhy contains "A name is letters", tWhy
   dispatch "bruAdd" to stack "BeyondRemoteUsers" with "shorty", "abc", empty
   put the result into tWhy
   check "users refused: a short password", tWhy contains "at least 8 characters", tWhy
   dispatch "bruAdd" to stack "BeyondRemoteUsers" with "roley", "long-enough-1", "big boss"
   put the result into tWhy
   check "users refused: a role that is no name", tWhy contains "A role is letters", tWhy
   dispatch "bruAdd" to stack "BeyondRemoteUsers" with "temp", "temp-password-1", "staff, helper"
   dispatch "bruSetDisabled" to stack "BeyondRemoteUsers" with "temp", true
   put the result into tWhy
   dispatch function "bruUsers" to stack "BeyondRemoteUsers"
   put the result into tUsers
   check "users: listed by name, with their roles, and the disabled said", tWhy is empty and \
         tUsers is ("boss" & tab & "admin" & tab & return & "pleb" & tab & tab & return & "temp" & tab & "staff,helper" & tab & "disabled"), tUsers
   dispatch "bruRead" to stack "BeyondRemoteUsers"
   check "users window: the list, in words", \
         line 2 of field "users" of stack "BeyondRemoteUsers" is ("pleb" & tab & "no roles" & tab) \
         and line 3 of field "users" of stack "BeyondRemoteUsers" is ("temp" & tab & "staff, helper" & tab & "disabled") \
         and field "status" of stack "BeyondRemoteUsers" is "3 users.", field "users" of stack "BeyondRemoteUsers"
   set the hilitedLine of field "users" of stack "BeyondRemoteUsers" to 3
   send "mouseUp" to field "users" of stack "BeyondRemoteUsers"
   check "users window: a click on a user puts it in the fields, and Disable becomes Enable", \
         field "name" of stack "BeyondRemoteUsers" is "temp" and field "roles" of stack "BeyondRemoteUsers" is "staff,helper" \
         and the label of button "disable" of stack "BeyondRemoteUsers" is "Enable", \
         field "name" of stack "BeyondRemoteUsers" && the label of button "disable" of stack "BeyondRemoteUsers"
   put "helper" into field "roles" of stack "BeyondRemoteUsers"
   send "mouseUp" to button "setRoles" of stack "BeyondRemoteUsers"
   check "users window: Set roles", field "status" of stack "BeyondRemoteUsers" contains "are now: helper" \
         and line 3 of field "users" of stack "BeyondRemoteUsers" begins with ("temp" & tab & "helper" & tab), field "status" of stack "BeyondRemoteUsers"
   send "mouseUp" to button "disable" of stack "BeyondRemoteUsers"
   check "users window: Enable", field "status" of stack "BeyondRemoteUsers" contains "can sign in again" \
         and line 3 of field "users" of stack "BeyondRemoteUsers" is ("temp" & tab & "helper" & tab) \
         and the label of button "disable" of stack "BeyondRemoteUsers" is "Disable", field "users" of stack "BeyondRemoteUsers"
   put "nobody" into field "name" of stack "BeyondRemoteUsers"
   send "mouseUp" to button "setRoles" of stack "BeyondRemoteUsers"
   check "users window: no such user", field "status" of stack "BeyondRemoteUsers" contains "There is no such user", field "status" of stack "BeyondRemoteUsers"
   put empty into field "name" of stack "BeyondRemoteUsers"
   send "mouseUp" to button "add" of stack "BeyondRemoteUsers"
   check "users window: Add with no name says to give one", field "status" of stack "BeyondRemoteUsers" contains "type a name", field "status" of stack "BeyondRemoteUsers"
   dispatch "bruSetPassword" to stack "BeyondRemoteUsers" with "temp", "temp-password-2"
   put the result into tWhy
   check "users: a new password", tWhy is empty, tWhy
   dispatch "bruRemove" to stack "BeyondRemoteUsers" with "temp"
   put the result into tWhy
   dispatch function "bruUsers" to stack "BeyondRemoteUsers"
   check "users: removed", tWhy is empty and the result is ("boss" & tab & "admin" & tab & return & "pleb" & tab & tab), the result
   check "users: kept in the deployment's state folder, for its owner alone", \
         there is a folder (pOut & "/private/state/store") and the number of lines of folders(pOut & "/private/state/store") >= 2, \
         folders(pOut & "/private/state/store")
   close stack "BeyondRemoteUsers"
end usersCheck

command wholeRowsCheck
   local tOne, tRow, tInner, tTop, tLines, tWas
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
   -- Rows of one whole height, and the list ends on a row when scrolled to
   -- the bottom; with every row the same height that also means it ends on
   -- a row at rest. One formula on every platform: in the Mac's own look
   -- the engine scrolls a field with the default border one point further
   -- (OXTField::vscroll, engine/src/field.cpp), and the window gives the
   -- list that point of height there (brdMacPoint), so the scroll's end is
   -- a whole number of rows past the space above the text there too.
   check "deploy window: the list of handlers is whole rows tall, and ends whole when scrolled", \
         the fixedLineHeight of field "handlers" and tRow is the textHeight of field "handlers" \
         and the formattedHeight of field "handlers" is 31 * tRow + (tOne - tRow) \
         and tRow > 0 \
         and (the vScroll of field "handlers" + 2 * the borderWidth of field "handlers" - (tOne - tRow) div 2) mod tRow is 0 \
         and the height of field "handlers" <= 181 and the height of field "handlers" > 180 - tRow, \
         "row" && tRow && "one line" && tOne && "inside" && tInner && "scrolled" && the vScroll of field "handlers" \
         && "look" && the lookAndFeel \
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
   -- (the choices the window keeps between times: in the work folder)
   brdSetMemoryFile sWork & "/deploy-memory.dat"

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
         and tPage ends with ("remoteServe" & return & "?>") and line 1 of tPage is "<?lc", tPage
   put brdPage("x.livecodescript", "a", empty, empty) into tPage
   check "deploy page: nothing signed in and no limit, when none was chosen", \
         not (tPage contains "signedIn") and not (tPage contains "remoteLimit"), tPage
   check "deploy page: no role and nothing said of what handlers take, when nothing was", \
         not (tPage contains "role:") and not (tPage contains "remoteParams"), tPage
   put brdPage("x.livecodescript", "a", "b", empty, \
         "c" & tab & "admin" & return & "d" & tab & "role:staff" & return & "e" & tab & " admin ", \
         "a" & tab & "integer 1 100" & tab & "optional text 20" & return & "b" & return & "c" & tab & "oneOf plain,gold") into tPage
   check "deploy page: the handlers for each role, a line a role", \
         tPage contains ("remoteExpose" && quote & "c,e" & quote & comma && quote & "role:admin" & quote & return) \
         and tPage contains ("remoteExpose" && quote & "d" & quote & comma && quote & "role:staff" & quote & return), tPage
   check "deploy page: what handlers take, after all that may be called and before remoteServe", \
         tPage contains ("remoteParams" && quote & "a" & quote & comma && quote & "integer 1 100" & quote & comma && quote & "optional text 20" & quote & return) \
         and tPage contains ("remoteParams" && quote & "b" & quote & return) \
         and tPage contains ("remoteParams" && quote & "c" & quote & comma && quote & "oneOf plain,gold" & quote & return) \
         and offset("remoteParams", tPage) > offset("role:staff", tPage) \
         and tPage ends with ("remoteServe" & return & "?>"), tPage

   -- what a parameter may be said to be: what the server library takes
   start using stack ($REMOTE_CHECK_REPO & "/tools/remote/server/beyond-remote-server.livecodescript")
   remoteExpose "probeHandler"
   local tSpec, tWrong
   -- (with | between them: a oneOf has commas)
   set the itemDelimiter to "|"
   put empty into tWrong
   repeat for each item tSpec in "integer|integer 1|integer 1 100|integer -5 5|number|number 0.5 2.5|text|text 200|oneOf plain,gold|oneOf a|boolean|array|any|optional integer 1 5|optional text|Integer 1 5|optional oneOf x,y"
      if brdSpecProblem(tSpec) is not empty or serverTakes(tSpec) is not empty then
         put tSpec & ":" && brdSpecProblem(tSpec) && serverTakes(tSpec) & return after tWrong
      end if
   end repeat
   check "deploy parameters: what the server takes, the window takes", tWrong is empty, tWrong
   put empty into tWrong
   repeat for each item tSpec in "integr|integer a|integer 1 2 3|text 0|text x|text 1.5|oneOf|boolean true|array 2|any thing|optional|optional fish|number 1 two"
      if brdSpecProblem(tSpec) is empty or serverTakes(tSpec) is empty then
         put tSpec & ":" && brdSpecProblem(tSpec) && serverTakes(tSpec) & return after tWrong
      end if
   end repeat
   check "deploy parameters: what the server refuses, the window refuses first", tWrong is empty, tWrong
   set the itemDelimiter to comma
   check "deploy parameters: and what would break the page it writes, or is surely a slip", \
         brdSpecProblem(empty) is not empty and brdSpecProblem("text" && quote & "x" & quote) contains "quotes" \
         and brdSpecProblem("integer 5 1") contains "least comes before", \
         brdSpecProblem("integer 5 1")
   check "deploy parameters: none, or at most 8", \
         brdSpecsProblem("none") is empty and brdSpecsProblem(" none ") is empty \
         and brdSpecsProblem("any" & return & "any" & return & "any" & return & "any" & return & "any" & return & "any" & return & "any" & return & "any") is empty \
         and brdSpecsProblem("any" & return & "any" & return & "any" & return & "any" & return & "any" & return & "any" & return & "any" & return & "any" & return & "any") contains "at most 8" \
         and brdSpecsProblem("integer" & return & "fish") contains "fish", \
         brdSpecsProblem("any" & return & "any" & return & "any" & return & "any" & return & "any" & return & "any" & return & "any" & return & "any" & return & "any")
   check "deploy roles: a role's name, with or without role: before it", \
         brdRoleName("admin") is "admin" and brdRoleName(" role:staff_2 ") is "staff_2" and brdRoleName("a-b") is "a-b" \
         and brdRoleName("role:") is empty and brdRoleName("two words") is empty and brdRoleName("admin;x") is empty \
         and brdRoleName(empty) is empty, brdRoleName("role:staff_2")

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
   put refusal(sApp, sKit, tOut, "quoteFor", empty, empty, "account" & tab & "big boss") into tWhy
   check "deploy refused: a role that is no name", tWhy contains "role is letters" and there is no folder tOut, tWhy
   put refusal(sApp, sKit, tOut, "quoteFor", empty, empty, "account" & tab & "admin" & return & "account" & tab & "staff") into tWhy
   check "deploy refused: a handler given two roles", tWhy contains "two roles" and there is no folder tOut, tWhy
   put refusal(sApp, sKit, tOut, "quoteFor", empty, empty, "quoteFor" & tab & "admin") into tWhy
   check "deploy refused: a handler for anyone and for a role", tWhy contains "twice" and there is no folder tOut, tWhy
   put refusal(sApp, sKit, tOut, empty, empty, empty, "qaPrice" & tab & "admin") into tWhy
   check "deploy refused: a private handler for a role", tWhy contains "qaPrice" and tWhy contains "private" and there is no folder tOut, tWhy
   put refusal(sApp, sKit, tOut, "quoteFor", empty, empty, empty, "quoteFor" & tab & "integer 1 100000" & tab & "fish") into tWhy
   check "deploy refused: a parameter the server would not take", tWhy contains "quoteFor takes" and tWhy contains "fish" and there is no folder tOut, tWhy
   put refusal(sApp, sKit, tOut, "quoteFor", empty, empty, empty, "priceLadder" & tab & "text 20") into tWhy
   check "deploy refused: what a handler takes, said of one no client may call", tWhy contains "priceLadder" and tWhy contains "no client may call it" and there is no folder tOut, tWhy
   put refusal(sApp, sKit, tOut, "quoteFor", empty, empty, empty, "quoteFor" & tab & "any" & return & "quoteFor") into tWhy
   check "deploy refused: what a handler takes, said twice", tWhy contains "said twice" and there is no folder tOut, tWhy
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
   check "deploy sign-in found: through the users the library keeps (remoteUserSignIn)", \
         brdSignsIn("   if remoteUserSignIn(pName, pPassword) then return true") \
         and not brdSignsIn("-- remoteUserSignIn(x, y)"), "brdSignsIn"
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
         "function whoAmI" & return & "   return remoteUser()" & return & "end whoAmI" & return & \
         "function resetAll" & return & "   return " & quote & "reset" & quote & return & "end resetAll" & return & \
         "function logIn pName, pPassword" & return & "   if not remoteUserSignIn(pName, pPassword) then remoteFail " & quote & "sign_in_failed" & quote & ", " & quote & "No." & quote & return & \
         "   return remoteUser()" & return & "end logIn" & return \
         into url ("binfile:" & sWork & "/times-app.livecodescript")
   put sWork & "/out-times" into tOut
   put refusal(sWork & "/times-app.livecodescript", sKit, tOut, "times,logIn", "whoAmI", empty, \
         "resetAll" & tab & "admin", "times" & tab & "integer 1 1000" & return & "whoAmI") into tWhy
   check "deploy: an application of its own is written", tWhy is empty, tWhy
   put url ("binfile:" & tOut & "/site/remote.lc") into tPage
   check "deploy: its page has the role and what the handlers take", \
         tPage contains ("remoteExpose" && quote & "resetAll" & quote & comma && quote & "role:admin" & quote) \
         and tPage contains ("remoteParams" && quote & "times" & quote & comma && quote & "integer 1 1000" & quote) \
         and tPage contains ("remoteParams" && quote & "whoAmI" & quote & return), tPage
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
         and there is a file (tOut & "/webserver/caddy-site.conf") and there is a file (tOut & "/webserver/iis-web.config") \
         and there is a folder (tOut & "/private/state") and files(tOut & "/private/state") is empty, allUnder(tOut)
   check "deploy: nothing of the kit's sample comes along", \
         there is no file (tOut & "/private/quote-app.livecodescript") and there is no file (tOut & "/site/index.html"), allUnder(tOut)
   check "deploy: nothing in the site folder holds the script", \
         not (url ("binfile:" & tOut & "/site/remote.lc") contains "kSecretFactor") \
         and not (url ("binfile:" & tOut & "/site/remote.lc") contains "hiddenTimes"), "held"

   usersCheck tOut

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
   -- a role, and what handlers take (Role... and Takes... ask for them;
   -- these are what they then do)
   set the hilitedLine of field "handlers" of stack "BeyondRemoteDeploy" to empty
   send "mouseUp" to button "role" of stack "BeyondRemoteDeploy"
   check "deploy window: Role... with no handler chosen says to choose one", \
         field "status" of stack "BeyondRemoteDeploy" contains "Choose a handler", field "status" of stack "BeyondRemoteDeploy"
   send "mouseUp" to button "params" of stack "BeyondRemoteDeploy"
   check "deploy window: Takes... with no handler chosen says to choose one", \
         field "status" of stack "BeyondRemoteDeploy" contains "Choose a handler", field "status" of stack "BeyondRemoteDeploy"
   dispatch "brdSetAccess" to stack "BeyondRemoteDeploy" with "account", "role:staff"
   check "deploy window: a handler for a role", the result is empty \
         and field "handlers" of stack "BeyondRemoteDeploy" contains ("account" & tab & "users with the role staff"), \
         the result && field "handlers" of stack "BeyondRemoteDeploy"
   dispatch "brdSetAccess" to stack "BeyondRemoteDeploy" with "account", "role:not one"
   check "deploy window: a role that is no name is refused", the result contains "role is letters" \
         and field "handlers" of stack "BeyondRemoteDeploy" contains ("account" & tab & "users with the role staff"), the result
   dispatch "brdSetParams" to stack "BeyondRemoteDeploy" with "quoteFor", "integer 1 100000" & return & " oneOf plain,silver,gold "
   check "deploy window: what a handler takes is said in the list", the result is empty \
         and field "handlers" of stack "BeyondRemoteDeploy" contains ("quoteFor" & tab & "anyone may call it" & tab & "2 parameters checked"), \
         the result && field "handlers" of stack "BeyondRemoteDeploy"
   dispatch "brdSetParams" to stack "BeyondRemoteDeploy" with "brokenCall", "none"
   check "deploy window: a handler that takes nothing", the result is empty \
         and field "handlers" of stack "BeyondRemoteDeploy" contains ("brokenCall" & tab & "anyone may call it" & tab & "takes nothing"), \
         the result && field "handlers" of stack "BeyondRemoteDeploy"
   dispatch "brdSetParams" to stack "BeyondRemoteDeploy" with "signIn", "text 100" & return & "integr"
   check "deploy window: what the server would not take is refused, and nothing changes", the result contains "integr" \
         and field "handlers" of stack "BeyondRemoteDeploy" contains ("signIn" & tab & "anyone may call it" & return), the result
   -- said of a handler no client may call: kept, but not written
   dispatch "brdSetParams" to stack "BeyondRemoteDeploy" with "qaSecretFormula", "none"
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
   check "deploy window: and the role and what handlers take", \
         tPage contains ("remoteExpose" && quote & "account" & quote & comma && quote & "role:staff" & quote) \
         and tPage contains ("remoteParams" && quote & "quoteFor" & quote & comma && quote & "integer 1 100000" & quote & comma && quote & "oneOf plain,silver,gold" & quote) \
         and tPage contains ("remoteParams" && quote & "brokenCall" & quote & return), tPage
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
   newAppChecks
   close stack "BeyondRemoteDeploy"
end runChecks

-- What was chosen is back when the script is read again, and New...
-- makes a script that deploys and works (remote_check.py serves
-- out-accounts and signs up, in and out on it).
function noneCovers pStack
   local tField, tButton
   repeat with tField = 1 to the number of fields of stack pStack
      repeat with tButton = 1 to the number of buttons of stack pStack
         if intersect(field tField of stack pStack, button tButton of stack pStack) then return false
      end repeat
   end repeat
   return true
end noneCovers

command newAppChecks
   local tWhy, tScript, tPage
   send "mouseUp" to button "read" of stack "BeyondRemoteDeploy"
   check "deploy window: read again, the choices of last time are back", \
         field "handlers" of stack "BeyondRemoteDeploy" contains ("quoteFor" & tab & "anyone may call it" & tab & "2 parameters checked") \
         and field "handlers" of stack "BeyondRemoteDeploy" contains ("account" & tab & "users with the role staff") \
         and field "signIn" of stack "BeyondRemoteDeploy" is "signIn" \
         and field "status" of stack "BeyondRemoteDeploy" contains "from last time", \
         field "status" of stack "BeyondRemoteDeploy" && field "handlers" of stack "BeyondRemoteDeploy"
   check "deploy window: kept in the file given, never beside the script", \
         there is a file (sWork & "/deploy-memory.dat") and there is no file (sApp & ".dat"), files(sWork)
   check "deploy window: the memory file is the one given", \
         brdMemoryFile() is (sWork & "/deploy-memory.dat"), brdMemoryFile()

   -- several sign-in handlers
   put brdPage("x.livecodescript", "a,b", empty, "a, b") into tPage
   check "deploy page: several sign-in handlers limited", tPage contains ("remoteLimit" && quote & "a,b" & quote & ", 5, 300"), tPage

   -- New...
   put "x" into url ("binfile:" & sWork & "/taken.livecodescript")
   dispatch "brdNewApp" to stack "BeyondRemoteDeploy" with sWork & "/taken.livecodescript", "simple"
   check "deploy new: never over a file that is there", the result contains "already" and url ("binfile:" & sWork & "/taken.livecodescript") is "x", the result
   dispatch "brdNewApp" to stack "BeyondRemoteDeploy" with sWork & "/odd name.livecodescript", "simple"
   check "deploy new: a file name a page could not name is refused", the result contains "file name", the result
   dispatch "brdNewApp" to stack "BeyondRemoteDeploy" with sWork & "/hello-there", "simple"
   put the result into tWhy
   put textDecode(url ("binfile:" & sWork & "/hello-there.livecodescript"), "UTF-8") into tScript
   check "deploy new simple: written, named from its file, marked to stay on the server", tWhy is empty \
         and line 1 of tScript is ("script" && quote & "HelloThere" & quote) and tScript contains (return & brdMark() & return) \
         and field "app" of stack "BeyondRemoteDeploy" is (sWork & "/hello-there.livecodescript"), tWhy && line 1 of tScript
   check "deploy new simple: its handlers chosen as it means them", \
         field "handlers" of stack "BeyondRemoteDeploy" is ("hello" & tab & "anyone may call it" & tab & "1 parameter checked" & return & "addUp" & tab & "anyone may call it" & tab & "2 parameters checked"), \
         field "handlers" of stack "BeyondRemoteDeploy"
   dispatch "brdNewApp" to stack "BeyondRemoteDeploy" with sWork & "/my-notes.livecodescript", "accounts"
   put the result into tWhy
   check "deploy new with accounts: written, its handlers chosen, sign-up and sign-in limited", tWhy is empty \
         and field "handlers" of stack "BeyondRemoteDeploy" contains ("userList" & tab & "users with the role admin" & tab & "takes nothing") \
         and field "handlers" of stack "BeyondRemoteDeploy" contains ("saveNote" & tab & "signed-in users only" & tab & "1 parameter checked") \
         and field "signIn" of stack "BeyondRemoteDeploy" is "signIn,signUp", tWhy && field "handlers" of stack "BeyondRemoteDeploy"
   put textDecode(url ("binfile:" & sWork & "/my-notes-client.livecodescript"), "UTF-8") into tScript
   check "deploy new: its client half beside it, named for it, holding nothing of the server's", \
         line 1 of tScript is ("script" && quote & "MyNotesClient" & quote) and not (tScript contains brdMark()) \
         and not (tScript contains "@@") and tScript contains "remoteCall(" & quote & "saveNote" & quote \
         and field "status" of stack "BeyondRemoteDeploy" contains "my-notes-client.livecodescript", line 1 of tScript
   put textDecode(url ("binfile:" & sWork & "/hello-there-client.livecodescript"), "UTF-8") into tScript
   check "deploy new simple: its client half too", line 1 of tScript is ("script" && quote & "HelloThereClient" & quote) \
         and not (tScript contains "@@") and not (tScript contains brdMark()), line 1 of tScript
   go stack (sWork & "/hello-there-client.livecodescript")
   check "deploy new simple: its client opens, builds its window, and no field lies over a button", \
         there is a button "addUp" of stack "HelloThereClient" and there is a field "answer" of stack "HelloThereClient" \
         and noneCovers("HelloThereClient"), the number of controls of stack "HelloThereClient"
   delete stack "HelloThereClient"
   put sWork & "/hello-there.livecodescript" into field "app" of stack "BeyondRemoteDeploy"
   send "mouseUp" to button "read" of stack "BeyondRemoteDeploy"
   put sWork & "/out-hello" into field "out" of stack "BeyondRemoteDeploy"
   send "mouseUp" to button "deploy" of stack "BeyondRemoteDeploy"
   check "deploy new simple: it deploys as it was chosen", \
         field "status" of stack "BeyondRemoteDeploy" begins with "Written to" \
         and url ("binfile:" & sWork & "/out-hello/site/remote.lc") contains ("remoteParams" && quote & "addUp" & quote & comma && quote & "number" & quote & comma && quote & "number" & quote), \
         field "status" of stack "BeyondRemoteDeploy"
   put "mine" into url ("binfile:" & sWork & "/keep-client.livecodescript")
   dispatch "brdNewApp" to stack "BeyondRemoteDeploy" with sWork & "/keep.livecodescript", "simple"
   check "deploy new: a client file that is there is left as it was", the result is empty \
         and url ("binfile:" & sWork & "/keep-client.livecodescript") is "mine" \
         and not (field "status" of stack "BeyondRemoteDeploy" contains "client half"), the result
   dispatch "brdNewApp" to stack "BeyondRemoteDeploy" with sWork & "/my-notes.livecodescript", "accounts"
   check "deploy new: the same name again is refused", the result contains "already", the result
   put sWork & "/my-notes.livecodescript" into field "app" of stack "BeyondRemoteDeploy"
   send "mouseUp" to button "read" of stack "BeyondRemoteDeploy"
   put sWork & "/out-accounts" into field "out" of stack "BeyondRemoteDeploy"
   send "mouseUp" to button "deploy" of stack "BeyondRemoteDeploy"
   check "deploy new with accounts: it deploys, with no note about sign-ins", \
         field "status" of stack "BeyondRemoteDeploy" begins with "Written to", field "status" of stack "BeyondRemoteDeploy"
   put url ("binfile:" & sWork & "/out-accounts/site/remote.lc") into tPage
   check "deploy new with accounts: the page it wrote", \
         tPage contains ("remoteExpose" && quote & "signUp,signIn" & quote & return) \
         and tPage contains ("remoteExpose" && quote & "userList" & quote & comma && quote & "role:admin" & quote) \
         and tPage contains ("remoteLimit" && quote & "signIn,signUp" & quote) \
         and tPage contains ("remoteParams" && quote & "saveNote" & quote & comma && quote & "text 2000" & quote), tPage
end newAppChecks
