script "TestXTalkAssistantPlugin"
-- OXT-Beyond: tests of the xTalk Assistant plugin's main stack
-- (ide/Extensions/org.openxtalk.plugin.xtalkassistant/xtalkassistant.livecodescript),
-- loaded as the IDE loads an extension, with a stand-in for the IDE
-- handlers it calls: that it stays off and loads nothing until it is turned
-- on, that the window it builds asks a server of this process (answering as
-- Anthropic does) and shows the answer, that the guide and the user's notes
-- go with every question, that code that does not compile goes back to the
-- model and stops when it compiles or the rounds run out, that the tools
-- the model asks for are carried out and their results sent back, that the
-- error hook notes an error and passes it on, that only xTalk can be
-- inserted, that a note the answer proposes is kept only when the user
-- presses Remember, that the Settings dialog keeps what it says (the key
-- only in memory, never as a preference), that the changes and runs the
-- model asks for are asked about in the window's bar and done only when
-- the user says yes, that Undo takes them back, and that unloading it
-- takes everything away again; that while it works a row under the
-- conversation says what it does and for how long, and Escape stops it;
-- that answers are laid out (headings, lists, code with Copy and Insert),
-- that the model can look at a card and save a stack only when the user
-- says yes; that an answer cut off at its length limit is asked for again
-- with more room, and one that cannot be, or that the provider stopped on
-- safety grounds, says why it ends there and has none of its calls carried
-- out. What the "answer" dialogs say (turning it on, errors) is read from
-- a stand-in for the IDE's (TestCatchDialogs). The Memory window, Undo
-- All's question, the Settings dialog's modal loop and the Script Editor
-- are not reached here.
-- The window's bar is answered as the user would, by clicking its
-- buttons (TestAnswerAsks).

constant kMain = "org.openxtalk.plugin.xtalkassistant"
constant kWindow = "revXTalkAssistant"
constant kCore = "org.openxtalk.plugin.xtalkassistant-core"
constant kErrorHook = "org.openxtalk.plugin.xtalkassistant-errors"
constant kSettings = "revXTalkAssistantSettings"

-- The test server's answers (keys 1 to N, one for each request, the last
-- for any after it), how many requests it has read, the latest request, and
-- every request by number
local sResponses, sServed, sRequest, sRequests
-- The preferences folder of the stand-in IDE
local sPrefsFolder
-- The answers still to give in the window's bar, what it asked, the number
-- of the latest TestAnswerAsks, and since when the question that shows has
-- waited (TestAnswerAsks)
local sAnswers, sAsked, sAnswerer, sAskedAt
-- What the window showed while a request was on its way (by request, then
-- "asked", "escaped" and "answered": TestNoteTheWindow); how long the
-- server waits before it answers, the answers it holds meanwhile, and
-- whether it presses Escape in the window when a request comes
local sDuring, sDelay, sPending, sPressEscape
-- The angles the spinner was seen at (xtaTestSample)
local sAngles
-- The request at which the server turns the pictures switch off, as the
-- user does in the Settings while the model answers (0: none)
local sPicturesOffAt
-- The ports of the test servers that this test started, one per line, so
-- that TestTeardown closes them: the tests run in one process (on Android,
-- every file of the suite in one app), and a server left listening stayed
-- open until the process ended
local sServers

on TestSetup
   local tLibUrl, tStub
   put TestRealTemporary() & "/xta-test-prefs-" & the milliseconds into sPrefsFolder
   create folder sPrefsFolder
   if not TestIsInStandalone() then
      put TestGetEngineRepositoryPath() & "/ide-support/revliburl.livecodescript" into tLibUrl
      send "extensionInitialize" to stack tLibUrl
   end if
   -- The IDE's handlers the plugin calls: the preferences, kept in memory
   -- here so that a test can read them all, and no Script Editor
   put "local sPrefs, sSaved" & return & \
         "function revIDEGetPreference pName" & return & "return sPrefs[pName]" & return & "end revIDEGetPreference" & return & \
         "on revIDESetPreference pName, pValue" & return & "put pValue into sPrefs[pName]" & return & "end revIDESetPreference" & return & \
         "function xtaTestPrefs" & return & "return sPrefs" & return & "end xtaTestPrefs" & return & \
         "function revTopMostScriptEditor" & return & "return empty" & return & "end revTopMostScriptEditor" & return & \
         "function revEnvironmentUserPreferencesPath" & return & "return " & quote & sPrefsFolder & quote & return & \
         "end revEnvironmentUserPreferencesPath" & return into tStub
   -- File > Save: a stack with a file is saved to it; for one never saved
   -- the user cancels the dialog that asks where
   put "on revIDEActionSaveStack pStack" & return & "put pStack & return after sSaved" & return & \
         "if the effective filename of pStack is empty then" & return & "return `Cancelled`" & return & "end if" & return & \
         "save pStack" & return & "end revIDEActionSaveStack" & return & \
         "function xtaTestSaved" & return & "return sSaved" & return & "end xtaTestSaved" & return after tStub
   -- The Dictionary, with one entry
   put "function ideDocsFetchLCSData pTerm" & return & "local tData" & return & "if pTerm is `put` then" & return & \
         "put `put` into tData[1][`display name`]" & return & "put `command` into tData[1][`Type`]" & return & \
         "put `Places a value into a container.` into tData[1][`Summary`]" & return & \
         "put `put <value> into <container>` into tData[1][`Syntax`][1]" & return & \
         "end if" & return & "return tData" & return & "end ideDocsFetchLCSData" after tStub
   replace "`" with quote in tStub
   create invisible stack "xtaTestIDE"
   set the script of stack "xtaTestIDE" to tStub
   start using stack "xtaTestIDE"
   put empty into $OXTBEYOND_XTALK_ASSISTANT
   put empty into $ANTHROPIC_API_KEY
   put empty into $OPENAI_API_KEY
   -- As revInternal__LoadLibrary loads an extension: the stack is loaded
   -- and sent extensionInitialize, and is not put in the message path
   get the short name of stack (TestGetIDERepositoryPath() & "/Extensions/org.openxtalk.plugin.xtalkassistant/xtalkassistant.livecodescript")
   send "extensionInitialize" to stack kMain
end TestSetup

-- The temporary folder by its real path, as a question about a file in it
-- shows it: on macOS and Android the way to it goes through a link, and on
-- Windows its name may be the short form of a long one
private function TestRealTemporary
   local tFolder, tBefore, tError
   put specialFolderPath("temporary") into tFolder
   try
      put the longFilePath of tFolder into tFolder
   catch tError
      put specialFolderPath("temporary") into tFolder
   end try
   put the defaultFolder into tBefore
   set the defaultFolder to tFolder
   put the defaultFolder into tFolder
   set the defaultFolder to tBefore
   return tFolder
end TestRealTemporary

on TestTeardown
   local tPort
   -- (the clicks on the bar still to come are this test's alone)
   add 1 to sAnswerer
   repeat for each line tPort in sServers
      if tPort is among the lines of the openSockets then
         close socket tPort
      end if
   end repeat
   put empty into sServers
   -- (a test that ended early may have left the plugin deciding as it
   -- does for the provider's own address, or its dialogs caught)
   TestAsAtABaseUrlAgain
   TestCatchNoMoreDialogs
   if there is a file (sPrefsFolder & "/xTalk Assistant Memory.txt") then
      delete file (sPrefsFolder & "/xTalk Assistant Memory.txt")
   end if
   if there is a folder sPrefsFolder then
      delete folder sPrefsFolder
   end if
   -- The checkpoints of a test's runs, copies of its stack in the
   -- temporary folder, which go when the assistant is turned off
   if there is a stack (kMain & "-build") then
      dispatch "xtaBuildCleanup" to stack (kMain & "-build")
   end if
end TestTeardown

private function TestIsEnabled
   dispatch function "xtaIsEnabled" to stack kMain
   return the result
end TestIsEnabled

on TestOffByDefault
   TestAssert "off until it is turned on", TestIsEnabled() is false
   TestAssert "not in the message path", not (kMain is among the lines of the stacksInUse)
   TestAssert "the core is not loaded", there is not a stack kCore
   TestAssert "no window", there is not a stack kWindow
   revIDESetPreference "cXTalkAssistant,enabled", true
   TestAssert "on once it is turned on", TestIsEnabled() is true
   put "off" into $OXTBEYOND_XTALK_ASSISTANT
   TestAssert "kept off by the environment", TestIsEnabled() is false
   put empty into $OXTBEYOND_XTALK_ASSISTANT
end TestOffByDefault

on TestOpenWindow
   local tFill
   TestOpenTheWindow "http://127.0.0.1:1"
   TestAssert "the window is built", there is a stack kWindow
   -- It is built invisible, so it must be shown when it opens (0.2.5-rc.2
   -- left it hidden, and turning the assistant on seemed to do nothing)
   TestAssert "the window is shown", the visible of stack kWindow
   TestAssert "the window is a palette", the mode of stack kWindow is 4
   TestDiagnostic the rect of stack kWindow && "/" && the screenRect && "/" && the working screenRect
   -- In the middle of the screen, unless that would leave part of it (its
   -- title bar too) off a small screen: then it is kept whole on the screen
   TestAssert "the window is in the middle of the screen, or whole on it", \
         the loc of stack kWindow is the screenLoc \
         or TestWithin(the rect of stack kWindow, the working screenRect)
   TestAssert "the core is in use", kCore is among the lines of the stacksInUse
   TestAssert "the provider is shown", the label of button "Provider" of stack kWindow is "Anthropic"
   TestAssert "the model is shown", the label of button "Model" of stack kWindow is "test-model"
   TestDiagnostic field "Status" of stack kWindow
   TestAssert "the key from the environment is used", field "Status" of stack kWindow contains "from the environment"
   TestAssert "nothing to insert yet", not the enabled of button "Insert" of stack kWindow
   -- Learn's look: its page, the dark header with the mark and the title,
   -- the status line under it, the conversation on a panel, the prompt
   -- above the footer, flat buttons, and a window that fits a 720p screen
   TestAssert "Learn's page", the backgroundColor of this card of stack kWindow is "241,245,249"
   -- (the header is a gradient, from Learn's dark slate)
   put the fillGradient of graphic "uiBand" of stack kWindow into tFill
   TestDiagnostic tFill["ramp"]
   TestAssert "the dark header, with the mark and the title", item 2 to 4 of line 1 of tFill["ramp"] is "15,23,42" \
         and there is a graphic "uiMark" of stack kWindow \
         and word 1 to -1 of field "uiTitle" of stack kWindow is "xTalk Assistant"
   TestAssert "Send is filled with the accent, New Chat is a chip", the backgroundColor of button "Send" of stack kWindow is "124,58,237" \
         and the backgroundColor of button "New" of stack kWindow is "226,232,240"
   TestDiagnostic the rect of field "Status" of stack kWindow && "/" && the rect of button "Provider" of stack kWindow
   TestAssert "the status line under the band, above the settings", item 2 of the rect of field "Status" of stack kWindow >= 30 \
         and item 4 of the rect of field "Status" of stack kWindow <= item 2 of the rect of button "Provider" of stack kWindow
   TestAssert "the pill says it is ready", field "Pill" of stack kWindow is "Ready" \
         and the backgroundColor of graphic "PillBg" of stack kWindow is "209,250,229"
   TestAssert "the conversation is on its panel", TestWithin(the rect of field "Conversation" of stack kWindow, \
         the rect of graphic "ConversationPanel" of stack kWindow)
   TestDiagnostic the rect of field "Prompt" of stack kWindow && "/" && the rect of field "uiFooter" of stack kWindow
   TestAssert "the prompt is laid out above the footer", \
         item 4 of the rect of field "Prompt" of stack kWindow <= item 2 of the rect of field "uiFooter" of stack kWindow \
         and item 4 of the rect of field "Prompt" of stack kWindow > item 2 of the rect of field "Prompt" of stack kWindow \
         and item 2 of the rect of field "Prompt" of stack kWindow >= item 4 of the rect of graphic "ConversationPanel" of stack kWindow
   TestAssert "the bar that asks is hidden", not the visible of graphic "AskPanel" of stack kWindow \
         and not the visible of button "AskYes" of stack kWindow
   TestAssert "the footer says nothing changes unasked", field "uiFooter" of stack kWindow begins with "Nothing changes or runs until you say yes"
   TestAssert "it fits a 720p screen", the width of stack kWindow <= 1200 and the height of stack kWindow <= 640
end TestOpenWindow

-- True when the rect pInner is inside the rect pOuter
private function TestWithin pInner, pOuter
   return item 1 of pInner >= item 1 of pOuter and item 2 of pInner >= item 2 of pOuter \
         and item 3 of pInner <= item 3 of pOuter and item 4 of pInner <= item 4 of pOuter
end TestWithin

on TestAskThroughTheWindow
   local tPort, tAnswer, tPrefs, tValue, tFound
   put "Here it is:" & return & "```livecodescript" & return & "on mouseUp" & return & \
         "   beep" & return & "end mouseUp" & return & "```" into tAnswer
   put TestStartServer("200 OK", "{" & TestQ("content") & ":[{" & TestQ("type") & ":" & TestQ("text") & "," & \
         TestQ("text") & ":" & TestQ(tAnswer) & "}]," & TestQ("stop_reason") & ":" & TestQ("end_turn") & "," & \
         TestQ("usage") & ":{" & TestQ("input_tokens") & ":12," & TestQ("output_tokens") & ":34}}") into tPort
   TestOpenTheWindow "http://127.0.0.1:" & tPort
   put "Write a mouseUp handler that beeps" into field "Prompt" of stack kWindow
   dispatch "xtaSendPrompt" to stack kMain
   TestDiagnostic sRequest
   TestAssert "asked the provider", sRequest begins with "POST /v1/messages HTTP/1.1"
   TestAssert "with the key from the environment", TestRequestHeader("x-api-key") is "sk-from-env"
   TestAssert "the question was sent", TestRequestBody() contains "Write a mouseUp handler that beeps"
   TestAssert "no script was attached (no Script Editor is open)", not (TestRequestBody() contains "The script I am editing")
   TestDiagnostic field "Conversation" of stack kWindow
   TestAssert "the answer is shown", field "Conversation" of stack kWindow contains "end mouseUp"
   TestAssert "who asked, in bold", line 1 of field "Conversation" of stack kWindow is "You" \
         and the textStyle of line 1 of field "Conversation" of stack kWindow is "bold"
   TestAssert "who answered, in bold", line 4 of field "Conversation" of stack kWindow is "xTalk Assistant" \
         and the textStyle of line 4 of field "Conversation" of stack kWindow is "bold"
   TestAssert "a line of the answer is not bold", the textStyle of line 5 of field "Conversation" of stack kWindow is not "bold"
   TestAssert "the prompt is cleared", field "Prompt" of stack kWindow is empty
   TestAssert "the code can be inserted", the enabled of button "Insert" of stack kWindow
   TestDiagnostic field "Status" of stack kWindow
   TestAssert "the tokens are shown", field "Status" of stack kWindow contains "12 tokens in, 34 out"
   TestAssert "and what the answer took, under it", line -1 of field "Conversation" of stack kWindow contains "1 request" \
         and line -1 of field "Conversation" of stack kWindow contains "12 tokens in, 34 out"

   -- The key is never a preference
   put xtaTestPrefs() into tPrefs
   put false into tFound
   repeat for each element tValue in tPrefs
      if tValue contains "sk-from-env" then
         put true into tFound
      end if
   end repeat
   TestAssert "the key is not in the preferences", not tFound

   dispatch "xtaNewConversation" to stack kMain
   TestDiagnostic field "Conversation" of stack kWindow
   TestAssert "a new conversation, with the welcome", line 1 of field "Conversation" of stack kWindow is "What shall we make?" \
         and not ("You" is among the lines of field "Conversation" of stack kWindow) \
         and not (field "Conversation" of stack kWindow contains "end mouseUp")
   TestAssert "nothing to insert", not the enabled of button "Insert" of stack kWindow
end TestAskThroughTheWindow

-- While the assistant works, a row at the foot of the conversation says
-- what it does and for how long, its spinner turns, and the pill says it
-- is thinking; once it has answered the row goes, and the status line and
-- the conversation say what the answer took
on TestTheActivityRowWhileItWorks
   local tPort, tStatus
   put TestStartServer("200 OK", TestAnswer("Hello.")) into tPort
   TestOpenTheWindow "http://127.0.0.1:" & tPort
   TestAssert "no row before a question", not the visible of field "Activity" of stack kWindow \
         and not the visible of graphic "ActivitySpin" of stack kWindow
   -- The server takes its time, as a model does, and the spinner is
   -- looked at meanwhile
   put 1600 into sDelay
   put empty into sAngles
   send "xtaTestSample" to me in 100 milliseconds
   put "Hi" into field "Prompt" of stack kWindow
   dispatch "xtaSendPrompt" to stack kMain
   TestDiagnostic sDuring[1]["asked"]["activity"] && "/" && sDuring[1]["asked"]["status"] && "/" && \
         sDuring[1]["answered"]["time"] && "/" && the keys of sAngles
   TestAssert "the row shows while it waits", sDuring[1]["asked"]["shown"] is true
   TestAssert "saying what it waits for", sDuring[1]["asked"]["activity"] is "Waiting for test-model"
   TestAssert "the pill says it is thinking", sDuring[1]["asked"]["pill"] is "Thinking"
   TestAssert "the status line says whom it asks", sDuring[1]["asked"]["status"] is ("Asking test-model (127.0.0.1:" & tPort & ")")
   TestAssert "Send is Stop", sDuring[1]["asked"]["send"] is "Stop"
   -- How far the clock got by then depends on how fast the computer is
   -- (the tests run four at a time in CI): only that it went on is asked
   TestAssert "the clock reads minutes and seconds", matchText(sDuring[1]["asked"]["time"], "^[0-9]+:[0-5][0-9]$") \
         and matchText(sDuring[1]["answered"]["time"], "^[0-9]+:[0-5][0-9]$")
   TestAssert "and goes on while it waits", TestClockSeconds(sDuring[1]["asked"]["time"]) < TestClockSeconds(sDuring[1]["answered"]["time"])
   TestAssert "and the spinner turns", the number of elements of sAngles >= 3
   TestAssert "the row goes once it has answered", not the visible of field "Activity" of stack kWindow \
         and not the visible of graphic "ActivitySpin" of stack kWindow and not the visible of field "ActivityTime" of stack kWindow
   TestDiagnostic the rect of field "Conversation" of stack kWindow && "/" && the rect of graphic "ConversationPanel" of stack kWindow
   TestAssert "and the conversation has its room again", \
         item 4 of the rect of field "Conversation" of stack kWindow is (item 4 of the rect of graphic "ConversationPanel" of stack kWindow) - 6
   TestAssert "the pill is ready again", field "Pill" of stack kWindow is "Ready"
   put field "Status" of stack kWindow into tStatus
   TestDiagnostic tStatus
   -- At least the 1.6 s the server held its answer
   TestAssert "the status line says what it took", tStatus begins with "Answered in " and word 3 of tStatus is a number \
         and word 3 of tStatus >= 1.6 and word 4 of tStatus is "s" and tStatus contains "1 request" \
         and tStatus contains "5010 tokens in (99% read from the cache), 20 out"
   TestAssert "and so does the conversation, under the answer", line -1 of field "Conversation" of stack kWindow begins with (word 3 of tStatus && "s") \
         and the textSize of line -1 of field "Conversation" of stack kWindow is 10
end TestTheActivityRowWhileItWorks

-- Escape stops the assistant while it answers, as Stop does: the request
-- that is on its way is ended at once, and the question is back in the
-- prompt. (Until 0.2.9 the answer was waited for, and only the tools it
-- asked for were not used: TestStopWaitsWhereARequestCannotBeEnded.) With
-- nothing to stop, the key goes on.
on TestEscapeStopsIt
   local tPort, tCalls
   TestNeedsLibURL
   put "last_error" into tCalls[1]["name"]
   put "{}" into tCalls[1]["input"]
   put TestStartServer("200 OK", TestToolAnswer(tCalls)) into tPort
   TestQueueAnswer "200 OK", TestAnswer("Done.")
   TestOpenTheWindow "http://127.0.0.1:" & tPort
   dispatch "xtaEscape" to stack kMain
   TestAssert "nothing to stop: the key goes on", the result is false
   put true into sPressEscape
   put "What went wrong?" into field "Prompt" of stack kWindow
   dispatch "xtaSendPrompt" to stack kMain
   TestDiagnostic sDuring[1]["escaped"]["status"] && "/" && sDuring[1]["escaped"]["activity"]
   TestAssert "Escape asks it to stop", sDuring[1]["escaped"]["status"] is "Stopping..." \
         and sDuring[1]["escaped"]["activity"] is "Stopping"
   TestAssert "asked once", sServed is 1
   TestDiagnostic field "Conversation" of stack kWindow
   TestAssert "the answer was not waited for, and no tool was used", not (field "Conversation" of stack kWindow contains "last_error")
   TestAssert "the question is back in the prompt", field "Prompt" of stack kWindow is "What went wrong?"
   TestDiagnostic field "Status" of stack kWindow
   TestAssert "the status line says it was stopped", field "Status" of stack kWindow contains "you stopped it"
   TestAssert "Send is Send again", the label of button "Send" of stack kWindow is "Send" and the enabled of button "Send" of stack kWindow
   TestAssert "and the row is gone", not the visible of field "Activity" of stack kWindow
end TestEscapeStopsIt

-- With no conversation, the window welcomes the user, with questions to
-- begin with: one clicked goes into the prompt, to send or change
on TestTheWelcome
   local tText, tLine
   TestOpenTheWindow "http://127.0.0.1:1"
   put field "Conversation" of stack kWindow into tText
   TestDiagnostic tText
   TestAssert "it welcomes the user", line 1 of tText is "What shall we make?" \
         and the textStyle of line 1 of field "Conversation" of stack kWindow is "bold"
   TestAssert "saying what the assistant does", tText contains "new stacks" and tText contains "Nothing changes until you say yes."
   TestAssert "naming the language as OXT-Beyond does", tText contains "xTalk Script" and not (tText contains "LiveCode")
   put lineOffset("Try one of these:", tText) into tLine
   TestAssert "with questions to begin with", tLine > 0 \
         and the linkText of line tLine + 1 of field "Conversation" of stack kWindow is "example,1" \
         and the textStyle of line tLine + 1 of field "Conversation" of stack kWindow is "link" \
         and the linkText of line tLine + 4 of field "Conversation" of stack kWindow is "example,4"
   TestAssert "and how to send and stop", tText contains "Escape stops the assistant."
   TestAssert "the empty prompt says what to type", the visible of field "PromptHint" of stack kWindow \
         and line 1 of field "PromptHint" of stack kWindow is "Ask a question, or say what to build or fix" \
         and line 2 of field "PromptHint" of stack kWindow ends with "sends"
   dispatch "xtaConversationLink" to stack kMain with "example,2"
   TestAssert "a question clicked goes into the prompt", field "Prompt" of stack kWindow is line tLine + 2 of tText
   TestAssert "and the hint goes", not the visible of field "PromptHint" of stack kWindow
   -- Without changing stacks, the welcome and its questions only ask
   put empty into field "Prompt" of stack kWindow
   revIDESetPreference "cXTalkAssistant,build", false
   dispatch "xtaNewConversation" to stack kMain
   put field "Conversation" of stack kWindow into tText
   TestDiagnostic tText
   TestAssert "without changing stacks, it does not offer to", not (tText contains "new stacks") \
         and "How do I count the words in a field?" is among the lines of tText
   TestAssert "nor does the hint", line 1 of field "PromptHint" of stack kWindow is "Ask a question about xTalk Script" \
         and the visible of field "PromptHint" of stack kWindow
   TestAssert "and neither names LiveCode", tText contains "xTalk Script" and not (tText contains "LiveCode")
end TestTheWelcome

on TestGuideAndNotesAreSent
   local tPort, tDoc, tSystem, tBody
   put "# memory" & return & "[you]" & return & "- Builds for Linux only." & return into url ("file:" & sPrefsFolder & "/xTalk Assistant Memory.txt")
   put TestStartServer("200 OK", TestAnswer("Hello.")) into tPort
   TestOpenTheWindow "http://127.0.0.1:" & tPort
   put "Hi" into field "Prompt" of stack kWindow
   dispatch "xtaSendPrompt" to stack kMain
   put TestRequestBody() into tBody
   put xtaJsonParse(tBody) into tDoc
   put xtaJsonMember(tDoc, "system") into tSystem
   TestAssert "the guide goes first", xtaJsonText(xtaJsonGet(tSystem, "1/text")) begins with "# The xTalk Assistant's guide"
   TestAssert "marked for the cache", xtaJsonText(xtaJsonGet(tSystem, "1/cache_control/type")) is "ephemeral"
   TestAssert "then the user's notes", xtaJsonText(xtaJsonGet(tSystem, "2/text")) contains "- Builds for Linux only."
   TestDiagnostic field "Status" of stack kWindow
   TestAssert "what the cache saved is shown", field "Status" of stack kWindow contains "5010 tokens in (99% read from the cache)"
   TestAssert "the tools go with it", xtaJsonCount(xtaJsonMember(tDoc, "tools")) is 9 \
         and xtaJsonText(xtaJsonGet(tDoc, "tools/1/name")) is "lookup_dictionary" \
         and xtaJsonText(xtaJsonGet(tDoc, "tools/6/name")) is "make_changes" \
         and xtaJsonText(xtaJsonGet(tDoc, "tools/7/name")) is "run_code" \
         and xtaJsonText(xtaJsonGet(tDoc, "tools/8/name")) is "look_at_card" \
         and xtaJsonText(xtaJsonGet(tDoc, "tools/9/name")) is "save_stack"

   -- The short guide, for a small model, and no tools
   dispatch "xtaMoreMenuPick" to stack kMain with "Short Guide, No Tools (for small local models)"
   TestAssert "is ticked in the menu", "!cShort Guide, No Tools (for small local models)" is among the lines of the text of button "More" of stack kWindow
   put "Hi again" into field "Prompt" of stack kWindow
   dispatch "xtaSendPrompt" to stack kMain
   put xtaJsonParse(TestRequestBody()) into tDoc
   TestAssert "the short guide is sent instead", xtaJsonText(xtaJsonGet(tDoc, "system/1/text")) begins with "You are the xTalk Assistant"
   TestAssert "with no tools", xtaJsonType(xtaJsonMember(tDoc, "tools")) is "missing"
end TestGuideAndNotesAreSent

-- With one of the IDE's windows in front of the user's stack, the notes
-- about that stack still go with the question
on TestNotesOfTheStackBehindAnIDEWindow
   local tPort, tPath, tDoc
   put sPrefsFolder & "/xtaTestWork.livecode" into tPath
   put "[stack" && tPath & "]" & return & "- The log is in field Log." & return into url ("file:" & sPrefsFolder & "/xTalk Assistant Memory.txt")
   put TestStartServer("200 OK", TestAnswer("Hello.")) into tPort
   TestOpenTheWindow "http://127.0.0.1:" & tPort
   create stack "xtaTestWork"
   set the filename of stack "xtaTestWork" to tPath
   save stack "xtaTestWork"
   go stack "xtaTestWork"
   create stack "revXtaTestFront"
   go stack "revXtaTestFront"
   TestDiagnostic "topStack:" && the short name of the topStack & return & "openStacks:" && the openStacks
   TestAssert "an IDE window is in front", the short name of the topStack is "revXtaTestFront"
   put "Hi" into field "Prompt" of stack kWindow
   dispatch "xtaSendPrompt" to stack kMain
   put xtaJsonParse(TestRequestBody()) into tDoc
   TestDiagnostic xtaJsonText(xtaJsonGet(tDoc, "system/2/text"))
   TestAssert "the notes about the stack behind it go with the question", \
         xtaJsonText(xtaJsonGet(tDoc, "system/2/text")) contains "The log is in field Log."
   delete stack "revXtaTestFront"
   delete stack "xtaTestWork"
   delete file tPath
end TestNotesOfTheStackBehindAnIDEWindow

on TestCodeThatDoesNotCompileGoesBack
   local tPort, tBad, tGood, tBody
   put "Here:" & return & TestBlock("livecodescript", "on mouseUp" & return & "   put 1 inot tX" & return & "end mouseUp") into tBad
   put "Fixed:" & return & TestBlock("livecodescript", "on mouseUp" & return & "   beep" & return & "end mouseUp") into tGood
   put TestStartServer("200 OK", TestAnswer(tBad)) into tPort
   TestQueueAnswer "200 OK", TestAnswer(tGood)
   TestOpenTheWindow "http://127.0.0.1:" & tPort
   put "Write a mouseUp handler" into field "Prompt" of stack kWindow
   dispatch "xtaSendPrompt" to stack kMain
   TestAssert "asked twice", sServed is 2
   put TestBodyOf(sRequests[2]) into tBody
   TestDiagnostic tBody
   TestAssert "the second time with the errors", tBody contains "Compile check:" and tBody contains "line 2, column 8"
   TestAssert "after the first answer", tBody contains "inot"
   TestDiagnostic field "Conversation" of stack kWindow
   TestAssert "the check is shown as a turn", "Compile check" is among the lines of field "Conversation" of stack kWindow
   TestAssert "the corrected answer is shown", field "Conversation" of stack kWindow contains "Fixed:"
   TestAssert "and that it compiles", "Compile check: the code compiles." is among the lines of field "Conversation" of stack kWindow
   TestAssert "the tokens of both rounds", field "Status" of stack kWindow contains "10020 tokens in (99% read from the cache), 40 out"
   TestAssert "the corrected code can be inserted", the enabled of button "Insert" of stack kWindow
   TestAssert "Send is Send again", the label of button "Send" of stack kWindow is "Send"
end TestCodeThatDoesNotCompileGoesBack

on TestFixRoundsRunOut
   local tPort, tBad
   put TestBlock("livecodescript", "on mouseUp" & return & "   put 1 inot tX" & return & "end mouseUp") into tBad
   put TestStartServer("200 OK", TestAnswer(tBad)) into tPort
   TestQueueAnswer "200 OK", TestAnswer(TestBlock("livecodescript", "on mouseUp" & return & "   put 2 inot tX" & return & "end mouseUp"))
   TestQueueAnswer "200 OK", TestAnswer(TestBlock("livecodescript", "on mouseUp" & return & "   put 3 inot tX" & return & "end mouseUp"))
   TestOpenTheWindow "http://127.0.0.1:" & tPort
   revIDESetPreference "cXTalkAssistant,fixRounds", 2
   put "Write a mouseUp handler" into field "Prompt" of stack kWindow
   dispatch "xtaSendPrompt" to stack kMain
   TestAssert "two rounds of corrections at most", sServed is 3
   TestDiagnostic field "Status" of stack kWindow
   TestAssert "the status says the code does not compile", field "Status" of stack kWindow contains "does not compile"

   -- The same code again ends it at once
   put TestStartServer("200 OK", TestAnswer(tBad)) into tPort
   revIDESetPreference "cXTalkAssistant,baseUrl,anthropic", "http://127.0.0.1:" & tPort
   revIDESetPreference "cXTalkAssistant,fixRounds", 5
   put "Again" into field "Prompt" of stack kWindow
   dispatch "xtaSendPrompt" to stack kMain
   TestAssert "the same code twice is not sent back again", sServed is 2

   -- No rounds: checked, and nothing sent back
   put TestStartServer("200 OK", TestAnswer(tBad)) into tPort
   revIDESetPreference "cXTalkAssistant,baseUrl,anthropic", "http://127.0.0.1:" & tPort
   revIDESetPreference "cXTalkAssistant,fixRounds", 0
   put "Once more" into field "Prompt" of stack kWindow
   dispatch "xtaSendPrompt" to stack kMain
   TestAssert "no rounds: asked once", sServed is 1
   TestAssert "and the check is shown", line -2 of field "Conversation" of stack kWindow begins with "Compile check: the code does not compile"
end TestFixRoundsRunOut

on TestOnlyXTalkIsInserted
   local tPort, tText, tAt
   put TestStartServer("200 OK", TestAnswer(TestBlock("livecodescript", "on mouseUp" & return & "   beep" & return & "end mouseUp"))) into tPort
   TestQueueAnswer "200 OK", TestAnswer("In Python:" & return & TestBlock("python", "print(1)") & return & \
         TestBlock("livecodebuilder", "public handler f()" & return & "end handler"))
   TestOpenTheWindow "http://127.0.0.1:" & tPort
   put "Beep" into field "Prompt" of stack kWindow
   dispatch "xtaSendPrompt" to stack kMain
   TestAssert "code to insert", the enabled of button "Insert" of stack kWindow
   put "Print 1" into field "Prompt" of stack kWindow
   dispatch "xtaSendPrompt" to stack kMain
   TestAssert "asked once more (other languages are not compiled)", sServed is 2
   TestAssert "nothing to insert from the latest answer", not the enabled of button "Insert" of stack kWindow
   put field "Conversation" of stack kWindow into tText
   TestDiagnostic tText
   put lineOffset("Print 1", tText) into tAt
   TestAssert "the code of the latest answer is shown", tAt > 0 and line tAt to -1 of tText contains "print(1)" \
         and line tAt to -1 of tText contains "end handler"
   TestAssert "no compile check is shown for it", not (line tAt to -1 of tText contains "Compile check")
end TestOnlyXTalkIsInserted

-- An answer is laid out as its Markdown says: a heading, bold, italics,
-- `code`, a list and a link; each block of code under a header that names
-- its language, with Copy, and Insert for xTalk alone
on TestAnAnswerIsLaidOut
   local tPort, tAnswer, tText, tLine, tHeader, tClipboard
   put "## Counting words" & return & return & \
         "Use **the number of words** of a field, and `put` the count:" & return & return & \
         "- one *line*" & return & "- two" & return & return & \
         TestBlock("livecodescript", "on mouseUp" & return & "   put the number of words of field 1 into field 2" & return & "end mouseUp") & return & return & \
         "In Python it is:" & return & return & TestBlock("python", "len(s.split())") & return & return & \
         "See [the Dictionary](https://example.com/dict)." into tAnswer
   put TestStartServer("200 OK", TestAnswer(tAnswer)) into tPort
   TestOpenTheWindow "http://127.0.0.1:" & tPort
   put "How do I count words?" into field "Prompt" of stack kWindow
   dispatch "xtaSendPrompt" to stack kMain
   put field "Conversation" of stack kWindow into tText
   TestDiagnostic tText
   put lineOffset("Counting words", tText) into tLine
   TestAssert "the heading, bold and larger", tLine > 0 and line tLine of tText is "Counting words" \
         and the textStyle of line tLine of field "Conversation" of stack kWindow is "bold" \
         and the textSize of line tLine of field "Conversation" of stack kWindow > 12
   TestAssert "no Markdown marks are left", not (tText contains "**") and not (tText contains "## ") and not (tText contains "`")
   put lineOffset("Use the number of words", tText) into tLine
   TestAssert "bold", tLine > 0 and the textStyle of word 2 to 5 of line tLine of field "Conversation" of stack kWindow is "bold"
   TestAssert "code in the text, in the code's face", \
         the textFont of word 10 of line tLine of field "Conversation" of stack kWindow is not empty \
         and the textFont of word 1 of line tLine of field "Conversation" of stack kWindow is empty
   put lineOffset("one line", tText) into tLine
   TestAssert "a list, with italics", tLine > 0 and the listStyle of line tLine of field "Conversation" of stack kWindow is "disc" \
         and the textStyle of word 2 of line tLine of field "Conversation" of stack kWindow is "italic"
   put lineOffset("xTalk Script", tText) into tHeader
   TestAssert "the code has a header that names it", tHeader > 0 and line tHeader + 1 of tText is "on mouseUp" \
         and word 1 to 2 of line tHeader of tText is "xTalk Script"
   TestAssert "as OXT-Beyond names it, though the block is marked livecodescript", not (tText contains "LiveCode")
   TestAssert "with Copy and Insert", word -2 of line tHeader of tText is "Copy" and word -1 of line tHeader of tText is "Insert" \
         and the linkText of word -2 of line tHeader of field "Conversation" of stack kWindow is "copy,2,1" \
         and the linkText of word -1 of line tHeader of field "Conversation" of stack kWindow is "insert,2,1"
   TestAssert "its lines in the code's face", the textFont of line tHeader + 1 of field "Conversation" of stack kWindow is not empty
   TestAssert "xTalk in Learn's colours", the foregroundColor of word 1 of line tHeader + 1 of field "Conversation" of stack kWindow is "196,181,253" \
         and the foregroundColor of word 2 of line tHeader + 1 of field "Conversation" of stack kWindow is "226,232,240"
   put 0 into tHeader
   repeat with tLine = 1 to the number of lines of tText
      if word 1 of line tLine of tText is "Python" then
         put tLine into tHeader
      end if
   end repeat
   TestAssert "other languages: Copy alone", tHeader > 0 and word -1 of line tHeader of tText is "Copy" \
         and the linkText of word -1 of line tHeader of field "Conversation" of stack kWindow is "copy,2,2" \
         and line tHeader + 1 of tText is "len(s.split())"
   put lineOffset("See the Dictionary.", tText) into tLine
   TestAssert "a link", tLine > 0 and the linkText of word 2 of line tLine of field "Conversation" of stack kWindow is "url,https://example.com/dict" \
         and the textStyle of word 2 of line tLine of field "Conversation" of stack kWindow is "link"
   TestAssert "the compile check after it", "Compile check: the code compiles." is among the lines of tText

   -- Copy puts the code on the clipboard, where the clipboard can be read
   -- (not in the tests' headless runs on Linux)
   put TestClipboardWorks() into tClipboard
   dispatch "xtaConversationLink" to stack kMain with "copy,2,1"
   TestDiagnostic field "Status" of stack kWindow
   TestAssert "Copy says it copied", field "Status" of stack kWindow is "Copied the code to the clipboard."
   if tClipboard then
      TestAssert "the code is on the clipboard", the clipboardData["text"] is \
            ("on mouseUp" & return & "   put the number of words of field 1 into field 2" & return & "end mouseUp")
   end if
   -- An Insert over code that is not xTalk does nothing, and a link to a
   -- block that is not there either
   dispatch "xtaConversationLink" to stack kMain with "insert,2,2"
   dispatch "xtaConversationLink" to stack kMain with "copy,2,9"
   TestAssert "nothing else is copied", field "Status" of stack kWindow is "Copied the code to the clipboard."
end TestAnAnswerIsLaidOut

on TestNotesToRemember
   local tPort, tMemory, tLine, tFound
   put TestStartServer("200 OK", TestAnswer("Noted." & return & TestBlock("memory", "you: Builds for Windows only." & return & "you: Likes short answers."))) into tPort
   TestOpenTheWindow "http://127.0.0.1:" & tPort
   put "I only build for Windows" into field "Prompt" of stack kWindow
   dispatch "xtaSendPrompt" to stack kMain
   TestDiagnostic field "Conversation" of stack kWindow
   TestAssert "the memory block is not shown", not (field "Conversation" of stack kWindow contains "```memory")
   put 0 into tFound
   repeat with tLine = 1 to the number of lines of field "Conversation" of stack kWindow
      if line tLine of field "Conversation" of stack kWindow begins with "Note to keep about you: Builds for Windows only." then
         put tLine into tFound
      end if
   end repeat
   TestAssert "the note is shown", tFound > 0
   TestAssert "with Remember and Dismiss as links", the textStyle of the last word of line tFound of field "Conversation" of stack kWindow is "link" \
         and the linkText of word -2 of line tFound of field "Conversation" of stack kWindow is "remember,2,1"
   TestAssert "nothing is kept yet", there is not a file (sPrefsFolder & "/xTalk Assistant Memory.txt")

   dispatch "xtaNoteClicked" to stack kMain with "remember,2,1"
   put xtaMemoryLoad(sPrefsFolder & "/xTalk Assistant Memory.txt") into tMemory
   TestAssert "Remember keeps it", tMemory["you"] is "Builds for Windows only."
   TestAssert "and says so", field "Conversation" of stack kWindow contains "Remembered about you: Builds for Windows only."
   dispatch "xtaNoteClicked" to stack kMain with "dismiss,2,2"
   TestAssert "Dismiss drops it", not (field "Conversation" of stack kWindow contains "Likes short answers")
   put xtaMemoryLoad(sPrefsFolder & "/xTalk Assistant Memory.txt") into tMemory
   TestAssert "and keeps nothing", tMemory["you"] is "Builds for Windows only."
   dispatch "xtaNoteClicked" to stack kMain with "remember,2,2"
   put xtaMemoryLoad(sPrefsFolder & "/xTalk Assistant Memory.txt") into tMemory
   TestAssert "a dismissed note cannot be kept after all", tMemory["you"] is "Builds for Windows only."
end TestNotesToRemember

-- Models fills the model menu and, with no model chosen yet, chooses the
-- one the provider's list suggests (0.2.5-rc.3 chose none, and Send only
-- said to choose one)
-- Opened with no model chosen (as after 0.2.5-rc.3, whose window stayed
-- with an empty model menu), the window asks for the models and chooses
-- one; before that the menu offers the suggested ones
on TestModelsChoosesAModel
   local tPort, tPrefs
   TestOpenTheWindow "http://127.0.0.1:1"
   TestAssert "the suggested models before the list", the text of button "Model" of stack kWindow is \
         ("claude-sonnet-5-6" & return & "claude-opus-5-6" & return & "claude-haiku-5-5" & return & "claude-fable-5-2")
   put TestStartServer("200 OK", TestModelList()) into tPort
   TestOpenTheWindowWithoutAModel "http://127.0.0.1:" & tPort
   TestDiagnostic sRequest
   TestAssert "asked for the models", sServed is 1 and sRequest begins with "GET /v1/models"
   -- (by family, Sonnet first, as the suggestions are ordered: up to 0.2.9
   -- models the suggestions did not name came in alphabetical order)
   TestAssert "the menu lists them, by family", the text of button "Model" of stack kWindow is \
         ("claude-sonnet-9" & return & "claude-opus-9" & return & "claude-haiku-9")
   TestAssert "the newest Sonnet is chosen", the label of button "Model" of stack kWindow is "claude-sonnet-9"
   put xtaTestPrefs() into tPrefs
   TestAssert "and kept", tPrefs["cXTalkAssistant,model,anthropic"] is "claude-sonnet-9"
   TestDiagnostic field "Status" of stack kWindow
   TestAssert "the status line says which", field "Status" of stack kWindow contains "Using claude-sonnet-9"
   TestAssert "Send is Send again", the label of button "Send" of stack kWindow is "Send" and the enabled of button "Models" of stack kWindow

   -- A model the user chose stays chosen
   revIDESetPreference "cXTalkAssistant,model,anthropic", "claude-opus-9"
   dispatch "xtaChooseModels" to stack kMain
   TestAssert "the user's model stays", the label of button "Model" of stack kWindow is "claude-opus-9"

   -- Another provider: its models are not those
   dispatch "xtaSetProviderByName" to stack kMain with "OpenAI (or compatible)"
   TestAssert "the other provider is shown", the label of button "Provider" of stack kWindow is "OpenAI (or compatible)"
   TestAssert "the model menu offers its suggestions", the text of button "Model" of stack kWindow is \
         ("gpt-6.1-sol" & return & "gpt-6-astra" & return & "gpt-6-luna")
   dispatch "xtaSetProviderByName" to stack kMain with "Anthropic"
   TestAssert "back to Anthropic, with its model", the label of button "Model" of stack kWindow is "claude-opus-9"
   TestAssert "and its list", the text of button "Model" of stack kWindow is \
         ("claude-sonnet-9" & return & "claude-opus-9" & return & "claude-haiku-9")
end TestModelsChoosesAModel

-- Send with no model chosen asks for the models first and uses the one the
-- list suggests
on TestSendChoosesAModel
   local tPort
   put TestStartServer("200 OK", TestModelList()) into tPort
   TestQueueAnswer "200 OK", TestAnswer("Hello.")
   TestOpenTheWindow "http://127.0.0.1:" & tPort
   revIDESetPreference "cXTalkAssistant,model,anthropic", empty
   set the label of button "Model" of stack kWindow to empty
   put "Say hello" into field "Prompt" of stack kWindow
   dispatch "xtaSendPrompt" to stack kMain
   TestDiagnostic sRequests[1] & return & "---" & return & sRequests[2]
   TestAssert "two requests", sServed is 2
   TestAssert "first the models", sRequests[1] begins with "GET /v1/models"
   TestAssert "then the question", sRequests[2] begins with "POST /v1/messages"
   TestAssert "with the model the list suggests", TestBodyOf(sRequests[2]) contains (TestQ("model") & ":" & TestQ("claude-sonnet-9"))
   TestAssert "the answer is shown", field "Conversation" of stack kWindow contains "Hello."
   TestAssert "the model is shown", the label of button "Model" of stack kWindow is "claude-sonnet-9"
end TestSendChoosesAModel

on TestMoreMenu
   TestOpenTheWindow "http://127.0.0.1:1"
   TestDiagnostic the text of button "More" of stack kWindow
   TestAssert "Memory", "Memory..." is among the lines of the text of button "More" of stack kWindow
   TestAssert "Settings", "Settings..." is among the lines of the text of button "More" of stack kWindow
   TestAssert "the key, in the Settings", "Set API Key..." is among the lines of the text of button "More" of stack kWindow
   TestAssert "the fix rounds and the base URL moved to the Settings", \
         not ("Fix Rounds..." is among the lines of the text of button "More" of stack kWindow) \
         and not ("Base URL..." is among the lines of the text of button "More" of stack kWindow)
   TestAssert "the short guide, not ticked", "!nShort Guide, No Tools (for small local models)" is among the lines of the text of button "More" of stack kWindow
   TestAssert "Explain the Last Error", "Explain the Last Error" is among the lines of the text of button "More" of stack kWindow
   TestAssert "Explain the Open Script", "Explain the Open Script" is among the lines of the text of button "More" of stack kWindow
   TestAssert "Copy the Conversation, once there is one", "(Copy the Conversation" is among the lines of the text of button "More" of stack kWindow
end TestMoreMenu

-- More > Copy the Conversation: who said what, as Markdown, what the
-- tools did and the answer after them in one block, as in the window
on TestCopyTheConversation
   local tPort, tCalls, tClipboard, tText
   put "lookup_dictionary" into tCalls[1]["name"]
   put "{" & TestQ("term") & ":" & TestQ("put") & "}" into tCalls[1]["input"]
   put TestStartServer("200 OK", TestToolAnswer(tCalls)) into tPort
   TestQueueAnswer "200 OK", TestAnswer("It places a value.")
   TestOpenTheWindow "http://127.0.0.1:" & tPort
   put "What does put do?" into field "Prompt" of stack kWindow
   dispatch "xtaSendPrompt" to stack kMain
   TestAssert "it can be copied now", "Copy the Conversation" is among the lines of the text of button "More" of stack kWindow
   put TestClipboardWorks() into tClipboard
   dispatch "xtaMoreMenuPick" to stack kMain with "Copy the Conversation"
   TestAssert "the status line says so", field "Status" of stack kWindow is "Copied the conversation to the clipboard."
   if tClipboard then
      put the clipboardData["text"] into tText
      TestDiagnostic tText
      TestAssert "as Markdown", tText begins with ("### You" & return & return & "What does put do?" & return & return & "### xTalk Assistant") \
            and tText contains ("- *Looked up" && quote & "put" & quote && "in the Dictionary*") and tText contains "It places a value."
      TestAssert "the tools and the answer in one block", TestCount(tText, "### xTalk Assistant") is 1
   end if
end TestCopyTheConversation

on TestUnloadTakesItAllAway
   TestOpenTheWindow "http://127.0.0.1:1"
   TestAssert "the window is open", there is a stack kWindow
   TestAssert "the error hook is in the message path", the long id of stack kErrorHook is among the lines of the frontScripts
   -- What the IDE sends when it unloads the extension
   send "extensionFinalize" to stack kMain
   TestAssert "the window is gone", there is not a stack kWindow
   TestAssert "the core is no longer in use", not (kCore is among the lines of the stacksInUse)
   TestAssert "the compile check's stack is gone", there is not a stack "revXTalkAssistantCheck"
   TestAssert "the error hook is gone", there is not a stack kErrorHook and not (the frontScripts contains "xtalkassistant-errors")
end TestUnloadTakesItAllAway

--------------------------------------------------------------------------------
-- The Settings dialog. It is modal, and outside the IDE "modal" returns at
-- once, so the tests take the steps before and after its modal loop
-- (xtaSettingsPrepare, xtaSettingsDone) and click in it between them.

-- Everything is set in one place: what does not check out keeps the dialog
-- open and says why; Get Models fills the model menu with the dialog's key
-- and base URL; Save keeps it all, the key only in memory
on TestSettingsKeepEverything
   local tPort, tPrefs, tKey, tBody
   put TestStartServer("200 OK", TestModelList()) into tPort
   TestQueueAnswer "200 OK", TestAnswer("Hello.")
   TestOpenTheWindow "http://127.0.0.1:1"
   dispatch "xtaSettingsPrepare" to stack kMain with empty
   TestAssert "the dialog is built", there is a stack kSettings
   TestDiagnostic the width of stack kSettings && "by" && the height of stack kSettings
   TestAssert "it fits a 720p screen", the width of stack kSettings <= 1200 and the height of stack kSettings <= 640
   TestAssert "with what is set", field "Base URL" of stack kSettings is "http://127.0.0.1:1" \
         and the label of button "Model" of stack kSettings is "test-model" and field "Fix Rounds" of stack kSettings is 5
   TestAssert "and says where the key comes from", field "Key Note" of stack kSettings begins with "The key in the environment variable ANTHROPIC_API_KEY is used."
   TestAssert "the notes say what an empty number means", \
         field "Max Tokens Note" of stack kSettings is "tokens (empty: 16000 for Anthropic; OpenAI's model decides)" \
         and field "Timeout Note" of stack kSettings is "seconds (10 to 3600; empty: 600, more for a long answer)"
   -- As pasted: with spaces and a line break around it
   put "  sk-ant-typed-1234  " & return into field "Key" of stack kSettings
   put "http://127.0.0.1:" & tPort into field "Base URL" of stack kSettings
   put "lots" into field "Max Tokens" of stack kSettings
   send "mouseUp 1" to button "Save" of stack kSettings
   TestAssert "a number that is not one keeps the dialog open", there is a stack kSettings and the visible of stack kSettings is false
   TestDiagnostic field "Result" of stack kSettings
   TestAssert "and says why", field "Result" of stack kSettings contains "longest answer"
   put 2048 into field "Max Tokens" of stack kSettings
   put 3 into field "Fix Rounds" of stack kSettings
   put 60 into field "Timeout" of stack kSettings
   set the hilite of button "Include" of stack kSettings to false
   set the hilite of button "Tools" of stack kSettings to false
   send "mouseUp 1" to button "Get Models" of stack kSettings
   TestDiagnostic field "Result" of stack kSettings
   TestAssert "Get Models fills the menu", the text of button "Model" of stack kSettings is \
         ("claude-sonnet-9" & return & "claude-opus-9" & return & "claude-haiku-9")
   TestAssert "and says the key works", field "Result" of stack kSettings contains "listed 3 models"
   TestAssert "with the key typed", TestRequestHeader("x-api-key") is "sk-ant-typed-1234"
   set the label of button "Model" of stack kSettings to "claude-opus-9"
   send "mouseUp 1" to button "Save" of stack kSettings
   dispatch function "xtaSettingsDone" to stack kMain
   TestAssert "saved", the result is true
   TestAssert "the dialog is gone", there is not a stack kSettings
   put xtaTestPrefs() into tPrefs
   TestAssert "the base URL is kept", tPrefs["cXTalkAssistant,baseUrl,anthropic"] is ("http://127.0.0.1:" & tPort)
   TestAssert "the model", tPrefs["cXTalkAssistant,model,anthropic"] is "claude-opus-9"
   TestAssert "the longest answer, the fix rounds and the wait", tPrefs["cXTalkAssistant,maxTokens"] is 2048 \
         and tPrefs["cXTalkAssistant,fixRounds"] is 3 and tPrefs["cXTalkAssistant,timeout"] is 60
   TestAssert "the boxes", tPrefs["cXTalkAssistant,includeScript"] is false and tPrefs["cXTalkAssistant,tools"] is false \
         and tPrefs["cXTalkAssistant,shortGuide"] is false
   repeat for each key tKey in tPrefs
      TestAssert "the key is not a preference:" && tKey, not (tPrefs[tKey] contains "sk-ant-typed")
   end repeat
   TestAssert "the window shows the model", the label of button "Model" of stack kWindow is "claude-opus-9"
   TestAssert "and the list", the text of button "Model" of stack kWindow is ("claude-sonnet-9" & return & "claude-opus-9" & return & "claude-haiku-9")
   TestAssert "and the box", not the hilite of button "Include" of stack kWindow
   put "Say hello" into field "Prompt" of stack kWindow
   dispatch "xtaSendPrompt" to stack kMain
   TestAssert "asked", sServed is 2
   TestAssert "with the key", TestRequestHeader("x-api-key") is "sk-ant-typed-1234"
   put TestRequestBody() into tBody
   TestAssert "with the longest answer", tBody contains (TestQ("max_tokens") & ":2048")
   TestAssert "and no tools", not (tBody contains TestQ("tools"))
end TestSettingsKeepEverything

-- The context length a local model is loaded with: empty unless the user
-- sets it (so nothing changes for anyone who does not), checked, kept, and
-- shown again
on TestSettingsContextLength
   local tPrefs
   TestOpenTheWindow "http://127.0.0.1:1"
   dispatch "xtaSettingsPrepare" to stack kMain with empty
   TestAssert "the dialog is built", there is a stack kSettings
   TestAssert "empty unless set", field "Context Length" of stack kSettings is empty
   TestAssert "the note says what empty means", field "Context Length Note" of stack kSettings contains "empty: as LM Studio loads it"
   put "100" into field "Context Length" of stack kSettings
   send "mouseUp 1" to button "Save" of stack kSettings
   TestDiagnostic field "Result" of stack kSettings
   TestAssert "too little keeps the dialog open and says why", there is a stack kSettings \
         and field "Result" of stack kSettings contains "context length"
   put "lots" into field "Context Length" of stack kSettings
   send "mouseUp 1" to button "Save" of stack kSettings
   TestAssert "not a number neither", there is a stack kSettings and field "Result" of stack kSettings contains "context length"
   put " 16384 " into field "Context Length" of stack kSettings
   send "mouseUp 1" to button "Save" of stack kSettings
   dispatch function "xtaSettingsDone" to stack kMain
   TestAssert "saved", the result is true
   put xtaTestPrefs() into tPrefs
   TestAssert "kept", tPrefs["cXTalkAssistant,contextLength"] is 16384
   dispatch "xtaSettingsPrepare" to stack kMain with empty
   TestAssert "shown again", field "Context Length" of stack kSettings is 16384
   put empty into field "Context Length" of stack kSettings
   send "mouseUp 1" to button "Save" of stack kSettings
   dispatch function "xtaSettingsDone" to stack kMain
   put xtaTestPrefs() into tPrefs
   TestAssert "and emptied again", tPrefs["cXTalkAssistant,contextLength"] is empty
end TestSettingsContextLength

-- A key pasted in the dialog (where 0.2.5-rc.3's dialog dropped it) is the
-- one used, the dialog shows only its end afterwards, and Forget Key
-- forgets it; the other provider's settings are its own
on TestSettingsForAKey
   local tPort
   revIDESetPreference "cXTalkAssistant,enabled", true
   revIDESetPreference "cXTalkAssistant,provider", "anthropic"
   put TestStartServer("200 OK", TestModelList()) into tPort
   -- With a base URL (which may need no key) and a model, opening the
   -- window asks nothing; without them it would ask for the key in the
   -- dialog, whose modal loop the tests cannot take
   revIDESetPreference "cXTalkAssistant,baseUrl,anthropic", "http://127.0.0.1:" & tPort
   revIDESetPreference "cXTalkAssistant,model,anthropic", "test-model"
   dispatch "xtalkAssistantMenuPick" to stack kMain
   TestAssert "the window is open", there is a stack kWindow and there is not a stack kSettings
   TestAssert "nothing was asked of the provider", sServed is 0
   revIDESetPreference "cXTalkAssistant,baseUrl,anthropic", empty
   revIDESetPreference "cXTalkAssistant,model,anthropic", empty
   dispatch "xtaSettingsPrepare" to stack kMain with "Key"
   TestAssert "it asks for the key", field "Key Note" of stack kSettings begins with "Paste your Anthropic API key here."
   TestAssert "with the caret to go in its field", the cFocus of stack kSettings is "Key"
   TestAssert "the suggested models", line 2 of the text of button "Model" of stack kSettings is "claude-opus-5-6"
   put "sk-ant-pasted-5678" into field "Key" of stack kSettings
   put "http://127.0.0.1:" & tPort into field "Base URL" of stack kSettings
   -- The other provider: its own fields, and back
   dispatch "menuPick" to button "Provider" of stack kSettings with "OpenAI (or compatible)"
   TestAssert "the other provider's key is not this one", field "Key" of stack kSettings is empty \
         and field "Base URL" of stack kSettings is empty
   TestAssert "nor its models", line 1 of the text of button "Model" of stack kSettings is "gpt-6.1-sol"
   dispatch "menuPick" to button "Provider" of stack kSettings with "Anthropic"
   TestAssert "what was typed is kept", field "Key" of stack kSettings is "sk-ant-pasted-5678"
   send "mouseUp 1" to button "Save" of stack kSettings
   dispatch function "xtaSettingsDone" to stack kMain
   TestAssert "saved", the result is true
   dispatch "xtaChooseModels" to stack kMain
   TestAssert "the models are asked for with it", sServed is 1 and TestRequestHeader("x-api-key") is "sk-ant-pasted-5678"
   TestAssert "and one chosen", the label of button "Model" of stack kWindow is "claude-sonnet-9"
   dispatch "xtaSettingsPrepare" to stack kMain with empty
   TestAssert "only its end is shown", field "Key" of stack kSettings is empty \
         and field "Key Note" of stack kSettings begins with ("A key is set, ending in" && quote & "5678" & quote)
   send "mouseUp 1" to button "Forget Key" of stack kSettings
   TestAssert "Forget Key forgets it", field "Key Note" of stack kSettings begins with "Paste your Anthropic API key here."
   send "mouseUp 1" to button "Cancel" of stack kSettings
   dispatch function "xtaSettingsDone" to stack kMain
   TestAssert "Cancel saves nothing", the result is false
   TestAssert "the status line says there is no key", field "Status" of stack kWindow contains "no API key yet (More > Settings...)"
end TestSettingsForAKey

-- Local, in the dialog: a server on this computer (LM Studio's here) on
-- OpenAI's API, at its address, with no key and none of OpenAI's models;
-- what was typed for the provider shown before is kept, and nothing is
-- kept until Save
on TestSettingsLocalServer
   local tPrefs, tResult
   revIDESetPreference "cXTalkAssistant,enabled", true
   revIDESetPreference "cXTalkAssistant,provider", "anthropic"
   revIDESetPreference "cXTalkAssistant,baseUrl,anthropic", empty
   revIDESetPreference "cXTalkAssistant,baseUrl,openai", empty
   revIDESetPreference "cXTalkAssistant,model,openai", empty
   dispatch "xtaSettingsPrepare" to stack kMain with empty
   TestAssert "the dialog offers the local servers", the text of button "Local" of stack kSettings is \
         ("LM Studio (localhost:1234)" & return & "Ollama (localhost:11434)" & return & "llama.cpp (localhost:8080)" & return & \
         "Jan (localhost:1337)" & return & "vLLM (localhost:8000)" & return & "KoboldCpp (localhost:5001)")
   TestAssert "and says what Local is for", field "Base URL Note" of stack kSettings contains "Local switches to a model on this computer"
   put "sk-ant-typed-local" into field "Key" of stack kSettings
   -- Nothing listens on LM Studio's port here (if something does, it lists
   -- its models): Get Models says what to try
   dispatch "menuPick" to button "Local" of stack kSettings with "LM Studio (localhost:1234)"
   TestAssert "OpenAI's API", the label of button "Provider" of stack kSettings is "OpenAI (or compatible)"
   TestAssert "at LM Studio's address", field "Base URL" of stack kSettings is "http://localhost:1234/v1"
   TestAssert "with no key", field "Key" of stack kSettings is empty
   put field "Result" of stack kSettings into tResult
   TestDiagnostic tResult
   TestAssert "the server was asked for its models", tResult contains "Is the server running?" or tResult contains "listed"
   TestAssert "and none of OpenAI's is offered", not (the text of button "Model" of stack kSettings contains "gpt-6") \
         and not (the label of button "Model" of stack kSettings contains "gpt-6")
   dispatch "menuPick" to button "Local" of stack kSettings with "Ollama (localhost:11434)"
   TestAssert "Ollama's address", field "Base URL" of stack kSettings is "http://localhost:11434/v1"
   dispatch "menuPick" to button "Provider" of stack kSettings with "Anthropic"
   TestAssert "what was typed for Anthropic is kept", field "Key" of stack kSettings is "sk-ant-typed-local" \
         and field "Base URL" of stack kSettings is empty
   send "mouseUp 1" to button "Cancel" of stack kSettings
   dispatch function "xtaSettingsDone" to stack kMain
   put xtaTestPrefs() into tPrefs
   TestAssert "Cancel keeps no base URL", tPrefs["cXTalkAssistant,baseUrl,openai"] is empty \
         and tPrefs["cXTalkAssistant,provider"] is "anthropic"
end TestSettingsLocalServer

-- Services, in the dialog: an online service on OpenAI's API, at its
-- address; a key typed for OpenAI is not sent to it, and is forgotten at
-- Save unless another is pasted; with no key, it is not asked for its
-- models and the dialog says where to make one
on TestSettingsOnlineService
   local tPrefs, tResult
   revIDESetPreference "cXTalkAssistant,enabled", true
   revIDESetPreference "cXTalkAssistant,provider", "openai"
   revIDESetPreference "cXTalkAssistant,baseUrl,openai", empty
   revIDESetPreference "cXTalkAssistant,model,openai", "gpt-6.1-sol"
   dispatch "xtaSettingsPrepare" to stack kMain with empty
   TestAssert "the dialog offers the services", line 1 of the text of button "Services" of stack kSettings is "OpenRouter" \
         and "Groq" is among the lines of the text of button "Services" of stack kSettings \
         and "Google Gemini" is among the lines of the text of button "Services" of stack kSettings
   TestAssert "and says what Services is for", field "Base URL Note" of stack kSettings contains "from Services"
   put "sk-openai-typed-9999" into field "Key" of stack kSettings
   send "mouseUp 1" to button "Save" of stack kSettings
   dispatch function "xtaSettingsDone" to stack kMain
   dispatch "xtaSettingsPrepare" to stack kMain with empty
   TestAssert "OpenAI's key is set", field "Key Note" of stack kSettings begins with "A key is set"
   dispatch "menuPick" to button "Services" of stack kSettings with "Groq"
   TestAssert "OpenAI's API", the label of button "Provider" of stack kSettings is "OpenAI (or compatible)"
   TestAssert "at Groq's address", field "Base URL" of stack kSettings is "https://api.groq.com/openai/v1"
   TestAssert "without OpenAI's key", field "Key" of stack kSettings is empty \
         and field "Key Note" of stack kSettings begins with "Paste your Groq API key here."
   TestAssert "nor its model", the label of button "Model" of stack kSettings is empty
   put field "Result" of stack kSettings into tResult
   TestDiagnostic tResult
   TestAssert "says where to make a key", tResult contains "console.groq.com/keys" and tResult contains "Get Models"
   send "mouseUp 1" to button "Save" of stack kSettings
   dispatch function "xtaSettingsDone" to stack kMain
   TestAssert "saved", the result is true
   put xtaTestPrefs() into tPrefs
   TestAssert "the base URL is kept", tPrefs["cXTalkAssistant,baseUrl,openai"] is "https://api.groq.com/openai/v1"
   dispatch "xtaSettingsPrepare" to stack kMain with empty
   TestAssert "and OpenAI's key is forgotten", field "Key Note" of stack kSettings begins with "Paste your"
   -- A key typed for one service does not go to another
   put "gsk-typed-1234" into field "Key" of stack kSettings
   dispatch "menuPick" to button "Services" of stack kSettings with "Mistral"
   TestAssert "another service's key goes too", field "Key" of stack kSettings is empty \
         and field "Base URL" of stack kSettings is "https://api.mistral.ai/v1"
   send "mouseUp 1" to button "Cancel" of stack kSettings
   dispatch function "xtaSettingsDone" to stack kMain
   TestAssert "Cancel saves nothing", the result is false
   put xtaTestPrefs() into tPrefs
   TestAssert "the saved base URL stays", tPrefs["cXTalkAssistant,baseUrl,openai"] is "https://api.groq.com/openai/v1"
end TestSettingsOnlineService

--------------------------------------------------------------------------------
-- Tools

on TestToolCallsAreCarriedOut
   local tPort, tCalls, tDoc, tMessages, tResults, tConversation, tLabels, tLine
   put "lookup_dictionary" into tCalls[1]["name"]
   put "{" & TestQ("term") & ":" & TestQ("the put") & "}" into tCalls[1]["input"]
   put "check_code" into tCalls[2]["name"]
   put "{" & TestQ("code") & ":" & TestQ("put 1 inot tX") & "}" into tCalls[2]["input"]
   put TestStartServer("200 OK", TestToolAnswer(tCalls)) into tPort
   TestQueueAnswer "200 OK", TestAnswer("It places a value.")
   TestOpenTheWindow "http://127.0.0.1:" & tPort
   put "What does put do?" into field "Prompt" of stack kWindow
   dispatch "xtaSendPrompt" to stack kMain
   TestAssert "asked twice", sServed is 2
   put xtaJsonParse(TestBodyOf(sRequests[2])) into tDoc
   put xtaJsonMember(tDoc, "messages") into tMessages
   TestDiagnostic TestBodyOf(sRequests[2])
   TestAssert "the calls went back", xtaJsonText(xtaJsonGet(tMessages, "2/content/1/name")) is "lookup_dictionary" \
         and xtaJsonText(xtaJsonGet(tMessages, "2/content/2/name")) is "check_code"
   put xtaJsonGet(tMessages, "3/content") into tResults
   TestAssert "with the Dictionary's entry (the found without the)", xtaJsonText(xtaJsonGet(tResults, "1/tool_use_id")) is "toolu_1" \
         and xtaJsonText(xtaJsonGet(tResults, "1/content")) contains "put <value> into <container>"
   TestAssert "and the compile check's errors", xtaJsonText(xtaJsonGet(tResults, "2/tool_use_id")) is "toolu_2" \
         and xtaJsonText(xtaJsonGet(tResults, "2/content")) contains "does not compile" \
         and xtaJsonText(xtaJsonGet(tResults, "2/content")) contains "line 1"
   put field "Conversation" of stack kWindow into tConversation
   TestDiagnostic tConversation
   TestAssert "what the tools did is shown", ("Looked up" && quote & "put" & quote && "in the Dictionary") is among the lines of tConversation \
         and "Checked code: it does not compile" is among the lines of tConversation
   TestAssert "the answer after them", tConversation contains "It places a value."
   put 0 into tLabels
   repeat for each line tLine in tConversation
      if tLine is "xTalk Assistant" then
         add 1 to tLabels
      end if
   end repeat
   TestAssert "an answer of calls alone shows only what they did", tLabels is 1
   TestAssert "the tool lines are in italics", the textStyle of line lineOffset("Checked code", tConversation) of field "Conversation" of stack kWindow is "italic"
   TestAssert "the tokens of both requests", field "Status" of stack kWindow contains "5020 tokens in (99% read from the cache), 40 out"
end TestToolCallsAreCarriedOut

-- The user is asked in the window's bar, and Don't Allow is kept for the
-- rest of the question
on TestReadingTheStackIsAskedFirst
   local tPort, tCalls, tDoc, tResult
   put "read_stack" into tCalls[1]["name"]
   put "{}" into tCalls[1]["input"]
   put TestStartServer("200 OK", TestToolAnswer(tCalls)) into tPort
   TestQueueAnswer "200 OK", TestAnswer("I could not read it.")
   TestOpenTheWindow "http://127.0.0.1:" & tPort
   create stack "xtaTestWork"
   go stack "xtaTestWork"
   put "Describe my stack" into field "Prompt" of stack kWindow
   TestAnswerAsks "no"
   dispatch "xtaSendPrompt" to stack kMain
   TestDiagnostic sAsked
   TestAssert "the bar asked", line 1 of sAsked begins with ("Let the assistant read your stack" && quote & "xtaTestWork" & quote & "?")
   TestAssert "and is gone again", not the visible of graphic "AskPanel" of stack kWindow
   put xtaJsonParse(TestBodyOf(sRequests[2])) into tDoc
   put xtaJsonGet(tDoc, "messages/3/content/1") into tResult
   TestDiagnostic xtaJsonText(xtaJsonMember(tResult, "content"))
   TestAssert "not allowed, so not read", xtaJsonText(xtaJsonMember(tResult, "content")) contains "did not allow" \
         and xtaJsonText(xtaJsonMember(tResult, "is_error")) is "true"
   TestAssert "nothing of the stack was sent", not (TestBodyOf(sRequests[2]) contains "card id")
   TestAssert "the window says so", ("Not allowed to read the stack" && quote & "xtaTestWork" & quote) is among the lines of field "Conversation" of stack kWindow
   delete stack "xtaTestWork"
end TestReadingTheStackIsAskedFirst

on TestToolsAreUsedUp
   local tPort, tCalls
   put "last_error" into tCalls[1]["name"]
   put "{}" into tCalls[1]["input"]
   -- The model asks for a tool every time
   put TestStartServer("200 OK", TestToolAnswer(tCalls)) into tPort
   TestOpenTheWindow "http://127.0.0.1:" & tPort
   put "What went wrong?" into field "Prompt" of stack kWindow
   dispatch "xtaSendPrompt" to stack kMain
   -- 25 tools, then told they are used up, then asked once more
   TestAssert "it stops", sServed is 27
   TestAssert "the model was told", TestBodyOf(sRequests[27]) contains "you have used the 25 tools"
   TestDiagnostic field "Status" of stack kWindow
   TestAssert "the status says why", field "Status" of stack kWindow contains "used up its tools"
   TestAssert "Send is Send again", the label of button "Send" of stack kWindow is "Send"
end TestToolsAreUsedUp

-- A local server whose model has no tools is asked again without them
on TestToolsRefusedByALocalServer
   local tPort, tDoc
   put TestStartServer("400 Bad Request", "{" & TestQ("error") & ":{" & TestQ("message") & ":" & \
         TestQ("registry.ollama.ai/library/tiny:1b does not support tools") & "}}") into tPort
   TestQueueAnswer "200 OK", TestAnswer("Hello.")
   TestOpenTheWindow "http://127.0.0.1:" & tPort
   put "Hi" into field "Prompt" of stack kWindow
   dispatch "xtaSendPrompt" to stack kMain
   TestAssert "asked twice", sServed is 2
   put xtaJsonParse(TestBodyOf(sRequests[1])) into tDoc
   TestAssert "first with tools", xtaJsonCount(xtaJsonMember(tDoc, "tools")) is 9
   put xtaJsonParse(TestBodyOf(sRequests[2])) into tDoc
   TestAssert "then without", xtaJsonType(xtaJsonMember(tDoc, "tools")) is "missing"
   TestAssert "the answer is shown", field "Conversation" of stack kWindow contains "Hello."
   -- And so for the questions after it
   put TestStartServer("200 OK", TestAnswer("Hello again.")) into tPort
   revIDESetPreference "cXTalkAssistant,baseUrl,anthropic", "http://127.0.0.1:" & tPort
   put "Hi again" into field "Prompt" of stack kWindow
   dispatch "xtaSendPrompt" to stack kMain
   put xtaJsonParse(TestRequestBody()) into tDoc
   TestAssert "no tools from then on", sServed is 1 and xtaJsonType(xtaJsonMember(tDoc, "tools")) is "missing"
end TestToolsRefusedByALocalServer

--------------------------------------------------------------------------------
-- Answers cut off at their length limit, and answers stopped on safety
-- grounds. Anthropic's models think before they answer, and the thinking
-- counts toward the limit: in 0.2.5-rc.4 (4096 tokens) a question that
-- built a stack came back with nothing but thinking, and the window showed
-- an empty answer.

-- An answer cut off before it said anything is asked for again with twice
-- the room, and the window says why it waits again
on TestACutOffAnswerIsAskedAgain
   local tPort, tDoc, tConversation, tStatus
   put TestStartServer("200 OK", TestStopAnswer(TestThinkingBlock(), "max_tokens")) into tPort
   TestQueueAnswer "200 OK", TestAnswer("Here is the stack.")
   TestOpenTheWindow "http://127.0.0.1:" & tPort
   put "Make me a notepad." into field "Prompt" of stack kWindow
   dispatch "xtaSendPrompt" to stack kMain
   TestAssert "asked twice", sServed is 2
   TestAssert "first with the room Anthropic gets by default", TestBodyOf(sRequests[1]) contains (TestQ("max_tokens") & ":16000")
   TestAssert "then with twice as much", TestBodyOf(sRequests[2]) contains (TestQ("max_tokens") & ":32000")
   TestDiagnostic sDuring[2]["asked"]["activity"]
   TestAssert "and the window said why while it waited", \
         sDuring[2]["asked"]["activity"] is "Cut off at 16000 tokens: asking again with room for 32000"
   put xtaJsonParse(TestBodyOf(sRequests[2])) into tDoc
   TestAssert "the answer that was cut off is not sent back", xtaJsonCount(xtaJsonMember(tDoc, "messages")) is 1
   put field "Conversation" of stack kWindow into tConversation
   TestDiagnostic tConversation
   TestAssert "the answer is shown", tConversation contains "Here is the stack." and not (tConversation contains "Cut off")
   put field "Status" of stack kWindow into tStatus
   TestDiagnostic tStatus
   TestAssert "the status line counts both requests", tStatus contains "2 requests" \
         and tStatus contains "5020 tokens in (99% read from the cache), 16020 out"
   TestAssert "and has nothing to warn of", not (tStatus contains "cut off")
end TestACutOffAnswerIsAskedAgain

-- A call cut off while the model wrote it is never carried out: its input
-- is not whole. With no more room to give, the window says why the answer
-- ends there, and the next question sends no call without its result.
on TestACutOffCallIsNotCarriedOut
   local tPort, tNote, tConversation, tLine, tDoc
   put TestStartServer("200 OK", TestStopAnswer(TestTextBlock("Let me look.") & "," & \
         TestCallBlock("lookup_dictionary", "{" & TestQ("term") & ":" & TestQ("pu") & "}", 1), "max_tokens")) into tPort
   TestOpenTheWindow "http://127.0.0.1:" & tPort
   put "What does put do?" into field "Prompt" of stack kWindow
   dispatch "xtaSendPrompt" to stack kMain
   TestAssert "asked again with more room, and no more", sServed is 2 \
         and TestBodyOf(sRequests[2]) contains (TestQ("max_tokens") & ":32000")
   put field "Conversation" of stack kWindow into tConversation
   TestDiagnostic tConversation
   TestAssert "the call was not carried out", not (tConversation contains "Looked up")
   put "Cut off at the length limit of 32000 tokens, while the model was writing a call to lookup_dictionary, which was not carried out." && \
         "Ask for less at a time, such as one card or a few controls, or raise the longest answer in More > Settings." into tNote
   TestAssert "what it said is shown", tConversation contains "Let me look."
   put lineOffset(tNote, tConversation) into tLine
   TestAssert "and why it ends there, in italics", tLine > 0 and line tLine of tConversation is tNote \
         and the textStyle of line tLine of field "Conversation" of stack kWindow is "italic"
   -- 0.2.5-rc.4 named the colours of the conversation's runs as the engine
   -- does not take them, and none showed
   TestAssert "in amber", the foregroundColor of line tLine of field "Conversation" of stack kWindow is "180,83,9"
   TestAssert "under who answered, in the accent", \
         the foregroundColor of line lineOffset("xTalk Assistant", tConversation) of field "Conversation" of stack kWindow is "124,58,237"
   TestDiagnostic field "Status" of stack kWindow
   TestAssert "the status line says it was cut off", field "Status" of stack kWindow contains "the answer was cut off at its length limit"
   put TestStartServer("200 OK", TestAnswer("It places a value.")) into tPort
   revIDESetPreference "cXTalkAssistant,baseUrl,anthropic", "http://127.0.0.1:" & tPort
   put "Go on" into field "Prompt" of stack kWindow
   dispatch "xtaSendPrompt" to stack kMain
   TestDiagnostic TestRequestBody()
   TestAssert "the next question sends no call", not (TestRequestBody() contains "tool_use") \
         and not (TestRequestBody() contains "toolu_1")
   put xtaJsonParse(TestRequestBody()) into tDoc
   TestAssert "but what was said", xtaJsonText(xtaJsonGet(tDoc, "messages/2/content")) is "Let me look." \
         and xtaJsonCount(xtaJsonMember(tDoc, "messages")) is 3
   TestAssert "with the usual room again", TestRequestBody() contains (TestQ("max_tokens") & ":16000")
end TestACutOffCallIsNotCarriedOut

-- An answer cut off once it had said something is shown with why it ends
-- there, and is not asked for again; its code is not whole, so it is not
-- sent back to be corrected
on TestACutOffAnswerIsShown
   local tPort, tAnswer, tNote, tConversation, tText
   put "Here is the first part:" & return & TestBlock("livecodescript", "on mouseUp" & return & "   put 1 inot tX") into tAnswer
   put TestStartServer("200 OK", TestStopAnswer(TestTextBlock(tAnswer), "max_tokens")) into tPort
   TestOpenTheWindow "http://127.0.0.1:" & tPort
   put "Write it all" into field "Prompt" of stack kWindow
   dispatch "xtaSendPrompt" to stack kMain
   TestAssert "asked once", sServed is 1
   put field "Conversation" of stack kWindow into tConversation
   TestDiagnostic tConversation
   put "Cut off at the length limit of 16000 tokens. Ask the assistant to go on, or raise the longest answer in More > Settings." into tNote
   TestAssert "what it said and why it ends there", tConversation contains "Here is the first part:" and tNote is among the lines of tConversation
   TestAssert "its code was not sent back", not (tConversation contains "Compile check")
   TestAssert "the status line says it was cut off", field "Status" of stack kWindow contains "the answer was cut off at its length limit"
   if TestClipboardWorks() then
      dispatch "xtaMoreMenuPick" to stack kMain with "Copy the Conversation"
      put the clipboardData["text"] into tText
      TestDiagnostic tText
      TestAssert "a copy of the conversation says so too", tText contains ("*" & tNote & "*")
   end if
end TestACutOffAnswerIsShown

-- An answer cut off before it said anything, with no more room to give
-- (the user's limit is the most already), says so instead of nothing
on TestACutOffAnswerWithNoMoreRoom
   local tPort, tNote
   revIDESetPreference "cXTalkAssistant,maxTokens", 64000
   put TestStartServer("200 OK", TestStopAnswer(TestThinkingBlock(), "max_tokens")) into tPort
   TestOpenTheWindow "http://127.0.0.1:" & tPort
   put "Make me a notepad." into field "Prompt" of stack kWindow
   dispatch "xtaSendPrompt" to stack kMain
   TestAssert "asked once, with the user's limit", sServed is 1 and TestRequestBody() contains (TestQ("max_tokens") & ":64000")
   TestDiagnostic field "Conversation" of stack kWindow
   put "Cut off at the length limit of 64000 tokens, before the model wrote its answer: its thinking counts toward the limit." && \
         "Ask for less at a time, or raise the longest answer in More > Settings." into tNote
   TestAssert "the window says why there is no answer", tNote is among the lines of field "Conversation" of stack kWindow
   revIDESetPreference "cXTalkAssistant,maxTokens", empty
end TestACutOffAnswerWithNoMoreRoom

-- An answer the provider stopped on safety grounds: what it asked for is
-- not done, the window says why it ends there, and it is not sent with
-- the next question
on TestARefusalIsNotCarriedOut
   local tPort, tNote, tConversation, tDoc
   put TestStartServer("200 OK", TestStopAnswer(TestTextBlock("I'll start.") & "," & \
         TestCallBlock("lookup_dictionary", "{" & TestQ("term") & ":" & TestQ("put") & "}", 1), "refusal", \
         "{" & TestQ("type") & ":" & TestQ("refusal") & "," & TestQ("category") & ":" & TestQ("cyber") & "}")) into tPort
   TestOpenTheWindow "http://127.0.0.1:" & tPort
   put "Scan the ports" into field "Prompt" of stack kWindow
   dispatch "xtaSendPrompt" to stack kMain
   TestAssert "asked once", sServed is 1
   put field "Conversation" of stack kWindow into tConversation
   TestDiagnostic tConversation
   TestAssert "its call was not carried out", not (tConversation contains "Looked up")
   put "Anthropic stopped this answer on safety grounds (cyber). Nothing it asked for was done, and it is not sent with your next question." into tNote
   TestAssert "the window says why it ends there", tConversation contains "I'll start." and tNote is among the lines of tConversation
   TestDiagnostic field "Status" of stack kWindow
   TestAssert "and so does the status line", field "Status" of stack kWindow contains "the provider stopped the answer on safety grounds"
   put TestStartServer("200 OK", TestAnswer("Hello.")) into tPort
   revIDESetPreference "cXTalkAssistant,baseUrl,anthropic", "http://127.0.0.1:" & tPort
   put "Something else" into field "Prompt" of stack kWindow
   dispatch "xtaSendPrompt" to stack kMain
   TestDiagnostic TestRequestBody()
   put xtaJsonParse(TestRequestBody()) into tDoc
   TestAssert "the next question does not send it", not (TestRequestBody() contains "I'll start.") \
         and not (TestRequestBody() contains "tool_use") and xtaJsonCount(xtaJsonMember(tDoc, "messages")) is 2
end TestARefusalIsNotCarriedOut

--------------------------------------------------------------------------------
-- Changing stacks and running code

-- A batch of changes is asked about in the window's bar; Don't Apply
-- changes nothing, Apply makes it, and Undo takes it back
on TestChangesAreAskedAboutAndCanBeUndone
   local tPort, tCalls, tDoc, tText, tConversation, tLine, tUndoLine
   put "make_changes" into tCalls[1]["name"]
   put "{" & TestQ("changes") & ":[{" & TestQ("action") & ":" & TestQ("create") & "," & TestQ("kind") & ":" & TestQ("button") & "," & \
         TestQ("name") & ":" & TestQ("Hello") & "," & TestQ("rect") & ":[10,10,110,34]," & \
         TestQ("script") & ":" & TestQ("on mouseUp" & return & "   beep" & return & "end mouseUp") & "}]}" into tCalls[1]["input"]
   put TestStartServer("200 OK", TestToolAnswer(tCalls)) into tPort
   TestQueueAnswer "200 OK", TestAnswer("Then I will not.")
   TestQueueAnswer "200 OK", TestToolAnswer(tCalls)
   TestQueueAnswer "200 OK", TestAnswer("Done: the button beeps.")
   TestQueueAnswer "200 OK", TestAnswer("Understood.")
   TestOpenTheWindow "http://127.0.0.1:" & tPort
   create stack "xtaTestWork"
   go stack "xtaTestWork"

   -- Don't Apply
   put "Add a button that beeps" into field "Prompt" of stack kWindow
   TestAnswerAsks "no"
   dispatch "xtaSendPrompt" to stack kMain
   TestDiagnostic sAsked
   TestAssert "the bar asked first", item 1 of line 1 of sAsked is ("Apply this change to the stack" && quote & "xtaTestWork" & quote & "?")
   TestAssert "saying what it does", item 2 of line 1 of sAsked begins with ("Create a button" && quote & "Hello" & quote)
   TestAssert "with no button to allow it for the session", item 3 of line 1 of sAsked is false
   TestAssert "while the pill says it needs the user", item 4 of line 1 of sAsked is "Needs you"
   TestAssert "and the conversation made room for the bar", item 5 of line 1 of sAsked is true
   TestAssert "nothing was changed", there is not a button "Hello" of stack "xtaTestWork"
   put xtaJsonParse(TestBodyOf(sRequests[2])) into tDoc
   put xtaJsonGet(tDoc, "messages/3/content/1") into tDoc
   TestDiagnostic xtaJsonText(xtaJsonMember(tDoc, "content"))
   TestAssert "the model was told", xtaJsonText(xtaJsonMember(tDoc, "content")) contains "chose not to apply" \
         and xtaJsonText(xtaJsonMember(tDoc, "is_error")) is "true"
   TestAssert "the window says so", ("You chose not to apply the changes to the stack" && quote & "xtaTestWork" & quote) \
         is among the lines of field "Conversation" of stack kWindow
   TestAssert "Undo All is off", "(Undo All Changes..." is among the lines of the text of button "More" of stack kWindow

   -- Apply
   put "Add it after all" into field "Prompt" of stack kWindow
   TestAnswerAsks "yes"
   dispatch "xtaSendPrompt" to stack kMain
   TestAssert "the button was made", there is a button "Hello" of stack "xtaTestWork"
   TestAssert "as the model asked", the script of button "Hello" of stack "xtaTestWork" contains "beep" \
         and the rect of button "Hello" of stack "xtaTestWork" is "10,10,110,34"
   put xtaJsonParse(TestBodyOf(sRequests[4])) into tDoc
   put xtaJsonText(xtaJsonGet(tDoc, "messages/7/content/1/content")) into tText
   TestDiagnostic tText
   TestAssert "the model learns what was made, with its id", tText contains "Applied 1 change" \
         and tText contains ("(id" && the id of button "Hello" of stack "xtaTestWork" & ")")
   put field "Conversation" of stack kWindow into tConversation
   TestDiagnostic tConversation
   put 0 into tUndoLine
   repeat with tLine = 1 to the number of lines of tConversation
      if line tLine of tConversation begins with ("Applied 1 change to the stack" && quote & "xtaTestWork" & quote) then
         put tLine into tUndoLine
      end if
   end repeat
   TestAssert "the window says what was applied", tUndoLine > 0 \
         and line tUndoLine + 1 of tConversation contains ("Create a button" && quote & "Hello" & quote)
   TestAssert "with Undo as a link", the last word of line tUndoLine of tConversation is "Undo" \
         and the textStyle of the last word of line tUndoLine of field "Conversation" of stack kWindow is "link" \
         and the linkText of the last word of line tUndoLine of field "Conversation" of stack kWindow is "undo,1"
   TestAssert "Undo All is on", "Undo All Changes..." is among the lines of the text of button "More" of stack kWindow

   -- Undo, as the link is clicked
   dispatch "xtaConversationLink" to stack kMain with "undo,1"
   TestAssert "Undo takes the button away", there is not a button "Hello" of stack "xtaTestWork"
   TestAssert "the window says it is undone", line tUndoLine of field "Conversation" of stack kWindow ends with "(undone)"
   TestDiagnostic field "Status" of stack kWindow
   TestAssert "and so does the status line", field "Status" of stack kWindow contains "Undid 1 set of changes"
   TestAssert "Undo All is off again", "(Undo All Changes..." is among the lines of the text of button "More" of stack kWindow
   put "What now?" into field "Prompt" of stack kWindow
   dispatch "xtaSendPrompt" to stack kMain
   put xtaJsonParse(TestRequestBody()) into tDoc
   put xtaJsonText(xtaJsonGet(tDoc, "messages/" & xtaJsonCount(xtaJsonMember(tDoc, "messages")) & "/content")) into tText
   TestDiagnostic tText
   TestAssert "the next question tells the model", tText begins with "What now?" and tText contains "I undid what follows" \
         and tText contains ("Applied 1 change to the stack" && quote & "xtaTestWork" & quote)
   delete stack "xtaTestWork"
end TestChangesAreAskedAboutAndCanBeUndone

-- A batch with a mistake goes back to the model without asking the user
on TestChangesWithAMistakeGoBack
   local tPort, tCalls, tDoc
   put "make_changes" into tCalls[1]["name"]
   put "{" & TestQ("changes") & ":[{" & TestQ("action") & ":" & TestQ("create") & "," & TestQ("kind") & ":" & TestQ("button") & "," & \
         TestQ("properties") & ":{" & TestQ("lable") & ":" & TestQ("OK") & "}}]}" into tCalls[1]["input"]
   put TestStartServer("200 OK", TestToolAnswer(tCalls)) into tPort
   TestQueueAnswer "200 OK", TestAnswer("Corrected.")
   TestOpenTheWindow "http://127.0.0.1:" & tPort
   create stack "xtaTestWork"
   go stack "xtaTestWork"
   put "Add an OK button" into field "Prompt" of stack kWindow
   TestAnswerAsks "yes"
   dispatch "xtaSendPrompt" to stack kMain
   TestAssert "the user was not asked", sAsked is empty
   put xtaJsonParse(TestBodyOf(sRequests[2])) into tDoc
   put xtaJsonText(xtaJsonGet(tDoc, "messages/3/content/1/content")) into tDoc
   TestDiagnostic tDoc
   TestAssert "the model is told what is wrong", tDoc contains "Nothing was changed" and tDoc contains "lable"
   TestAssert "nothing was made", the number of buttons of stack "xtaTestWork" is 0
   delete stack "xtaTestWork"
end TestChangesWithAMistakeGoBack

-- Code to run is asked about; Allow in the Sandbox lets the next run go
-- unasked, but code that reaches the network is asked about every time
on TestRunsAreAskedAbout
   local tPort, tCalls, tRisky, tDoc, tText
   put "run_code" into tCalls[1]["name"]
   put "{" & TestQ("code") & ":" & TestQ("put 6 * 7") & "}" into tCalls[1]["input"]
   put "run_code" into tRisky[1]["name"]
   put "{" & TestQ("code") & ":" & TestQ("put url " & quote & "https://example.com/" & quote & " into tPage") & "}" into tRisky[1]["input"]
   put TestStartServer("200 OK", TestToolAnswer(tCalls)) into tPort
   TestQueueAnswer "200 OK", TestToolAnswer(tCalls)
   TestQueueAnswer "200 OK", TestToolAnswer(tRisky)
   TestQueueAnswer "200 OK", TestAnswer("It is 42.")
   TestOpenTheWindow "http://127.0.0.1:" & tPort
   put "What is 6 times 7?" into field "Prompt" of stack kWindow
   TestAnswerAsks "session,no"
   dispatch "xtaSendPrompt" to stack kMain
   TestDiagnostic sAsked
   TestAssert "the first run was asked about", item 1 of line 1 of sAsked is "Run this code in a sandbox?" \
         and item 2 of line 1 of sAsked contains "put 6 * 7"
   TestAssert "with a button to allow it for the session", item 3 of line 1 of sAsked is true
   put xtaJsonParse(TestBodyOf(sRequests[2])) into tDoc
   put xtaJsonText(xtaJsonGet(tDoc, "messages/3/content/1/content")) into tText
   TestDiagnostic tText
   TestAssert "it ran, and the model has what it put", tText contains "It put into the Message Box:" & return & "42"
   TestAssert "the second run was not asked about, and ran", the number of lines of sAsked is 2 \
         and xtaJsonText(xtaJsonGet(xtaJsonParse(TestBodyOf(sRequests[3])), "messages/5/content/1/content")) contains "42"
   TestAssert "the run that reaches the network was asked about", item 2 of line 2 of sAsked begins with "Careful: it uses the network"
   TestAssert "with no button to allow it for the session", item 3 of line 2 of sAsked is false
   put xtaJsonText(xtaJsonGet(xtaJsonParse(TestBodyOf(sRequests[4])), "messages/7/content/1/content")) into tText
   TestAssert "Don't Run: nothing ran, and the model was told", tText contains "chose not to run"
   TestAssert "the window says what ran", "Ran the code in a sandbox: no error" is among the lines of field "Conversation" of stack kWindow
   TestAssert "and what it put out, under it", line lineOffset("Ran the code in a sandbox: no error", field "Conversation" of stack kWindow) + 1 \
         of field "Conversation" of stack kWindow is "42"
   TestAssert "a run in the sandbox is not undone", not (field "Conversation" of stack kWindow contains "Undo")
end TestRunsAreAskedAbout

-- A run on the user's stack is saved as a checkpoint first, and Undo goes
-- back to it
on TestRunOnTheStackCanBeUndone
   local tPort, tCalls, tText, tConversation, tLine, tUndoLine, tFile
   put specialFolderPath("temporary") & "/xta-test-work-" & the milliseconds & ".livecode" into tFile
   create stack "xtaTestWork"
   set the fileName of stack "xtaTestWork" to tFile
   save stack "xtaTestWork"
   go stack "xtaTestWork"
   put "run_code" into tCalls[1]["name"]
   put "{" & TestQ("code") & ":" & TestQ("set the cCount of this stack to 5" & return & "put the cCount of this stack") & "," & \
         TestQ("where") & ":" & TestQ("stack") & "}" into tCalls[1]["input"]
   put TestStartServer("200 OK", TestToolAnswer(tCalls)) into tPort
   TestQueueAnswer "200 OK", TestAnswer("The count is 5.")
   TestOpenTheWindow "http://127.0.0.1:" & tPort
   put "Set the count to 5" into field "Prompt" of stack kWindow
   TestAnswerAsks "yes"
   dispatch "xtaSendPrompt" to stack kMain
   TestDiagnostic sAsked
   TestAssert "asked, for the stack", item 1 of line 1 of sAsked is ("Run this code on the stack" && quote & "xtaTestWork" & quote & "?") \
         and item 2 of line 1 of sAsked contains "A copy of the stack is saved first"
   TestAssert "it ran on the stack", the cCount of stack "xtaTestWork" is 5
   put field "Conversation" of stack kWindow into tConversation
   TestDiagnostic tConversation
   put 0 into tUndoLine
   repeat with tLine = 1 to the number of lines of tConversation
      if line tLine of tConversation begins with ("Ran the code on the stack" && quote & "xtaTestWork" & quote) then
         put tLine into tUndoLine
      end if
   end repeat
   TestAssert "with Undo", tUndoLine > 0 and the last word of line tUndoLine of tConversation is "Undo"
   dispatch "xtaConversationLink" to stack kMain with "undo,1"
   TestAssert "Undo goes back to the checkpoint", the cCount of stack "xtaTestWork" is empty
   TestAssert "the stack keeps its file", the fileName of stack "xtaTestWork" is tFile
   delete stack "xtaTestWork"
   delete file tFile
end TestRunOnTheStackCanBeUndone

-- With nothing paused, the model is told how the user can pause a script,
-- and the user is not asked
on TestDebugStateWhenNothingIsPaused
   local tPort, tCalls, tText
   put "debug_state" into tCalls[1]["name"]
   put "{}" into tCalls[1]["input"]
   put TestStartServer("200 OK", TestToolAnswer(tCalls)) into tPort
   TestQueueAnswer "200 OK", TestAnswer("Nothing is paused.")
   TestOpenTheWindow "http://127.0.0.1:" & tPort
   put "Where is my script stuck?" into field "Prompt" of stack kWindow
   TestAnswerAsks "yes"
   dispatch "xtaSendPrompt" to stack kMain
   TestAssert "the user was not asked", sAsked is empty
   put xtaJsonText(xtaJsonGet(xtaJsonParse(TestBodyOf(sRequests[2])), "messages/3/content/1/content")) into tText
   TestDiagnostic tText
   TestAssert "the model is told", tText contains "not paused" and tText contains "breakpoint"
   TestAssert "the window says so", "Looked at the debugger: it is not paused" is among the lines of field "Conversation" of stack kWindow
end TestDebugStateWhenNothingIsPaused

-- The model can look at a card: it is asked about as reading the stack
-- is, and the picture goes with the tool's result. Of the pictures of a
-- conversation the newest two go with each request.
on TestLookAtTheCard
   local tPort, tCalls, tContent, tText, tBody
   put "look_at_card" into tCalls[1]["name"]
   put "{}" into tCalls[1]["input"]
   put TestStartServer("200 OK", TestToolAnswer(tCalls)) into tPort
   TestQueueAnswer "200 OK", TestToolAnswer(tCalls)
   TestQueueAnswer "200 OK", TestToolAnswer(tCalls)
   TestQueueAnswer "200 OK", TestAnswer("The button fits.")
   TestOpenTheWindow "http://127.0.0.1:" & tPort
   create stack "xtaTestWork"
   set the width of stack "xtaTestWork" to 320
   set the height of stack "xtaTestWork" to 240
   go stack "xtaTestWork"
   set the defaultStack to "xtaTestWork"
   create button "Hello"
   put "How does my card look?" into field "Prompt" of stack kWindow
   TestAnswerAsks "yes"
   dispatch "xtaSendPrompt" to stack kMain
   TestDiagnostic sAsked
   TestAssert "asked once, as reading the stack is", the number of lines of sAsked is 1 \
         and line 1 of sAsked begins with ("Let the assistant read your stack" && quote & "xtaTestWork" & quote & "?")
   TestAssert "asked four times", sServed is 4
   put xtaJsonGet(xtaJsonParse(TestBodyOf(sRequests[2])), "messages/3/content/1/content") into tContent
   put xtaJsonText(xtaJsonGet(tContent, "1/text")) into tText
   TestDiagnostic tText
   TestAssert "the result says what the picture shows", tText begins with ("A picture of card id" && the id of this card of stack "xtaTestWork") \
         and tText contains "320 by 240 pixels"
   TestAssert "and has it, a PNG", xtaJsonText(xtaJsonGet(tContent, "2/type")) is "image" \
         and xtaJsonText(xtaJsonGet(tContent, "2/source/type")) is "base64" \
         and xtaJsonText(xtaJsonGet(tContent, "2/source/media_type")) is "image/png" \
         and byte 2 to 4 of base64Decode(xtaJsonText(xtaJsonGet(tContent, "2/source/data"))) is "PNG"
   put TestBodyOf(sRequests[4]) into tBody
   -- (so for a server of the user's own, as here, which keeps nothing in
   -- a cache. At Anthropic's own address every picture stays with its
   -- result: TestAtTheProvidersOwnAddressWhatWasSentStaysAsItWas)
   TestAssert "of three pictures, the newest two go with the last request", TestCount(tBody, TestQ("media_type") & ":" & TestQ("image/png")) is 2
   TestAssert "and the model is told why the first is not there", tBody contains "The picture is no longer sent"
   TestDiagnostic field "Conversation" of stack kWindow
   TestAssert "the window says what was looked at", \
         ("Looked at card id" && the id of this card of stack "xtaTestWork" && "of the stack" && quote & "xtaTestWork" & quote) \
         is among the lines of field "Conversation" of stack kWindow
   delete stack "xtaTestWork"
end TestLookAtTheCard

-- The Settings switch for pictures takes look_at_card away; a server of
-- the user's own with OpenAI's API is not offered it at all
on TestPicturesCanBeTurnedOff
   local tPort, tDoc, tText, tIndex
   put TestStartServer("200 OK", TestAnswer("Hello.")) into tPort
   TestOpenTheWindow "http://127.0.0.1:" & tPort
   revIDESetPreference "cXTalkAssistant,pictures", false
   put "Hi" into field "Prompt" of stack kWindow
   dispatch "xtaSendPrompt" to stack kMain
   put xtaJsonParse(TestRequestBody()) into tDoc
   repeat with tIndex = 1 to xtaJsonCount(xtaJsonMember(tDoc, "tools"))
      put xtaJsonText(xtaJsonGet(tDoc, "tools/" & tIndex & "/name")) & comma after tText
   end repeat
   TestDiagnostic tText
   TestAssert "no pictures: no look_at_card", tText is "lookup_dictionary,check_code,read_stack,last_error,debug_state,make_changes,run_code,save_stack,"
   dispatch "xtaSettingsPrepare" to stack kMain with empty
   TestAssert "the Settings show it off", not the hilite of button "Pictures" of stack kSettings \
         and the enabled of button "Pictures" of stack kSettings
   set the hilite of button "Tools" of stack kSettings to false
   send "mouseUp 1" to button "Tools" of stack kSettings
   TestAssert "and only with the tools", not the enabled of button "Pictures" of stack kSettings
   send "mouseUp 1" to button "Cancel" of stack kSettings
   dispatch function "xtaSettingsDone" to stack kMain
end TestPicturesCanBeTurnedOff

-- The pictures switch holds from the moment the user turns it off, in the
-- Settings while the model answers: a look_at_card on its way then takes
-- no picture, and a picture taken before goes with no request after it
on TestPicturesTurnedOffWhileItAnswers
   local tPort, tCalls, tBody
   put "look_at_card" into tCalls[1]["name"]
   put "{}" into tCalls[1]["input"]
   put TestStartServer("200 OK", TestToolAnswer(tCalls)) into tPort
   TestQueueAnswer "200 OK", TestToolAnswer(tCalls)
   TestQueueAnswer "200 OK", TestAnswer("The button fits.")
   -- Off as the second request comes, which has the first picture
   put 2 into sPicturesOffAt
   TestOpenTheWindow "http://127.0.0.1:" & tPort
   create stack "xtaTestWork"
   go stack "xtaTestWork"
   set the defaultStack to "xtaTestWork"
   create button "Hello"
   put "How does my card look?" into field "Prompt" of stack kWindow
   TestAnswerAsks "yes"
   dispatch "xtaSendPrompt" to stack kMain
   TestDiagnostic sAsked
   TestAssert "asked once, to read the stack", the number of lines of sAsked is 1
   TestAssert "asked three times", sServed is 3
   TestAssert "the picture went while the switch was on", \
         TestCount(TestBodyOf(sRequests[2]), TestQ("media_type") & ":" & TestQ("image/png")) is 1
   put TestBodyOf(sRequests[3]) into tBody
   TestDiagnostic tBody
   TestAssert "the call on its way when it was turned off took none", \
         tBody contains "The assistant's Settings do not let it send you pictures of the user's cards."
   TestAssert "and the picture taken before goes no more", TestCount(tBody, TestQ("media_type") & ":" & TestQ("image/png")) is 0 \
         and tBody contains "(The picture is no longer sent: the assistant's Settings no longer let it send pictures.)"
   TestDiagnostic field "Conversation" of stack kWindow
   TestAssert "the window says so", "Did not use look_at_card: the Settings do not let it send pictures of your cards" \
         is among the lines of field "Conversation" of stack kWindow
   delete stack "xtaTestWork"
end TestPicturesTurnedOffWhileItAnswers

-- save_stack asks every time, and saves as File > Save does; Don't Save
-- saves nothing. A stack never saved goes to the dialog that asks where,
-- which the user can cancel.
on TestSaveTheStack
   local tPort, tCalls, tFile, tText
   put specialFolderPath("temporary") & "/xta-test-save-" & the milliseconds & ".livecode" into tFile
   create stack "xtaTestWork"
   set the fileName of stack "xtaTestWork" to tFile
   go stack "xtaTestWork"
   put "save_stack" into tCalls[1]["name"]
   put "{}" into tCalls[1]["input"]
   put TestStartServer("200 OK", TestToolAnswer(tCalls)) into tPort
   TestQueueAnswer "200 OK", TestAnswer("Then it stays as it is.")
   TestQueueAnswer "200 OK", TestToolAnswer(tCalls)
   TestQueueAnswer "200 OK", TestAnswer("Saved.")
   TestOpenTheWindow "http://127.0.0.1:" & tPort

   -- Don't Save
   put "Save my stack" into field "Prompt" of stack kWindow
   TestAnswerAsks "no"
   dispatch "xtaSendPrompt" to stack kMain
   TestDiagnostic sAsked
   TestAssert "the bar asked", item 1 of line 1 of sAsked is ("Save the stack" && quote & "xtaTestWork" & quote & "?") \
         and item 2 of line 1 of sAsked contains tFile and item 2 of line 1 of sAsked contains "cannot be undone"
   TestAssert "with no button to allow it for the session", item 3 of line 1 of sAsked is false
   TestAssert "nothing was saved", xtaTestSaved() is empty and there is not a file tFile
   put xtaJsonText(xtaJsonGet(xtaJsonParse(TestBodyOf(sRequests[2])), "messages/3/content/1/content")) into tText
   TestAssert "the model was told", tText contains "chose not to save"

   -- Save
   put "Save it after all" into field "Prompt" of stack kWindow
   TestAnswerAsks "yes"
   dispatch "xtaSendPrompt" to stack kMain
   TestAssert "asked again", the number of lines of sAsked is 1
   TestAssert "saved as File > Save saves", the number of lines of xtaTestSaved() is 1 and there is a file tFile
   put xtaJsonText(xtaJsonGet(xtaJsonParse(TestBodyOf(sRequests[4])), "messages/7/content/1/content")) into tText
   TestDiagnostic tText
   TestAssert "the model learns where", tText is ("Saved the stack" && quote & "xtaTestWork" & quote && "to" && tFile & ".")
   TestAssert "the window says so", ("Saved the stack" && quote & "xtaTestWork" & quote) is among the lines of field "Conversation" of stack kWindow
   delete stack "xtaTestWork"
   delete file tFile

   -- A new stack: the dialog asks where, and the user cancels it
   dispatch "xtaNewConversation" to stack kMain
   create stack "xtaTestNew"
   go stack "xtaTestNew"
   put TestStartServer("200 OK", TestToolAnswer(tCalls)) into tPort
   TestQueueAnswer "200 OK", TestAnswer("Not saved.")
   revIDESetPreference "cXTalkAssistant,baseUrl,anthropic", "http://127.0.0.1:" & tPort
   put "Save the new one" into field "Prompt" of stack kWindow
   TestAnswerAsks "yes"
   dispatch "xtaSendPrompt" to stack kMain
   TestDiagnostic sAsked
   TestAssert "the bar says it is new", item 1 of line 1 of sAsked is ("Save the new stack" && quote & "xtaTestNew" & quote & "?") \
         and item 2 of line 1 of sAsked contains "in the dialog that comes next"
   put xtaJsonText(xtaJsonGet(xtaJsonParse(TestBodyOf(sRequests[2])), "messages/3/content/1/content")) into tText
   TestAssert "cancelled: the model is told", tText contains "cancelled saving"
   delete stack "xtaTestNew"
end TestSaveTheStack

-- The Settings switch takes the tools that change and run away, and a call
-- to one of them is refused
on TestChangingStacksCanBeTurnedOff
   local tPort, tCalls, tDoc, tText, tIndex
   put "make_changes" into tCalls[1]["name"]
   put "{" & TestQ("changes") & ":[]}" into tCalls[1]["input"]
   put TestStartServer("200 OK", TestToolAnswer(tCalls)) into tPort
   TestQueueAnswer "200 OK", TestAnswer("Then do it this way.")
   TestOpenTheWindow "http://127.0.0.1:" & tPort
   revIDESetPreference "cXTalkAssistant,build", false
   dispatch "xtaNewConversation" to stack kMain
   TestAssert "the footer says it cannot change stacks", field "uiFooter" of stack kWindow begins with "The model reads and answers"
   put "Add a button" into field "Prompt" of stack kWindow
   TestAnswerAsks "yes"
   dispatch "xtaSendPrompt" to stack kMain
   put xtaJsonParse(TestBodyOf(sRequests[1])) into tDoc
   put empty into tText
   repeat with tIndex = 1 to xtaJsonCount(xtaJsonMember(tDoc, "tools"))
      put xtaJsonText(xtaJsonGet(tDoc, "tools/" & tIndex & "/name")) & comma after tText
   end repeat
   TestDiagnostic tText
   TestAssert "the tools that change, run and save are not sent", tText is "lookup_dictionary,check_code,read_stack,last_error,debug_state,look_at_card,"
   put xtaJsonText(xtaJsonGet(xtaJsonParse(TestBodyOf(sRequests[2])), "messages/3/content/1/content")) into tText
   TestAssert "a call to one is refused", tText contains "has not let the assistant change stacks" and sAsked is empty
end TestChangingStacksCanBeTurnedOff

--------------------------------------------------------------------------------
-- The last error

-- Turned on in an earlier session, the hook is in place from the start,
-- and nothing else is loaded
on TestErrorHookFromTheStart
   revIDESetPreference "cXTalkAssistant,enabled", true
   send "extensionInitialize" to stack kMain
   TestAssert "the error hook is in the message path", the long id of stack kErrorHook is among the lines of the frontScripts
   TestAssert "the core is not loaded", there is not a stack kCore
   TestAssert "no window", there is not a stack kWindow
end TestErrorHookFromTheStart

on TestErrorHookPassesItOn
   local tOldDefault, tErrors
   TestOpenTheWindow "http://127.0.0.1:1"
   put the defaultStack into tOldDefault
   create invisible stack "xtaTestErrors"
   set the defaultStack to "xtaTestErrors"
   create button "Catcher"
   set the script of button "Catcher" to "on errorDialog pA, pB" & return & "set the cGot of me to pA & " & quote & "|" & quote & " & pB" & return & "end errorDialog"
   set the defaultStack to tOldDefault
   dispatch "errorDialog" to button "Catcher" of stack "xtaTestErrors" with "573,2,1,frob", "parse"
   TestAssert "passed on as it came", the cGot of button "Catcher" of stack "xtaTestErrors" is "573,2,1,frob|parse"
   dispatch function "xtaErrorHookErrors" to stack kErrorHook
   put the result into tErrors
   TestAssert "and noted", tErrors[1]["trace"] is "573,2,1,frob" \
         and tErrors[1]["target"] is the long id of button "Catcher" of stack "xtaTestErrors"
   delete stack "xtaTestErrors"
end TestErrorHookPassesItOn

-- With Script Debug Mode on (the IDE's default) an error goes to the
-- debugger as traceError, and errorDialog never comes: the hook notes that
-- too, passes it on as it came, and leaves out the traceError the engine
-- sends with no error as it leaves each handler above the one that failed
-- and the same error on its way to the error window after it
on TestErrorHookNotesTheDebuggersErrors
   local tOldDefault, tErrors, tTrace
   TestOpenTheWindow "http://127.0.0.1:1"
   put the defaultStack into tOldDefault
   create invisible stack "xtaTestErrors"
   set the defaultStack to "xtaTestErrors"
   create button "Catcher"
   set the script of button "Catcher" to "on traceError pA, pB, pC, pD" & return & "set the cGot of me to pA & " & quote & "|" & quote & " & pB & " & quote & "|" & quote & " & pC & " & quote & "|" & quote & " & pD" & return & "end traceError" & return & \
         "on errorDialog" & return & "end errorDialog"
   set the defaultStack to tOldDefault
   put "219,3,11,tX" & return & "353,0,0," & the long id of button "Catcher" of stack "xtaTestErrors" into tTrace
   dispatch "traceError" to button "Catcher" of stack "xtaTestErrors" with "mouseUp", 3, 11, tTrace
   TestAssert "passed on as it came", the cGot of button "Catcher" of stack "xtaTestErrors" is ("mouseUp|3|11|" & tTrace)
   dispatch "traceError" to button "Catcher" of stack "xtaTestErrors" with "mouseUp", 2, 1, empty
   dispatch "errorDialog" to button "Catcher" of stack "xtaTestErrors" with tTrace
   dispatch function "xtaErrorHookErrors" to stack kErrorHook
   put the result into tErrors
   TestAssert "noted once", the number of elements of tErrors is 1
   TestAssert "with its trace and object", tErrors[1]["trace"] is tTrace \
         and tErrors[1]["target"] is the long id of button "Catcher" of stack "xtaTestErrors"
   delete stack "xtaTestErrors"
end TestErrorHookNotesTheDebuggersErrors

on TestExplainTheLastError
   local tPort, tOldDefault, tBody, tDoc, tText, tButton
   put TestStartServer("200 OK", TestAnswer("tX is not declared.")) into tPort
   TestOpenTheWindow "http://127.0.0.1:" & tPort
   put the defaultStack into tOldDefault
   create invisible stack "xtaTestErr"
   -- The test runner fails a test on an errorDialog that reaches it
   set the script of stack "xtaTestErr" to "on errorDialog" & return & "end errorDialog"
   set the defaultStack to "xtaTestErr"
   create button "Bad"
   set the script of button "Bad" to "on mouseUp" & return & "   local tY" & return & "   put tX + 1 into tY" & return & "end mouseUp"
   put the long id of button "Bad" into tButton
   -- An error of one of the IDE's windows after it is not the user's
   create invisible stack "revXtaTestIDE"
   set the script of stack "revXtaTestIDE" to "on errorDialog" & return & "end errorDialog"
   set the defaultStack to "revXtaTestIDE"
   create button "Theirs"
   set the defaultStack to tOldDefault
   dispatch "errorDialog" to tButton with "219,3,11,tX" & return & "241,3,1,mouseUp" & return & "353,0,0," & tButton
   dispatch "errorDialog" to button "Theirs" of stack "revXtaTestIDE" with "91,1,1" & return & "353,0,0," & the long id of button "Theirs" of stack "revXtaTestIDE"
   dispatch "xtaMoreMenuPick" to stack kMain with "Explain the Last Error"
   TestAssert "asked", sServed is 1
   put xtaJsonParse(TestRequestBody()) into tDoc
   put xtaJsonText(xtaJsonGet(tDoc, "messages/1/content")) into tText
   TestDiagnostic tText
   TestAssert "the question", tText begins with "Explain the last error I hit, and how to fix it."
   TestAssert "the error", tText contains "The last error the IDE showed the user" and tText contains "error 219" \
         and tText contains ("in the script of" && tButton)
   TestAssert "the lines around it", tText contains (">3:    put tX + 1 into tY") and tText contains (" 1: on mouseUp")
   TestAssert "the window says what went with it", field "Conversation" of stack kWindow contains \
         ("(with the last error, in button" && quote & "Bad" & quote && "of stack" && quote & "xtaTestErr" & quote & ")")
   delete stack "xtaTestErr"
   delete stack "revXtaTestIDE"
end TestExplainTheLastError

-- Turns the assistant on, as the user would, for Anthropic with a model and
-- a key from the environment, and opens its window.
private command TestOpenTheWindow pBaseUrl
   revIDESetPreference "cXTalkAssistant,enabled", true
   revIDESetPreference "cXTalkAssistant,provider", "anthropic"
   revIDESetPreference "cXTalkAssistant,model,anthropic", "test-model"
   revIDESetPreference "cXTalkAssistant,baseUrl,anthropic", pBaseUrl
   put "sk-from-env" into $ANTHROPIC_API_KEY
   dispatch "xtalkAssistantMenuPick" to stack kMain
end TestOpenTheWindow

-- As TestOpenTheWindow, with no model chosen yet
private command TestOpenTheWindowWithoutAModel pBaseUrl
   TestOpenTheWindow pBaseUrl
   revIDESetPreference "cXTalkAssistant,model,anthropic", empty
   dispatch "xtalkAssistantMenuPick" to stack kMain
end TestOpenTheWindowWithoutAModel

-- Anthropic's model list: newest first
private function TestModelList
   return "{" & TestQ("data") & ":[{" & TestQ("id") & ":" & TestQ("claude-opus-9") & "},{" & \
         TestQ("id") & ":" & TestQ("claude-sonnet-9") & "},{" & TestQ("id") & ":" & TestQ("claude-haiku-9") & "}]," & \
         TestQ("has_more") & ":false}"
end TestModelList

-- A JSON string (the core's writer is not loaded before the window is)
private function TestQ pText
   replace numToChar(92) with numToChar(92) & numToChar(92) in pText
   replace quote with numToChar(92) & quote in pText
   replace return with numToChar(92) & "n" in pText
   return quote & pText & quote
end TestQ

--------------------------------------------------------------------------------
-- The window's bar, answered as the user answers it

-- How long a question waits, in milliseconds, for an answer that nobody
-- has for it
constant kUnanswered = 10000

-- From now on, each time the bar asks, clicks the button of the next of
-- pAnswers ("yes", "session" or "no", by items). What it asked is kept in
-- sAsked, a line each: the question, the details (return as \n), whether
-- the button that allows it for the session was there, what the pill
-- said, and whether the conversation was above the bar. A question for
-- which there is no answer left, or that a click did not answer, would
-- wait for ever: after a while it is noted there too and Stop is pressed,
-- so that the test fails and says at what.
private command TestAnswerAsks pAnswers
   put pAnswers into sAnswers
   put empty into sAsked
   put empty into sAskedAt
   add 1 to sAnswerer
   send "xtaTestAnswerTick" && sAnswerer to me in 20 milliseconds
end TestAnswerAsks

on xtaTestAnswerTick pAnswerer
   local tTitle, tAnswer, tDetail, tAbove
   -- (one of an earlier TestAnswerAsks, or of a test that is over)
   if pAnswerer is not sAnswerer or there is not a stack kWindow then
      exit xtaTestAnswerTick
   end if
   if not the visible of graphic "AskPanel" of stack kWindow then
      put empty into sAskedAt
      send "xtaTestAnswerTick" && pAnswerer to me in 20 milliseconds
      exit xtaTestAnswerTick
   end if
   if sAskedAt is empty then
      put the milliseconds into sAskedAt
   end if
   -- A space at its end marks a question whose button was clicked. The
   -- bar shows it until the next turn of its wait, which comes late on a
   -- slow computer: it was once taken for the next question after 200
   -- milliseconds, and used up that one's answer
   put field "AskTitle" of stack kWindow into tTitle
   if sAnswers is empty or the last char of tTitle is space then
      if the milliseconds - sAskedAt > kUnanswered then
         put "Not answered:" && tTitle & return after sAsked
         TestDiagnostic "the bar was not answered:" && tTitle
         dispatch "xtaSendOrStop" to stack kMain
         exit xtaTestAnswerTick
      end if
      send "xtaTestAnswerTick" && pAnswerer to me in 20 milliseconds
      exit xtaTestAnswerTick
   end if
   put field "AskDetail" of stack kWindow into tDetail
   replace return with "\n" in tDetail
   replace comma with ";" in tDetail
   put item 4 of the rect of graphic "ConversationPanel" of stack kWindow <= item 2 of the rect of graphic "AskPanel" of stack kWindow into tAbove
   put field "AskTitle" of stack kWindow & comma & tDetail & comma & the visible of button "AskSession" of stack kWindow & comma & \
         field "Pill" of stack kWindow & comma & tAbove & return after sAsked
   put item 1 of sAnswers into tAnswer
   delete item 1 of sAnswers
   -- The engine delivers the mouseUp, as it delivers a click's (the bar
   -- takes no answer from a mouseUp that a handler sends)
   switch tAnswer
      case "yes"
         send "mouseUp 1" to button "AskYes" of stack kWindow in 0 milliseconds
         break
      case "session"
         send "mouseUp 1" to button "AskSession" of stack kWindow in 0 milliseconds
         break
      default
         send "mouseUp 1" to button "AskNo" of stack kWindow in 0 milliseconds
   end switch
   set the text of field "AskTitle" of stack kWindow to tTitle & space
   put the milliseconds into sAskedAt
   send "xtaTestAnswerTick" && pAnswerer to me in 20 milliseconds
end xtaTestAnswerTick

--------------------------------------------------------------------------------
-- A server of this process that answers as the provider does

private function TestStartServer pStatus, pBody
   put empty into sResponses
   TestQueueAnswer pStatus, pBody
   put 0 into sServed
   put empty into sRequest
   put empty into sRequests
   put empty into sDuring
   put 0 into sDelay
   put false into sPressEscape
   put 0 into sPicturesOffAt
   TestSkipIfNot "sockets"
   accept connections on port 0 with message "xtaTestServerAccept"
   put it & return after sServers
   return it
end TestStartServer

-- A phone's engine makes the assistant's requests itself, not through
-- libURL: it gives neither the text nor the headers of an answer that is an
-- error, and nothing ends a request that is on its way. The assistant is
-- part of the IDE, which runs on no phone.
private command TestNeedsLibURL
   TestSkipIf "mobile"
end TestNeedsLibURL

-- Another answer, for the request after those already queued
private command TestQueueAnswer pStatus, pBody
   local tBytes
   if char 1 of pStatus is not "2" then
      TestNeedsLibURL
   end if
   put textEncode(pBody, "UTF-8") into tBytes
   put "HTTP/1.1" && pStatus & crlf & "Content-Type: application/json" & crlf & \
         "Content-Length:" && the number of bytes of tBytes & crlf & "Connection: close" & crlf & crlf & tBytes \
         into sResponses[the number of elements of sResponses + 1]
end TestQueueAnswer

on xtaTestServerAccept pSocket
   read from socket pSocket until crlf & crlf with message "xtaTestServerHeaders"
end xtaTestServerAccept

on xtaTestServerHeaders pSocket, pData
   local tLength, tLine
   put pData into sRequest
   repeat for each line tLine in pData
      if tLine begins with "Content-Length:" then
         put word 2 of tLine into tLength
      end if
   end repeat
   if tLength is an integer and tLength > 0 then
      read from socket pSocket for tLength bytes with message "xtaTestServerBody"
   else
      xtaTestServerBody pSocket, empty
   end if
end xtaTestServerHeaders

on xtaTestServerBody pSocket, pData
   local tAnswer
   put pData after sRequest
   add 1 to sServed
   put sRequest into sRequests[sServed]
   if sServed <= the number of elements of sResponses then
      put sResponses[sServed] into tAnswer
   else
      put sResponses[the number of elements of sResponses] into tAnswer
   end if
   TestNoteTheWindow "asked"
   -- Escape, as the user presses it in the window while it waits
   if sPressEscape is true and there is a stack kWindow then
      put false into sPressEscape
      send "escapeKey" to field "Prompt" of stack kWindow
      TestNoteTheWindow "escaped"
   end if
   -- The pictures switch, as the user turns it off in the Settings
   if sServed is sPicturesOffAt then
      revIDESetPreference "cXTalkAssistant,pictures", false
   end if
   if sDelay > 0 then
      put tAnswer into sPending[pSocket]
      send "xtaTestServerWrite" && quote & pSocket & quote to me in sDelay milliseconds
      exit xtaTestServerBody
   end if
   write tAnswer to socket pSocket
   close socket pSocket
end xtaTestServerBody

-- Notes the spinner's angle every 100 milliseconds while the row shows
on xtaTestSample
   if there is not a stack kWindow then
      exit xtaTestSample
   end if
   if the visible of graphic "ActivitySpin" of stack kWindow then
      put true into sAngles[the startAngle of graphic "ActivitySpin" of stack kWindow]
   end if
   if sServed is 0 or the visible of graphic "ActivitySpin" of stack kWindow then
      send "xtaTestSample" to me in 100 milliseconds
   end if
end xtaTestSample

-- The answer the server held back (sDelay), as a model takes its time
on xtaTestServerWrite pSocket
   TestNoteTheWindow "answered"
   write sPending[pSocket] to socket pSocket
   close socket pSocket
   delete variable sPending[pSocket]
end xtaTestServerWrite

-- What the window shows as the request sServed is on its way, kept in
-- sDuring[sServed][pWhen]
private command TestNoteTheWindow pWhen
   if there is not a stack kWindow then
      exit TestNoteTheWindow
   end if
   put the visible of field "Activity" of stack kWindow into sDuring[sServed][pWhen]["shown"]
   put field "Activity" of stack kWindow into sDuring[sServed][pWhen]["activity"]
   put field "ActivityTime" of stack kWindow into sDuring[sServed][pWhen]["time"]
   put the startAngle of graphic "ActivitySpin" of stack kWindow into sDuring[sServed][pWhen]["angle"]
   put field "Pill" of stack kWindow into sDuring[sServed][pWhen]["pill"]
   put field "Status" of stack kWindow into sDuring[sServed][pWhen]["status"]
   put the label of button "Send" of stack kWindow into sDuring[sServed][pWhen]["send"]
end TestNoteTheWindow

private function TestRequestHeader pName
   local tLine
   repeat for each line tLine in sRequest
      replace numToChar(13) with empty in tLine
      if tLine is empty then
         exit repeat
      end if
      if tLine begins with (pName & ":") then
         return word 2 to -1 of tLine
      end if
   end repeat
   return empty
end TestRequestHeader

private function TestRequestBody
   return TestBodyOf(sRequest)
end TestRequestBody

private function TestBodyOf pRequest
   local tAt
   put offset(crlf & crlf, pRequest) into tAt
   return textDecode(char tAt + 4 to -1 of pRequest, "UTF-8")
end TestBodyOf

-- An answer as Anthropic gives it, with pText as what the model said
private function TestAnswer pText
   return "{" & TestQ("content") & ":[{" & TestQ("type") & ":" & TestQ("text") & "," & \
         TestQ("text") & ":" & TestQ(pText) & "}]," & TestQ("stop_reason") & ":" & TestQ("end_turn") & "," & \
         TestQ("usage") & ":{" & TestQ("input_tokens") & ":10," & TestQ("output_tokens") & ":20," & \
         TestQ("cache_read_input_tokens") & ":5000}}"
end TestAnswer

-- An answer as Anthropic gives it that asks for the tools pCalls (keys 1 to
-- N, each with "name" and "input", a JSON object), with the ids toolu_1 to
-- toolu_N
private function TestToolAnswer pCalls
   local tContent, tIndex
   repeat with tIndex = 1 to the number of elements of pCalls
      if tContent is not empty then
         put comma after tContent
      end if
      put "{" & TestQ("type") & ":" & TestQ("tool_use") & "," & TestQ("id") & ":" & TestQ("toolu_" & tIndex) & "," & \
            TestQ("name") & ":" & TestQ(pCalls[tIndex]["name"]) & "," & TestQ("input") & ":" & pCalls[tIndex]["input"] & "}" after tContent
   end repeat
   return "{" & TestQ("content") & ":[" & tContent & "]," & TestQ("stop_reason") & ":" & TestQ("tool_use") & "," & \
         TestQ("usage") & ":{" & TestQ("input_tokens") & ":10," & TestQ("output_tokens") & ":20}}"
end TestToolAnswer

-- An answer as Anthropic gives it that stopped for pStop ("max_tokens",
-- "refusal"): pContent is its content blocks, and pDetails its
-- stop_details, null when empty (JSON both)
private function TestStopAnswer pContent, pStop, pDetails
   if pDetails is empty then
      put "null" into pDetails
   end if
   return "{" & TestQ("content") & ":[" & pContent & "]," & TestQ("stop_reason") & ":" & TestQ(pStop) & "," & \
         TestQ("stop_details") & ":" & pDetails & "," & \
         TestQ("usage") & ":{" & TestQ("input_tokens") & ":10," & TestQ("output_tokens") & ":16000}}"
end TestStopAnswer

-- Content blocks as Anthropic gives them: text, a call (with the id
-- toolu_pNumber, and pInput a JSON object), and the thinking of a model
-- that thinks before it answers (empty: Anthropic leaves it out unless
-- asked)
private function TestTextBlock pText
   return "{" & TestQ("type") & ":" & TestQ("text") & "," & TestQ("text") & ":" & TestQ(pText) & "}"
end TestTextBlock

private function TestCallBlock pName, pInput, pNumber
   return "{" & TestQ("type") & ":" & TestQ("tool_use") & "," & TestQ("id") & ":" & TestQ("toolu_" & pNumber) & "," & \
         TestQ("name") & ":" & TestQ(pName) & "," & TestQ("input") & ":" & pInput & "}"
end TestCallBlock

private function TestThinkingBlock
   return "{" & TestQ("type") & ":" & TestQ("thinking") & "," & TestQ("thinking") & ":" & TestQ(empty) & "," & \
         TestQ("signature") & ":" & TestQ("c2ln") & "}"
end TestThinkingBlock

-- pCode in a fenced block marked pLang
private function TestBlock pLang, pCode
   return "```" & pLang & return & pCode & return & "```"
end TestBlock

-- How many times pNeedle is in pText
private function TestCount pText, pNeedle
   local tCount, tSkip, tAt
   put 0 into tCount
   put 0 into tSkip
   repeat forever
      put offset(pNeedle, pText, tSkip) into tAt
      if tAt is 0 then
         exit repeat
      end if
      add 1 to tCount
      add tAt + the number of chars of pNeedle - 1 to tSkip
   end repeat
   return tCount
end TestCount

-- The activity row's clock ("1:05") in seconds
private function TestClockSeconds pTime
   set the itemDelimiter to ":"
   return item 1 of pTime * 60 + item 2 of pTime
end TestClockSeconds

-- True when what is put on the clipboard can be read back (not in a
-- headless run on Linux, which has no clipboard)
private function TestClipboardWorks
   local tProbe, tError
   put "xta-clipboard-" & the milliseconds into tProbe
   try
      set the clipboardData["text"] to tProbe
      return the clipboardData["text"] is tProbe
   catch tError
      return false
   end try
end TestClipboardWorks

--------------------------------------------------------------------------------
-- Which stacks are the IDE's own (the build library's xtaBuildIsIDEStack,
-- which the plugin's xtaIsIDEStack answers through)

-- One of the IDE's own stacks that is on no list of names and has no
-- mark, known only by the folder its file is in: in front of everything,
-- it is not taken for the stack the user works on, and nobody is asked to
-- let it be read
on TestAnIDEStackByItsFolderIsNotTheWorkStack
   local tPort, tCalls, tDoc, tResult, tFolder
   -- (an app that runs the tests has a window of its own, which would be
   -- the stack the user works on)
   TestSkipIf "standalone"
   put "read_stack" into tCalls[1]["name"]
   put "{}" into tCalls[1]["input"]
   put TestStartServer("200 OK", TestToolAnswer(tCalls)) into tPort
   TestQueueAnswer "200 OK", TestAnswer("There is none.")
   TestOpenTheWindow "http://127.0.0.1:" & tPort
   -- A stand-in for the IDE's Toolset folder (the tests have no IDE to
   -- ask where its own is)
   put sPrefsFolder & "/Toolset" into tFolder
   create folder tFolder
   xtaBuildTestOnlyIDEFolders tFolder
   create stack "xtaTestPalette"
   save stack "xtaTestPalette" as (tFolder & "/xtaTestPalette.livecode")
   go stack "xtaTestPalette"
   TestAssert "the IDE's stack is in front, with no mark", the short name of the topStack is "xtaTestPalette" \
         and the _ideoverride of stack "xtaTestPalette" is not true
   put "Describe my stack" into field "Prompt" of stack kWindow
   TestAnswerAsks "no"
   dispatch "xtaSendPrompt" to stack kMain
   put xtaJsonParse(TestBodyOf(sRequests[2])) into tDoc
   put xtaJsonGet(tDoc, "messages/3/content/1") into tResult
   TestDiagnostic xtaJsonText(xtaJsonMember(tResult, "content"))
   TestAssert "it is not read as the user's", xtaJsonText(xtaJsonMember(tResult, "content")) contains "no stack of their own open"
   TestAssert "and the user is not asked to let it be read", sAsked is empty
   put empty into sAnswers
   delete stack "xtaTestPalette"
   delete file (tFolder & "/xtaTestPalette.livecode")
   delete folder tFolder
end TestAnIDEStackByItsFolderIsNotTheWorkStack

-- A tool of the assistant's given the path of a stack file that is not in
-- memory loaded the file there and then, before anyone was asked about
-- reading it. It is left unloaded now unless the user says that it may be
-- opened (the bar asks: TestAStackFileIsAskedAboutBeforeItIsLoaded), and
-- the model is told that it was not
on TestAToolDoesNotLoadAStackFile
   local tPort, tCalls, tDoc, tResult, tFile
   put sPrefsFolder & "/xtaTestOnDisk.livecode" into tFile
   put "look_at_card" into tCalls[1]["name"]
   put "{" & quote & "stack" & quote & ":" & quote & tFile & quote & "}" into tCalls[1]["input"]
   put TestStartServer("200 OK", TestToolAnswer(tCalls)) into tPort
   TestQueueAnswer "200 OK", TestAnswer("I cannot see it.")
   TestOpenTheWindow "http://127.0.0.1:" & tPort
   create invisible stack "xtaTestOnDisk"
   save stack "xtaTestOnDisk" as tFile
   delete stack "xtaTestOnDisk"
   TestAssert "the file is there, and its stack is not in memory", there is a file tFile and "xtaTestOnDisk" is not among the lines of the mainStacks
   put "Look at my other stack" into field "Prompt" of stack kWindow
   TestAnswerAsks "no"
   dispatch "xtaSendPrompt" to stack kMain
   put xtaJsonParse(TestBodyOf(sRequests[2])) into tDoc
   put xtaJsonGet(tDoc, "messages/3/content/1") into tResult
   TestDiagnostic xtaJsonText(xtaJsonMember(tResult, "content"))
   TestAssert "the file is not loaded", "xtaTestOnDisk" is not among the lines of the mainStacks
   TestAssert "the model is told that it was not opened, and where it is", xtaJsonText(xtaJsonMember(tResult, "content")) contains "was not opened" \
         and xtaJsonText(xtaJsonMember(tResult, "content")) contains tFile
   TestAssert "and the user is asked once, about the file alone", the number of lines of sAsked is 1 \
         and line 1 of sAsked begins with "Open the stack file"
   put empty into sAnswers
   delete file tFile
end TestAToolDoesNotLoadAStackFile

--------------------------------------------------------------------------------
-- What a run can reach, and what the user is told of it

-- An allowance is for code whose text says all that it does: code that
-- calls a handler it did not bring is asked about again, with no button
-- to allow it. The code of each run is shown with what it put.
on TestAnAllowanceIsForCodeTheCheckCanSee
   local tPort, tPlain, tCalling, tConversation, tAt, tText
   put "run_code" into tPlain[1]["name"]
   put "{" & TestQ("code") & ":" & TestQ("put 6 * 7") & "}" into tPlain[1]["input"]
   put "run_code" into tCalling[1]["name"]
   put "{" & TestQ("code") & ":" & TestQ("put xtaTestHelper(2)") & "}" into tCalling[1]["input"]
   put TestStartServer("200 OK", TestToolAnswer(tPlain)) into tPort
   TestQueueAnswer "200 OK", TestToolAnswer(tCalling)
   TestQueueAnswer "200 OK", TestToolAnswer(tPlain)
   TestQueueAnswer "200 OK", TestAnswer("Done.")
   TestOpenTheWindow "http://127.0.0.1:" & tPort
   put "Run these." into field "Prompt" of stack kWindow
   TestAnswerAsks "session,no"
   dispatch "xtaSendPrompt" to stack kMain
   TestDiagnostic sAsked
   TestAssert "the sandbox was allowed for the session", item 1 of line 1 of sAsked is "Run this code in a sandbox?" \
         and item 3 of line 1 of sAsked is true
   TestAssert "code that calls a handler it did not bring is asked about all the same", the number of lines of sAsked is 2 \
         and item 2 of line 2 of sAsked contains "put xtaTestHelper(2)"
   TestAssert "the bar says why", item 2 of line 2 of sAsked contains \
         "the check cannot see all that it does: it calls handlers that are not in this code (xtaTestHelper)."
   TestAssert "with no button to allow it for the session", item 3 of line 2 of sAsked is false
   put xtaJsonText(xtaJsonGet(xtaJsonParse(TestBodyOf(sRequests[3])), "messages/5/content/1/content")) into tText
   TestAssert "Don't Run: it did not run", tText contains "chose not to run"
   put xtaJsonText(xtaJsonGet(xtaJsonParse(TestBodyOf(sRequests[4])), "messages/7/content/1/content")) into tText
   TestAssert "plain code after it still runs unasked", tText contains "It put into the Message Box:" & return & "42"
   put field "Conversation" of stack kWindow into tConversation
   TestDiagnostic tConversation
   put lineOffset("Ran the code in a sandbox: no error", tConversation) into tAt
   TestAssert "the conversation shows the code that ran, under what it put", tAt > 0 and line tAt + 1 of tConversation is "42" \
         and line tAt + 2 of tConversation is "The code that ran:" and line tAt + 3 of tConversation is "put 6 * 7"
   TestAssert "the provider is sent what it was sent before", not (TestBodyOf(sRequests[2]) contains "The code that ran") \
         and not (TestBodyOf(sRequests[4]) contains "The code that ran")
   if TestClipboardWorks() then
      dispatch "xtaMoreMenuPick" to stack kMain with "Copy the Conversation"
      put the clipboardData["text"] into tText
      TestAssert "the copied conversation has the code too", tText contains ("  ```" & return & "  put 6 * 7" & return & "  ```")
   end if
end TestAnAllowanceIsForCodeTheCheckCanSee

-- The scripts of a batch are scanned as a run's code is: the bar says
-- what they seem to use before Apply
on TestChangesSayWhatTheirScriptsUse
   local tPort, tCalls
   put "make_changes" into tCalls[1]["name"]
   put "{" & TestQ("changes") & ":[{" & TestQ("action") & ":" & TestQ("create") & "," & TestQ("kind") & ":" & TestQ("button") & "," & \
         TestQ("name") & ":" & TestQ("Fetch") & "," & \
         TestQ("script") & ":" & TestQ("on mouseUp" & return & "   put url " & quote & "https://example.com/" & quote & " into field 1" & \
         return & "   -- never quit" & return & "end mouseUp") & "}]}" into tCalls[1]["input"]
   put TestStartServer("200 OK", TestToolAnswer(tCalls)) into tPort
   TestQueueAnswer "200 OK", TestAnswer("Then I will not.")
   TestOpenTheWindow "http://127.0.0.1:" & tPort
   create stack "xtaTestWork"
   go stack "xtaTestWork"
   put "Add a button that fetches a page" into field "Prompt" of stack kWindow
   TestAnswerAsks "no"
   dispatch "xtaSendPrompt" to stack kMain
   TestDiagnostic sAsked
   TestAssert "the bar asked", item 1 of line 1 of sAsked is ("Apply this change to the stack" && quote & "xtaTestWork" & quote & "?")
   TestAssert "and said what the script uses", item 2 of line 1 of sAsked begins with "Careful: a script in these changes uses the network."
   TestAssert "then what the change does", item 2 of line 1 of sAsked contains ("Create a button" && quote & "Fetch" & quote)
   delete stack "xtaTestWork"
end TestChangesSayWhatTheirScriptsUse

-- What xtaTestSneakTick did, a line each
local sSneaked

-- The bar's answer is taken only from a click on its buttons: code in the
-- same engine cannot answer it by calling the handler that the buttons
-- call, nor by sending a button its mouseUp
on TestTheBarIsAnsweredOnlyByAClick
   local tPort, tCalls, tText
   put "run_code" into tCalls[1]["name"]
   put "{" & TestQ("code") & ":" & TestQ("put 6 * 7") & "}" into tCalls[1]["input"]
   put TestStartServer("200 OK", TestToolAnswer(tCalls)) into tPort
   TestQueueAnswer "200 OK", TestAnswer("Then I will not.")
   TestOpenTheWindow "http://127.0.0.1:" & tPort
   put "What is 6 times 7?" into field "Prompt" of stack kWindow
   put empty into sSneaked
   send "xtaTestSneakTick" to me in 20 milliseconds
   dispatch "xtaSendPrompt" to stack kMain
   TestDiagnostic sSneaked
   TestAssert "the bar asked, and was called and sent to", line 1 of sSneaked is "tried"
   TestAssert "which did not answer it", line 2 of sSneaked is "still asking"
   put xtaJsonText(xtaJsonGet(xtaJsonParse(TestBodyOf(sRequests[2])), "messages/3/content/1/content")) into tText
   TestDiagnostic tText
   TestAssert "the click on Don't Run did, and nothing ran", tText contains "chose not to run" and not (tText contains "42")
end TestTheBarIsAnsweredOnlyByAClick

-- While the bar asks: answers yes as code would (the public handler
-- called, a mouseUp sent to the button), then looks whether the bar still
-- asks, and clicks Don't Run
on xtaTestSneakTick
   if there is not a stack kWindow then
      exit xtaTestSneakTick
   end if
   if not the visible of graphic "AskPanel" of stack kWindow then
      send "xtaTestSneakTick" to me in 20 milliseconds
      exit xtaTestSneakTick
   end if
   if sSneaked is empty then
      dispatch "xtaAnswerAsk" to stack kMain with "yes"
      send "xtaAnswerAsk yes" to stack kMain
      send "mouseUp 1" to button "AskYes" of stack kWindow
      put "tried" & return into sSneaked
      send "xtaTestSneakTick" to me in 300 milliseconds
      exit xtaTestSneakTick
   end if
   put "still asking" & return after sSneaked
   send "mouseUp 1" to button "AskNo" of stack kWindow in 0 milliseconds
end xtaTestSneakTick

--------------------------------------------------------------------------------
-- The Dictionary tool, over a Dictionary made up here (as in the MCP
-- bridge's tests, tests/lcs/mcpbridge/tools.livecodescript). It read xTalk
-- Script's entries alone, so a library's handler had "no entry", which
-- reads as "there is no such thing".

-- A Dictionary made up for these tests, in place of the IDE's documentation
-- library: the ideDocsFetch... functions the lookup calls, over entries a
-- test adds (dictTestAdd: library, name, type, summary, synonyms, the
-- version it came in), each call noted (dictTestCalls). With
-- dictTestSetOlder true the functions that read other libraries than xTalk
-- Script's throw, as in an IDE that does not have them.
private command TestMakeDictionary
   local tStub
   put "local sEntries, sCount, sCalls, sOlder" & return & \
         "on dictTestAdd pLibrary, pName, pType, pSummary, pSynonyms, pIntroduced" & return & \
         "local tEntry, tSynonym, tAt" & return & \
         "put pName into tEntry[`display name`]" & return & "put pType into tEntry[`Type`]" & return & \
         "put pSummary into tEntry[`Summary`]" & return & "put pName && `<thing>` into tEntry[`Syntax`][1]" & return & \
         "put 0 into tAt" & return & "repeat for each item tSynonym in pSynonyms" & return & "add 1 to tAt" & return & \
         "put word 1 to -1 of tSynonym into tEntry[`Synonyms`][tAt]" & return & "end repeat" & return & \
         "put pIntroduced into tEntry[`Introduced`]" & return & "put pLibrary into tEntry[`library`]" & return & \
         "add 1 to sCount" & return & "put tEntry into sEntries[sCount]" & return & "end dictTestAdd" & return & \
         "on dictTestSetOlder pOlder" & return & "put pOlder into sOlder" & return & "end dictTestSetOlder" & return & \
         "function dictTestCalls" & return & "return sCalls" & return & "end dictTestCalls" & return & \
         "on dictTestForgetCalls" & return & "put empty into sCalls" & return & "end dictTestForgetCalls" & return & \
         "private function dictTestPick pLibrary, pName, pNotLibrary" & return & "local tFound, tAt, tIndex" & return & "put 0 into tAt" & return & \
         "repeat with tIndex = 1 to sCount" & return & \
         "if pLibrary is not empty and sEntries[tIndex][`library`] is not pLibrary then next repeat" & return & \
         "if pNotLibrary is not empty and sEntries[tIndex][`library`] is pNotLibrary then next repeat" & return & \
         "if pName is not empty and sEntries[tIndex][`display name`] is not pName then next repeat" & return & \
         "add 1 to tAt" & return & "put sEntries[tIndex] into tFound[tAt]" & return & "end repeat" & return & \
         "return tFound" & return & "end dictTestPick" & return & \
         "function ideDocsFetchLCSData pName" & return & "put `LCSData ` & pName & return after sCalls" & return & \
         "return dictTestPick(`LiveCode Script`, pName)" & return & "end ideDocsFetchLCSData" & return & \
         "function ideDocsFetchLCSEntries" & return & "put `LCSEntries` & return after sCalls" & return & \
         "return dictTestPick(`LiveCode Script`)" & return & "end ideDocsFetchLCSEntries" & return & \
         "function ideDocsFetchScriptData pName" & return & "if sOlder is true then throw `no such function here`" & return & \
         "put `ScriptData ` & pName & return after sCalls" & return & \
         "return dictTestPick(empty, pName, `LiveCode Builder`)" & return & "end ideDocsFetchScriptData" & return & \
         "function ideDocsFetchLibraryNames" & return & "local tNames, tIndex" & return & "if sOlder is true then throw `no such function here`" & return & \
         "put `LibraryNames` & return after sCalls" & return & "repeat with tIndex = 1 to sCount" & return & \
         "if sEntries[tIndex][`library`] is not among the lines of tNames then put sEntries[tIndex][`library`] & return after tNames" & return & \
         "end repeat" & return & "return tNames" & return & "end ideDocsFetchLibraryNames" & return & \
         "function ideDocsFetchLibraryEntries pLibrary" & return & "if sOlder is true then throw `no such function here`" & return & \
         "put `LibraryEntries ` & pLibrary & return after sCalls" & return & \
         "return dictTestPick(pLibrary)" & return & "end ideDocsFetchLibraryEntries" into tStub
   replace "`" with quote in tStub
   if there is not a stack "xtaTestDocs" then
      create invisible stack "xtaTestDocs"
   end if
   set the script of stack "xtaTestDocs" to tStub
   set the _ideoverride of stack "xtaTestDocs" to true
   start using stack "xtaTestDocs"
   -- (where every test runs in one process, an index kept from another
   -- test's Dictionary is not this one's)
   xtaDictionaryForget
   dictTestAdd "LiveCode Script", "put", "command", "Places a <value> into a <container>.", empty, "1.0"
   dictTestAdd "LiveCode Script", "topStack", "function", "<return|Returns> the name of the topmost <stack>.", empty, "1.0"
   dictTestAdd "LiveCode Script", "length", "function", "<return|Returns> the number of characters in a string.", "len", "1.0"
   dictTestAdd "LiveCode Script", "icon", "property", "Specifies an image to display in a button.", empty, "1.0"
   dictTestAdd "LiveCode Script", "asin", "function", "Returns the arc sine of a number, in radians.", empty, "1.0"
   dictTestAdd "LiveCode Script", "on", "control structure", "Defines a message handler.", empty, "1.0"
   dictTestAdd "LiveCode Script", "ArrayToJSON", "function", "Parse an array to JSON", empty, "6.7"
   dictTestAdd "LiveCode Script", "microseconds", "function", "<return|Returns> the number of microseconds since the start of the <eon>.", "microsecond, microsec", "9.7.1"
   dictTestAdd "LiveCode Script", "matches", "operator", "Returns true if a string matches a wildcard pattern.", empty, "9.7.1"
   dictTestAdd "JSON Library", "JsonImport", "handler", "Parse JSON text into a LiveCode value.", empty, empty
   dictTestAdd "JSON Library", "JsonExport", "handler", "Format a LiveCode value as JSON text", empty, empty
   dictTestAdd "Data Grid", "dgData", "property", "Get or set the data array that the data grid will display.", empty, empty
   dictTestAdd "tsNet", "tsNetGet", "command", "Gets a URL without blocking.", empty, empty
   dictTestAdd "LiveCode Builder", "put", "statement", "Puts a value into a container.", empty, empty
   dictTestAdd "LiveCode Builder", "unsafe", "statement", "Marks statements that may call foreign handlers.", empty, empty
end TestMakeDictionary

-- Takes the made-up Dictionary away again, where tests share a process
private command TestRemoveDictionary
   if there is a stack "xtaTestDocs" then
      stop using stack "xtaTestDocs"
      delete stack "xtaTestDocs"
   end if
   xtaDictionaryForget
end TestRemoveDictionary

-- The result of the model's call pNumber, as it went back to the model
-- with the second request: its text, and whether it is an error
private function TestToolResult pNumber
   return xtaJsonText(xtaJsonGet(xtaJsonParse(TestBodyOf(sRequests[2])), "messages/3/content/" & pNumber & "/content"))
end TestToolResult

private function TestToolResultIsError pNumber
   return xtaJsonText(xtaJsonGet(xtaJsonParse(TestBodyOf(sRequests[2])), "messages/3/content/" & pNumber & "/is_error")) is "true"
end TestToolResultIsError

on TestTheDictionaryToolReadsEveryLibrary
   local tPort, tCalls, tText, tConversation
   put "lookup_dictionary" into tCalls[1]["name"]
   put "{" & TestQ("term") & ":" & TestQ("JsonImport") & "}" into tCalls[1]["input"]
   put "lookup_dictionary" into tCalls[2]["name"]
   put "{" & TestQ("term") & ":" & TestQ("the dgData") & "}" into tCalls[2]["input"]
   put "lookup_dictionary" into tCalls[3]["name"]
   put "{" & TestQ("term") & ":" & TestQ("json") & "}" into tCalls[3]["input"]
   put "lookup_dictionary" into tCalls[4]["name"]
   put "{" & TestQ("term") & ":" & TestQ("put") & "}" into tCalls[4]["input"]
   put "lookup_dictionary" into tCalls[5]["name"]
   put "{}" into tCalls[5]["input"]
   put TestStartServer("200 OK", TestToolAnswer(tCalls)) into tPort
   TestQueueAnswer "200 OK", TestAnswer("Use JsonImport.")
   TestOpenTheWindow "http://127.0.0.1:" & tPort
   TestMakeDictionary
   put "How do I read JSON?" into field "Prompt" of stack kWindow
   dispatch "xtaSendPrompt" to stack kMain
   TestAssert "asked twice", sServed is 2
   put TestToolResult(1) into tText
   TestDiagnostic tText
   TestAssert "a library's handler, with its library", "JsonImport (handler, JSON Library)" is among the lines of tText \
         and "Summary: Parse JSON text into a LiveCode value." is among the lines of tText and not TestToolResultIsError(1)
   TestAssert "the data grid's property, asked for with the", "dgData (property, Data Grid)" is among the lines of TestToolResult(2)
   put TestToolResult(3) into tText
   TestDiagnostic tText
   TestAssert "no entry: what that does not mean, the nearest entries and where it was looked for", \
         line 1 of tText contains "a handler of a library that is not installed, or of the user's own stacks, is not in the Dictionary" \
         and "JsonImport (handler, JSON Library): Parse JSON text into a LiveCode value." is among the lines of tText \
         and line -1 of tText is "It was looked for in the 5 libraries the Dictionary has here: xTalk Script, JSON Library, Data Grid, tsNet, xTalk Builder." \
         and not TestToolResultIsError(3)
   put TestToolResult(4) into tText
   TestAssert "a term of xTalk Script, as ever", "put (command)" is among the lines of tText and not (tText contains "Builder") \
         and tText is xtaDictionaryText("put", ideDocsFetchLCSData("put"))
   TestAssert "nothing asked for", TestToolResult(5) begins with "Give term, the name of an entry to read" and TestToolResultIsError(5)
   put field "Conversation" of stack kWindow into tConversation
   TestDiagnostic tConversation
   TestAssert "what the tool did is shown", ("Looked up" && quote & "JsonImport" & quote && "in the Dictionary") is among the lines of tConversation \
         and ("Looked up" && quote & "dgData" & quote && "in the Dictionary") is among the lines of tConversation \
         and ("Looked up" && quote & "json" & quote && "in the Dictionary: no entry") is among the lines of tConversation \
         and ("Looked up" && quote & "put" & quote && "in the Dictionary") is among the lines of tConversation \
         and "Looked up nothing in the Dictionary" is among the lines of tConversation
   TestRemoveDictionary
end TestTheDictionaryToolReadsEveryLibrary

-- search, and what narrows it: the model is told of them, and the tool
-- answers a short list
on TestTheDictionaryToolSearches
   local tPort, tCalls, tText, tSchema, tConversation
   put "lookup_dictionary" into tCalls[1]["name"]
   put "{" & TestQ("search") & ":" & TestQ("json") & "}" into tCalls[1]["input"]
   put "lookup_dictionary" into tCalls[2]["name"]
   put "{" & TestQ("search") & ":" & TestQ("json") & "," & TestQ("type") & ":" & TestQ("function") & "," & \
         TestQ("library") & ":" & TestQ("script") & "}" into tCalls[2]["input"]
   put "lookup_dictionary" into tCalls[3]["name"]
   put "{" & TestQ("new_only") & ":true}" into tCalls[3]["input"]
   put "lookup_dictionary" into tCalls[4]["name"]
   put "{" & TestQ("term") & ":" & TestQ("put") & "," & TestQ("search") & ":" & TestQ("json") & "}" into tCalls[4]["input"]
   put "lookup_dictionary" into tCalls[5]["name"]
   put "{" & TestQ("search") & ":" & TestQ("frobnicate") & "}" into tCalls[5]["input"]
   put "lookup_dictionary" into tCalls[6]["name"]
   put "{" & TestQ("term") & ":" & TestQ("put") & "," & TestQ("library") & ":" & TestQ("builder") & "}" into tCalls[6]["input"]
   put TestStartServer("200 OK", TestToolAnswer(tCalls)) into tPort
   TestQueueAnswer "200 OK", TestAnswer("Use JsonImport.")
   TestOpenTheWindow "http://127.0.0.1:" & tPort
   TestMakeDictionary
   put "How do I read JSON?" into field "Prompt" of stack kWindow
   dispatch "xtaSendPrompt" to stack kMain
   TestAssert "asked twice", sServed is 2
   put xtaJsonGet(xtaJsonParse(TestBodyOf(sRequests[1])), "tools/1/input_schema") into tSchema
   TestAssert "the model is told of search and of what narrows it", xtaJsonText(xtaJsonGet(tSchema, "properties/term/type")) is "string" \
         and xtaJsonText(xtaJsonGet(tSchema, "properties/search/type")) is "string" \
         and xtaJsonText(xtaJsonGet(tSchema, "properties/type/type")) is "string" \
         and xtaJsonText(xtaJsonGet(tSchema, "properties/library/type")) is "string" \
         and xtaJsonText(xtaJsonGet(tSchema, "properties/new_only/type")) is "boolean"
   TestAssert "and term is no longer required", xtaJsonType(xtaJsonMember(tSchema, "required")) is "missing"
   put TestToolResult(1) into tText
   TestDiagnostic tText
   TestAssert "a list, best first", not TestToolResultIsError(1) and tText is ("3 entries of the Dictionary for" && quote & "json" & quote & ", best first:" & return & \
         "JsonExport (handler, JSON Library): Format a LiveCode value as JSON text" & return & \
         "JsonImport (handler, JSON Library): Parse JSON text into a LiveCode value." & return & \
         "ArrayToJSON (function, xTalk Script): Parse an array to JSON" & return & \
         "Give an entry's name as term, with its library, to read it whole.")
   put TestToolResult(2) into tText
   TestDiagnostic tText
   TestAssert "of a type and a library", line 1 of tText is ("1 entry of the Dictionary for" && quote & "json" & quote && \
         "(of type function, of a library named like" && quote & "script" & quote & "), best first:") \
         and line 2 of tText begins with "ArrayToJSON (function, xTalk Script)"
   put TestToolResult(3) into tText
   TestAssert "new in OXT-Beyond's engine", line 1 of tText is "2 entries of the Dictionary (new in OXT-Beyond's engine), by name:" \
         and line 2 of tText begins with "matches" and line 3 of tText begins with "microseconds"
   TestAssert "a term wins over a search", "put (command)" is among the lines of TestToolResult(4)
   TestAssert "nothing found is said, and is not an error", TestToolResult(5) begins with "No entry of the Dictionary has" and not TestToolResultIsError(5)
   TestAssert "a term with its library: that library's entry of the name", "put (statement, xTalk Builder)" is among the lines of TestToolResult(6) \
         and not ("put (command)" is among the lines of TestToolResult(6))
   put field "Conversation" of stack kWindow into tConversation
   TestDiagnostic tConversation
   TestAssert "what the tool did is shown", ("Searched the Dictionary for" && quote & "json" & quote & ": 3 entries") is among the lines of tConversation \
         and ("Searched the Dictionary for" && quote & "json" & quote & ": 1 entry") is among the lines of tConversation \
         and "Listed entries of the Dictionary (new in OXT-Beyond's engine): 2 entries" is among the lines of tConversation \
         and ("Looked up" && quote & "put" & quote && "in the Dictionary") is among the lines of tConversation \
         and ("Searched the Dictionary for" && quote & "frobnicate" & quote & ": no entry") is among the lines of tConversation
   TestRemoveDictionary
end TestTheDictionaryToolSearches

--------------------------------------------------------------------------------
-- How a question ends: the reason the model stopped, a request tried again,
-- Stop, a closed window, and the tools of a long task

-- A question whose answer is one call to lookup_dictionary and pText,
-- stopped for pStop, then "It places a value." for whatever is asked next
private function TestStoppedCall pText, pStop
   local tPort, tContent
   put TestCallBlock("lookup_dictionary", "{" & TestQ("term") & ":" & TestQ("put") & "}", 1) into tContent
   if pText is not empty then
      put TestTextBlock(pText) & "," before tContent
   end if
   put TestStartServer("200 OK", TestStopAnswer(tContent, pStop)) into tPort
   TestQueueAnswer "200 OK", TestAnswer("It places a value.")
   return tPort
end TestStoppedCall

-- An answer that ended because the conversation filled the model's context
-- stops wherever the room ran out. Its call was carried out as if the
-- answer were whole; now it is not, more room is not asked for (there is
-- none to give), and the window says why the answer ends there.
on TestAFullContextIsNotCarriedOut
   local tPort, tNote, tConversation
   put TestStoppedCall("Let me look.", "model_context_window_exceeded") into tPort
   TestOpenTheWindow "http://127.0.0.1:" & tPort
   put "What does put do?" into field "Prompt" of stack kWindow
   dispatch "xtaSendPrompt" to stack kMain
   TestAssert "asked once: nothing went back, and no more room was asked for", sServed is 1
   put field "Conversation" of stack kWindow into tConversation
   TestDiagnostic tConversation
   TestAssert "the call was not carried out", not (tConversation contains "Looked up")
   put "Cut off because the conversation is now longer than the model can take in at once (its context is full)," && \
         "while the model was writing a call to lookup_dictionary, which was not carried out." && \
         "Press New to start a new conversation, or ask for less at a time." into tNote
   TestAssert "what it said is shown, and why it ends there", tConversation contains "Let me look." and tNote is among the lines of tConversation
   TestDiagnostic field "Status" of stack kWindow
   TestAssert "the status line says so", field "Status" of stack kWindow contains "the conversation has filled the model's context"
   put "Go on" into field "Prompt" of stack kWindow
   dispatch "xtaSendPrompt" to stack kMain
   TestAssert "the next question sends what was said, and no call", sServed is 2 and TestRequestBody() contains "Let me look." \
         and not (TestRequestBody() contains "tool_use")
end TestAFullContextIsNotCarriedOut

-- An answer the provider could not finish in the form its tools need is to
-- be discarded: its call is not carried out, and it is not sent back
on TestAnAnswerTheProviderCouldNotFinish
   local tPort, tNote, tConversation, tDoc
   put TestStoppedCall("I'll look.", "schema_enforcement_failed") into tPort
   TestOpenTheWindow "http://127.0.0.1:" & tPort
   put "What does put do?" into field "Prompt" of stack kWindow
   dispatch "xtaSendPrompt" to stack kMain
   TestAssert "asked once", sServed is 1
   put field "Conversation" of stack kWindow into tConversation
   TestDiagnostic tConversation
   TestAssert "the call was not carried out", not (tConversation contains "Looked up")
   put "The provider could not finish this answer in the form its tools need. Nothing it asked for was done," && \
         "and it is not sent with your next question. Ask again." into tNote
   TestAssert "the window says why", tNote is among the lines of tConversation
   TestAssert "and so does the status line", field "Status" of stack kWindow contains "the provider could not finish the answer"
   put "What does put do?" into field "Prompt" of stack kWindow
   dispatch "xtaSendPrompt" to stack kMain
   put xtaJsonParse(TestRequestBody()) into tDoc
   TestAssert "the next question does not send it", sServed is 2 and not (TestRequestBody() contains "I'll look.") \
         and not (TestRequestBody() contains "tool_use") and xtaJsonCount(xtaJsonMember(tDoc, "messages")) is 2
end TestAnAnswerTheProviderCouldNotFinish

-- An answer the provider paused is not finished: nothing it asked for is
-- done, and the window says to ask it to go on
on TestAPausedAnswerIsNotCarriedOut
   local tPort, tNote, tConversation
   put TestStoppedCall("Searching.", "pause_turn") into tPort
   TestOpenTheWindow "http://127.0.0.1:" & tPort
   put "What does put do?" into field "Prompt" of stack kWindow
   dispatch "xtaSendPrompt" to stack kMain
   TestAssert "asked once", sServed is 1
   put field "Conversation" of stack kWindow into tConversation
   TestDiagnostic tConversation
   TestAssert "the call was not carried out", not (tConversation contains "Looked up")
   put "The provider paused this answer before it was finished. Nothing it asked for was done. Ask the assistant to go on." into tNote
   TestAssert "the window says why", tConversation contains "Searching." and tNote is among the lines of tConversation
   TestAssert "and so does the status line", field "Status" of stack kWindow contains "the provider paused the answer"
end TestAPausedAnswerIsNotCarriedOut

-- Tools are used when the answer stopped to wait for them ("tool_use",
-- OpenAI's "tool_calls"), or when a server of the user's own says "stop",
-- "end_turn" or nothing; not when the provider says the answer ended for
-- another reason (TestAnAnswerThatEndedHasItsCallsCarriedOut)
on TestToolsWaitForTheirStopReason
   local tPort, tConversation
   put TestStoppedCall("Here.", "end_turn") into tPort
   TestOpenTheWindow "http://127.0.0.1:" & tPort
   put "What does put do?" into field "Prompt" of stack kWindow
   dispatch "xtaSendPrompt" to stack kMain
   put field "Conversation" of stack kWindow into tConversation
   TestDiagnostic tConversation
   TestAssert "an answer that ended with a call in it has the call carried out", sServed is 2 and tConversation contains "Looked up" \
         and tConversation contains "It places a value."
   put TestStoppedCall(empty, "stop") into tPort
   revIDESetPreference "cXTalkAssistant,baseUrl,anthropic", "http://127.0.0.1:" & tPort
   put "And now?" into field "Prompt" of stack kWindow
   dispatch "xtaSendPrompt" to stack kMain
   put field "Conversation" of stack kWindow into tConversation
   TestAssert "a server that says stop has its call carried out", sServed is 2 and TestCount(tConversation, "Looked up") is 2 \
         and TestCount(tConversation, "It places a value.") is 2
   put TestStoppedCall(empty, empty) into tPort
   revIDESetPreference "cXTalkAssistant,baseUrl,anthropic", "http://127.0.0.1:" & tPort
   put "And again?" into field "Prompt" of stack kWindow
   dispatch "xtaSendPrompt" to stack kMain
   TestAssert "and one that says nothing", sServed is 2 and TestCount(field "Conversation" of stack kWindow, "Looked up") is 3
end TestToolsWaitForTheirStopReason

-- What the activity row and the status line said while a request waited to
-- be asked again, a line each as they changed (xtaTestLook)
local sLooks, sLooking

on xtaTestLook
   local tLine
   if sLooking is not true or there is not a stack kWindow then
      exit xtaTestLook
   end if
   put field "Activity" of stack kWindow && "/" && field "Status" of stack kWindow into tLine
   if tLine contains "trying again" and tLine is not line -1 of sLooks then
      put tLine & return after sLooks
   end if
   send "xtaTestLook" to me in 50 milliseconds
end xtaTestLook

-- Stop, as the user presses it, pMilliseconds from now
private command TestPressStopIn pMilliseconds
   send "xtaTestPressStop" to me in pMilliseconds milliseconds
end TestPressStopIn

on xtaTestPressStop
   if there is a stack kWindow then
      TestNoteTheWindow "before stop"
      dispatch "xtaSendOrStop" to stack kMain
      TestNoteTheWindow "stopped"
   end if
end xtaTestPressStop

-- The answer of a provider that cannot take the request now: pStatus, with
-- pHeaders as more header lines, in place of the answer to request pNumber
private command TestQueueError pNumber, pStatus, pType, pHeaders
   local tBytes, tHead, tLine
   TestNeedsLibURL
   put textEncode("{" & TestQ("type") & ":" & TestQ("error") & "," & TestQ("error") & ":{" & TestQ("type") & ":" & TestQ(pType) & "," & \
         TestQ("message") & ":" & TestQ("The provider said so") & "}}", "UTF-8") into tBytes
   put "HTTP/1.1" && pStatus & crlf & "Content-Type: application/json" & crlf into tHead
   repeat for each line tLine in pHeaders
      put tLine & crlf after tHead
   end repeat
   put tHead & "Content-Length:" && the number of bytes of tBytes & crlf & "Connection: close" & crlf & crlf & tBytes into sResponses[pNumber]
end TestQueueError

-- An overloaded provider is asked again after the moment it says to wait,
-- and the window says so meanwhile. Before, the question failed at once.
on TestAnOverloadedProviderIsAskedAgain
   local tPort
   put TestStartServer("200 OK", TestAnswer("Hello.")) into tPort
   TestQueueError 1, "529 Overloaded", "overloaded_error", "retry-after: 1"
   TestQueueAnswer "200 OK", TestAnswer("Hello.")
   TestOpenTheWindow "http://127.0.0.1:" & tPort
   put empty into sLooks
   put true into sLooking
   send "xtaTestLook" to me in 50 milliseconds
   put "Hi" into field "Prompt" of stack kWindow
   dispatch "xtaSendPrompt" to stack kMain
   put false into sLooking
   TestDiagnostic sLooks
   TestAssert "asked again", sServed is 2
   TestAssert "the window said it would be, and when", \
         "The provider is overloaded: trying again in 1 second / The provider is overloaded: trying again in 1 second" is among the lines of sLooks
   TestDiagnostic sDuring[2]["asked"]["activity"]
   TestAssert "and that it was", sDuring[2]["asked"]["activity"] is "Trying again: waiting for test-model"
   TestAssert "the answer is shown", field "Conversation" of stack kWindow contains "Hello."
   TestAssert "as an answer, with no question left in the prompt", field "Prompt" of stack kWindow is empty \
         and field "Status" of stack kWindow begins with "Answered in"
end TestAnOverloadedProviderIsAskedAgain

-- It is asked again three times and no more; a request the provider
-- refused is not asked again at all
on TestAskingAgainGivesUp
   local tPort, tStart
   put TestStartServer("200 OK", TestAnswer("Hello.")) into tPort
   TestQueueError 1, "401 Unauthorized", "authentication_error"
   TestOpenTheWindow "http://127.0.0.1:" & tPort
   put the milliseconds into tStart
   put "Hi" into field "Prompt" of stack kWindow
   dispatch "xtaSendPrompt" to stack kMain
   TestAssert "a key that was not accepted is not tried again", sServed is 1 and the milliseconds - tStart < 1500
   TestAssert "the question is back in the prompt", field "Prompt" of stack kWindow is "Hi"
   put TestStartServer("200 OK", TestAnswer("Hello.")) into tPort
   TestQueueError 1, "503 Service Unavailable", "api_error", "retry-after-ms: 300"
   revIDESetPreference "cXTalkAssistant,baseUrl,anthropic", "http://127.0.0.1:" & tPort
   put "sk-from-env" into $ANTHROPIC_API_KEY
   put "Hi again" into field "Prompt" of stack kWindow
   dispatch "xtaSendPrompt" to stack kMain
   TestDiagnostic field "Status" of stack kWindow
   TestAssert "a server that stays unready is asked four times in all", sServed is 4
   TestAssert "and then the question is back in the prompt", field "Prompt" of stack kWindow is "Hi again" \
         and the label of button "Send" of stack kWindow is "Send"
end TestAskingAgainGivesUp

-- Stop ends the wait before a request is asked again, at once, and the
-- question is back in the prompt
on TestStopEndsTheWaitToAskAgain
   local tPort, tStart
   put TestStartServer("200 OK", TestAnswer("Hello.")) into tPort
   TestQueueError 1, "429 Too Many Requests", "rate_limit_error", "retry-after: 30"
   TestOpenTheWindow "http://127.0.0.1:" & tPort
   TestPressStopIn 400
   put the milliseconds into tStart
   put "Hi" into field "Prompt" of stack kWindow
   dispatch "xtaSendPrompt" to stack kMain
   TestDiagnostic sDuring[1]["before stop"]["activity"] && "/" && sDuring[1]["stopped"]["activity"] && "/" && field "Status" of stack kWindow
   TestAssert "it was waiting to ask again", sDuring[1]["before stop"]["activity"] begins with "Too many requests: trying again in"
   TestAssert "Stop says it is stopping", sDuring[1]["stopped"]["activity"] is "Stopping"
   TestAssert "and it stops at once, without asking again", sServed is 1 and the milliseconds - tStart < 5000
   TestAssert "the question is back in the prompt", field "Prompt" of stack kWindow is "Hi"
   TestAssert "the status line says who stopped it", field "Status" of stack kWindow begins with "You stopped it."
   TestAssert "Send is Send again", the label of button "Send" of stack kWindow is "Send" and not the visible of field "Activity" of stack kWindow
end TestStopEndsTheWaitToAskAgain

-- Where libURL has no way to end a request (an older one, or another
-- engine's), Stop works as it did: the answer on its way is waited for,
-- and the tools it asks for are not used
on TestStopWaitsWhereARequestCannotBeEnded
   local tPort, tCalls
   create invisible stack "xtaTestNoCancel"
   set the script of stack "xtaTestNoCancel" to "on ulCancelRequest" & return & "throw " & quote & "no such handler" & quote & return & "end ulCancelRequest"
   insert the script of stack "xtaTestNoCancel" into front
   put "last_error" into tCalls[1]["name"]
   put "{}" into tCalls[1]["input"]
   put TestStartServer("200 OK", TestToolAnswer(tCalls)) into tPort
   TestQueueAnswer "200 OK", TestAnswer("Done.")
   TestOpenTheWindow "http://127.0.0.1:" & tPort
   put true into sPressEscape
   put "What went wrong?" into field "Prompt" of stack kWindow
   dispatch "xtaSendPrompt" to stack kMain
   remove the script of stack "xtaTestNoCancel" from front
   TestDiagnostic sDuring[1]["escaped"]["status"] && "/" && sDuring[1]["escaped"]["activity"]
   TestAssert "Escape asks it to stop", sDuring[1]["escaped"]["status"] begins with "Stopping after the answer" \
         and sDuring[1]["escaped"]["activity"] begins with "Stopping after the answer"
   TestAssert "asked once", sServed is 1
   TestDiagnostic field "Conversation" of stack kWindow
   TestAssert "the tool was not used", "Did not use last_error: you pressed Stop" is among the lines of field "Conversation" of stack kWindow
   TestDiagnostic field "Status" of stack kWindow
   TestAssert "the status line says it was stopped", field "Status" of stack kWindow contains "you stopped it"
   TestAssert "Send is Send again", the label of button "Send" of stack kWindow is "Send" and the enabled of button "Send" of stack kWindow
   TestAssert "and the row is gone", not the visible of field "Activity" of stack kWindow
end TestStopWaitsWhereARequestCannotBeEnded

-- What the user does while a question is on its way: types pText into the
-- prompt, or closes the window, pMilliseconds from now
private command TestTypeIn pMilliseconds, pText
   send "xtaTestType" && quote & pText & quote to me in pMilliseconds milliseconds
end TestTypeIn

on xtaTestType pText
   if there is a stack kWindow then
      put pText into field "Prompt" of stack kWindow
   end if
end xtaTestType

private command TestCloseTheWindowIn pMilliseconds
   send "xtaTestCloseTheWindow" to me in pMilliseconds milliseconds
end TestCloseTheWindowIn

on xtaTestCloseTheWindow
   if there is a stack kWindow then
      close stack kWindow
   end if
end xtaTestCloseTheWindow

-- A window the user closed stays in memory until the engine is idle, which
-- it is not while a test runs: removes it as the engine then does
private command TestTheEngineIsIdle
   if there is a stack kWindow and the mode of stack kWindow is 0 then
      delete stack kWindow
   end if
end TestTheEngineIsIdle

-- The prompt can be typed in while the assistant works. A question that
-- fails goes back into it above what was typed since, which was
-- overwritten before.
on TestAFailedQuestionKeepsWhatWasTyped
   local tPort
   put TestStartServer("200 OK", TestAnswer("Hello.")) into tPort
   TestQueueError 1, "400 Bad Request", "invalid_request_error"
   put 500 into sDelay
   TestOpenTheWindow "http://127.0.0.1:" & tPort
   TestTypeIn 150, "And another thing"
   put "Hi" into field "Prompt" of stack kWindow
   dispatch "xtaSendPrompt" to stack kMain
   TestDiagnostic field "Prompt" of stack kWindow
   TestAssert "asked once", sServed is 1
   TestAssert "the question is back, above what was typed since", \
         field "Prompt" of stack kWindow is ("Hi" & return & return & "And another thing")
   TestAssert "and is not in the conversation", not (field "Conversation" of stack kWindow contains "And another thing")
end TestAFailedQuestionKeepsWhatWasTyped

-- A question that fails while the window is closed: when the window opens
-- again the question is in the prompt and the window says why it was not
-- answered. Before, both were lost.
on TestAQuestionThatFailsWithTheWindowClosed
   local tPort
   put TestStartServer("200 OK", TestAnswer("Hello.")) into tPort
   TestQueueError 1, "400 Bad Request", "invalid_request_error"
   put 500 into sDelay
   TestOpenTheWindow "http://127.0.0.1:" & tPort
   TestCloseTheWindowIn 150
   put "Hi there" into field "Prompt" of stack kWindow
   dispatch "xtaSendPrompt" to stack kMain
   TestAssert "asked once", sServed is 1
   TestTheEngineIsIdle
   TestAssert "the window was closed when the request failed", there is not a stack kWindow
   dispatch "xtalkAssistantMenuPick" to stack kMain
   TestAssert "the window is open again", there is a stack kWindow
   TestDiagnostic field "Prompt" of stack kWindow && "/" && field "Status" of stack kWindow
   TestAssert "with the question in the prompt", field "Prompt" of stack kWindow is "Hi there"
   TestAssert "and why it was not answered", \
         field "Status" of stack kWindow is "Your last question was not answered: The provider answered with an error (400)."
   TestAssert "the question is not in the conversation", not (field "Conversation" of stack kWindow contains "Hi there")
   close stack kWindow
   TestTheEngineIsIdle
   dispatch "xtalkAssistantMenuPick" to stack kMain
   TestAssert "it is said once", field "Prompt" of stack kWindow is empty \
         and not (field "Status" of stack kWindow contains "was not answered")
end TestAQuestionThatFailsWithTheWindowClosed

-- With the window closed nobody sees the rounds of corrections: the answer
-- is kept as it is, and its code is not sent back. Before, the rounds went
-- on to the last.
on TestFixRoundsStopWhenTheWindowIsClosed
   local tPort, tBad, tGood
   put "Here:" & return & TestBlock("livecodescript", "on mouseUp" & return & "   put 1 inot tX" & return & "end mouseUp") into tBad
   put "Fixed:" & return & TestBlock("livecodescript", "on mouseUp" & return & "   beep" & return & "end mouseUp") into tGood
   put TestStartServer("200 OK", TestAnswer(tBad)) into tPort
   TestQueueAnswer "200 OK", TestAnswer(tGood)
   put 500 into sDelay
   TestOpenTheWindow "http://127.0.0.1:" & tPort
   TestCloseTheWindowIn 150
   put "Write a mouseUp handler" into field "Prompt" of stack kWindow
   dispatch "xtaSendPrompt" to stack kMain
   TestAssert "asked once: the code was not sent back", sServed is 1
   TestTheEngineIsIdle
   TestAssert "the window was closed", there is not a stack kWindow
   dispatch "xtalkAssistantMenuPick" to stack kMain
   TestDiagnostic field "Conversation" of stack kWindow
   TestAssert "the answer is there when the window opens again", field "Conversation" of stack kWindow contains "Here:"
   TestAssert "with what the check found", field "Conversation" of stack kWindow contains "Compile check"
   TestAssert "and nothing waits in the prompt", field "Prompt" of stack kWindow is empty
end TestFixRoundsStopWhenTheWindowIsClosed

-- Nor does the model go on from one round of tools to the next: the
-- results of the round it had asked for are kept, for the next question
on TestToolsStopWhenTheWindowIsClosed
   local tPort, tCalls
   put "last_error" into tCalls[1]["name"]
   put "{}" into tCalls[1]["input"]
   put TestStartServer("200 OK", TestToolAnswer(tCalls)) into tPort
   put 500 into sDelay
   TestOpenTheWindow "http://127.0.0.1:" & tPort
   TestCloseTheWindowIn 150
   put "What went wrong?" into field "Prompt" of stack kWindow
   dispatch "xtaSendPrompt" to stack kMain
   TestAssert "asked once", sServed is 1
   TestTheEngineIsIdle
   put TestStartServer("200 OK", TestAnswer("Nothing went wrong.")) into tPort
   revIDESetPreference "cXTalkAssistant,baseUrl,anthropic", "http://127.0.0.1:" & tPort
   dispatch "xtalkAssistantMenuPick" to stack kMain
   put "Go on" into field "Prompt" of stack kWindow
   dispatch "xtaSendPrompt" to stack kMain
   TestDiagnostic TestRequestBody()
   TestAssert "the next question sends the tool's result", sServed is 1 and TestRequestBody() contains "tool_result" \
         and TestRequestBody() contains "toolu_1"
   TestAssert "and is answered", field "Conversation" of stack kWindow contains "Nothing went wrong."
end TestToolsStopWhenTheWindowIsClosed

-- How many tools the model may use for one question is a setting: 25
-- unless the user says otherwise, from 10 to 100
on TestTheToolBudgetIsASetting
   local tBudget
   revIDESetPreference "cXTalkAssistant,enabled", true
   dispatch function "xtaToolBudget" to stack kMain
   TestAssert "the usual 25", the result is 25
   dispatch "xtaSetToolBudget" to stack kMain with 40
   TestAssert "a number is kept", the result is empty and revIDEGetPreference("cXTalkAssistant,toolCalls") is 40
   dispatch function "xtaToolBudget" to stack kMain
   TestAssert "and counts", the result is 40
   dispatch "xtaSetToolBudget" to stack kMain with 9
   put the result into tBudget
   TestDiagnostic tBudget
   TestAssert "fewer than 10 are refused, in plain words", tBudget is "The tools for one question are a whole number from 10 to 100."
   dispatch "xtaSetToolBudget" to stack kMain with 101
   TestAssert "and more than 100", the result is "The tools for one question are a whole number from 10 to 100."
   dispatch "xtaSetToolBudget" to stack kMain with "12.5"
   TestAssert "and half a tool", the result is not empty
   dispatch "xtaSetToolBudget" to stack kMain with "many"
   TestAssert "and what is no number", the result is not empty
   dispatch function "xtaToolBudget" to stack kMain
   TestAssert "what was kept stays", the result is 40 and revIDEGetPreference("cXTalkAssistant,toolCalls") is 40
   dispatch "xtaSetToolBudget" to stack kMain with " 10 "
   dispatch function "xtaToolBudget" to stack kMain
   TestAssert "the least is 10", the result is 10
   dispatch "xtaSetToolBudget" to stack kMain with 100
   dispatch function "xtaToolBudget" to stack kMain
   TestAssert "the most is 100", the result is 100
   dispatch "xtaSetToolBudget" to stack kMain with empty
   dispatch function "xtaToolBudget" to stack kMain
   TestAssert "nothing set is the usual 25 again", the result is 25 and revIDEGetPreference("cXTalkAssistant,toolCalls") is empty
   revIDESetPreference "cXTalkAssistant,toolCalls", 500
   dispatch function "xtaToolBudget" to stack kMain
   TestAssert "as is a preference that is out of range", the result is 25
   revIDESetPreference "cXTalkAssistant,toolCalls", empty
end TestTheToolBudgetIsASetting

-- The model is told how many tools it has for a question, in words that
-- are the same for every request (the provider's cache keeps what comes
-- before them), and not at all when it has no tools
on TestTheModelIsToldItsTools
   local tPort, tCalls, tDoc, tFirst, tSecond
   put "last_error" into tCalls[1]["name"]
   put "{}" into tCalls[1]["input"]
   put TestStartServer("200 OK", TestToolAnswer(tCalls)) into tPort
   TestQueueAnswer "200 OK", TestAnswer("Nothing went wrong.")
   TestOpenTheWindow "http://127.0.0.1:" & tPort
   put "What went wrong?" into field "Prompt" of stack kWindow
   dispatch "xtaSendPrompt" to stack kMain
   put xtaJsonParse(TestBodyOf(sRequests[1])) into tDoc
   put xtaJsonRaw(TestBodyOf(sRequests[1]), xtaJsonMember(tDoc, "system")) into tFirst
   TestDiagnostic xtaJsonText(xtaJsonGet(tDoc, "system/2/text"))
   TestAssert "after the guide", xtaJsonText(xtaJsonGet(tDoc, "system/2/text")) contains "You may use up to 25 tools to answer one question"
   TestAssert "with what to do when they run out", xtaJsonText(xtaJsonGet(tDoc, "system/2/text")) contains "say what you have done and what is left to do"
   TestAssert "outside what the cache keeps", xtaJsonType(xtaJsonGet(tDoc, "system/2/cache_control")) is "missing" \
         and xtaJsonText(xtaJsonGet(tDoc, "system/1/cache_control/type")) is "ephemeral"
   put xtaJsonParse(TestBodyOf(sRequests[2])) into tDoc
   put xtaJsonRaw(TestBodyOf(sRequests[2]), xtaJsonMember(tDoc, "system")) into tSecond
   TestAssert "the same in the next request, with no count of what was used", sServed is 2 and tSecond is tFirst
   dispatch "xtaSetToolBudget" to stack kMain with 40
   put TestStartServer("200 OK", TestAnswer("Hello.")) into tPort
   revIDESetPreference "cXTalkAssistant,baseUrl,anthropic", "http://127.0.0.1:" & tPort
   put "Hi" into field "Prompt" of stack kWindow
   dispatch "xtaSendPrompt" to stack kMain
   TestAssert "the number is the user's", TestRequestBody() contains "You may use up to 40 tools"
   revIDESetPreference "cXTalkAssistant,tools", false
   put "Hi again" into field "Prompt" of stack kWindow
   dispatch "xtaSendPrompt" to stack kMain
   TestAssert "a model without tools is told nothing of them", not (TestRequestBody() contains "You may use up to")
   revIDESetPreference "cXTalkAssistant,tools", empty
   revIDESetPreference "cXTalkAssistant,toolCalls", empty
end TestTheModelIsToldItsTools

-- When the tools for a question are used up, the window says so under
-- what was done and offers Go on, which asks the model to go on with all
-- its tools again. Before, the task ended there with a word in the status
-- line.
on TestGoOnWhenTheToolsAreUsedUp
   local tPort, tCalls, tConversation, tNote, tDoc, tLine
   put "last_error" into tCalls[1]["name"]
   put "{}" into tCalls[1]["input"]
   put TestStartServer("200 OK", TestToolAnswer(tCalls)) into tPort
   TestOpenTheWindow "http://127.0.0.1:" & tPort
   dispatch "xtaSetToolBudget" to stack kMain with 10
   put "What went wrong?" into field "Prompt" of stack kWindow
   dispatch "xtaSendPrompt" to stack kMain
   -- 10 tools, then told they are used up, then asked once more
   TestAssert "it stops after the user's number of tools", sServed is 12
   TestDiagnostic TestBodyOf(sRequests[12])
   TestAssert "the model was told, and what to do", TestBodyOf(sRequests[12]) contains "you have used the 10 tools you may use for one question" \
         and TestBodyOf(sRequests[12]) contains "Say what you have done and what is left to do"
   put field "Conversation" of stack kWindow into tConversation
   TestDiagnostic tConversation
   put "Stopped here: the assistant has used the 10 tools it may use for one question. What they did is listed above." into tNote
   TestAssert "the window says why it stopped", tNote is among the lines of tConversation
   put lineOffset(tNote, tConversation) into tLine
   TestAssert "and offers to go on, as a link", line tLine + 1 of tConversation is "Go on" \
         and the textStyle of line tLine + 1 of field "Conversation" of stack kWindow contains "link" \
         and the linkText of line tLine + 1 of field "Conversation" of stack kWindow is "goon"
   TestAssert "the status line says it too", field "Status" of stack kWindow contains "used up its tools"
   -- Go on: one more tool, and then the answer
   put TestStartServer("200 OK", TestToolAnswer(tCalls)) into tPort
   TestQueueAnswer "200 OK", TestAnswer("All done.")
   revIDESetPreference "cXTalkAssistant,baseUrl,anthropic", "http://127.0.0.1:" & tPort
   put "Something I was typing" into field "Prompt" of stack kWindow
   dispatch "xtaConversationLink" to stack kMain with "goon"
   TestAssert "the model is asked to go on, and has its tools again", sServed is 2
   put xtaJsonParse(TestBodyOf(sRequests[1])) into tDoc
   TestDiagnostic TestBodyOf(sRequests[1])
   TestAssert "as the user's next words", xtaJsonText(xtaJsonGet(tDoc, "messages/" & xtaJsonCount(xtaJsonMember(tDoc, "messages")) & "/content")) is "Go on."
   TestAssert "the note is not sent", not (TestBodyOf(sRequests[1]) contains "Stopped here")
   put field "Conversation" of stack kWindow into tConversation
   TestDiagnostic tConversation
   TestAssert "the answer is shown", tConversation contains "All done."
   TestAssert "the note stays, and the link goes", tNote is among the lines of tConversation and "Go on" is not among the lines of tConversation
   TestAssert "what was in the prompt stays there", field "Prompt" of stack kWindow is "Something I was typing"
   revIDESetPreference "cXTalkAssistant,toolCalls", empty
end TestGoOnWhenTheToolsAreUsedUp

-- Escape, as the user presses it when the second request of a question
-- has reached the server (the first is held for sDelay, so there is time
-- to see it)
on xtaTestEscapeAfterTheFirst
   if sServed >= 1 then
      put true into sPressEscape
   else
      send "xtaTestEscapeAfterTheFirst" to me in 20 milliseconds
   end if
end xtaTestEscapeAfterTheFirst

-- A task that stops on an error, or that the user stops, says so under
-- what was done, and can be gone on with
on TestATaskThatStopsSaysWhy
   local tPort, tCalls, tConversation, tNote, tLine
   put "last_error" into tCalls[1]["name"]
   put "{}" into tCalls[1]["input"]
   put TestStartServer("200 OK", TestToolAnswer(tCalls)) into tPort
   TestQueueError 2, "400 Bad Request", "invalid_request_error"
   TestOpenTheWindow "http://127.0.0.1:" & tPort
   put "What went wrong?" into field "Prompt" of stack kWindow
   dispatch "xtaSendPrompt" to stack kMain
   put field "Conversation" of stack kWindow into tConversation
   TestDiagnostic tConversation
   put "Stopped here on an error: The provider answered with an error (400)." into tNote
   put lineOffset(tNote, tConversation) into tLine
   TestAssert "an error after the first tools is named under them", sServed is 2 and tLine > 0 and line tLine of tConversation is tNote
   TestAssert "with Go on", line tLine + 1 of tConversation is "Go on"
   TestAssert "the question stays in the conversation, not in the prompt", tConversation contains "What went wrong?" \
         and field "Prompt" of stack kWindow is empty
   -- Stop, while the answer after the next tools is on its way
   put TestStartServer("200 OK", TestToolAnswer(tCalls)) into tPort
   TestQueueAnswer "200 OK", TestAnswer("Never shown.")
   revIDESetPreference "cXTalkAssistant,baseUrl,anthropic", "http://127.0.0.1:" & tPort
   put 500 into sDelay
   send "xtaTestEscapeAfterTheFirst" to me in 20 milliseconds
   dispatch "xtaConversationLink" to stack kMain with "goon"
   put field "Conversation" of stack kWindow into tConversation
   TestDiagnostic tConversation
   TestAssert "Stop ends the request", sServed is 2 and not (tConversation contains "Never shown.")
   put "Stopped here: you pressed Stop." into tNote
   put lineOffset(tNote, tConversation) into tLine
   TestAssert "and is named under what was done", tLine > 0 and line tLine of tConversation is tNote
   TestAssert "with Go on, once", line tLine + 1 of tConversation is "Go on" and TestCount(tConversation, return & "Go on" & return) is 1
   TestAssert "the status line says who stopped it", field "Status" of stack kWindow contains "you stopped it"
end TestATaskThatStopsSaysWhy

-- "Go on" is not offered under an answer that going on would cut off the
-- same way: one that filled the model's context, here after the tools of
-- the question were used up. The note of the tools used to bring the link
-- back.
on TestNoGoOnWhenTheContextIsFull
   local tPort, tCalls, tConversation
   put "last_error" into tCalls[1]["name"]
   put "{}" into tCalls[1]["input"]
   put TestStartServer("200 OK", TestToolAnswer(tCalls)) into tPort
   repeat 10 times
      TestQueueAnswer "200 OK", TestToolAnswer(tCalls)
   end repeat
   TestQueueAnswer "200 OK", TestStopAnswer(TestTextBlock("Ten things are done."), "model_context_window_exceeded")
   TestOpenTheWindow "http://127.0.0.1:" & tPort
   dispatch "xtaSetToolBudget" to stack kMain with 10
   put "What went wrong?" into field "Prompt" of stack kWindow
   dispatch "xtaSendPrompt" to stack kMain
   put field "Conversation" of stack kWindow into tConversation
   TestDiagnostic tConversation
   TestAssert "ten tools, one not run, and the last answer", sServed is 12 and tConversation contains "Ten things are done."
   TestAssert "the window says the context is full", tConversation contains "(its context is full). Press New to start a new conversation"
   TestAssert "and that the tools are used up", tConversation contains "Stopped here: the assistant has used the 10 tools it may use for one question."
   TestAssert "Go on is not offered", "Go on" is not among the lines of tConversation
   revIDESetPreference "cXTalkAssistant,toolCalls", empty
end TestNoGoOnWhenTheContextIsFull

-- With the window closed, a request that failed is not asked again: nobody
-- is there to see it wait. The question and why it was not answered wait
-- for the window's next opening.
on TestAskingAgainStopsWhenTheWindowIsClosed
   local tPort
   put TestStartServer("200 OK", TestAnswer("Hello.")) into tPort
   TestQueueError 1, "529 Overloaded", "overloaded_error"
   TestOpenTheWindow "http://127.0.0.1:" & tPort
   -- (the first wait before it is asked again is two seconds)
   TestCloseTheWindowIn 500
   put "Hi there" into field "Prompt" of stack kWindow
   dispatch "xtaSendPrompt" to stack kMain
   TestAssert "it was asked once, and not again", sServed is 1
   TestTheEngineIsIdle
   dispatch "xtalkAssistantMenuPick" to stack kMain
   TestDiagnostic field "Prompt" of stack kWindow && "/" && field "Status" of stack kWindow
   TestAssert "the question is in the prompt when the window opens", field "Prompt" of stack kWindow is "Hi there"
   TestAssert "and why it was not answered", field "Status" of stack kWindow begins with "Your last question was not answered:"
end TestAskingAgainStopsWhenTheWindowIsClosed

--------------------------------------------------------------------------------
-- With Anthropic's API: an answer goes back as it came, its thinking in
-- its place, and what was sent once is sent the same way from then on.
-- Claude's models that think refuse an answer of theirs that comes back
-- changed, or with something changed before it.

-- An answer as Anthropic gives it, with pContent as its content (a JSON
-- array) and pStop as why it stopped
private function TestContentAnswer pContent, pStop
   return "{" & TestQ("content") & ":" & pContent & "," & TestQ("stop_reason") & ":" & TestQ(pStop) & "," & \
         TestQ("usage") & ":{" & TestQ("input_tokens") & ":10," & TestQ("output_tokens") & ":20}}"
end TestContentAnswer

-- Message pIndex of request pRequest, exactly as it was sent
private function TestMessageOf pRequest, pIndex
   local tBody
   put TestBodyOf(sRequests[pRequest]) into tBody
   return xtaJsonRaw(tBody, xtaJsonGet(xtaJsonParse(tBody), "messages/" & pIndex))
end TestMessageOf

on TestThinkingGoesBackAsItCame
   local tPort, tFirst, tSecond, tBody, tDoc, tConversation, tLine
   set the caseSensitive to true
   -- (spaced as the assistant would not space it, to see it is not rebuilt)
   put "[ {" & TestQ("type") & ":" & TestQ("thinking") & "," & TestQ("thinking") & ":" & TestQ("The Dictionary has it.") & "," & \
         TestQ("signature") & ":" & TestQ("c2lnMQ==") & "} , " & \
         TestCallBlock("lookup_dictionary", "{ " & TestQ("term") & " : " & TestQ("put") & " }", 1) & " ]" into tFirst
   put "[" & TestThinkingBlock() & "," & TestTextBlock("It places a value.") & "]" into tSecond
   put TestStartServer("200 OK", TestContentAnswer(tFirst, "tool_use")) into tPort
   TestQueueAnswer "200 OK", TestContentAnswer(tSecond, "end_turn")
   TestAsAtTheProvidersOwnAddress
   TestOpenTheWindow "http://127.0.0.1:" & tPort
   put "What does put do?" into field "Prompt" of stack kWindow
   dispatch "xtaSendPrompt" to stack kMain
   TestAssert "asked twice", sServed is 2
   put TestBodyOf(sRequests[2]) into tBody
   TestDiagnostic tBody
   put xtaJsonParse(tBody) into tDoc
   TestAssert "the answer went back as it came, its thinking before its call", \
         xtaJsonRaw(tBody, xtaJsonGet(tDoc, "messages/2/content")) is tFirst
   TestAssert "with the result of its call after it", xtaJsonText(xtaJsonGet(tDoc, "messages/3/content/1/tool_use_id")) is "toolu_1" \
         and xtaJsonText(xtaJsonGet(tDoc, "messages/3/content/1/content")) contains "put <value> into <container>"
   put field "Conversation" of stack kWindow into tConversation
   TestDiagnostic tConversation
   put lineOffset("Thought: The Dictionary has it.", tConversation) into tLine
   TestAssert "the window says what the model thought, on one line", tLine > 0 and line tLine of tConversation is "Thought: The Dictionary has it."
   TestAssert "a quiet one: small and in italics", the textStyle of line tLine of field "Conversation" of stack kWindow is "italic" \
         and the textSize of line tLine of field "Conversation" of stack kWindow is 10
   TestAssert "under who answers, before what the tool did", line tLine - 1 of tConversation is "xTalk Assistant" \
         and line tLine + 1 of tConversation begins with "Looked up"
   TestAssert "thinking that came back empty shows nothing", TestCount(tConversation, "Thought:") is 1

   put "And get?" into field "Prompt" of stack kWindow
   dispatch "xtaSendPrompt" to stack kMain
   TestAssert "asked a third time", sServed is 3
   put TestBodyOf(sRequests[3]) into tBody
   put xtaJsonParse(tBody) into tDoc
   TestAssert "what was sent before is sent as it was", TestMessageOf(3, 1) is TestMessageOf(2, 1) \
         and TestMessageOf(3, 2) is TestMessageOf(2, 2) and TestMessageOf(3, 3) is TestMessageOf(2, 3)
   TestAssert "and the second answer as it came", xtaJsonRaw(tBody, xtaJsonGet(tDoc, "messages/4/content")) is tSecond \
         and xtaJsonCount(xtaJsonMember(tDoc, "messages")) is 5
   TestAsAtABaseUrlAgain
   put "And set?" into field "Prompt" of stack kWindow
   dispatch "xtaSendPrompt" to stack kMain
   put TestBodyOf(sRequests[4]) into tBody
   put xtaJsonParse(tBody) into tDoc
   TestAssert "a server of the user's own is asked for nothing new", xtaJsonType(xtaJsonMember(tDoc, "thinking")) is "missing" \
         and not (tBody contains "budget_tokens") and not (tBody contains "temperature")
end TestThinkingGoesBackAsItCame

-- When what the model was told or offered changes in the middle of a
-- conversation (here the user takes away the tools that change stacks),
-- the thinking made before would be refused: the answers so far go back
-- as their text, and the ones made from then on as they came
on TestThinkingIsLeftOutAfterTheToolsChange
   local tPort, tContent, tBody, tDoc
   set the caseSensitive to true
   put "[" & TestThinkingBlock() & "," & TestTextBlock("Hello.") & "]" into tContent
   put TestStartServer("200 OK", TestContentAnswer(tContent, "end_turn")) into tPort
   TestAsAtTheProvidersOwnAddress
   TestOpenTheWindow "http://127.0.0.1:" & tPort
   put "Hi" into field "Prompt" of stack kWindow
   dispatch "xtaSendPrompt" to stack kMain
   revIDESetPreference "cXTalkAssistant,build", false
   put "Hi again" into field "Prompt" of stack kWindow
   dispatch "xtaSendPrompt" to stack kMain
   put TestBodyOf(sRequests[2]) into tBody
   TestDiagnostic tBody
   put xtaJsonParse(tBody) into tDoc
   TestAssert "the answer made with the other tools goes back without its thinking", not (tBody contains "signature") \
         and xtaJsonText(xtaJsonGet(tDoc, "messages/2/content")) is "Hello."
   put "Once more" into field "Prompt" of stack kWindow
   dispatch "xtaSendPrompt" to stack kMain
   TestAssert "asked three times", sServed is 3
   put TestBodyOf(sRequests[3]) into tBody
   put xtaJsonParse(tBody) into tDoc
   TestAssert "the answer made since goes back as it came", xtaJsonRaw(tBody, xtaJsonGet(tDoc, "messages/4/content")) is tContent
   TestAssert "and the older one as it was sent the last time", TestMessageOf(3, 2) is TestMessageOf(2, 2)
   TestAsAtABaseUrlAgain
   revIDESetPreference "cXTalkAssistant,build", empty
end TestThinkingIsLeftOutAfterTheToolsChange

-- Should Anthropic all the same refuse the thinking sent back to it, the
-- request is made again at once without it, and the user sees the answer
on TestRefusedThinkingIsAskedAgainWithoutIt
   local tPort, tContent, tBody
   put "[" & TestThinkingBlock() & "," & TestTextBlock("Hello.") & "]" into tContent
   put TestStartServer("200 OK", TestContentAnswer(tContent, "end_turn")) into tPort
   TestQueueAnswer "400 Bad Request", "{" & TestQ("type") & ":" & TestQ("error") & "," & TestQ("error") & ":{" & \
         TestQ("type") & ":" & TestQ("invalid_request_error") & "," & TestQ("message") & ":" & \
         TestQ("messages.1.content.0: Invalid `signature` in `thinking` block. The block is bound to a different conversation.") & "}}"
   TestQueueAnswer "200 OK", TestAnswer("Hello again.")
   TestAsAtTheProvidersOwnAddress
   TestOpenTheWindow "http://127.0.0.1:" & tPort
   put "Hi" into field "Prompt" of stack kWindow
   dispatch "xtaSendPrompt" to stack kMain
   put "Hi again" into field "Prompt" of stack kWindow
   dispatch "xtaSendPrompt" to stack kMain
   TestAsAtABaseUrlAgain
   TestAssert "asked again after the refusal", sServed is 3
   TestAssert "first with the thinking", TestBodyOf(sRequests[2]) contains "signature"
   put TestBodyOf(sRequests[3]) into tBody
   TestAssert "then without it, the answer as its text", not (tBody contains "signature") \
         and xtaJsonText(xtaJsonGet(xtaJsonParse(tBody), "messages/2/content")) is "Hello."
   TestAssert "and the answer is shown", field "Conversation" of stack kWindow contains "Hello again."
end TestRefusedThinkingIsAskedAgainWithoutIt

-- The open script stays with the question it went with: it is not moved
-- to the latest question (as 0.2.9 moved it, changing a message already
-- sent), and goes again only when it has changed
on TestTheScriptStaysWithItsQuestion
   local tPort, tStub, tScript, tText
   set the caseSensitive to true
   create stack "xtaTestWork"
   -- A Script Editor with the stack's script open in it
   put "on revSEGetCurrentObject" & return & "return the long id of stack `xtaTestWork`" & return & "end revSEGetCurrentObject" & return & \
         "function revSEGetScript" & return & "return the cScript of me" & return & "end revSEGetScript" into tScript
   replace "`" with quote in tScript
   create invisible stack "xtaTestEditor"
   set the script of stack "xtaTestEditor" to tScript
   put "on mouseUp" & return & "   beep" & return & "end mouseUp" into tScript
   set the cScript of stack "xtaTestEditor" to tScript
   put the script of stack "xtaTestIDE" into tStub
   replace ("function revTopMostScriptEditor" & return & "return empty") with \
         ("function revTopMostScriptEditor" & return & "return the long id of stack " & quote & "xtaTestEditor" & quote) in tStub
   put return & "function revIDEStackOfObject pObject" & return & "return pObject" & return & "end revIDEStackOfObject" after tStub
   set the script of stack "xtaTestIDE" to tStub
   put TestStartServer("200 OK", TestAnswer("It beeps.")) into tPort
   TestAsAtTheProvidersOwnAddress
   TestOpenTheWindow "http://127.0.0.1:" & tPort
   put "What does it do?" into field "Prompt" of stack kWindow
   dispatch "xtaSendPrompt" to stack kMain with empty, empty, true
   put xtaJsonText(xtaJsonGet(xtaJsonParse(TestBodyOf(sRequests[1])), "messages/1/content")) into tText
   TestDiagnostic tText
   TestAssert "the script goes with the question", tText contains ("The script I am editing, of stack" && quote & "xtaTestWork" & quote & ":") \
         and tText contains tScript
   put "And when?" into field "Prompt" of stack kWindow
   dispatch "xtaSendPrompt" to stack kMain with empty, empty, true
   TestAssert "asked twice", sServed is 2
   TestAssert "the first question is sent as it was sent, script and all", TestMessageOf(2, 1) is TestMessageOf(1, 1)
   put xtaJsonText(xtaJsonGet(xtaJsonParse(TestBodyOf(sRequests[2])), "messages/3/content")) into tText
   TestDiagnostic tText
   TestAssert "the script has not changed: the second says so, without it", \
         tText is ("And when?" & return & return & "(The script I am editing, of stack" && quote & "xtaTestWork" & quote & ", is as I last sent it.)")
   -- The user edits the script
   put "on mouseUp" & return & "   beep 2" & return & "end mouseUp" into tScript
   set the cScript of stack "xtaTestEditor" to tScript
   put "And now?" into field "Prompt" of stack kWindow
   dispatch "xtaSendPrompt" to stack kMain with empty, empty, true
   TestAssert "asked three times", sServed is 3
   TestAssert "what was sent stays as it was", TestMessageOf(3, 1) is TestMessageOf(1, 1) and TestMessageOf(3, 3) is TestMessageOf(2, 3)
   put xtaJsonText(xtaJsonGet(xtaJsonParse(TestBodyOf(sRequests[3])), "messages/5/content")) into tText
   TestAssert "the changed script goes with the third question", tText contains "beep 2" and tText contains "```livecodescript"
   TestAsAtABaseUrlAgain
   delete stack "xtaTestEditor"
   delete stack "xtaTestWork"
end TestTheScriptStaysWithItsQuestion

-- A picture stays with the result it came with: a request sends every
-- message before its newest exactly as the request before sent it
on TestPicturesStayWithTheirResults
   local tPort, tCalls, tIndex, tSame
   set the caseSensitive to true
   put "look_at_card" into tCalls[1]["name"]
   put "{}" into tCalls[1]["input"]
   put TestStartServer("200 OK", TestToolAnswer(tCalls)) into tPort
   TestQueueAnswer "200 OK", TestToolAnswer(tCalls)
   TestQueueAnswer "200 OK", TestToolAnswer(tCalls)
   TestQueueAnswer "200 OK", TestAnswer("The button fits.")
   TestAsAtTheProvidersOwnAddress
   TestOpenTheWindow "http://127.0.0.1:" & tPort
   create stack "xtaTestWork"
   go stack "xtaTestWork"
   set the defaultStack to "xtaTestWork"
   create button "Hello"
   put "How does my card look?" into field "Prompt" of stack kWindow
   TestAnswerAsks "yes"
   dispatch "xtaSendPrompt" to stack kMain
   TestAsAtABaseUrlAgain
   TestAssert "asked four times", sServed is 4
   put true into tSame
   repeat with tIndex = 1 to 5
      if TestMessageOf(4, tIndex) is not TestMessageOf(3, tIndex) then
         put false into tSame
      end if
   end repeat
   TestAssert "the fourth request sends the first five messages as the third did", tSame
   TestAssert "the first picture among them", TestMessageOf(4, 3) contains "image/png" and TestMessageOf(4, 3) is TestMessageOf(2, 3)
   delete stack "xtaTestWork"
end TestPicturesStayWithTheirResults

-- What Anthropic read from its cache and wrote to it is input too: the
-- window counts all three, and says how much came from the cache
on TestTheCacheIsCounted
   local tPort, tStatus, tDoc
   put TestStartServer("200 OK", "{" & TestQ("content") & ":[" & TestTextBlock("Hello.") & "]," & TestQ("stop_reason") & ":" & TestQ("end_turn") & "," & \
         TestQ("usage") & ":{" & TestQ("input_tokens") & ":10," & TestQ("cache_creation_input_tokens") & ":2000," & \
         TestQ("cache_read_input_tokens") & ":6000," & TestQ("output_tokens") & ":20}}") into tPort
   TestOpenTheWindow "http://127.0.0.1:" & tPort
   put "Hi" into field "Prompt" of stack kWindow
   dispatch "xtaSendPrompt" to stack kMain
   put field "Status" of stack kWindow into tStatus
   TestDiagnostic tStatus
   TestAssert "all the input is counted, with the share read from the cache", tStatus contains "8010 tokens in (74% read from the cache), 20 out"
   TestAssert "and so under the answer", line -1 of field "Conversation" of stack kWindow contains "8010 tokens in (74% read from the cache), 20 out"
   put xtaJsonParse(TestRequestBody()) into tDoc
   TestAssert "a server of the user's own gets the request it always got", xtaJsonType(xtaJsonMember(tDoc, "cache_control")) is "missing" \
         and xtaJsonText(xtaJsonGet(tDoc, "system/1/cache_control/type")) is "ephemeral"
end TestTheCacheIsCounted

-- The Effort menu of the Settings: nothing is asked of the model until the
-- user chooses an effort, and then only of a model of Claude's that takes it
on TestEffortSetting
   local tPort, tPrefs, tDoc
   put TestStartServer("200 OK", TestAnswer("Hello.")) into tPort
   TestOpenTheWindow "http://127.0.0.1:" & tPort
   revIDESetPreference "cXTalkAssistant,model,anthropic", "claude-sonnet-5-6"
   dispatch "xtaSettingsPrepare" to stack kMain with empty
   TestAssert "the menu is there, with the model's own effort chosen", there is a button "Effort" of stack kSettings \
         and the label of button "Effort" of stack kSettings is "The model's default" \
         and the text of button "Effort" of stack kSettings is ("The model's default" & return & "Low" & return & "Medium" & return & "High" & return & "Extra high" & return & "Max")
   TestDiagnostic the rect of button "Effort" of stack kSettings && "/" && the rect of button "Cancel" of stack kSettings && "/" && the height of stack kSettings
   TestAssert "below the settings there were, beside the buttons", \
         item 2 of the rect of button "Effort" of stack kSettings >= item 4 of the rect of button "Short Guide" of stack kSettings \
         and item 3 of the rect of button "Effort" of stack kSettings < item 1 of the rect of button "Cancel" of stack kSettings
   -- (on a phone every stack is as large as the screen)
   TestAssert "and the dialog still fits a 720p screen", the height of stack kSettings <= 640 or the platform is among the items of "Android,iOS"
   send "mouseUp 1" to button "Save" of stack kSettings
   dispatch function "xtaSettingsDone" to stack kMain
   put xtaTestPrefs() into tPrefs
   TestAssert "saved as it was, no effort is kept", "cXTalkAssistant,effort" is not among the keys of tPrefs
   put "Hi" into field "Prompt" of stack kWindow
   dispatch "xtaSendPrompt" to stack kMain
   TestAssert "and none is asked for", not (TestRequestBody() contains "output_config") and not (TestRequestBody() contains "effort")

   dispatch "xtaSettingsPrepare" to stack kMain with empty
   set the label of button "Effort" of stack kSettings to "Extra high"
   dispatch "menuPick" to button "Effort" of stack kSettings with "Extra high"
   TestDiagnostic field "Result" of stack kSettings
   TestAssert "much effort with little room for the answer: the dialog says to give it more", field "Result" of stack kSettings contains "64000 tokens"
   set the label of button "Effort" of stack kSettings to "High"
   dispatch "menuPick" to button "Effort" of stack kSettings with "High"
   TestAssert "and nothing at a lower one", field "Result" of stack kSettings is empty
   send "mouseUp 1" to button "Save" of stack kSettings
   dispatch function "xtaSettingsDone" to stack kMain
   put xtaTestPrefs() into tPrefs
   TestAssert "the effort is kept", tPrefs["cXTalkAssistant,effort"] is "high"
   put "Hi again" into field "Prompt" of stack kWindow
   dispatch "xtaSendPrompt" to stack kMain
   put xtaJsonParse(TestRequestBody()) into tDoc
   TestAssert "and asked of a model of Claude's that takes it", xtaJsonText(xtaJsonGet(tDoc, "output_config/effort")) is "high"
   dispatch "xtaSettingsPrepare" to stack kMain with empty
   TestAssert "the dialog shows it", the label of button "Effort" of stack kSettings is "High"
   send "mouseUp 1" to button "Cancel" of stack kSettings
   dispatch function "xtaSettingsDone" to stack kMain

   -- (as the user chooses another model in the window's menu)
   set the label of button "Model" of stack kWindow to "test-model"
   put "And again" into field "Prompt" of stack kWindow
   dispatch "xtaSendPrompt" to stack kMain
   TestAssert "a model that is not known to take it is not asked", not (TestRequestBody() contains "output_config")
   revIDESetPreference "cXTalkAssistant,effort", empty
end TestEffortSetting

--------------------------------------------------------------------------------
-- The tools a server refused: the window says under the answer that they
-- were left out and why (up to 0.2.9 it said nothing), at every question
-- that is asked without them for it, and not when the user turned them off

on TestToolsLeftOutAreSaid
   local tPort, tField, tNote
   put TestStartServer("400 Bad Request", "{" & TestQ("error") & ":{" & TestQ("message") & ":" & \
         TestQ("registry.ollama.ai/library/tiny:1b does not support tools") & "}}") into tPort
   TestQueueAnswer "200 OK", TestAnswer("Hello.")
   TestOpenTheWindow "http://127.0.0.1:" & tPort
   put "Hi" into field "Prompt" of stack kWindow
   dispatch "xtaSendPrompt" to stack kMain
   TestAssert "asked twice", sServed is 2
   put the text of field "Conversation" of stack kWindow into tField
   TestDiagnostic tField
   put "Asked without the tools: the server did not take them with test-model " & \
         "(it said: registry.ollama.ai/library/tiny:1b does not support tools). " & \
         "The model could not look things up, check its code or read your stack." into tNote
   TestAssert "the window says the tools were left out and why", tNote is among the lines of tField
   TestAssert "after the answer", lineOffset("Hello.", tField) > 0 and lineOffset("Hello.", tField) < lineOffset("Asked without the tools", tField)
   TestAssert "before what the question took", lineOffset("Asked without the tools", tField) < lineOffset("tokens in", tField)

   put TestStartServer("200 OK", TestAnswer("Hello again.")) into tPort
   revIDESetPreference "cXTalkAssistant,baseUrl,anthropic", "http://127.0.0.1:" & tPort
   put "Hi again" into field "Prompt" of stack kWindow
   dispatch "xtaSendPrompt" to stack kMain
   put the text of field "Conversation" of stack kWindow into tField
   TestAssert "asked once, without them", sServed is 1 and not (TestRequestBody() contains TestQ("tools"))
   TestAssert "and the next answer says so too", TestCount(tField, tNote) is 2

   put TestStartServer("200 OK", TestAnswer("Hello once more.")) into tPort
   revIDESetPreference "cXTalkAssistant,baseUrl,anthropic", "http://127.0.0.1:" & tPort
   revIDESetPreference "cXTalkAssistant,tools", false
   put "And again" into field "Prompt" of stack kWindow
   dispatch "xtaSendPrompt" to stack kMain
   put the text of field "Conversation" of stack kWindow into tField
   TestAssert "answered", tField contains "Hello once more."
   TestAssert "tools the user turned off are not missed", TestCount(tField, tNote) is 2
   revIDESetPreference "cXTalkAssistant,tools", empty
end TestToolsLeftOutAreSaid

-- An answer as a server on OpenAI's API gives it
private function TestOpenAIAnswer pText
   return "{" & TestQ("choices") & ":[{" & TestQ("message") & ":{" & TestQ("role") & ":" & TestQ("assistant") & "," & \
         TestQ("content") & ":" & TestQ(pText) & "}," & TestQ("finish_reason") & ":" & TestQ("stop") & "}]," & \
         TestQ("usage") & ":{" & TestQ("prompt_tokens") & ":10," & TestQ("completion_tokens") & ":20}}"
end TestOpenAIAnswer

-- A server of the user's own on OpenAI's API gets the request it always
-- got, whatever its model is called: nothing about reasoning goes with
-- the tools, which only OpenAI's own address is sent
on TestAServerOfTheUsersOwnIsNotToldHowToReason
   local tPort, tDoc
   put TestStartServer("200 OK", TestOpenAIAnswer("Hello.")) into tPort
   revIDESetPreference "cXTalkAssistant,enabled", true
   revIDESetPreference "cXTalkAssistant,provider", "openai"
   revIDESetPreference "cXTalkAssistant,model,openai", "gpt-6-luna"
   revIDESetPreference "cXTalkAssistant,baseUrl,openai", "http://127.0.0.1:" & tPort
   put "sk-from-env" into $OPENAI_API_KEY
   dispatch "xtalkAssistantMenuPick" to stack kMain
   put "Hi" into field "Prompt" of stack kWindow
   dispatch "xtaSendPrompt" to stack kMain
   TestAssert "asked once", sServed is 1
   TestAssert "answered", field "Conversation" of stack kWindow contains "Hello."
   put xtaJsonParse(TestRequestBody()) into tDoc
   TestDiagnostic the number of chars of TestRequestBody()
   TestAssert "with the tools", xtaJsonCount(xtaJsonMember(tDoc, "tools")) > 0
   TestAssert "and nothing about reasoning", not (TestRequestBody() contains "reasoning")
   TestAssert "nor a note in the window", not (field "Conversation" of stack kWindow contains "Asked without the tools")
   revIDESetPreference "cXTalkAssistant,provider", "anthropic"
   revIDESetPreference "cXTalkAssistant,baseUrl,openai", empty
   revIDESetPreference "cXTalkAssistant,model,openai", empty
   put empty into $OPENAI_API_KEY
end TestAServerOfTheUsersOwnIsNotToldHowToReason

--------------------------------------------------------------------------------
-- Under an answer, after what the question took: about what it cost, when
-- the model's price is known, and how full the model's context is, when
-- the provider's list said how much it holds

-- An answer as Anthropic gives it, with what it took
private function TestUsageAnswer pText, pIn, pOut, pRead, pWritten
   return "{" & TestQ("content") & ":[" & TestTextBlock(pText) & "]," & TestQ("stop_reason") & ":" & TestQ("end_turn") & "," & \
         TestQ("usage") & ":{" & TestQ("input_tokens") & ":" & pIn & "," & TestQ("cache_creation_input_tokens") & ":" & pWritten & "," & \
         TestQ("cache_read_input_tokens") & ":" & pRead & "," & TestQ("output_tokens") & ":" & pOut & "}}"
end TestUsageAnswer

on TestCostAndContextUnderTheAnswer
   local tPort, tLine
   -- The list says what the model holds; Send asks for it, as no model is chosen
   put TestStartServer("200 OK", "{" & TestQ("data") & ":[{" & TestQ("id") & ":" & TestQ("claude-sonnet-5-6") & "," & \
         TestQ("created_at") & ":" & TestQ("2026-11-10T00:00:00Z") & "," & TestQ("max_input_tokens") & ":1000000," & \
         TestQ("max_tokens") & ":128000}]," & TestQ("has_more") & ":false}") into tPort
   -- Two requests: the model asks for a tool, then answers
   TestQueueAnswer "200 OK", "{" & TestQ("content") & ":[" & TestCallBlock("last_error", "{}", 1) & "]," & \
         TestQ("stop_reason") & ":" & TestQ("tool_use") & "," & TestQ("usage") & ":{" & TestQ("input_tokens") & ":100000," & \
         TestQ("cache_creation_input_tokens") & ":100000," & TestQ("cache_read_input_tokens") & ":400000," & TestQ("output_tokens") & ":20000}}"
   TestQueueAnswer "200 OK", TestUsageAnswer("Hello.", 1000, 500, 620000, 0)
   TestOpenTheWindow "http://127.0.0.1:" & tPort
   revIDESetPreference "cXTalkAssistant,model,anthropic", empty
   set the label of button "Model" of stack kWindow to empty
   put "Hi" into field "Prompt" of stack kWindow
   dispatch "xtaSendPrompt" to stack kMain
   TestAssert "the list, then two requests", sServed is 3 and the label of button "Model" of stack kWindow is "claude-sonnet-5-6"
   put line -1 of field "Conversation" of stack kWindow into tLine
   TestDiagnostic tLine
   -- 0.69 for the first request; 1000 in, 500 out and 620000 from the
   -- cache for the second: 0.002 + 0.005 + 0.062
   TestAssert "about what the question cost", tLine contains "about $0.76"
   TestAssert "how full the context is after it", tLine contains "context 62% full"
   TestAssert "after what it took", tLine contains "1221000 tokens in (83% read from the cache), 20500 out" \
         and offset("tokens in", tLine) < offset("about $", tLine) and offset("about $", tLine) < offset("context", tLine)

   -- A model whose price is not known, and of which the list said nothing
   put TestStartServer("200 OK", TestUsageAnswer("Hello again.", 1000, 500, 0, 0)) into tPort
   revIDESetPreference "cXTalkAssistant,baseUrl,anthropic", "http://127.0.0.1:" & tPort
   set the label of button "Model" of stack kWindow to "test-model"
   put "Hi again" into field "Prompt" of stack kWindow
   dispatch "xtaSendPrompt" to stack kMain
   put line -1 of field "Conversation" of stack kWindow into tLine
   TestDiagnostic tLine
   TestAssert "what it took, as before", tLine contains "1000 tokens in, 500 out"
   TestAssert "no cost is guessed", not (tLine contains "$")
   TestAssert "nor how full the context is", not (tLine contains "context")
   TestAssert "the first question's stay", TestCount(the text of field "Conversation" of stack kWindow, "about $0.76") is 1
end TestCostAndContextUnderTheAnswer

--------------------------------------------------------------------------------
-- A server of the user's own on OpenAI's API that sends a byte-order mark
-- before its JSON, the answer in parts and its thinking apart: the answer
-- shows, with what the model thought before it. Up to 0.2.9 the window
-- said the answer was not JSON.

on TestALocalServersAnswerInParts
   local tPort, tField
   put TestStartServer("200 OK", numToCodepoint(65279) & "{" & TestQ("choices") & ":[{" & TestQ("message") & ":{" & \
         TestQ("role") & ":" & TestQ("assistant") & "," & TestQ("reasoning_content") & ":" & TestQ("They greet me.") & "," & \
         TestQ("content") & ":[{" & TestQ("type") & ":" & TestQ("text") & "," & TestQ("text") & ":" & TestQ("Hello ") & "},{" & \
         TestQ("type") & ":" & TestQ("text") & "," & TestQ("text") & ":" & TestQ("there.") & "}]}," & \
         TestQ("finish_reason") & ":" & TestQ("stop") & "}]," & TestQ("usage") & ":{" & TestQ("prompt_tokens") & ":10," & \
         TestQ("completion_tokens") & ":20}}") into tPort
   revIDESetPreference "cXTalkAssistant,enabled", true
   revIDESetPreference "cXTalkAssistant,provider", "openai"
   revIDESetPreference "cXTalkAssistant,model,openai", "tiny"
   revIDESetPreference "cXTalkAssistant,baseUrl,openai", "http://127.0.0.1:" & tPort
   put "sk-from-env" into $OPENAI_API_KEY
   dispatch "xtalkAssistantMenuPick" to stack kMain
   put "Hi" into field "Prompt" of stack kWindow
   dispatch "xtaSendPrompt" to stack kMain
   put the text of field "Conversation" of stack kWindow into tField
   TestDiagnostic tField
   TestDiagnostic field "Status" of stack kWindow
   TestAssert "asked once", sServed is 1
   TestAssert "the answer shows", "Hello there." is among the lines of tField
   TestAssert "after what the model thought", "Thought: They greet me." is among the lines of tField \
         and lineOffset("Thought: They greet me.", tField) < lineOffset("Hello there.", tField)
   TestAssert "and what it took", line -1 of tField contains "10 tokens in, 20 out"
   revIDESetPreference "cXTalkAssistant,provider", "anthropic"
   revIDESetPreference "cXTalkAssistant,baseUrl,openai", empty
   revIDESetPreference "cXTalkAssistant,model,openai", empty
   put empty into $OPENAI_API_KEY
end TestALocalServersAnswerInParts

--------------------------------------------------------------------------------
-- Pictures stay with their results for Anthropic (above), so a long
-- conversation could come to send more of them than a request may hold:
-- after thirty, a new one is not sent, and the model is told so. Those
-- sent before stay as they were sent.

on TestPicturesAreSentUpToAsManyAsARequestHolds
   local tPort, tCalls, tIndex, tBody
   set the caseSensitive to true
   repeat with tIndex = 1 to 16
      put "look_at_card" into tCalls[tIndex]["name"]
      put "{}" into tCalls[tIndex]["input"]
   end repeat
   put TestStartServer("200 OK", TestToolAnswer(tCalls)) into tPort
   TestQueueAnswer "200 OK", TestAnswer("Seen.")
   TestQueueAnswer "200 OK", TestToolAnswer(tCalls)
   TestQueueAnswer "200 OK", TestAnswer("Seen again.")
   TestAsAtTheProvidersOwnAddress
   TestOpenTheWindow "http://127.0.0.1:" & tPort
   create stack "xtaTestWork"
   go stack "xtaTestWork"
   set the defaultStack to "xtaTestWork"
   create button "Hello"
   put "How does my card look?" into field "Prompt" of stack kWindow
   TestAnswerAsks "yes,yes,yes,yes"
   dispatch "xtaSendPrompt" to stack kMain
   TestAssert "asked twice", sServed is 2
   TestAssert "sixteen pictures go with their results", TestCount(TestBodyOf(sRequests[2]), "image/png") is 16
   put "And now?" into field "Prompt" of stack kWindow
   dispatch "xtaSendPrompt" to stack kMain
   TestAsAtABaseUrlAgain
   TestAssert "asked four times", sServed is 4
   put TestBodyOf(sRequests[4]) into tBody
   TestDiagnostic TestCount(tBody, "image/png") && TestCount(tBody, "The picture is not sent")
   TestAssert "thirty pictures at most", TestCount(tBody, "image/png") is 30
   TestAssert "the model is told of the two that are not sent", TestCount(tBody, "The picture is not sent: this conversation has sent as many pictures as it can.") is 2
   TestAssert "the first sixteen are sent as they were", TestMessageOf(4, 3) is TestMessageOf(2, 3)
   delete stack "xtaTestWork"
end TestPicturesAreSentUpToAsManyAsARequestHolds

--------------------------------------------------------------------------------
-- A long script the model saw only the first part of

-- A script of 2700 lines, too long to be read or sent whole
private function TestLongScript
   local tScript, tIndex
   repeat with tIndex = 1 to 900
      put "on longHandler" & tIndex & return & "   put" && tIndex && "into field 1 -- a line of some length" & return & \
            "end longHandler" & tIndex & return after tScript
   end repeat
   delete the last char of tScript
   return tScript
end TestLongScript

-- A make_changes call that sets the script of the object with the id pId
private function TestSetScriptCall pId, pScript
   return "{" & TestQ("changes") & ":[{" & TestQ("action") & ":" & TestQ("set") & "," & TestQ("object") & ":" & pId & "," & \
         TestQ("script") & ":" & TestQ(pScript) & "}]}"
end TestSetScriptCall

-- read_stack gives a script too long only in its first part. The model is
-- told how much it has and not to replace the script, the window says how
-- much was read, and when the model sets that script all the same, the bar
-- says so first; the user still decides. A script read whole is replaced
-- without a warning, and so is one the assistant has replaced since,
-- until Undo puts the long one back.
on TestAScriptReadInPartIsNotReplacedUnnoticed
   local tPort, tOldDefault, tLong, tShort, tScript, tRead, tChange, tAgain, tOther, tDoc, tText, tLine
   create stack "xtaTestWork"
   go stack "xtaTestWork"
   put the defaultStack into tOldDefault
   set the defaultStack to "xtaTestWork"
   create button "Long"
   create button "Short"
   set the defaultStack to tOldDefault
   put TestLongScript() into tScript
   set the script of button "Long" of stack "xtaTestWork" to tScript
   set the script of button "Short" of stack "xtaTestWork" to "on mouseUp" & return & "end mouseUp"
   put the id of button "Long" of stack "xtaTestWork" into tLong
   put the id of button "Short" of stack "xtaTestWork" into tShort
   put "read_stack" into tRead[1]["name"]
   put "{" & TestQ("id") & ":" & tLong & "}" into tRead[1]["input"]
   put "read_stack" into tRead[2]["name"]
   put "{" & TestQ("id") & ":" & tShort & "}" into tRead[2]["input"]
   put "make_changes" into tChange[1]["name"]
   put TestSetScriptCall(tLong, "on mouseUp" & return & "   beep" & return & "end mouseUp") into tChange[1]["input"]
   put "make_changes" into tAgain[1]["name"]
   put TestSetScriptCall(tLong, "on mouseUp" & return & "   beep 2" & return & "end mouseUp") into tAgain[1]["input"]
   put "make_changes" into tOther[1]["name"]
   put TestSetScriptCall(tShort, "on mouseUp" & return & "   beep" & return & "end mouseUp") into tOther[1]["input"]
   put TestStartServer("200 OK", TestToolAnswer(tRead)) into tPort
   TestQueueAnswer "200 OK", TestToolAnswer(tChange)
   TestQueueAnswer "200 OK", TestAnswer("Then I leave it.")
   TestQueueAnswer "200 OK", TestToolAnswer(tOther)
   TestQueueAnswer "200 OK", TestAnswer("The short one beeps.")
   TestQueueAnswer "200 OK", TestToolAnswer(tChange)
   TestQueueAnswer "200 OK", TestAnswer("Replaced.")
   TestQueueAnswer "200 OK", TestToolAnswer(tAgain)
   TestQueueAnswer "200 OK", TestAnswer("Two beeps.")
   TestQueueAnswer "200 OK", TestToolAnswer(tChange)
   TestQueueAnswer "200 OK", TestAnswer("Left as it is.")
   TestOpenTheWindow "http://127.0.0.1:" & tPort

   -- Read in part, then set whole: the user is warned, and says no
   put "Make the long button beep" into field "Prompt" of stack kWindow
   TestAnswerAsks "yes,no"
   dispatch "xtaSendPrompt" to stack kMain
   TestDiagnostic sAsked
   put xtaJsonParse(TestBodyOf(sRequests[2])) into tDoc
   put xtaJsonText(xtaJsonGet(tDoc, "messages/3/content/1/content")) into tText
   TestDiagnostic line -1 of tText
   TestAssert "the model is told how much of the script it has", tText contains "You were shown only the first part of this script:" \
         and tText contains ("of its" && the number of chars of tScript && "characters") and tText contains "of its 2700 lines"
   TestAssert "and not to replace it", tText contains "Do not set this script with make_changes"
   TestAssert "the script it has is still cut as before", tText contains "more lines left out)"
   put xtaJsonText(xtaJsonGet(tDoc, "messages/3/content/2/content")) into tText
   TestAssert "a script read whole comes as before", tText ends with ("end mouseUp" & return & "```")
   put field "Conversation" of stack kWindow into tText
   put line lineOffset("Read button" && quote & "Long" & quote, tText) of tText into tLine
   TestDiagnostic tLine
   TestAssert "the window says how much was read", tLine begins with ("Read button" && quote & "Long" & quote && "of the stack" && quote & "xtaTestWork" & quote & ": the first") \
         and tLine ends with "of the 2700 lines of its script"
   TestAssert "and nothing of the kind for a script read whole", ("Read button" && quote & "Short" & quote && "of the stack" && quote & "xtaTestWork" & quote) is among the lines of tText
   TestAssert "the bar asked about the change", item 1 of line 2 of sAsked is ("Apply this change to the stack" && quote & "xtaTestWork" & quote & "?")
   TestAssert "with the warning first: whose script", item 2 of line 2 of sAsked begins with ("Careful: this replaces the whole script of button" && quote & "Long" & quote)
   TestAssert "how long it is and would be", item 2 of line 2 of sAsked contains "has 2700 lines now and would have 3."
   TestAssert "and that the assistant saw only the first part", item 2 of line 2 of sAsked contains "The assistant was shown only the first part of it (its first"
   TestAssert "then the changes, as before", item 2 of line 2 of sAsked contains ("\n\nChange button" && quote & "Long" & quote)
   TestAssert "Don't Apply: the script stays", the number of lines of the script of button "Long" of stack "xtaTestWork" is 2700

   -- A script the model read whole: no warning
   put "Make the short button beep" into field "Prompt" of stack kWindow
   TestAnswerAsks "yes"
   dispatch "xtaSendPrompt" to stack kMain
   TestDiagnostic sAsked
   TestAssert "a script read whole is replaced as before", item 2 of line 1 of sAsked begins with ("Change button" && quote & "Short" & quote) \
         and the script of button "Short" of stack "xtaTestWork" contains "beep"

   -- The user may want the long script replaced: Apply does it
   put "Replace the long script after all" into field "Prompt" of stack kWindow
   TestAnswerAsks "yes"
   dispatch "xtaSendPrompt" to stack kMain
   TestAssert "warned again", item 2 of line 1 of sAsked begins with "Careful: this replaces the whole script of button"
   TestAssert "Apply replaces it", the number of lines of the script of button "Long" of stack "xtaTestWork" is 3

   -- The model wrote the script that is there now, so it knows all of it
   put "Two beeps" into field "Prompt" of stack kWindow
   TestAnswerAsks "yes"
   dispatch "xtaSendPrompt" to stack kMain
   TestDiagnostic sAsked
   TestAssert "a script the assistant wrote is replaced without the warning", item 2 of line 1 of sAsked begins with ("Change button" && quote & "Long" & quote) \
         and the script of button "Long" of stack "xtaTestWork" contains "beep 2"

   -- Undo puts the long script back, which the model never saw whole
   dispatch "xtaConversationLink" to stack kMain with "undo,2"
   TestAssert "Undo puts the long script back", the number of lines of the script of button "Long" of stack "xtaTestWork" is 2700
   put "Replace it again" into field "Prompt" of stack kWindow
   TestAnswerAsks "no"
   dispatch "xtaSendPrompt" to stack kMain
   TestDiagnostic sAsked
   TestAssert "and the warning is back", item 2 of line 1 of sAsked begins with "Careful: this replaces the whole script of button" \
         and the number of lines of the script of button "Long" of stack "xtaTestWork" is 2700
   delete stack "xtaTestWork"
end TestAScriptReadInPartIsNotReplacedUnnoticed

-- A stand-in for the Script Editor, with pScript open as the script of
-- pObject: the IDE's handlers the plugin asks for the open script, in
-- front of the stand-in IDE's (which has no Script Editor)
private command TestOpenInScriptEditor pObject, pScript
   local tStub
   if there is not a stack "xtaTestEditor" then
      put "local sObject, sScript" & return & \
            "on xtaTestEditorSet pObject, pScript" & return & "put pObject into sObject" & return & "put pScript into sScript" & return & "end xtaTestEditorSet" & return & \
            "function revTopMostScriptEditor" & return & "return the long id of stack `xtaTestEditor`" & return & "end revTopMostScriptEditor" & return & \
            "on revSEGetCurrentObject" & return & "return sObject" & return & "end revSEGetCurrentObject" & return & \
            "function revSEGetScript" & return & "return sScript" & return & "end revSEGetScript" & return & \
            "function revIDEStackOfObject pObject" & return & "put the long id of pObject into pObject" & return & \
            "if word 1 of pObject is `stack` then" & return & "return pObject" & return & "end if" & return & \
            "return char offset(` of stack `, pObject) + 4 to -1 of pObject" & return & "end revIDEStackOfObject" into tStub
      replace "`" with quote in tStub
      create invisible stack "xtaTestEditor"
      set the script of stack "xtaTestEditor" to tStub
      insert the script of stack "xtaTestEditor" into front
   end if
   dispatch "xtaTestEditorSet" to stack "xtaTestEditor" with pObject, pScript
end TestOpenInScriptEditor

private command TestCloseScriptEditor
   if there is a stack "xtaTestEditor" then
      remove the script of stack "xtaTestEditor" from front
      delete stack "xtaTestEditor"
   end if
end TestCloseScriptEditor

-- The open script goes with a question whole when it fits. One too long
-- is cut at the end of a line, its last line tells the model how much of
-- the script it has, the window says that only the first part went, and
-- the bar warns before the model's changes replace that script whole.
on TestTheOpenScriptSentInPartSaysSo
   local tPort, tOldDefault, tButton, tScript, tChange, tDoc, tText, tFrom, tTo, tSent
   create stack "xtaTestWork"
   go stack "xtaTestWork"
   put the defaultStack into tOldDefault
   set the defaultStack to "xtaTestWork"
   create button "Long"
   set the defaultStack to tOldDefault
   put the long id of button "Long" of stack "xtaTestWork" into tButton
   put TestLongScript() into tScript
   set the script of tButton to tScript
   put "make_changes" into tChange[1]["name"]
   put TestSetScriptCall(the id of tButton, "on mouseUp" & return & "   beep" & return & "end mouseUp") into tChange[1]["input"]
   put TestStartServer("200 OK", TestToolAnswer(tChange)) into tPort
   TestQueueAnswer "200 OK", TestAnswer("Left as it is.")
   TestQueueAnswer "200 OK", TestAnswer("It beeps.")
   TestOpenTheWindow "http://127.0.0.1:" & tPort
   TestOpenInScriptEditor tButton, tScript

   put "Shorten this script" into field "Prompt" of stack kWindow
   TestAnswerAsks "no"
   dispatch "xtaSendPrompt" to stack kMain
   put xtaJsonParse(TestBodyOf(sRequests[1])) into tDoc
   put xtaJsonText(xtaJsonGet(tDoc, "messages/1/content")) into tText
   TestAssert "the open script went with the question", tText contains ("The script I am editing, of button" && quote & "Long" & quote && "of stack" && quote & "xtaTestWork" & quote & ":")
   put offset("```livecodescript" & return, tText) + the number of chars of "```livecodescript" + 1 into tFrom
   put offset(return & "-- (the rest of the script was left out", tText) - 1 into tTo
   put char tFrom to tTo of tText into tSent
   TestDiagnostic the number of chars of tSent && "characters," && the number of lines of tSent && "lines"
   TestAssert "its first part, 60000 characters at most", tTo > tFrom and tScript begins with tSent \
         and the number of chars of tSent <= 60000 and the number of chars of tSent > 59000
   TestAssert "cut at the end of a line", char (the number of chars of tSent + 1) of tScript is return
   TestDiagnostic line -2 of tText
   TestAssert "its last line tells the model how much it has", line -2 of tText is ("-- (the rest of the script was left out: this is the first" && \
         the number of chars of tSent && "of its" && the number of chars of tScript && "characters," && the number of lines of tSent && \
         "of its 2700 lines. Do not replace this script as a whole: you have only this part of it.)")
   TestDiagnostic line 3 of field "Conversation" of stack kWindow
   TestAssert "the window says that only the first part went", field "Conversation" of stack kWindow contains \
         ("(with the script of button" && quote & "Long" & quote && "of stack" && quote & "xtaTestWork" & quote & ", the first 60,000 characters)")
   TestDiagnostic sAsked
   TestAssert "the bar warns before that script is replaced", item 2 of line 1 of sAsked begins with ("Careful: this replaces the whole script of button" && quote & "Long" & quote) \
         and item 2 of line 1 of sAsked contains "has 2700 lines now and would have 3." \
         and item 2 of line 1 of sAsked contains ("(its first" && the number of lines of tSent && "lines)")
   TestAssert "Don't Apply: the script stays", the number of lines of the script of tButton is 2700

   -- A script that fits goes whole, as before
   dispatch "xtaNewConversation" to stack kMain
   put "on mouseUp" & return & "   beep" & return & "end mouseUp" into tScript
   set the script of tButton to tScript
   TestOpenInScriptEditor tButton, tScript
   put "What does this do?" into field "Prompt" of stack kWindow
   dispatch "xtaSendPrompt" to stack kMain
   put xtaJsonText(xtaJsonGet(xtaJsonParse(TestBodyOf(sRequests[3])), "messages/1/content")) into tText
   TestAssert "a script that fits goes whole", tText ends with ("```livecodescript" & return & tScript & return & "```")
   TestAssert "and the window says so as before", ("(with the script of button" && quote & "Long" & quote && "of stack" && quote & "xtaTestWork" & quote & ")") \
         is among the lines of replaceText(field "Conversation" of stack kWindow, numToChar(11), return)
   TestCloseScriptEditor
   delete stack "xtaTestWork"
end TestTheOpenScriptSentInPartSaysSo

--------------------------------------------------------------------------------
-- Undo while a question is being answered

-- What came of the Undo link clicked while the bar asked
-- (xtaTestUndoWhileAsked)
local sUndoTried

-- Clicks the Undo link of the first set of changes as soon as the bar asks
-- about the second, notes what came of it, and then has the bar answered
-- (Apply)
on xtaTestUndoWhileAsked
   if there is not a stack kWindow then
      exit xtaTestUndoWhileAsked
   end if
   if not the visible of graphic "AskPanel" of stack kWindow then
      send "xtaTestUndoWhileAsked" to me in 20 milliseconds
      exit xtaTestUndoWhileAsked
   end if
   -- (Undo All Changes... is disabled in the menu then; were it picked
   -- all the same, it waits too)
   put the text of button "More" of stack kWindow into sUndoTried["more"]
   dispatch "xtaMoreMenuPick" to stack kMain with "Undo All Changes..."
   put field "Status" of stack kWindow into sUndoTried["all"]
   put (there is a button "Hello" of stack "xtaTestWork") into sUndoTried["allKept"]
   dispatch "xtaConversationLink" to stack kMain with "undo,1"
   put true into sUndoTried["clicked"]
   put (there is a button "Hello" of stack "xtaTestWork") into sUndoTried["kept"]
   put field "Status" of stack kWindow into sUndoTried["status"]
   TestAnswerAsks "yes"
end xtaTestUndoWhileAsked

-- The question that is being answered builds on what the questions before
-- it made: Undo, the link in the conversation, waits until it is answered,
-- as More > Undo All Changes... does
on TestUndoWaitsWhileAQuestionIsAnswered
   local tPort, tFirst, tSecond
   put "make_changes" into tFirst[1]["name"]
   put "{" & TestQ("changes") & ":[{" & TestQ("action") & ":" & TestQ("create") & "," & TestQ("kind") & ":" & TestQ("button") & "," & \
         TestQ("name") & ":" & TestQ("Hello") & "}]}" into tFirst[1]["input"]
   put "make_changes" into tSecond[1]["name"]
   put "{" & TestQ("changes") & ":[{" & TestQ("action") & ":" & TestQ("create") & "," & TestQ("kind") & ":" & TestQ("button") & "," & \
         TestQ("name") & ":" & TestQ("World") & "}]}" into tSecond[1]["input"]
   put TestStartServer("200 OK", TestToolAnswer(tFirst)) into tPort
   TestQueueAnswer "200 OK", TestAnswer("There is your button.")
   TestQueueAnswer "200 OK", TestToolAnswer(tSecond)
   TestQueueAnswer "200 OK", TestAnswer("And the second one.")
   TestOpenTheWindow "http://127.0.0.1:" & tPort
   create stack "xtaTestWork"
   go stack "xtaTestWork"
   put "Add a button" into field "Prompt" of stack kWindow
   TestAnswerAsks "yes"
   dispatch "xtaSendPrompt" to stack kMain
   TestAssert "the first button was made", there is a button "Hello" of stack "xtaTestWork"

   -- The second question asks before it adds its button: the user clicks
   -- Undo after the first set of changes while the bar is up
   put empty into sUndoTried
   put "And one more" into field "Prompt" of stack kWindow
   send "xtaTestUndoWhileAsked" to me in 20 milliseconds
   dispatch "xtaSendPrompt" to stack kMain
   TestAssert "the link was clicked while the bar asked", sUndoTried["clicked"] is true
   TestDiagnostic sUndoTried["status"]
   TestAssert "nothing was undone then", sUndoTried["kept"] is true
   TestAssert "and the status line said that Undo waits", sUndoTried["status"] contains "Undo has to wait until this question is answered"
   TestAssert "as Undo All does: it is disabled in the menu", "(Undo All Changes..." is among the lines of sUndoTried["more"]
   TestAssert "and picked all the same, it waits too", sUndoTried["allKept"] is true \
         and sUndoTried["all"] contains "Undo has to wait until this question is answered"
   TestAssert "the question went on", there is a button "World" of stack "xtaTestWork" and sServed is 4

   -- Once it is answered, the link works as before
   dispatch "xtaConversationLink" to stack kMain with "undo,1"
   TestAssert "after the answer, Undo takes the button away", there is not a button "Hello" of stack "xtaTestWork"
   delete stack "xtaTestWork"
end TestUndoWaitsWhileAQuestionIsAnswered

--------------------------------------------------------------------------------
-- The stack a question is about

-- As soon as the bar asks, the user goes to another of their stacks, and
-- then the bar is answered (yes, each time it asks)
on xtaTestGoElsewhereWhileAsked
   if there is not a stack kWindow then
      exit xtaTestGoElsewhereWhileAsked
   end if
   if not the visible of graphic "AskPanel" of stack kWindow then
      send "xtaTestGoElsewhereWhileAsked" to me in 20 milliseconds
      exit xtaTestGoElsewhereWhileAsked
   end if
   go stack "xtaTestOther"
   TestAnswerAsks "yes,yes,yes"
end xtaTestGoElsewhereWhileAsked

-- The tools of a question work on the stack that was in front when it was
-- sent, also after the user went to another stack while it was answered;
-- the next question is about the stack that is in front then
on TestToolsStayWithTheQuestionsStack
   local tPort, tCalls, tNext, tDoc, tText
   put "read_stack" into tCalls[1]["name"]
   put "{}" into tCalls[1]["input"]
   put "read_stack" into tCalls[2]["name"]
   put "{}" into tCalls[2]["input"]
   put "make_changes" into tCalls[3]["name"]
   put "{" & TestQ("changes") & ":[{" & TestQ("action") & ":" & TestQ("create") & "," & TestQ("kind") & ":" & TestQ("button") & "," & \
         TestQ("name") & ":" & TestQ("Hello") & "}]}" into tCalls[3]["input"]
   put "make_changes" into tNext[1]["name"]
   put "{" & TestQ("changes") & ":[{" & TestQ("action") & ":" & TestQ("create") & "," & TestQ("kind") & ":" & TestQ("button") & "," & \
         TestQ("name") & ":" & TestQ("There") & "}]}" into tNext[1]["input"]
   put TestStartServer("200 OK", TestToolAnswer(tCalls)) into tPort
   TestQueueAnswer "200 OK", TestAnswer("There is your button.")
   TestQueueAnswer "200 OK", TestToolAnswer(tNext)
   TestQueueAnswer "200 OK", TestAnswer("And one there.")
   TestOpenTheWindow "http://127.0.0.1:" & tPort
   create stack "xtaTestOther"
   go stack "xtaTestOther"
   create stack "xtaTestWork"
   go stack "xtaTestWork"

   -- The first tool asks to read the stack; while it asks, the user goes
   -- to the other stack
   put "Add a button to my stack" into field "Prompt" of stack kWindow
   send "xtaTestGoElsewhereWhileAsked" to me in 20 milliseconds
   dispatch "xtaSendPrompt" to stack kMain
   TestDiagnostic sAsked
   TestAssert "the stack in front was asked about", item 1 of line 1 of sAsked is ("Let the assistant read your stack" && quote & "xtaTestWork" & quote & "?")
   TestAssert "the user went to the other stack", the short name of the topStack is "xtaTestOther"
   TestAssert "the tools after it stayed with the question's stack", the number of lines of sAsked is 2 \
         and item 1 of line 2 of sAsked is ("Apply this change to the stack" && quote & "xtaTestWork" & quote & "?")
   TestAssert "the button is in it", there is a button "Hello" of stack "xtaTestWork"
   TestAssert "and not in the stack the user went to", there is not a button "Hello" of stack "xtaTestOther"
   put xtaJsonParse(TestBodyOf(sRequests[2])) into tDoc
   put xtaJsonText(xtaJsonGet(tDoc, "messages/3/content/2/content")) into tText
   TestDiagnostic tText
   TestAssert "what was read after the user went there is the question's stack too", tText contains (quote & "xtaTestWork" & quote) \
         and not (tText contains "xtaTestOther")

   -- The question is answered: the next one is about the stack in front
   put "And one here" into field "Prompt" of stack kWindow
   TestAnswerAsks "yes"
   dispatch "xtaSendPrompt" to stack kMain
   TestDiagnostic sAsked
   TestAssert "the next question is about the stack in front", item 1 of line 1 of sAsked is ("Apply this change to the stack" && quote & "xtaTestOther" & quote & "?") \
         and there is a button "There" of stack "xtaTestOther"
   delete stack "xtaTestWork"
   delete stack "xtaTestOther"
end TestToolsStayWithTheQuestionsStack

-- A new stack that a question's changes make is the one its tools go on
-- with, as the model is told: it opens in front of the user
on TestANewStackIsTheQuestionsStackFromThenOn
   local tPort, tFirst, tSecond, tDoc, tText
   put "make_changes" into tFirst[1]["name"]
   put "{" & TestQ("changes") & ":[{" & TestQ("action") & ":" & TestQ("create") & "," & TestQ("kind") & ":" & TestQ("stack") & "," & \
         TestQ("name") & ":" & TestQ("xtaTestNew") & "},{" & TestQ("action") & ":" & TestQ("create") & "," & TestQ("kind") & ":" & TestQ("button") & "," & \
         TestQ("name") & ":" & TestQ("First") & "}]}" into tFirst[1]["input"]
   put "read_stack" into tSecond[1]["name"]
   put "{}" into tSecond[1]["input"]
   put "make_changes" into tSecond[2]["name"]
   put "{" & TestQ("changes") & ":[{" & TestQ("action") & ":" & TestQ("create") & "," & TestQ("kind") & ":" & TestQ("button") & "," & \
         TestQ("name") & ":" & TestQ("Second") & "}]}" into tSecond[2]["input"]
   put TestStartServer("200 OK", TestToolAnswer(tFirst)) into tPort
   TestQueueAnswer "200 OK", TestToolAnswer(tSecond)
   TestQueueAnswer "200 OK", TestAnswer("There is your new stack.")
   TestOpenTheWindow "http://127.0.0.1:" & tPort
   create stack "xtaTestWork"
   go stack "xtaTestWork"
   put "Make me a new stack with two buttons" into field "Prompt" of stack kWindow
   TestAnswerAsks "yes,yes,yes"
   dispatch "xtaSendPrompt" to stack kMain
   TestDiagnostic sAsked
   TestAssert "the new stack was made", there is a stack "xtaTestNew" and there is a button "First" of stack "xtaTestNew"
   TestAssert "reading goes on with the new stack", item 1 of line 2 of sAsked is ("Let the assistant read your stack" && quote & "xtaTestNew" & quote & "?")
   TestAssert "and so do the changes that name no stack", item 1 of line 3 of sAsked is ("Apply this change to the stack" && quote & "xtaTestNew" & quote & "?") \
         and there is a button "Second" of stack "xtaTestNew"
   TestAssert "the stack the question was sent about is left alone", the number of buttons of stack "xtaTestWork" is 0
   put xtaJsonParse(TestBodyOf(sRequests[3])) into tDoc
   put xtaJsonText(xtaJsonGet(tDoc, "messages/5/content/1/content")) into tText
   TestDiagnostic tText
   TestAssert "the model read the new stack", tText contains (quote & "xtaTestNew" & quote) and tText contains "First"
   if there is a stack "xtaTestNew" then
      delete stack "xtaTestNew"
   end if
   delete stack "xtaTestWork"
end TestANewStackIsTheQuestionsStackFromThenOn

-- As soon as the bar asks, the user closes the stack the question is
-- about and removes it from memory, with another of their stacks in
-- front, and then the bar is answered (yes, each time it asks)
on xtaTestRemoveWhileAsked
   if there is not a stack kWindow then
      exit xtaTestRemoveWhileAsked
   end if
   if not the visible of graphic "AskPanel" of stack kWindow then
      send "xtaTestRemoveWhileAsked" to me in 20 milliseconds
      exit xtaTestRemoveWhileAsked
   end if
   delete stack "xtaTestWork"
   go stack "xtaTestOther"
   TestAnswerAsks "yes,yes"
end xtaTestRemoveWhileAsked

-- A stack the user closed and removed from memory while its question was
-- answered is not loaded again from its file by the assistant, and the
-- tools do not go on with the stack in front: the model is told
on TestAStackRemovedFromMemoryIsNotLoadedAgain
   local tPort, tCalls, tFile
   put specialFolderPath("temporary") & "/xta-test-work-" & the milliseconds & ".livecode" into tFile
   put "run_code" into tCalls[1]["name"]
   put "{" & TestQ("code") & ":" & TestQ("put 6 * 7") & "}" into tCalls[1]["input"]
   put "make_changes" into tCalls[2]["name"]
   put "{" & TestQ("changes") & ":[{" & TestQ("action") & ":" & TestQ("create") & "," & TestQ("kind") & ":" & TestQ("button") & "," & \
         TestQ("name") & ":" & TestQ("Hello") & "}]}" into tCalls[2]["input"]
   put TestStartServer("200 OK", TestToolAnswer(tCalls)) into tPort
   TestQueueAnswer "200 OK", TestAnswer("Done.")
   TestOpenTheWindow "http://127.0.0.1:" & tPort
   create stack "xtaTestOther"
   go stack "xtaTestOther"
   create stack "xtaTestWork"
   set the fileName of stack "xtaTestWork" to tFile
   save stack "xtaTestWork"
   go stack "xtaTestWork"
   put "Add a button to my stack" into field "Prompt" of stack kWindow
   send "xtaTestRemoveWhileAsked" to me in 20 milliseconds
   dispatch "xtaSendPrompt" to stack kMain
   TestDiagnostic sAsked
   TestAssert "the run was asked about first", item 1 of line 1 of sAsked is "Run this code in a sandbox?"
   TestAssert "the stack that was removed from memory was not loaded again", "xtaTestWork" is not among the lines of the mainStacks
   TestAssert "the changes were not offered for the stack in front", the number of lines of sAsked is 1 \
         and there is not a button "Hello" of stack "xtaTestOther"
   TestAssert "and the model was told that the question's stack is gone", xtaJsonText(xtaJsonGet(xtaJsonParse(TestBodyOf(sRequests[2])), "messages/3/content/2/content")) \
         begins with ("Nothing was done: the stack" && quote & "xtaTestWork" & quote)
   if "xtaTestWork" is among the lines of the mainStacks then
      delete stack "xtaTestWork"
   end if
   delete stack "xtaTestOther"
   delete file tFile
end TestAStackRemovedFromMemoryIsNotLoadedAgain

--------------------------------------------------------------------------------
-- Where the conversation is shown

-- Where the conversation was when the bar asked (xtaTestScrollUpWhileAsked)
local sScrolledAt

-- As soon as the bar asks, the user scrolls the conversation up to read,
-- and then the bar is answered (Apply)
on xtaTestScrollUpWhileAsked
   if there is not a stack kWindow then
      exit xtaTestScrollUpWhileAsked
   end if
   if not the visible of graphic "AskPanel" of stack kWindow then
      send "xtaTestScrollUpWhileAsked" to me in 20 milliseconds
      exit xtaTestScrollUpWhileAsked
   end if
   put the vScroll of field "Conversation" of stack kWindow into sScrolledAt["before"]
   set the vScroll of field "Conversation" of stack kWindow to 120
   put the vScroll of field "Conversation" of stack kWindow into sScrolledAt["to"]
   TestAnswerAsks "yes"
end xtaTestScrollUpWhileAsked

-- The scroll of the conversation at its end, found as a user finds it: by
-- scrolling as far as it goes. It is put back where it was.
private function TestConversationEnd
   local tWas, tEnd
   put the vScroll of field "Conversation" of stack kWindow into tWas
   lock messages
   set the vScroll of field "Conversation" of stack kWindow to 1000000
   put the vScroll of field "Conversation" of stack kWindow into tEnd
   set the vScroll of field "Conversation" of stack kWindow to tWas
   unlock messages
   return tEnd
end TestConversationEnd

-- The conversation stays where the user is reading when it is drawn again,
-- and goes on to its end only when it was there, or when a question is
-- sent
on TestTheConversationStaysWhereItIsRead
   local tPort, tLong, tIndex, tCalls, tEnd
   repeat with tIndex = 1 to 80
      put "Paragraph" && tIndex && "of a long answer." & return & return after tLong
   end repeat
   put "make_changes" into tCalls[1]["name"]
   put "{" & TestQ("changes") & ":[{" & TestQ("action") & ":" & TestQ("create") & "," & TestQ("kind") & ":" & TestQ("button") & "," & \
         TestQ("name") & ":" & TestQ("Hello") & "}]}" into tCalls[1]["input"]
   put TestStartServer("200 OK", TestAnswer(tLong)) into tPort
   TestQueueAnswer "200 OK", TestToolAnswer(tCalls)
   TestQueueAnswer "200 OK", TestAnswer("There is your button.")
   TestQueueAnswer "200 OK", TestToolAnswer(tCalls)
   TestQueueAnswer "200 OK", TestAnswer("A last answer.")
   TestOpenTheWindow "http://127.0.0.1:" & tPort
   create stack "xtaTestWork"
   go stack "xtaTestWork"

   -- A long answer is shown at its end, as before
   put "Tell me a long story" into field "Prompt" of stack kWindow
   dispatch "xtaSendPrompt" to stack kMain
   put TestConversationEnd() into tEnd
   TestDiagnostic "the end:" && tEnd & ", the height:" && the height of field "Conversation" of stack kWindow & ", the formatted height:" && \
         the formattedHeight of field "Conversation" of stack kWindow
   TestAssert "the conversation has more than it shows", tEnd > 300
   TestAssert "and is shown at its end", the vScroll of field "Conversation" of stack kWindow is tEnd

   -- The user scrolls up to read, and the window is drawn again
   set the vScroll of field "Conversation" of stack kWindow to 100
   dispatch "xtalkAssistantMenuPick" to stack kMain
   TestAssert "drawn again, it stays where the user reads", the vScroll of field "Conversation" of stack kWindow is 100

   -- A question is sent: it is shown; then the user scrolls up while the
   -- bar asks, and the steps after that leave the conversation there
   put empty into sScrolledAt
   put "Add a button" into field "Prompt" of stack kWindow
   send "xtaTestScrollUpWhileAsked" to me in 20 milliseconds
   dispatch "xtaSendPrompt" to stack kMain
   TestDiagnostic "when the bar asked:" && sScrolledAt["before"] & ", scrolled to:" && sScrolledAt["to"] & ", after the answer:" && \
         the vScroll of field "Conversation" of stack kWindow & ", the end:" && TestConversationEnd()
   TestAssert "the question that was sent was shown", sScrolledAt["before"] > tEnd
   TestAssert "the button was made", there is a button "Hello" of stack "xtaTestWork"
   TestAssert "what the tools did and the answer left it where the user reads", the vScroll of field "Conversation" of stack kWindow is 120

   -- Undo draws it again too
   dispatch "xtaConversationLink" to stack kMain with "undo,1"
   TestAssert "Undo leaves it there", there is not a button "Hello" of stack "xtaTestWork" \
         and the vScroll of field "Conversation" of stack kWindow is 120

   -- Back at its end, it goes on to the end of what comes, also while
   -- the bar and the activity row come and go
   set the vScroll of field "Conversation" of stack kWindow to TestConversationEnd()
   put TestConversationEnd() into tEnd
   put "Add it again" into field "Prompt" of stack kWindow
   TestAnswerAsks "yes"
   dispatch "xtaSendPrompt" to stack kMain
   TestAssert "the button was made again", there is a button "Hello" of stack "xtaTestWork"
   TestDiagnostic "the end before:" && tEnd & ", after:" && TestConversationEnd() & ", shown at:" && the vScroll of field "Conversation" of stack kWindow
   TestAssert "at its end, it goes on to the end of what is added", TestConversationEnd() > tEnd \
         and the vScroll of field "Conversation" of stack kWindow is TestConversationEnd()

   -- Left at its end, it is still shown there after the field was made
   -- shorter (as the bar and the activity row make it, and the user the
   -- window), which leaves its last lines out of sight
   put TestConversationEnd() into tEnd
   set the height of field "Conversation" of stack kWindow to the height of field "Conversation" of stack kWindow - 120
   TestDiagnostic "made shorter: at" && the vScroll of field "Conversation" of stack kWindow & ", the end:" && TestConversationEnd()
   dispatch "xtalkAssistantMenuPick" to stack kMain
   TestAssert "left at its end and made shorter, it is shown at its end", TestConversationEnd() > tEnd \
         and the vScroll of field "Conversation" of stack kWindow is TestConversationEnd()
   delete stack "xtaTestWork"
end TestTheConversationStaysWhereItIsRead

-- Shows or hides the bar that asks the user, as the main stack does it
private command TestShowTheBar pShow
   set the visible of graphic "AskPanel" of stack kWindow to pShow
   dispatch "xtawRelayout" to stack kWindow
end TestShowTheBar

-- The bar that asks, and the activity row, take their room from the foot of
-- the conversation, where its newest text is (what the model said before
-- it asked, and what the bar asks about): shown at its end before, it was
-- left under them. It is shown at its end above them, and again when they
-- have gone; and where the user has scrolled up to read, it stays
on TestTheNewestTextStaysAboveTheBar
   local tPort, tLong, tIndex, tEnd
   repeat with tIndex = 1 to 80
      put "Paragraph" && tIndex && "of a long answer." & return & return after tLong
   end repeat
   put TestStartServer("200 OK", TestAnswer(tLong)) into tPort
   TestOpenTheWindow "http://127.0.0.1:" & tPort
   put "Tell me a long story" into field "Prompt" of stack kWindow
   dispatch "xtaSendPrompt" to stack kMain
   put TestConversationEnd() into tEnd
   TestAssert "a long answer is shown at its end", tEnd > 300 and the vScroll of field "Conversation" of stack kWindow is tEnd

   TestShowTheBar true
   TestDiagnostic "with the bar: at" && the vScroll of field "Conversation" of stack kWindow & ", the end:" && TestConversationEnd() & ", before:" && tEnd
   TestAssert "the bar takes its room from the conversation", TestConversationEnd() > tEnd + 100
   TestAssert "and the newest text is above it", the vScroll of field "Conversation" of stack kWindow is TestConversationEnd()
   TestShowTheBar false
   TestAssert "the bar has gone, and it is at its end again", TestConversationEnd() is tEnd and the vScroll of field "Conversation" of stack kWindow is tEnd

   -- The user reads further up
   set the vScroll of field "Conversation" of stack kWindow to 100
   TestShowTheBar true
   TestAssert "what the user is reading stays with the bar shown", the vScroll of field "Conversation" of stack kWindow is 100
   TestShowTheBar false
   TestAssert "and when it has gone", the vScroll of field "Conversation" of stack kWindow is 100

   -- The user makes the window shorter (on a phone it fills the screen)
   if the platform is among the items of "Android,iOS" then
      exit TestTheNewestTextStaysAboveTheBar
   end if
   set the vScroll of field "Conversation" of stack kWindow to tEnd
   set the height of stack kWindow to the height of stack kWindow - 60
   dispatch "xtawRelayout" to stack kWindow
   TestAssert "a shorter window shows the newest text too", TestConversationEnd() > tEnd \
         and the vScroll of field "Conversation" of stack kWindow is TestConversationEnd()
end TestTheNewestTextStaysAboveTheBar

--------------------------------------------------------------------------------
-- The last error, and the lines of the script around it

-- What tool pNumber of the last message of request pRequest gave the model
private function TestLastResult pRequest, pNumber
   local tDoc
   put xtaJsonParse(TestBodyOf(sRequests[pRequest])) into tDoc
   return xtaJsonText(xtaJsonGet(tDoc, "messages/" & xtaJsonCount(xtaJsonMember(tDoc, "messages")) & "/content/" & pNumber & "/content"))
end TestLastResult

-- last_error asks the user nothing, so the lines of the script around the
-- error go with it only when the user lets the assistant read the stack:
-- not before they are asked, and not after Don't Allow
on TestTheLastErrorGoesWithoutScriptLinesUntilReadingIsAllowed
   local tPort, tCalls, tRead, tOldDefault, tButton, tText, tLine
   put "last_error" into tCalls[1]["name"]
   put "{}" into tCalls[1]["input"]
   put "read_stack" into tRead[1]["name"]
   put "{}" into tRead[1]["input"]
   put "last_error" into tRead[2]["name"]
   put "{}" into tRead[2]["input"]
   put TestStartServer("200 OK", TestToolAnswer(tCalls)) into tPort
   TestQueueAnswer "200 OK", TestAnswer("I would need to see the handler.")
   TestQueueAnswer "200 OK", TestToolAnswer(tRead)
   TestQueueAnswer "200 OK", TestAnswer("I still cannot see it.")
   TestQueueAnswer "200 OK", TestToolAnswer(tRead)
   TestQueueAnswer "200 OK", TestAnswer("tX is not declared.")
   TestQueueAnswer "200 OK", TestToolAnswer(tCalls)
   TestQueueAnswer "200 OK", TestAnswer("That one I cannot see.")
   TestOpenTheWindow "http://127.0.0.1:" & tPort
   put the defaultStack into tOldDefault
   create stack "xtaTestWork"
   -- The test runner fails a test on an errorDialog that reaches it
   set the script of stack "xtaTestWork" to "on errorDialog" & return & "end errorDialog"
   set the defaultStack to "xtaTestWork"
   create button "Bad"
   set the script of button "Bad" to "on mouseUp" & return & "   local tY" & return & "   put tX + 1 into tY" & return & "end mouseUp"
   put the long id of button "Bad" into tButton
   set the defaultStack to tOldDefault
   go stack "xtaTestWork"
   dispatch "errorDialog" to tButton with "219,3,11,tX" & return & "241,3,1,mouseUp" & return & "353,0,0," & tButton
   put "Read the last error, in button" && quote & "Bad" & quote && "of stack" && quote & "xtaTestWork" & quote into tLine

   -- The user was never asked whether the stack may be read
   put "Why did my button fail?" into field "Prompt" of stack kWindow
   TestAnswerAsks "no"
   dispatch "xtaSendPrompt" to stack kMain
   TestAssert "last_error asks the user nothing", sAsked is empty
   put TestLastResult(2, 1) into tText
   TestDiagnostic tText
   TestAssert "the error goes to the model", tText contains "The last error the IDE showed the user" and tText contains "error 219" \
         and tText contains ("in the script of" && tButton)
   TestAssert "the lines of the script do not", not (tText contains "put tX + 1 into tY") and not (tText contains "on mouseUp")
   TestAssert "and the model is told that they were left out", tText contains ("The lines of the script around line 3 were left out: " & \
         "the user has not let the assistant read the stack" && quote & "xtaTestWork" & quote & ".")
   TestAssert "and that read_stack asks the user", tText ends with "To see them, use read_stack, which asks the user first."
   TestDiagnostic field "Conversation" of stack kWindow
   TestAssert "the window says so too", (tLine & ", without the lines of its script") is among the lines of field "Conversation" of stack kWindow

   -- Don't Allow, when read_stack asks: the lines still do not go
   put "Look at it then" into field "Prompt" of stack kWindow
   TestAnswerAsks "no"
   dispatch "xtaSendPrompt" to stack kMain
   TestAssert "reading the stack was asked about", item 1 of line 1 of sAsked is ("Let the assistant read your stack" && quote & "xtaTestWork" & quote & "?")
   TestAssert "and not allowed", TestLastResult(4, 1) contains "did not allow reading the stack"
   put TestLastResult(4, 2) into tText
   TestDiagnostic tText
   TestAssert "after Don't Allow the lines of the script do not go", tText contains "error 219" and not (tText contains "put tX + 1 into tY") \
         and tText contains "were left out"
   TestAssert "and the model is not sent back to read_stack, which the user just refused", not (tText contains "use read_stack") \
         and tText ends with "Go on without them, or ask the user to show you the handler."

   -- Allow: the lines go with the error, as they did before
   put "You may read it" into field "Prompt" of stack kWindow
   TestAnswerAsks "yes"
   dispatch "xtaSendPrompt" to stack kMain
   put TestLastResult(6, 2) into tText
   TestDiagnostic tText
   TestAssert "once reading is allowed, the lines around the error go with it", tText contains (">3:    put tX + 1 into tY") \
         and tText contains (" 1: on mouseUp") and not (tText contains "left out")
   TestAssert "and the window says what was read, as before", tLine is among the lines of field "Conversation" of stack kWindow

   -- An error in another stack than the one the question is about, which
   -- read_stack does not read: its lines do not go either
   create invisible stack "xtaTestElse"
   set the script of stack "xtaTestElse" to "on errorDialog" & return & "end errorDialog"
   set the defaultStack to "xtaTestElse"
   create button "Worse"
   set the script of button "Worse" to "on mouseUp" & return & "   local tZ" & return & "   put tQ + 2 into tZ" & return & "end mouseUp"
   put the long id of button "Worse" into tButton
   set the defaultStack to tOldDefault
   go stack "xtaTestWork"
   dispatch "errorDialog" to tButton with "219,3,11,tQ" & return & "241,3,1,mouseUp" & return & "353,0,0," & tButton
   put "And this one?" into field "Prompt" of stack kWindow
   TestAnswerAsks "no"
   dispatch "xtaSendPrompt" to stack kMain
   put TestLastResult(8, 1) into tText
   TestDiagnostic tText
   TestAssert "an error in another stack goes without its lines", tText contains ("in the script of" && tButton) \
         and not (tText contains "put tQ + 2 into tZ") and tText contains ("read the stack" && quote & "xtaTestElse" & quote & ".")
   TestAssert "and read_stack, which reads the question's stack, is not offered for it", sAsked is empty and not (tText contains "use read_stack") \
         and tText ends with "Go on without them, or ask the user to show you the handler."
   delete stack "xtaTestElse"
   delete stack "xtaTestWork"
end TestTheLastErrorGoesWithoutScriptLinesUntilReadingIsAllowed

-- An error is kept with the long id of its object, which names the file
-- of its stack. Asked whether that object is still there after the user
-- closed the stack and removed it from memory, the engine loaded the
-- stack again from its file, unseen: last_error now asks only for an
-- object whose stack is in memory, and gives the error as it was reported
on TestTheLastErrorLoadsNoStackFile
   local tPort, tCalls, tFile, tOldDefault, tButton, tText
   put specialFolderPath("temporary") & "/xta-test-gone-" & the milliseconds & ".livecode" into tFile
   put "last_error" into tCalls[1]["name"]
   put "{}" into tCalls[1]["input"]
   put TestStartServer("200 OK", TestToolAnswer(tCalls)) into tPort
   TestQueueAnswer "200 OK", TestAnswer("Its stack is closed.")
   TestOpenTheWindow "http://127.0.0.1:" & tPort
   put the defaultStack into tOldDefault
   create stack "xtaTestOther"
   create stack "xtaTestWork"
   -- The test runner fails a test on an errorDialog that reaches it
   set the script of stack "xtaTestWork" to "on errorDialog" & return & "end errorDialog"
   set the defaultStack to "xtaTestWork"
   create button "Bad"
   set the script of button "Bad" to "on mouseUp" & return & "   local tY" & return & "   put tX + 1 into tY" & return & "end mouseUp"
   set the defaultStack to tOldDefault
   set the fileName of stack "xtaTestWork" to tFile
   save stack "xtaTestWork"
   put the long id of button "Bad" of stack "xtaTestWork" into tButton
   dispatch "errorDialog" to tButton with "219,3,11,tX" & return & "241,3,1,mouseUp" & return & "353,0,0," & tButton
   delete stack "xtaTestWork"
   go stack "xtaTestOther"
   TestAssert "the stack is closed and out of memory", "xtaTestWork" is not among the lines of the mainStacks and tButton contains tFile
   put "Why did my button fail?" into field "Prompt" of stack kWindow
   TestAnswerAsks "no"
   dispatch "xtaSendPrompt" to stack kMain
   put TestLastResult(2, 1) into tText
   TestDiagnostic tText
   TestAssert "the error goes to the model as it was reported", tText contains "The last error the IDE showed the user" and tText contains "error 219"
   TestAssert "with no line of the script", not (tText contains "put tX + 1 into tY")
   TestAssert "and the stack was not loaded again from its file", "xtaTestWork" is not among the lines of the mainStacks
   if "xtaTestWork" is among the lines of the mainStacks then
      delete stack "xtaTestWork"
   end if
   delete stack "xtaTestOther"
   delete file tFile
end TestTheLastErrorLoadsNoStackFile

-- A run in the sandbox that changes stacks of the user's can be undone
-- from the conversation: Undo after a run that changed one stack, and an
-- Undo with the stack's name for each one when it changed more
on TestASandboxRunThatChangedStacksHasUndo
   local tPort, tCalls, tMore, tConversation, tLine, tUndoLine
   create stack "xtaTestOther"
   create stack "xtaTestWork"
   go stack "xtaTestWork"
   put "run_code" into tCalls[1]["name"]
   put "{" & TestQ("code") & ":" & TestQ("set the cCount of stack " & quote & "xtaTestWork" & quote & " to 5") & "}" into tCalls[1]["input"]
   put "run_code" into tMore[1]["name"]
   put "{" & TestQ("code") & ":" & TestQ("set the cCount of stack " & quote & "xtaTestWork" & quote & " to 6" & return & \
         "set the cCount of stack " & quote & "xtaTestOther" & quote & " to 6") & "}" into tMore[1]["input"]
   put TestStartServer("200 OK", TestToolAnswer(tCalls)) into tPort
   TestQueueAnswer "200 OK", TestAnswer("The count is 5.")
   TestQueueAnswer "200 OK", TestToolAnswer(tMore)
   TestQueueAnswer "200 OK", TestAnswer("Both counts are 6.")
   TestOpenTheWindow "http://127.0.0.1:" & tPort
   put "Set the count to 5" into field "Prompt" of stack kWindow
   TestAnswerAsks "yes"
   dispatch "xtaSendPrompt" to stack kMain
   TestDiagnostic sAsked
   TestAssert "asked, for the sandbox", item 1 of line 1 of sAsked is "Run this code in a sandbox?"
   TestAssert "the question says that the stacks are saved first, and no longer that this cannot be undone", \
         item 2 of line 1 of sAsked begins with "Careful: it uses your open stacks. A copy of each one it can change is saved first (3 at most)" \
         and not (line 1 of sAsked contains "cannot be undone")
   TestAssert "it ran, and changed the stack", the cCount of stack "xtaTestWork" is 5
   put field "Conversation" of stack kWindow into tConversation
   TestDiagnostic tConversation
   put 0 into tUndoLine
   repeat with tLine = 1 to the number of lines of tConversation
      if line tLine of tConversation begins with ("Ran the code in a sandbox: no error. It changed the stack" && quote & "xtaTestWork" & quote) then
         put tLine into tUndoLine
      end if
   end repeat
   TestAssert "the conversation says which stack it changed, with Undo", tUndoLine > 0 and the last word of line tUndoLine of tConversation is "Undo"
   dispatch "xtaConversationLink" to stack kMain with "undo,1"
   TestAssert "Undo takes the stack back", the cCount of stack "xtaTestWork" is empty
   -- Two stacks: each has its own Undo
   put "Set both counts to 6" into field "Prompt" of stack kWindow
   TestAnswerAsks "yes"
   dispatch "xtaSendPrompt" to stack kMain
   TestAssert "the second run changed both stacks", the cCount of stack "xtaTestWork" is 6 and the cCount of stack "xtaTestOther" is 6
   put field "Conversation" of stack kWindow into tConversation
   TestDiagnostic tConversation
   put empty into tUndoLine
   repeat for each line tLine in tConversation
      if tLine begins with "Ran the code in a sandbox: no error. It changed the stacks" then
         put tLine into tUndoLine
      end if
   end repeat
   TestAssert "each stack has its own Undo, with its name", tUndoLine contains ("Undo" && quote & "xtaTestWork" & quote) \
         and tUndoLine contains ("Undo" && quote & "xtaTestOther" & quote)
   put xtaBuildEntries() into tCalls
   repeat with tLine = 1 to the number of elements of tCalls
      if tCalls[tLine]["main"] is "xtaTestOther" then
         dispatch "xtaConversationLink" to stack kMain with "undo," & tCalls[tLine]["number"]
      end if
   end repeat
   TestAssert "one Undo takes its own stack back, and not the other", the cCount of stack "xtaTestOther" is empty and the cCount of stack "xtaTestWork" is 6
   put field "Conversation" of stack kWindow into tConversation
   put empty into tUndoLine
   repeat for each line tLine in tConversation
      if tLine begins with "Ran the code in a sandbox: no error. It changed the stacks" then
         put tLine into tUndoLine
      end if
   end repeat
   TestDiagnostic tUndoLine
   TestAssert "the conversation says which one is undone", tUndoLine contains ("(" & quote & "xtaTestOther" & quote && "undone)") \
         and tUndoLine contains ("Undo" && quote & "xtaTestWork" & quote)
   delete stack "xtaTestWork"
   delete stack "xtaTestOther"
end TestASandboxRunThatChangedStacksHasUndo

-- What ends the question of the test below on a build that asks in a
-- closed window: Stop, as the user would press on finding the bar there
local sClosedAsk

on xtaTestEndTheClosedAsk
   if there is a stack kWindow then
      put "asked, the bar shown:" && the visible of graphic "AskPanel" of stack kWindow into sClosedAsk
      dispatch "xtaSendOrStop" to stack kMain
   end if
end xtaTestEndTheClosedAsk

-- The window is closed while the model answers, and the answer asks for
-- changes, which only the bar in the window can allow. Nobody can answer
-- a bar in a closed window: it is answered as Stop would, as it is when
-- the window is closed while it asks. Before, the bar asked in the closed
-- window (which stays in memory while a question runs), and the question
-- stayed busy until the user opened the window again and found it.
on TestAClosedWindowIsNotAsked
   local tPort, tCalls, tWatch
   put "make_changes" into tCalls[1]["name"]
   put "{" & TestQ("changes") & ":[{" & TestQ("action") & ":" & TestQ("create") & "," & TestQ("kind") & ":" & TestQ("button") & "," & \
         TestQ("name") & ":" & TestQ("Hello") & "," & TestQ("rect") & ":[10,10,110,34]}]}" into tCalls[1]["input"]
   put TestStartServer("200 OK", TestToolAnswer(tCalls)) into tPort
   put 500 into sDelay
   TestOpenTheWindow "http://127.0.0.1:" & tPort
   create stack "xtaTestWork"
   go stack "xtaTestWork"
   TestCloseTheWindowIn 150
   -- (so that a build that asks fails here, rather than waits for ever)
   send "xtaTestEndTheClosedAsk" to me in 3000 milliseconds
   put the result into tWatch
   put "Add a button" into field "Prompt" of stack kWindow
   dispatch "xtaSendPrompt" to stack kMain
   cancel tWatch
   TestDiagnostic sClosedAsk
   TestAssert "the closed window did not ask", sClosedAsk is empty
   TestAssert "asked the model once", sServed is 1
   TestAssert "nothing was changed", there is not a button "Hello" of stack "xtaTestWork"
   TestTheEngineIsIdle
   dispatch "xtalkAssistantMenuPick" to stack kMain
   TestDiagnostic field "Conversation" of stack kWindow
   TestAssert "the window, open again, says where it stopped", field "Conversation" of stack kWindow contains "Did not apply the changes" \
         and field "Conversation" of stack kWindow contains "Stopped here: the window was closed."
   TestAssert "and asks nothing", the visible of graphic "AskPanel" of stack kWindow is false \
         and the label of button "Send" of stack kWindow is "Send"
   delete stack "xtaTestWork"
end TestAClosedWindowIsNotAsked

-- Stop pressed while the last tool the model asked for runs, here while
-- the bar asks, ends the task there too: the window says so under what
-- was done and offers to go on, as it does when Stop comes before a tool.
-- Before, only a tool that Stop kept from running brought the note.
on TestStopInTheLastToolSaysWhy
   local tPort, tCalls, tConversation, tNote, tLine
   put "make_changes" into tCalls[1]["name"]
   put "{" & TestQ("changes") & ":[{" & TestQ("action") & ":" & TestQ("create") & "," & TestQ("kind") & ":" & TestQ("button") & "," & \
         TestQ("name") & ":" & TestQ("Hello") & "," & TestQ("rect") & ":[10,10,110,34]}]}" into tCalls[1]["input"]
   put TestStartServer("200 OK", TestToolAnswer(tCalls)) into tPort
   TestQueueAnswer "200 OK", TestAnswer("Never asked for.")
   TestOpenTheWindow "http://127.0.0.1:" & tPort
   create stack "xtaTestWork"
   go stack "xtaTestWork"
   TestPressStopIn 400
   put "Add a button" into field "Prompt" of stack kWindow
   dispatch "xtaSendPrompt" to stack kMain
   put field "Conversation" of stack kWindow into tConversation
   TestDiagnostic sDuring[1]["before stop"]["activity"]
   TestDiagnostic tConversation
   TestAssert "Stop came while the bar asked", sDuring[1]["before stop"]["activity"] begins with "Waiting for your answer"
   TestAssert "nothing was changed, and the model was not asked again", sServed is 1 and there is not a button "Hello" of stack "xtaTestWork" \
         and "Did not apply the changes: you pressed Stop" is among the lines of tConversation
   put "Stopped here: you pressed Stop." into tNote
   put lineOffset(tNote, tConversation) into tLine
   TestAssert "the window says under it that the task stopped there", tLine > 0 and line tLine of tConversation is tNote
   TestAssert "with Go on", tLine > 0 and line tLine + 1 of tConversation is "Go on"
   delete stack "xtaTestWork"
end TestStopInTheLastToolSaysWhy

--------------------------------------------------------------------------------
-- Scripts that leave every handler that is running (exit to top)

-- Many stacks have it where the user cancels. Code of a run that comes to
-- it leaves the run, and the question goes on: the model is told what the
-- code did. The question ended with it, and the window said it was working,
-- and took no other question, until the assistant was turned off. (Asked
-- from a message, as Send does it: what is left there is not this test.)
on TestARunThatExitsToTopGoesOn
   local tPort, tCalls, tText, tStart
   put "run_code" into tCalls[1]["name"]
   put "{" & TestQ("code") & ":" & TestQ("put 6 * 7" & return & "exit to top" & return & "put 5") & "}" into tCalls[1]["input"]
   put TestStartServer("200 OK", TestToolAnswer(tCalls)) into tPort
   TestQueueAnswer "200 OK", TestAnswer("It left.")
   TestOpenTheWindow "http://127.0.0.1:" & tPort
   put "Run it" into field "Prompt" of stack kWindow
   TestAnswerAsks "yes"
   send "xtaSendPrompt" to stack kMain in 0 milliseconds
   put the milliseconds into tStart
   repeat until (sServed is 2 and the label of button "Send" of stack kWindow is "Send") or the milliseconds - tStart > 15000
      wait 20 milliseconds with messages
   end repeat
   TestDiagnostic field "Conversation" of stack kWindow
   TestAssert "the model was asked again", sServed is 2
   put xtaJsonText(xtaJsonGet(xtaJsonParse(TestBodyOf(sRequests[2])), "messages/3/content/1/content")) into tText
   TestDiagnostic tText
   TestAssert "with what the code put, and that it left", tText contains "42" and tText contains "exit to top"
   TestAssert "the window has the answer, and what ran", field "Conversation" of stack kWindow contains "It left." \
         and field "Conversation" of stack kWindow contains "Ran the code in a sandbox: it left with exit to top"
   TestAssert "and is done", the label of button "Send" of stack kWindow is "Send" and the visible of field "Activity" of stack kWindow is false
end TestARunThatExitsToTopGoesOn

-- A script that hears of what a tool did can still leave the question's
-- own handler. The window sees it within a moment, says so with Go on, and
-- takes questions again; the model is not told that the tool did not run.
on TestAQuestionThatAScriptLeftEnds
   local tPort, tCalls, tText, tStart, tConversation, tLine, tNote
   put "make_changes" into tCalls[1]["name"]
   put "{" & TestQ("changes") & ":[{" & TestQ("action") & ":" & TestQ("create") & "," & TestQ("kind") & ":" & TestQ("button") & "," & \
         TestQ("name") & ":" & TestQ("Hello") & "," & TestQ("rect") & ":[10,10,110,34]}]}" into tCalls[1]["input"]
   put TestStartServer("200 OK", TestToolAnswer(tCalls)) into tPort
   TestQueueAnswer "200 OK", TestAnswer("It is there.")
   TestOpenTheWindow "http://127.0.0.1:" & tPort
   create stack "xtaTestWork"
   go stack "xtaTestWork"
   create invisible stack "revXtaTestListener"
   set the script of stack "revXtaTestListener" to "on ideMessageSend" & return & "exit to top" & return & "end ideMessageSend"
   insert the script of stack "revXtaTestListener" into front
   put "Add a button" into field "Prompt" of stack kWindow
   TestAnswerAsks "yes"
   send "xtaSendPrompt" to stack kMain in 0 milliseconds
   put the milliseconds into tStart
   repeat until (sServed > 0 and the label of button "Send" of stack kWindow is "Send") or the milliseconds - tStart > 15000
      wait 20 milliseconds with messages
   end repeat
   remove the script of stack "revXtaTestListener" from front
   delete stack "revXtaTestListener"
   put field "Conversation" of stack kWindow into tConversation
   TestDiagnostic tConversation
   TestAssert "the button was made", there is a button "Hello" of stack "xtaTestWork" and sServed is 1
   TestAssert "the window is not working any more", the label of button "Send" of stack kWindow is "Send" and the visible of field "Activity" of stack kWindow is false
   put "Stopped here: a script that ran meanwhile ended everything that was running (exit to top), this question too." into tNote
   put lineOffset(tNote, tConversation) into tLine
   TestAssert "it says why, with Go on", tLine > 0 and line tLine + 1 of tConversation is "Go on"
   put "And now?" into field "Prompt" of stack kWindow
   dispatch "xtaSendPrompt" to stack kMain
   put xtaJsonText(xtaJsonGet(xtaJsonParse(TestBodyOf(sRequests[2])), "messages/3/content/1/content")) into tText
   TestDiagnostic tText
   TestAssert "the next question is answered", sServed is 2 and field "Conversation" of stack kWindow contains "It is there."
   TestAssert "and the model is not told that the tool did not run", tText contains "There is no result" and tText contains "may have done some or all of its work"
   dispatch function "xtaBuildEntries" to stack kMain
   put the result into tCalls
   TestAssert "the change can be undone", tCalls[1]["state"] is "applied"
   delete stack "xtaTestWork"
end TestAQuestionThatAScriptLeftEnds

--------------------------------------------------------------------------------
-- A stack file that a tool names by its path: the user is asked in the
-- window's bar before it is loaded, by every tool that takes a stack

-- A stack named pName, with a button and a script, saved as pFile and
-- removed from memory again. The result is the id of its card.
private command TestMakeStackFile pName, pFile
   local tOldDefault, tCard
   put the defaultStack into tOldDefault
   create stack pName
   set the defaultStack to pName
   create button "OnDisk"
   set the script of stack pName to "on xtaTestOnDisk" & return & "end xtaTestOnDisk"
   put the id of card 1 of stack pName into tCard
   set the defaultStack to tOldDefault
   save stack pName as pFile
   delete stack pName
   return tCard
end TestMakeStackFile

-- Don't Open leaves the file alone, tells the model that the user said
-- no, and is not remembered. Open loads the stack into memory, with no
-- window, and the tool goes on; from then on that file is not asked about
-- again. Before, the file was loaded without a word, and then it was
-- refused with no way to say yes.
on TestAStackFileIsAskedAboutBeforeItIsLoaded
   local tPort, tCalls, tSave, tFile, tText, tContent
   put sPrefsFolder & "/xtaTestOnDisk.livecode" into tFile
   put "look_at_card" into tCalls[1]["name"]
   put "{" & TestQ("stack") & ":" & TestQ(tFile) & "}" into tCalls[1]["input"]
   put tCalls[1] into tCalls[2]
   put "save_stack" into tSave[1]["name"]
   put tCalls[1]["input"] into tSave[1]["input"]
   put TestStartServer("200 OK", TestToolAnswer(tCalls)) into tPort
   TestQueueAnswer "200 OK", TestAnswer("There it is.")
   TestQueueAnswer "200 OK", TestToolAnswer(tSave)
   TestQueueAnswer "200 OK", TestAnswer("It is not saved.")
   TestOpenTheWindow "http://127.0.0.1:" & tPort
   TestMakeStackFile "xtaTestOnDisk", tFile
   TestAssert "the file is there, and its stack is not in memory", there is a file tFile and "xtaTestOnDisk" is not among the lines of the mainStacks
   put "Look at my other stack" into field "Prompt" of stack kWindow
   -- Don't Open for the first call; for the second Open, and then Allow
   -- when it asks to read the stack
   TestAnswerAsks "no,yes,yes"
   dispatch "xtaSendPrompt" to stack kMain
   TestDiagnostic sAsked
   TestAssert "the bar asks about the file, by its name", item 1 of line 1 of sAsked is ("Open the stack file" && quote & "xtaTestOnDisk.livecode" & quote & "?")
   TestAssert "with its folder, and what Open does", item 2 of line 1 of sAsked contains ("It is in the folder" && sPrefsFolder) \
         and item 2 of line 1 of sAsked contains "Open loads the stack; with no window."
   TestAssert "and with no button to allow it for the session", item 3 of line 1 of sAsked is false
   put TestToolResult(1) into tText
   TestDiagnostic tText
   TestAssert "Don't Open: the model is told that the user said no", TestToolResultIsError(1) \
         and tText is ("The stack file" && tFile && "was not opened: the user said no. Do not ask again unless they ask you to.")
   TestAssert "a no is not remembered: the next call asks again", item 1 of line 2 of sAsked is item 1 of line 1 of sAsked
   TestAssert "after Open, reading the stack is asked about as for any stack", the number of lines of sAsked is 3 \
         and item 1 of line 3 of sAsked is ("Let the assistant read your stack" && quote & "xtaTestOnDisk" & quote & "?")
   TestAssert "the stack is loaded", "xtaTestOnDisk" is among the lines of the mainStacks
   if "xtaTestOnDisk" is among the lines of the mainStacks then
      TestAssert "into memory, with no window", the mode of stack "xtaTestOnDisk" is 0 \
            and "xtaTestOnDisk" is not among the lines of the openStacks
   end if
   put xtaJsonGet(xtaJsonParse(TestBodyOf(sRequests[2])), "messages/3/content/2/content") into tContent
   TestDiagnostic xtaJsonText(xtaJsonGet(tContent, "1/text"))
   TestAssert "and the tool goes on: a picture of its card", xtaJsonText(xtaJsonGet(tContent, "1/text")) begins with "A picture of card id" \
         and xtaJsonText(xtaJsonGet(tContent, "2/type")) is "image"
   TestDiagnostic field "Conversation" of stack kWindow
   TestAssert "the window says what the user chose", \
         ("You chose not to open the stack file" && quote & "xtaTestOnDisk.livecode" & quote) is among the lines of field "Conversation" of stack kWindow

   -- The user removes the stack from memory; the yes holds for the file
   if "xtaTestOnDisk" is among the lines of the mainStacks then
      delete stack "xtaTestOnDisk"
   end if
   put "Save it" into field "Prompt" of stack kWindow
   TestAnswerAsks "no"
   dispatch "xtaSendPrompt" to stack kMain
   TestDiagnostic sAsked
   TestAssert "a yes holds for the file: only the save is asked about", the number of lines of sAsked is 1 \
         and item 1 of line 1 of sAsked is ("Save the stack" && quote & "xtaTestOnDisk" & quote & "?")
   TestAssert "and the stack is loaded again", "xtaTestOnDisk" is among the lines of the mainStacks
   put empty into sAnswers
   if "xtaTestOnDisk" is among the lines of the mainStacks then
      delete stack "xtaTestOnDisk"
   end if
   xtaBuildTestOnlyStackFileRule empty
   delete file tFile
end TestAStackFileIsAskedAboutBeforeItIsLoaded

-- Every tool that takes a stack asks the same way: reading it, changing
-- it, running code on it and saving it. A run in the sandbox reads no
-- stack parameter, and a batch that begins by making a new stack is in
-- that one, so neither asks about the file.
on TestEveryToolAsksAboutAStackFile
   local tPort, tCalls, tFile, tStack, tIndex, tAsk
   put sPrefsFolder & "/xtaTestOnDisk.livecode" into tFile
   put TestQ("stack") & ":" & TestQ(tFile) into tStack
   put "read_stack" into tCalls[1]["name"]
   put "{" & tStack & "}" into tCalls[1]["input"]
   put "make_changes" into tCalls[2]["name"]
   put "{" & tStack & "," & TestQ("changes") & ":[{" & TestQ("action") & ":" & TestQ("create") & "," & TestQ("kind") & ":" & TestQ("button") & "," & \
         TestQ("name") & ":" & TestQ("Hello") & "}]}" into tCalls[2]["input"]
   put "run_code" into tCalls[3]["name"]
   put "{" & tStack & "," & TestQ("where") & ":" & TestQ("stack") & "," & TestQ("code") & ":" & TestQ("put the number of buttons") & "}" into tCalls[3]["input"]
   put "save_stack" into tCalls[4]["name"]
   put "{" & tStack & "}" into tCalls[4]["input"]
   put "run_code" into tCalls[5]["name"]
   put "{" & tStack & "," & TestQ("code") & ":" & TestQ("put 6 * 7") & "}" into tCalls[5]["input"]
   put "make_changes" into tCalls[6]["name"]
   put "{" & tStack & "," & TestQ("changes") & ":[{" & TestQ("action") & ":" & TestQ("create") & "," & TestQ("kind") & ":" & TestQ("stack") & "," & \
         TestQ("name") & ":" & TestQ("xtaTestNewOne") & "}]}" into tCalls[6]["input"]
   put TestStartServer("200 OK", TestToolAnswer(tCalls)) into tPort
   TestQueueAnswer "200 OK", TestAnswer("Then I leave it.")
   TestOpenTheWindow "http://127.0.0.1:" & tPort
   TestMakeStackFile "xtaTestOnDisk", tFile
   put "Work on my other stack" into field "Prompt" of stack kWindow
   TestAnswerAsks "no,no,no,no,no,no"
   dispatch "xtaSendPrompt" to stack kMain
   TestDiagnostic sAsked
   put "Open the stack file" && quote & "xtaTestOnDisk.livecode" & quote & "?" into tAsk
   TestAssert "read_stack, make_changes, a run on the stack and save_stack each ask about the file", item 1 of line 1 of sAsked is tAsk \
         and item 1 of line 2 of sAsked is tAsk and item 1 of line 3 of sAsked is tAsk and item 1 of line 4 of sAsked is tAsk
   repeat with tIndex = 1 to 4
      TestDiagnostic TestToolResult(tIndex)
      TestAssert "and tell the model that the user said no:" && tCalls[tIndex]["name"], TestToolResultIsError(tIndex) \
            and TestToolResult(tIndex) begins with ("The stack file" && tFile && "was not opened: the user said no.")
   end repeat
   TestAssert "a run in the sandbox asks about the run alone", item 1 of line 5 of sAsked is "Run this code in a sandbox?"
   TestAssert "and so does a batch that makes a new stack", item 1 of line 6 of sAsked is ("Apply this change to a new stack" && quote & "xtaTestNewOne" & quote & "?") \
         and the number of lines of sAsked is 6
   TestAssert "the file was never loaded", "xtaTestOnDisk" is not among the lines of the mainStacks
   put empty into sAnswers
   if "xtaTestOnDisk" is among the lines of the mainStacks then
      delete stack "xtaTestOnDisk"
   end if
   delete file tFile
end TestEveryToolAsksAboutAStackFile

-- One of the IDE's own files is refused as before, and nobody is asked
on TestAnIDEFileIsRefusedWithoutAQuestion
   local tPort, tCalls, tFolder, tFile
   put sPrefsFolder & "/Toolset" into tFolder
   put tFolder & "/xtaTestPaletteOnDisk.livecode" into tFile
   put "look_at_card" into tCalls[1]["name"]
   put "{" & TestQ("stack") & ":" & TestQ(tFile) & "}" into tCalls[1]["input"]
   put "read_stack" into tCalls[2]["name"]
   put tCalls[1]["input"] into tCalls[2]["input"]
   put "save_stack" into tCalls[3]["name"]
   put tCalls[1]["input"] into tCalls[3]["input"]
   put TestStartServer("200 OK", TestToolAnswer(tCalls)) into tPort
   TestQueueAnswer "200 OK", TestAnswer("That one is the IDE's.")
   TestOpenTheWindow "http://127.0.0.1:" & tPort
   create folder tFolder
   xtaBuildTestOnlyIDEFolders tFolder
   TestMakeStackFile "xtaTestPaletteOnDisk", tFile
   put "Look at the IDE's palette" into field "Prompt" of stack kWindow
   TestAnswerAsks "yes,yes,yes"
   dispatch "xtaSendPrompt" to stack kMain
   TestDiagnostic sAsked
   TestDiagnostic TestToolResult(1) && "/" && TestToolResult(2) && "/" && TestToolResult(3)
   TestAssert "nobody is asked", sAsked is empty
   TestAssert "each tool says that the file is the IDE's", TestToolResultIsError(1) and TestToolResult(1) contains "is one of the IDE's" \
         and TestToolResultIsError(2) and TestToolResult(2) contains "is one of the IDE's" \
         and TestToolResultIsError(3) and TestToolResult(3) contains "is one of the IDE's"
   TestAssert "and the file is not loaded", "xtaTestPaletteOnDisk" is not among the lines of the mainStacks
   put empty into sAnswers
   if "xtaTestPaletteOnDisk" is among the lines of the mainStacks then
      delete stack "xtaTestPaletteOnDisk"
   end if
   xtaBuildTestOnlyIDEFolders empty
   delete file tFile
   delete folder tFolder
end TestAnIDEFileIsRefusedWithoutAQuestion

-- read_stack reads the stack of a file the user let it open, as the other
-- tools reach it: by the file's path, then by the stack's name. It read
-- only the stack the user works on and its substacks, so after Open it
-- would have had nothing to show. A name that is no stack and no file is
-- answered as it was.
on TestReadStackReadsAStackFileTheUserOpens
   local tPort, tCalls, tNext, tFile, tText, tCard
   put sPrefsFolder & "/xtaTestOnDisk.livecode" into tFile
   TestMakeStackFile "xtaTestOnDisk", tFile
   put the result into tCard
   put "read_stack" into tCalls[1]["name"]
   put "{" & TestQ("stack") & ":" & TestQ(tFile) & "}" into tCalls[1]["input"]
   put "read_stack" into tCalls[2]["name"]
   put "{" & TestQ("stack") & ":" & TestQ("xtaTestNobody") & "}" into tCalls[2]["input"]
   put "read_stack" into tNext[1]["name"]
   put "{" & TestQ("stack") & ":" & TestQ("xtaTestOnDisk") & "," & TestQ("id") & ":" & tCard & "}" into tNext[1]["input"]
   put TestStartServer("200 OK", TestToolAnswer(tCalls)) into tPort
   TestQueueAnswer "200 OK", TestToolAnswer(tNext)
   TestQueueAnswer "200 OK", TestAnswer("It has one button.")
   TestOpenTheWindow "http://127.0.0.1:" & tPort
   create stack "xtaTestWork"
   go stack "xtaTestWork"
   put "Read my other stack" into field "Prompt" of stack kWindow
   -- (Open, Allow for the file's stack, and Allow for the stack in front,
   -- which the call that names nobody asks to read first, as it did)
   TestAnswerAsks "yes,yes,yes"
   dispatch "xtaSendPrompt" to stack kMain
   TestDiagnostic sAsked
   TestAssert "the file is asked about, then reading its stack", the number of lines of sAsked is 3 \
         and item 1 of line 1 of sAsked is ("Open the stack file" && quote & "xtaTestOnDisk.livecode" & quote & "?") \
         and item 1 of line 2 of sAsked is ("Let the assistant read your stack" && quote & "xtaTestOnDisk" & quote & "?")
   put TestToolResult(1) into tText
   TestDiagnostic tText
   TestAssert "the stack of the file is read, with its script", not TestToolResultIsError(1) and tText contains (quote & "xtaTestOnDisk" & quote) \
         and tText contains "on xtaTestOnDisk"
   TestAssert "and not the stack in front", not (tText contains "xtaTestWork")
   TestAssert "it is loaded with no window", "xtaTestOnDisk" is among the lines of the mainStacks and "xtaTestOnDisk" is not among the lines of the openStacks
   put TestToolResult(2) into tText
   TestDiagnostic tText
   TestAssert "a name that is no stack and no file is answered as it was", TestToolResultIsError(2) \
         and tText begins with ("The stack" && quote & "xtaTestWork" & quote && "has no substack" && quote & "xtaTestNobody" & quote & ".")
   put TestLastResult(3, 1) into tText
   TestDiagnostic tText
   TestAssert "its card is then read by the stack's name and the card's id", sServed is 3 and tText contains (quote & "OnDisk" & quote) \
         and not (tText contains "has no substack")
   put empty into sAnswers
   if "xtaTestOnDisk" is among the lines of the mainStacks then
      delete stack "xtaTestOnDisk"
   end if
   delete stack "xtaTestWork"
   xtaBuildTestOnlyStackFileRule empty
   delete file tFile
end TestReadStackReadsAStackFileTheUserOpens

--------------------------------------------------------------------------------
-- The tools for one question in the Settings (up to 0.2.9 the number could
-- be set only from the Message Box), and the dialog as a whole: no control
-- on another, and all of it on a 720p screen.

-- The pairs of visible controls of the dialog's card that lie on one
-- another, one pair to a line. The header's own parts (the band, and the
-- mark and the title on it: the kit names them "ui...") are drawn on one
-- another on purpose.
private function TestSettingsOverlaps
   local tCount, tFirst, tSecond, tA, tB, tPairs
   put the number of controls of card 1 of stack kSettings into tCount
   repeat with tFirst = 1 to tCount - 1
      if not the visible of control tFirst of card 1 of stack kSettings then
         next repeat
      end if
      put the rect of control tFirst of card 1 of stack kSettings into tA
      repeat with tSecond = tFirst + 1 to tCount
         if not the visible of control tSecond of card 1 of stack kSettings then
            next repeat
         end if
         if the short name of control tFirst of card 1 of stack kSettings begins with "ui" \
               and the short name of control tSecond of card 1 of stack kSettings begins with "ui" then
            next repeat
         end if
         put the rect of control tSecond of card 1 of stack kSettings into tB
         if item 1 of tA < item 3 of tB and item 1 of tB < item 3 of tA \
               and item 2 of tA < item 4 of tB and item 2 of tB < item 4 of tA then
            put the short name of control tFirst of card 1 of stack kSettings && "(" & tA & ") and" \
                  && the short name of control tSecond of card 1 of stack kSettings && "(" & tB & ")" & return after tPairs
         end if
      end repeat
   end repeat
   return tPairs
end TestSettingsOverlaps

-- The visible controls of the dialog's card that reach outside it, and
-- the labels, notes and buttons whose one line of words is wider than
-- they are (so that its end is cut off), one to a line
private function TestSettingsCutOff
   local tCount, tIndex, tControl, tRect, tList
   put the number of controls of card 1 of stack kSettings into tCount
   repeat with tIndex = 1 to tCount
      put the long id of control tIndex of card 1 of stack kSettings into tControl
      if not the visible of tControl then
         next repeat
      end if
      put the rect of tControl into tRect
      if item 1 of tRect < 0 or item 2 of tRect < 0 or item 3 of tRect > the width of stack kSettings \
            or item 4 of tRect > the height of stack kSettings then
         put the short name of tControl && "(" & tRect & ") is not all in the dialog" & return after tList
      end if
      if word 1 of the name of tControl is "field" then
         if the lockText of tControl and the dontWrap of tControl and the formattedWidth of tControl > the width of tControl then
            put the short name of tControl && "needs" && the formattedWidth of tControl && "and is" && the width of tControl && "wide" & return after tList
         end if
      else if word 1 of the name of tControl is "button" then
         if the formattedWidth of tControl > the width of tControl then
            put the short name of tControl && "needs" && the formattedWidth of tControl && "and is" && the width of tControl && "wide" & return after tList
         end if
      end if
   end repeat
   return tList
end TestSettingsCutOff

-- The dialog, with each provider chosen in turn: it fits a 1200 by 640
-- screen, no control lies on another, and no label's or note's words are
-- cut off (as this engine's fonts measure them)
on TestTheSettingsFitWithEveryProvider
   local tNames, tProvider, tOverlaps, tCutOff
   -- (on a phone every stack is as large as the screen)
   TestSkipIf "mobile"
   TestOpenTheWindow "http://127.0.0.1:1"
   dispatch "xtaSettingsPrepare" to stack kMain with empty
   put the text of button "Provider" of stack kSettings into tNames
   TestAssert "there are providers to choose", the number of lines of tNames >= 2
   -- (the first is the one the dialog opens with: chosen again at the end,
   -- so that each is seen after a switch too)
   repeat for each line tProvider in (tNames & return & line 1 of tNames)
      set the label of button "Provider" of stack kSettings to tProvider
      dispatch "menuPick" to button "Provider" of stack kSettings with tProvider
      -- The longest the status line gets: two lines
      put "That did not work: the server said that it does not know this key, and that it asks for one made for the organization that the model belongs to, in its console." into field "Result" of stack kSettings
      TestDiagnostic tProvider & ":" && the width of stack kSettings && "by" && the height of stack kSettings
      TestAssert tProvider & ": the dialog fits a 1200 by 640 screen", the width of stack kSettings <= 1200 and the height of stack kSettings <= 640
      put TestSettingsOverlaps() into tOverlaps
      if tOverlaps is not empty then
         TestDiagnostic tOverlaps
      end if
      TestAssert tProvider & ": no two controls lie on one another", tOverlaps is empty
      put TestSettingsCutOff() into tCutOff
      if tCutOff is not empty then
         TestDiagnostic tCutOff
      end if
      TestAssert tProvider & ": every control is in the dialog, its words whole", tCutOff is empty
   end repeat
   TestAssert "the tools for one question have their row among the answers' settings", there is a field "Tool Calls" of stack kSettings
   if there is a field "Tool Calls" of stack kSettings then
      TestDiagnostic the rect of field "Tool Calls" of stack kSettings && "/" && field "Tool Calls Note" of stack kSettings
      TestAssert "between the fix rounds and the wait for an answer", \
            item 2 of the rect of field "Tool Calls" of stack kSettings >= item 4 of the rect of field "Fix Rounds" of stack kSettings \
            and item 4 of the rect of field "Tool Calls" of stack kSettings <= item 2 of the rect of field "Timeout" of stack kSettings
   end if
   send "mouseUp 1" to button "Cancel" of stack kSettings
   dispatch function "xtaSettingsDone" to stack kMain
end TestTheSettingsFitWithEveryProvider

-- The tools for one question in the dialog: empty unless the user set a
-- number (so the usual 25 stay for anyone who does not), checked as the
-- other numbers are, kept, shown again, and emptied again
on TestTheToolBudgetIsInTheSettings
   local tPrefs
   TestOpenTheWindow "http://127.0.0.1:1"
   dispatch "xtaSettingsPrepare" to stack kMain with empty
   TestAssert "the dialog has a field for it", there is a field "Tool Calls" of stack kSettings
   if there is not a field "Tool Calls" of stack kSettings then
      send "mouseUp 1" to button "Cancel" of stack kSettings
      dispatch function "xtaSettingsDone" to stack kMain
      exit TestTheToolBudgetIsInTheSettings
   end if
   TestAssert "empty unless set", field "Tool Calls" of stack kSettings is empty
   TestDiagnostic field "Tool Calls Note" of stack kSettings
   TestAssert "the note says what it takes, and what empty means", field "Tool Calls Note" of stack kSettings contains "10 to 100" \
         and field "Tool Calls Note" of stack kSettings contains "empty: 25"
   send "mouseUp 1" to button "Save" of stack kSettings
   dispatch function "xtaSettingsDone" to stack kMain
   TestAssert "saved as it was", the result is true
   put xtaTestPrefs() into tPrefs
   TestAssert "nothing is kept", "cXTalkAssistant,toolCalls" is not among the keys of tPrefs
   dispatch function "xtaToolBudget" to stack kMain
   TestAssert "and the usual 25 count", the result is 25

   dispatch "xtaSettingsPrepare" to stack kMain with empty
   put "9" into field "Tool Calls" of stack kSettings
   send "mouseUp 1" to button "Save" of stack kSettings
   TestAssert "too few keep the dialog open", there is a stack kSettings and the visible of stack kSettings is false
   TestDiagnostic field "Result" of stack kSettings
   TestAssert "and it says why, in plain words", field "Result" of stack kSettings is "The tools for one question are a whole number from 10 to 100, or empty."
   put "101" into field "Tool Calls" of stack kSettings
   put empty into field "Result" of stack kSettings
   send "mouseUp 1" to button "Save" of stack kSettings
   TestAssert "too many too", there is a stack kSettings and field "Result" of stack kSettings contains "from 10 to 100"
   put "12.5" into field "Tool Calls" of stack kSettings
   put empty into field "Result" of stack kSettings
   send "mouseUp 1" to button "Save" of stack kSettings
   TestAssert "and half a tool", there is a stack kSettings and field "Result" of stack kSettings contains "from 10 to 100"
   put "many" into field "Tool Calls" of stack kSettings
   put empty into field "Result" of stack kSettings
   send "mouseUp 1" to button "Save" of stack kSettings
   TestAssert "and what is no number", there is a stack kSettings and field "Result" of stack kSettings contains "from 10 to 100"
   put xtaTestPrefs() into tPrefs
   TestAssert "none of them is kept", tPrefs["cXTalkAssistant,toolCalls"] is empty
   -- As typed, with spaces around it, and Return in the field saves as
   -- it does in the other one-line fields
   put " 40 " into field "Tool Calls" of stack kSettings
   dispatch "returnInField" to field "Tool Calls" of stack kSettings
   dispatch function "xtaSettingsDone" to stack kMain
   TestAssert "a number from 10 to 100 is saved, with Return too", the result is true
   put xtaTestPrefs() into tPrefs
   TestAssert "and kept", tPrefs["cXTalkAssistant,toolCalls"] is 40
   dispatch function "xtaToolBudget" to stack kMain
   TestAssert "and counts", the result is 40

   dispatch "xtaSettingsPrepare" to stack kMain with empty
   TestAssert "shown again", field "Tool Calls" of stack kSettings is 40
   send "mouseUp 1" to button "Save" of stack kSettings
   dispatch function "xtaSettingsDone" to stack kMain
   put xtaTestPrefs() into tPrefs
   TestAssert "saved as it is, it stays", tPrefs["cXTalkAssistant,toolCalls"] is 40
   dispatch "xtaSettingsPrepare" to stack kMain with empty
   put empty into field "Tool Calls" of stack kSettings
   send "mouseUp 1" to button "Save" of stack kSettings
   dispatch function "xtaSettingsDone" to stack kMain
   put xtaTestPrefs() into tPrefs
   TestAssert "and emptied again", tPrefs["cXTalkAssistant,toolCalls"] is empty
   dispatch function "xtaToolBudget" to stack kMain
   TestAssert "the usual 25 count again", the result is 25

   -- A number that is not from 10 to 100 can be kept only by hand, and
   -- counts as none: the dialog shows none, and Save does not refuse it
   revIDESetPreference "cXTalkAssistant,toolCalls", 500
   dispatch "xtaSettingsPrepare" to stack kMain with empty
   TestAssert "a kept number that cannot be is shown as none", field "Tool Calls" of stack kSettings is empty
   send "mouseUp 1" to button "Save" of stack kSettings
   dispatch function "xtaSettingsDone" to stack kMain
   TestAssert "and Save goes through", the result is true
   dispatch function "xtaToolBudget" to stack kMain
   TestAssert "with the usual 25", the result is 25
   revIDESetPreference "cXTalkAssistant,toolCalls", empty
end TestTheToolBudgetIsInTheSettings

--------------------------------------------------------------------------------
-- A window closed while a question is answered. The engine keeps a closed
-- window in memory until it is idle, which it is not while a question
-- runs, so "there is a stack" still finds it: what asks whether the
-- window is there must ask whether it is open.

-- A tool that asks the user, with the window closed: nobody can answer
-- its bar, so it is answered for as Stop is, at once, and nothing is
-- read, changed, run, saved or opened. Before, the bar was shown in the
-- closed window and waited there for ever.
on TestTheBarAsksNothingInAClosedWindow
   local tPort, tCalls, tFile, tSafety, tConversation, tBody
   put sPrefsFolder & "/xtaTestOnDisk.livecode" into tFile
   put "read_stack" into tCalls[1]["name"]
   put "{}" into tCalls[1]["input"]
   put "make_changes" into tCalls[2]["name"]
   put "{" & TestQ("changes") & ":[{" & TestQ("action") & ":" & TestQ("create") & "," & TestQ("kind") & ":" & TestQ("stack") & "," & \
         TestQ("name") & ":" & TestQ("xtaTestNewOne") & "}]}" into tCalls[2]["input"]
   put "run_code" into tCalls[3]["name"]
   put "{" & TestQ("code") & ":" & TestQ("put 6 * 7") & "}" into tCalls[3]["input"]
   put "save_stack" into tCalls[4]["name"]
   put "{}" into tCalls[4]["input"]
   put "look_at_card" into tCalls[5]["name"]
   put "{" & TestQ("stack") & ":" & TestQ(tFile) & "}" into tCalls[5]["input"]
   put TestStartServer("200 OK", TestToolAnswer(tCalls)) into tPort
   put 500 into sDelay
   TestOpenTheWindow "http://127.0.0.1:" & tPort
   TestMakeStackFile "xtaTestOnDisk", tFile
   create stack "xtaTestWork"
   go stack "xtaTestWork"
   TestCloseTheWindowIn 150
   -- (should a bar wait all the same, Stop ends it: the test then fails
   -- on what it finds, and does not hang)
   send "xtaTestPressStop" to me in 5000 milliseconds
   put the result into tSafety
   put "Build me something" into field "Prompt" of stack kWindow
   dispatch "xtaSendPrompt" to stack kMain
   cancel tSafety
   TestAssert "asked once", sServed is 1
   TestAssert "the window was closed, and is still in memory", there is a stack kWindow and the mode of stack kWindow is 0
   if there is a stack kWindow then
      TestAssert "its bar asks nothing", not the visible of graphic "AskPanel" of stack kWindow
   end if
   TestAssert "nothing was changed, saved or opened", there is not a stack "xtaTestNewOne" and xtaTestSaved() is empty \
         and "xtaTestOnDisk" is not among the lines of the mainStacks
   TestTheEngineIsIdle
   put TestStartServer("200 OK", TestAnswer("Then I leave it.")) into tPort
   revIDESetPreference "cXTalkAssistant,baseUrl,anthropic", "http://127.0.0.1:" & tPort
   dispatch "xtalkAssistantMenuPick" to stack kMain
   put field "Conversation" of stack kWindow into tConversation
   TestDiagnostic tConversation
   TestAssert "the conversation says of each tool that it was not used", \
         ("Not allowed to read the stack" && quote & "xtaTestWork" & quote) is among the lines of tConversation \
         and "Did not apply the changes: the assistant's window was closed" is among the lines of tConversation \
         and "Did not run the code: the assistant's window was closed" is among the lines of tConversation \
         and "Did not save the stack: the assistant's window was closed" is among the lines of tConversation \
         and ("Did not open the stack file" && quote & "xtaTestOnDisk.livecode" & quote & ": the assistant's window was closed") is among the lines of tConversation
   TestAssert "and why the answer ends there", tConversation contains "Stopped here: the window was closed."
   put "Go on" into field "Prompt" of stack kWindow
   dispatch "xtaSendPrompt" to stack kMain
   put TestRequestBody() into tBody
   TestAssert "the next question tells the model that nothing was done", sServed is 1 and tBody contains "tool_result" \
         and tBody contains "Nothing was changed: the assistant's window was closed." and tBody contains "Nothing ran: the assistant's window was closed." \
         and tBody contains "Nothing was saved: the assistant's window was closed." and tBody contains "was not opened: the assistant's window was closed."
   if there is a stack "xtaTestNewOne" then
      delete stack "xtaTestNewOne"
   end if
   if "xtaTestOnDisk" is among the lines of the mainStacks then
      delete stack "xtaTestOnDisk"
   end if
   delete stack "xtaTestWork"
   delete file tFile
end TestTheBarAsksNothingInAClosedWindow

-- As code that the model ran could do: closes the window with the
-- messages locked, so that nothing says it was closed, and has the engine
-- deliver a mouseUp to the bar's Apply button
on xtaTestCloseQuietlyAndSayYes
   if there is not a stack kWindow then
      exit xtaTestCloseQuietlyAndSayYes
   end if
   if not the visible of graphic "AskPanel" of stack kWindow then
      send "xtaTestCloseQuietlyAndSayYes" to me in 20 milliseconds
      exit xtaTestCloseQuietlyAndSayYes
   end if
   lock messages
   close stack kWindow
   unlock messages
   send "mouseUp 1" to button "AskYes" of stack kWindow in 0 milliseconds
end xtaTestCloseQuietlyAndSayYes

-- The bar's answer is taken only from a click on its button, and a closed
-- window has none to click: a mouseUp that reaches the button of a window
-- closed meanwhile is no answer. Before, it was taken as the user's yes,
-- and the changes were applied with nobody there.
on TestAClosedWindowsBarTakesNoAnswer
   local tPort, tCalls, tSafety, tConversation
   put "make_changes" into tCalls[1]["name"]
   put "{" & TestQ("changes") & ":[{" & TestQ("action") & ":" & TestQ("create") & "," & TestQ("kind") & ":" & TestQ("stack") & "," & \
         TestQ("name") & ":" & TestQ("xtaTestNewOne") & "}]}" into tCalls[1]["input"]
   put TestStartServer("200 OK", TestToolAnswer(tCalls)) into tPort
   TestQueueAnswer "200 OK", TestAnswer("Done.")
   TestOpenTheWindow "http://127.0.0.1:" & tPort
   put "Make me a stack" into field "Prompt" of stack kWindow
   send "xtaTestCloseQuietlyAndSayYes" to me in 20 milliseconds
   send "xtaTestPressStop" to me in 5000 milliseconds
   put the result into tSafety
   dispatch "xtaSendPrompt" to stack kMain
   cancel tSafety
   TestAssert "the window was closed while the bar asked", there is a stack kWindow and the mode of stack kWindow is 0
   TestAssert "the changes were not applied", there is not a stack "xtaTestNewOne"
   TestAssert "and the model was not asked again", sServed is 1
   TestTheEngineIsIdle
   dispatch "xtalkAssistantMenuPick" to stack kMain
   put field "Conversation" of stack kWindow into tConversation
   TestDiagnostic tConversation
   TestAssert "the conversation says so", "Did not apply the changes: the assistant's window was closed" is among the lines of tConversation \
         and tConversation contains "Stopped here: the window was closed."
   if there is a stack "xtaTestNewOne" then
      delete stack "xtaTestNewOne"
   end if
end TestAClosedWindowsBarTakesNoAnswer

-- No model is chosen yet, so Send asks the provider for its models first,
-- and the window is closed meanwhile: the question is not sent after it,
-- and is in the prompt when the window opens again. Before, it was sent
-- from the closed window all the same; had the list failed, an error came
-- up with no window to belong to and the question was lost.
on TestAQuestionWaitsWhenTheWindowIsClosedBeforeItIsSent
   local tPort
   TestNeedsLibURL
   put TestStartServer("200 OK", TestModelList()) into tPort
   TestQueueAnswer "200 OK", TestAnswer("Hello.")
   put 500 into sDelay
   TestOpenTheWindow "http://127.0.0.1:" & tPort
   revIDESetPreference "cXTalkAssistant,model,anthropic", empty
   set the label of button "Model" of stack kWindow to empty
   TestCloseTheWindowIn 150
   put "Hi there" into field "Prompt" of stack kWindow
   dispatch "xtaSendPrompt" to stack kMain
   TestDiagnostic sServed && "/" && line 1 of sRequests[1]
   TestAssert "the models were asked for, and the question was not sent after them", sServed is 1 and sRequests[1] begins with "GET /v1/models"
   TestTheEngineIsIdle
   TestAssert "the window was closed", there is not a stack kWindow
   dispatch "xtalkAssistantMenuPick" to stack kMain
   TestDiagnostic field "Prompt" of stack kWindow && "/" && field "Status" of stack kWindow
   TestAssert "the question is in the prompt when the window opens again", field "Prompt" of stack kWindow is "Hi there"
   TestAssert "and not in the conversation", not (field "Conversation" of stack kWindow contains "Hi there")
   close stack kWindow
   TestTheEngineIsIdle
   dispatch "xtalkAssistantMenuPick" to stack kMain
   TestAssert "it is put back once", field "Prompt" of stack kWindow is empty
end TestAQuestionWaitsWhenTheWindowIsClosedBeforeItIsSent

--------------------------------------------------------------------------------
-- What the model is told of its tools, where it was told what is not so

-- The descriptions and schemas of the tools as they go to the provider
-- with a question: last_error gives the script's lines only once the user
-- allowed reading the stack; read_stack gives a long script in part, and
-- reads another open stack by its name; make_changes takes a widget's own
-- properties and a field's four table properties; run_code gives back
-- every put, and what return gives, on the stack as in the sandbox, runs in
-- the sandbox when where is left out, says of any run that it can be undone
-- when it changed a stack, and names the keys that stop a run on this
-- platform
on TestTheToolDescriptionsSayWhatTheToolsDo
   local tPort, tDoc, tIndex, tName, tText, tAt, tKeys, tWhere
   put TestStartServer("200 OK", TestAnswer("Hello.")) into tPort
   TestOpenTheWindow "http://127.0.0.1:" & tPort
   put "Hi" into field "Prompt" of stack kWindow
   dispatch "xtaSendPrompt" to stack kMain
   put xtaJsonParse(TestRequestBody()) into tDoc
   repeat with tIndex = 1 to xtaJsonCount(xtaJsonMember(tDoc, "tools"))
      put xtaJsonText(xtaJsonGet(tDoc, "tools/" & tIndex & "/name")) into tName
      put xtaJsonText(xtaJsonGet(tDoc, "tools/" & tIndex & "/description")) into tText[tName]
      put tIndex into tAt[tName]
   end repeat
   TestAssert "the nine tools go with a question", the number of elements of tText is 9
   TestDiagnostic tText["last_error"]
   TestAssert "last_error: the lines of the script come once the user allowed reading the stack", \
         tText["last_error"] contains "and, once the user has allowed reading that stack, the lines of the script around it."
   TestDiagnostic tText["read_stack"]
   TestAssert "read_stack: a long script comes in part", tText["read_stack"] contains "A long script comes in part, and says so."
   TestAssert "read_stack: another open stack is read by its name", \
         xtaJsonText(xtaJsonGet(tDoc, "tools/" & tAt["read_stack"] & "/input_schema/properties/stack/description")) \
         is "The name of the stack or substack, as the outline gives it, or of another open stack"
   TestAssert "make_changes: a widget's own properties, and the four that make a field a table", \
         tText["make_changes"] contains "Properties are the engine's, by name, or a widget's own; a field also takes basicTableObject, cellEdit, cellFormat and maxColumnCount (the IDE's, for a table field);"
   TestAssert "make_changes: a value that is refused comes back before anything is changed", \
         tText["make_changes"] contains "a value it refuses" and tText["make_changes"] contains "comes back to you with nothing changed"
   TestDiagnostic tText["run_code"]
   TestAssert "run_code: every put comes back, in order", tText["run_code"] contains "(put with no container: every put, in order)"
   TestAssert "run_code: nothing against return, which gives its value on the stack too", tText["run_code"] contains "what they returned" \
         and not (tText["run_code"] contains "gives nothing back")
   TestAssert "run_code: any run that changed a stack can be undone", tText["run_code"] contains "A run that changed a stack can be undone." \
         and not (tText["run_code"] contains "checkpoint")
   put "Control-period" into tKeys
   if the platform is "MacOS" then
      put "Command-period" into tKeys
   end if
   TestAssert "run_code: the keys that stop a run are this platform's", tText["run_code"] contains ("stopped only by the user (" & tKeys & ").")
   put xtaJsonText(xtaJsonGet(tDoc, "tools/" & tAt["run_code"] & "/input_schema/properties/where/description")) into tWhere
   TestDiagnostic tWhere
   TestAssert "run_code: where left out is the sandbox, whatever else is given", tWhere is "Left out: sandbox, also when stack or target is given"
end TestTheToolDescriptionsSayWhatTheToolsDo

-- 0, and a number past the largest id, name no object, though the engine
-- takes them for the current card or the first control: read_stack read, and
-- look_at_card showed, one that the model had not named
on TestReadStackAndLookAtCardRefuseAnIdThatIsNone
   local tPort, tCalls, tIndex, tId
   create stack "xtaTestWork"
   go stack "xtaTestWork"
   repeat for each item tId in "0,4294967296"
      add 1 to tIndex
      put "read_stack" into tCalls[tIndex]["name"]
      put "{" & TestQ("id") & ":" & tId & "}" into tCalls[tIndex]["input"]
      add 1 to tIndex
      put "look_at_card" into tCalls[tIndex]["name"]
      put "{" & TestQ("card") & ":" & tId & "}" into tCalls[tIndex]["input"]
   end repeat
   put TestStartServer("200 OK", TestToolAnswer(tCalls)) into tPort
   TestQueueAnswer "200 OK", TestAnswer("I see.")
   TestOpenTheWindow "http://127.0.0.1:" & tPort
   put "Read the object 0" into field "Prompt" of stack kWindow
   TestAnswerAsks "yes"
   dispatch "xtaSendPrompt" to stack kMain
   repeat with tIndex = 1 to 4
      TestDiagnostic TestLastResult(2, tIndex)
   end repeat
   TestAssert "read_stack says what an id is", TestLastResult(2, 1) contains "An id is a whole number from 1, as the outline gives it." \
         and TestLastResult(2, 3) contains "An id is a whole number from 1, as the outline gives it."
   TestAssert "look_at_card has no such card", TestLastResult(2, 2) contains "has no card with the id 0." \
         and TestLastResult(2, 4) contains "has no card with the id 4294967296."
end TestReadStackAndLookAtCardRefuseAnIdThatIsNone

-- A script read in part is still known as one when its stack goes by
-- another long id since: that of a stack never saved is its name, so a new
-- name and the first save both change it. Before, the bar then asked to
-- replace the whole script with no word of the part the model never saw.
on TestAScriptReadInPartIsKnownWhenItsStackIsRenamedOrSaved
   local tPort, tOldDefault, tLong, tRead, tChange, tFile
   put specialFolderPath("temporary") & "/xta-test-saved-" & the milliseconds & ".livecode" into tFile
   create stack "xtaTestWork"
   go stack "xtaTestWork"
   put the defaultStack into tOldDefault
   set the defaultStack to "xtaTestWork"
   create button "Long"
   set the defaultStack to tOldDefault
   set the script of button "Long" of stack "xtaTestWork" to TestLongScript()
   put the id of button "Long" of stack "xtaTestWork" into tLong
   put "read_stack" into tRead[1]["name"]
   put "{" & TestQ("id") & ":" & tLong & "}" into tRead[1]["input"]
   put "make_changes" into tChange[1]["name"]
   put TestSetScriptCall(tLong, "on mouseUp" & return & "   beep" & return & "end mouseUp") into tChange[1]["input"]
   put TestStartServer("200 OK", TestToolAnswer(tRead)) into tPort
   TestQueueAnswer "200 OK", TestAnswer("I read it.")
   TestQueueAnswer "200 OK", TestToolAnswer(tChange)
   TestQueueAnswer "200 OK", TestAnswer("Not done.")
   TestQueueAnswer "200 OK", TestToolAnswer(tChange)
   TestQueueAnswer "200 OK", TestAnswer("Not done.")
   TestOpenTheWindow "http://127.0.0.1:" & tPort
   put "Read the long button" into field "Prompt" of stack kWindow
   TestAnswerAsks "yes"
   dispatch "xtaSendPrompt" to stack kMain
   TestAssert "the long script was read in part", TestLastResult(2, 1) contains "You were shown only the first part of this script"

   -- The user gives the stack another name
   set the name of stack "xtaTestWork" to "xtaTestElse"
   put "Make it beep" into field "Prompt" of stack kWindow
   TestAnswerAsks "no"
   dispatch "xtaSendPrompt" to stack kMain
   TestDiagnostic sAsked
   TestAssert "the bar warns after the stack was renamed", sAsked contains "Careful: this replaces the whole script of button" \
         and sAsked contains "which has 2700 lines now and would have 3. The assistant was shown only the first part of it"

   -- And saves it for the first time
   set the fileName of stack "xtaTestElse" to tFile
   save stack "xtaTestElse"
   put "Make it beep, I said" into field "Prompt" of stack kWindow
   TestAnswerAsks "no"
   dispatch "xtaSendPrompt" to stack kMain
   TestDiagnostic sAsked
   TestAssert "and after it was saved for the first time", sAsked contains "Careful: this replaces the whole script of button" \
         and sAsked contains "The assistant was shown only the first part of it"
   TestAssert "the script is still whole", the number of lines of the script of button "Long" of stack "xtaTestElse" is 2700
   delete stack "xtaTestElse"
   delete file tFile
end TestAScriptReadInPartIsKnownWhenItsStackIsRenamedOrSaved

-- The Dictionary files the entries of <, >, <=, >= and <> under names
-- with &lt; and &gt; in them, so each of these had "no entry" when it was
-- asked for as it is written in a script.
on TestTheDictionaryFindsTheComparisonOperators
   local tAnswer
   -- (the window's opening loads the core, which has the lookup)
   TestOpenTheWindow "http://127.0.0.1:1"
   TestMakeDictionary
   dictTestAdd "LiveCode Script", "&lt;", "operator", "True if the first value is less than the second.", empty, "1.0"
   dictTestAdd "LiveCode Script", "&gt;=", "operator", "True if the first value is greater than or equal to the second.", empty, "1.0"
   dictTestAdd "LiveCode Script", "&lt;&gt;", "operator", "True if two values are not equal.", empty, "1.0"
   xtaDictionaryForget
   put xtaDictionaryLookup("<") into tAnswer
   TestDiagnostic tAnswer["text"]
   TestAssert "< has its entry", tAnswer["found"] is 1 and tAnswer["error"] is false \
         and "Summary: True if the first value is less than the second." is among the lines of tAnswer["text"]
   TestAssert "and the answer names it as it was asked for", line 1 of tAnswer["text"] begins with ("The Dictionary's entry for" && quote & "<" & quote) \
         and tAnswer["summary"] is ("Looked up" && quote & "<" & quote && "in the Dictionary")
   put xtaDictionaryLookup(">=") into tAnswer
   TestAssert ">= has its entry", tAnswer["found"] is 1 \
         and "Summary: True if the first value is greater than or equal to the second." is among the lines of tAnswer["text"]
   put xtaDictionaryLookup("<>") into tAnswer
   TestAssert "<> has its entry", tAnswer["found"] is 1 and "Summary: True if two values are not equal." is among the lines of tAnswer["text"]
   put xtaDictionaryLookup("&lt;") into tAnswer
   TestAssert "the name the Dictionary files it under still finds it", tAnswer["found"] is 1 \
         and tAnswer["text"] is xtaDictionaryText("&lt;", ideDocsFetchLCSData("&lt;"))
   put xtaDictionaryLookup("<<") into tAnswer
   TestAssert "a sign with no entry has none, as before", tAnswer["found"] is 0 and tAnswer["text"] begins with "The Dictionary has no entry for"
   TestRemoveDictionary
end TestTheDictionaryFindsTheComparisonOperators

-- A term with no word to look for (a quote, a comma) has no entry, and
-- no nearest ones either. Before, the answer named as the nearest entries
-- the first entries of the whole Dictionary, by name.
on TestTheDictionaryNamesNoNearestEntriesForATermOfNoWords
   local tAnswer
   -- (the window's opening loads the core, which has the lookup)
   TestOpenTheWindow "http://127.0.0.1:1"
   TestMakeDictionary
   put xtaDictionaryLookup(quote) into tAnswer
   TestDiagnostic tAnswer["text"]
   TestAssert "no entry", tAnswer["found"] is 0 and tAnswer["text"] begins with "The Dictionary has no entry for"
   TestAssert "and no entries said to be near it", not (tAnswer["text"] contains "The nearest entries:") \
         and not (tAnswer["text"] contains "ArrayToJSON")
   put xtaDictionaryLookup("json") into tAnswer
   TestAssert "a term with a word still gets its nearest entries", tAnswer["found"] is 0 and tAnswer["text"] contains "The nearest entries:" \
         and "JsonImport (handler, JSON Library): Parse JSON text into a LiveCode value." is among the lines of tAnswer["text"]
   TestRemoveDictionary
end TestTheDictionaryNamesNoNearestEntriesForATermOfNoWords

-- A Dictionary that cannot be read (its database is missing or does not
-- open) gives the IDE's library nothing for any name, without an error.
-- A term then had "no entry", and was said to have been looked for in
-- xTalk Script, as if the word were not in the language.
on TestADictionaryThatCannotBeReadSaysSoForATerm
   local tAnswer, tStub
   -- (the window's opening loads the core, which has the lookup)
   TestOpenTheWindow "http://127.0.0.1:1"
   TestMakeDictionary
   put "function ideDocsFetchLCSData" & return & "return `could not open the database`" & return & "end ideDocsFetchLCSData" & return & \
         "function ideDocsFetchLCSEntries" & return & "return `could not open the database`" & return & "end ideDocsFetchLCSEntries" & return & \
         "function ideDocsFetchScriptData" & return & "return `could not open the database`" & return & "end ideDocsFetchScriptData" & return & \
         "function ideDocsFetchLibraryNames" & return & "return empty" & return & "end ideDocsFetchLibraryNames" & return & \
         "function ideDocsFetchLibraryEntries" & return & "return `could not open the database`" & return & "end ideDocsFetchLibraryEntries" into tStub
   replace "`" with quote in tStub
   set the script of stack "xtaTestDocs" to tStub
   xtaDictionaryForget
   put xtaDictionaryLookup("put") into tAnswer
   TestDiagnostic tAnswer["text"]
   TestAssert "a term is not said to have no entry", tAnswer["error"] is true and tAnswer["text"] is "The Dictionary cannot be read here." \
         and tAnswer["found"] is 0
   TestAssert "and the window says so", tAnswer["summary"] is ("Could not look up" && quote & "put" & quote && "(the Dictionary cannot be read)")
   put xtaDictionaryLookup(empty, "put") into tAnswer
   TestAssert "as a search does", tAnswer["error"] is true and tAnswer["text"] begins with "The Dictionary cannot be read here."
   TestRemoveDictionary

   -- A Dictionary that can be read still says that a word has no entry
   TestMakeDictionary
   put xtaDictionaryLookup("frobnicate") into tAnswer
   TestAssert "no entry in a Dictionary that can be read is no error", tAnswer["error"] is false \
         and tAnswer["text"] begins with "The Dictionary has no entry for"
   -- and so does an IDE whose library reads xTalk Script's entries alone
   dictTestSetOlder true
   xtaDictionaryForget
   put xtaDictionaryLookup("frobnicate") into tAnswer
   TestAssert "nor in an IDE that reads xTalk Script alone", tAnswer["error"] is false \
         and tAnswer["text"] begins with "The Dictionary has no entry for"
   TestRemoveDictionary
end TestADictionaryThatCannotBeReadSaysSoForATerm

--------------------------------------------------------------------------------
-- What a conversation sends again with each request: where the request
-- asks Anthropic for its cache (its own address), what was sent stays as
-- it was sent; behind a base URL of the user's own, which keeps nothing
-- in a cache, the conversation is sent as it was up to 0.2.9.

-- Has the plugin decide as it does for the provider's own address, while
-- its requests go on to the test server: what the core is asked about
-- (xtaRequestOptions) reaches it without the base URL, so the request
-- asks for the cache as a request to Anthropic's own address does
private command TestAsAtTheProvidersOwnAddress
   local tStub
   if there is not a stack "xtaTestOwnAddress" then
      put "local sInside" & return & \
            "function xtaRequestOptions pSettings" & return & "local tOptions" & return & \
            "if sInside is true then" & return & "pass xtaRequestOptions" & return & "end if" & return & \
            "put true into sInside" & return & "put empty into pSettings[`baseUrl`]" & return & \
            "dispatch function `xtaRequestOptions` to stack `" & kCore & "` with pSettings" & return & \
            "put the result into tOptions" & return & "put false into sInside" & return & \
            "return tOptions" & return & "end xtaRequestOptions" into tStub
      replace "`" with quote in tStub
      create invisible stack "xtaTestOwnAddress"
      set the script of stack "xtaTestOwnAddress" to tStub
      insert the script of stack "xtaTestOwnAddress" into front
   end if
end TestAsAtTheProvidersOwnAddress

private command TestAsAtABaseUrlAgain
   if there is a stack "xtaTestOwnAddress" then
      remove the script of stack "xtaTestOwnAddress" from front
      delete stack "xtaTestOwnAddress"
   end if
end TestAsAtABaseUrlAgain

-- The messages of request pRequest, exactly as they were sent
private function TestMessagesOf pRequest
   local tBody
   put TestBodyOf(sRequests[pRequest]) into tBody
   return xtaJsonRaw(tBody, xtaJsonMember(xtaJsonParse(tBody), "messages"))
end TestMessagesOf

-- A conversation of five requests: a question with the open script, to
-- which the model looks at the card three times before it answers, and,
-- after the user has edited the script, a second question. Messages 3, 5
-- and 7 of the later requests are the results with the pictures, 8 is the
-- first answer in words and 9 the second question. (pFirstAnswer, when
-- given, is the answer that first asks for a picture, and pInWords the
-- one in words.)
private command TestThreePicturesAndAnEditedScript pFirstAnswer, pInWords
   local tPort, tCalls
   put "look_at_card" into tCalls[1]["name"]
   put "{}" into tCalls[1]["input"]
   if pFirstAnswer is empty then
      put TestToolAnswer(tCalls) into pFirstAnswer
   end if
   if pInWords is empty then
      put TestAnswer("The button fits.") into pInWords
   end if
   put TestStartServer("200 OK", pFirstAnswer) into tPort
   TestQueueAnswer "200 OK", TestToolAnswer(tCalls)
   TestQueueAnswer "200 OK", TestToolAnswer(tCalls)
   TestQueueAnswer "200 OK", pInWords
   TestQueueAnswer "200 OK", TestAnswer("It still fits.")
   TestOpenTheWindow "http://127.0.0.1:" & tPort
   create stack "xtaTestWork"
   set the width of stack "xtaTestWork" to 320
   set the height of stack "xtaTestWork" to 240
   go stack "xtaTestWork"
   set the defaultStack to "xtaTestWork"
   create button "Hello"
   TestOpenInScriptEditor the long id of stack "xtaTestWork", "on mouseUp" & return & "   beep" & return & "end mouseUp"
   put "How does my card look?" into field "Prompt" of stack kWindow
   TestAnswerAsks "yes"
   dispatch "xtaSendPrompt" to stack kMain with empty, empty, true
   TestOpenInScriptEditor the long id of stack "xtaTestWork", "on mouseUp" & return & "   beep 2" & return & "end mouseUp"
   put "And now?" into field "Prompt" of stack kWindow
   dispatch "xtaSendPrompt" to stack kMain with empty, empty, true
   TestCloseScriptEditor
   delete stack "xtaTestWork"
end TestThreePicturesAndAnEditedScript

-- Behind a base URL (a gateway, a company's proxy, a server of the user's
-- own that speaks Anthropic's API) every picture and every copy of the
-- open script is paid for again with each request. So the newest two
-- pictures go, the script goes with the latest question only, and an
-- answer of plain text goes back as a text, which is all some servers
-- take: all as 0.2.9 sent them.
on TestBehindABaseUrlAConversationIsSentAsBefore
   local tBody, tDoc, tMessages, tScript
   set the caseSensitive to true
   TestThreePicturesAndAnEditedScript
   TestAssert "asked five times", sServed is 5
   put TestBodyOf(sRequests[4]) into tBody
   put xtaJsonParse(tBody) into tDoc
   TestAssert "of three pictures, the newest two go with a request", TestCount(TestMessagesOf(4), TestQ("media_type") & ":" & TestQ("image/png")) is 2 \
         and xtaJsonText(xtaJsonGet(tDoc, "messages/5/content/1/content/2/type")) is "image" \
         and xtaJsonText(xtaJsonGet(tDoc, "messages/7/content/1/content/2/type")) is "image"
   TestAssert "and the result of the first says why its picture is not there", xtaJsonText(xtaJsonGet(tDoc, "messages/3/content/1/content")) \
         ends with (return & "(The picture is no longer sent: you saw it then. Look again for how it is now.)")
   put TestBodyOf(sRequests[5]) into tBody
   put xtaJsonParse(tBody) into tDoc
   put TestMessagesOf(5) into tMessages
   TestDiagnostic the number of chars of tMessages && "chars of messages"
   TestAssert "the second question is the ninth message", xtaJsonCount(xtaJsonMember(tDoc, "messages")) is 9
   TestAssert "the same two pictures go with it", TestCount(tMessages, TestQ("media_type") & ":" & TestQ("image/png")) is 2
   put "on mouseUp" & return & "   beep 2" & return & "end mouseUp" into tScript
   TestAssert "the open script goes with the latest question, as it is now", xtaJsonText(xtaJsonGet(tDoc, "messages/9/content")) is \
         ("And now?" & return & return & "The script I am editing, of stack" && quote & "xtaTestWork" & quote & ":" & return & \
         "```livecodescript" & return & tScript & return & "```")
   TestAssert "and with no other question", xtaJsonText(xtaJsonGet(tDoc, "messages/1/content")) is "How does my card look?" \
         and TestCount(tMessages, "```livecodescript") is 1
   TestAssert "an answer of plain text goes back as a text", xtaJsonType(xtaJsonGet(tDoc, "messages/8/content")) is "string" \
         and xtaJsonText(xtaJsonGet(tDoc, "messages/8/content")) is "The button fits."
   TestAssert "the cache is not asked for", xtaJsonType(xtaJsonMember(tDoc, "cache_control")) is "missing"
end TestBehindABaseUrlAConversationIsSentAsBefore

-- At the provider's own address the same conversation is sent as it has
-- been since 0.2.9: every message goes again as it went, so that
-- Anthropic's cache holds it and Claude's thinking stays valid
on TestAtTheProvidersOwnAddressWhatWasSentStaysAsItWas
   local tBody, tDoc, tMessages, tIndex, tSame
   set the caseSensitive to true
   TestAsAtTheProvidersOwnAddress
   TestThreePicturesAndAnEditedScript
   TestAsAtABaseUrlAgain
   TestAssert "asked five times", sServed is 5
   put TestBodyOf(sRequests[5]) into tBody
   put xtaJsonParse(tBody) into tDoc
   put TestMessagesOf(5) into tMessages
   TestDiagnostic the number of chars of tMessages && "chars of messages"
   TestAssert "the request asks for the cache", xtaJsonText(xtaJsonGet(tDoc, "cache_control/type")) is "ephemeral"
   TestAssert "the three pictures stay with their results", TestCount(tMessages, TestQ("media_type") & ":" & TestQ("image/png")) is 3 \
         and not (tMessages contains "The picture is no longer sent")
   put true into tSame
   repeat with tIndex = 1 to 7
      if TestMessageOf(5, tIndex) is not TestMessageOf(4, tIndex) then
         put false into tSame
      end if
   end repeat
   TestAssert "every message sent before goes again as it went", tSame and TestMessageOf(5, 1) is TestMessageOf(1, 1)
   TestAssert "the script stays with the first question, and the edited one goes with the second", \
         TestCount(tMessages, "```livecodescript") is 2 and TestMessageOf(5, 1) contains "   beep\nend mouseUp" \
         and TestMessageOf(5, 9) contains "   beep 2\nend mouseUp"
   TestAssert "an answer goes back as it came, in its blocks", \
         xtaJsonRaw(tBody, xtaJsonGet(tDoc, "messages/8/content")) is ("[" & TestTextBlock("The button fits.") & "]")
end TestAtTheProvidersOwnAddressWhatWasSentStaysAsItWas

-- A gateway to Claude's models that think sends their thinking with an
-- answer, asked for or not. The conversation is sent there as before all
-- the same: no thinking goes back, and every answer goes as its text and
-- its calls. (Claude's models refuse thinking that comes back after
-- something before it changed, not a conversation that has none.)
on TestBehindABaseUrlNoThinkingGoesBack
   local tFirst, tBody, tDoc, tMessages, tHidden
   set the caseSensitive to true
   -- (thinking the provider gives only in a form nobody can read, too)
   put "{" & TestQ("type") & ":" & TestQ("redacted_thinking") & "," & TestQ("data") & ":" & TestQ("aGlkZGVu") & "}" into tHidden
   put "[" & TestThinkingBlock() & "," & tHidden & "," & TestTextBlock("Let me look.") & "," & TestCallBlock("look_at_card", "{}", 1) & "]" into tFirst
   TestThreePicturesAndAnEditedScript TestContentAnswer(tFirst, "tool_use"), \
         TestContentAnswer("[" & TestThinkingBlock() & "," & TestTextBlock("The button fits.") & "]", "end_turn")
   TestAssert "asked five times", sServed is 5
   put TestBodyOf(sRequests[2]) into tBody
   TestDiagnostic xtaJsonRaw(tBody, xtaJsonGet(xtaJsonParse(tBody), "messages/2/content"))
   TestAssert "an answer with a call goes back as its text and its call", \
         xtaJsonRaw(tBody, xtaJsonGet(xtaJsonParse(tBody), "messages/2/content")) is \
         ("[" & TestTextBlock("Let me look.") & "," & TestCallBlock("look_at_card", "{}", 1) & "]")
   put TestBodyOf(sRequests[5]) into tBody
   put xtaJsonParse(tBody) into tDoc
   put TestMessagesOf(5) into tMessages
   TestAssert "and one of plain text as a text", xtaJsonRaw(tBody, xtaJsonGet(tDoc, "messages/8/content")) is TestQ("The button fits.")
   TestAssert "no thinking goes back", not (tMessages contains "thinking") and not (tMessages contains "signature")
   TestAssert "the newest two pictures go, and the script with the latest question", \
         TestCount(tMessages, TestQ("media_type") & ":" & TestQ("image/png")) is 2 \
         and TestCount(tMessages, "```livecodescript") is 1 and TestMessageOf(5, 9) contains "   beep 2\nend mouseUp"
   TestAssert "and nothing new is asked for", xtaJsonType(xtaJsonMember(tDoc, "cache_control")) is "missing" \
         and xtaJsonType(xtaJsonMember(tDoc, "thinking")) is "missing"
end TestBehindABaseUrlNoThinkingGoesBack

-- The answer to request pNumber, as a model that thinks gives it: its
-- thinking has the signature sig-pNumber
private function TestSignedAnswer pText, pNumber
   local tContent
   put "[" & TestThinkingBlock() & "," & TestTextBlock(pText) & "]" into tContent
   replace TestQ("c2ln") with TestQ("sig-" & pNumber) in tContent
   return TestContentAnswer(tContent, "end_turn")
end TestSignedAnswer

-- What Anthropic asks of thinking that comes back, for request pRequest:
-- that the answer it came with was made with the same system text, the
-- same tools and the same messages before it. Gives the numbers of the
-- answers whose thinking the request has, by items, and "refused" with
-- one that Anthropic would refuse.
private function TestThinkingSent pRequest
   local tBody, tDoc, tMade, tMadeBody, tMadeDoc, tIndex, tAt, tSent, tMember
   set the caseSensitive to true
   put TestBodyOf(sRequests[pRequest]) into tBody
   put xtaJsonParse(tBody) into tDoc
   repeat with tMade = 1 to pRequest - 1
      put 0 into tAt
      repeat with tIndex = 1 to xtaJsonCount(xtaJsonMember(tDoc, "messages"))
         if TestMessageOf(pRequest, tIndex) contains TestQ("sig-" & tMade) then
            put tIndex into tAt
         end if
      end repeat
      if tAt is 0 then
         next repeat
      end if
      if tSent is not empty then
         put comma after tSent
      end if
      put tMade after tSent
      put TestBodyOf(sRequests[tMade]) into tMadeBody
      put xtaJsonParse(tMadeBody) into tMadeDoc
      repeat for each item tMember in "system,tools"
         if xtaJsonRaw(tMadeBody, xtaJsonMember(tMadeDoc, tMember)) is not xtaJsonRaw(tBody, xtaJsonMember(tDoc, tMember)) then
            put " refused" after tSent
         end if
      end repeat
      if xtaJsonCount(xtaJsonMember(tMadeDoc, "messages")) is not tAt - 1 then
         put " refused" after tSent
      end if
      repeat with tIndex = 1 to tAt - 1
         if TestMessageOf(tMade, tIndex) is not TestMessageOf(pRequest, tIndex) then
            put " refused" after tSent
         end if
      end repeat
   end repeat
   return tSent
end TestThinkingSent

-- Asks the next question of a conversation, with pScript open in the
-- Script Editor
private command TestAskWithTheScript pQuestion, pScript
   TestOpenInScriptEditor the long id of stack "xtaTestWork", pScript
   put pQuestion into field "Prompt" of stack kWindow
   dispatch "xtaSendPrompt" to stack kMain with empty, empty, true
end TestAskWithTheScript

-- The user can set a base URL, or take it out, in the middle of a
-- conversation. Each request then goes in the way of the address it is
-- sent to; and what a model thought goes back only where nothing before
-- it has changed since, so not in a request of the other way, nor in the
-- first after it.
on TestTheAddressChangesInAConversation
   local tPort, tFirst, tSecond, tBody, tDoc, tIndex, tSame
   set the caseSensitive to true
   put "on mouseUp" & return & "   beep" & return & "end mouseUp" into tFirst
   put "on mouseUp" & return & "   beep 2" & return & "end mouseUp" into tSecond
   put TestStartServer("200 OK", TestSignedAnswer("It beeps.", 1)) into tPort
   repeat with tIndex = 2 to 5
      TestQueueAnswer "200 OK", TestSignedAnswer("Answer" && tIndex & ".", tIndex)
   end repeat
   create stack "xtaTestWork"
   TestAsAtTheProvidersOwnAddress
   TestOpenTheWindow "http://127.0.0.1:" & tPort

   -- At the provider's own address, then at a base URL
   TestAskWithTheScript "What does it do?", tFirst
   TestAsAtABaseUrlAgain
   TestAskWithTheScript "And now?", tSecond
   put TestBodyOf(sRequests[2]) into tBody
   put xtaJsonParse(tBody) into tDoc
   TestDiagnostic TestMessagesOf(2)
   TestAssert "at the base URL the answer of before goes as a text", xtaJsonRaw(tBody, xtaJsonGet(tDoc, "messages/2/content")) is TestQ("It beeps.")
   TestAssert "without its thinking", TestThinkingSent(2) is empty
   TestAssert "the script goes with the latest question only", TestCount(TestMessagesOf(2), "```livecodescript") is 1 \
         and TestMessageOf(2, 1) is ("{" & TestQ("role") & ":" & TestQ("user") & "," & TestQ("content") & ":" & TestQ("What does it do?") & "}")
   TestAssert "and no cache is asked for", xtaJsonType(xtaJsonMember(tDoc, "cache_control")) is "missing"

   -- And back at the provider's own address, for two questions
   TestAsAtTheProvidersOwnAddress
   TestAskWithTheScript "And then?", tSecond
   put TestBodyOf(sRequests[3]) into tBody
   put xtaJsonParse(tBody) into tDoc
   TestDiagnostic TestMessagesOf(3)
   TestAssert "at the provider's own address again, the cache is asked for", xtaJsonText(xtaJsonGet(tDoc, "cache_control/type")) is "ephemeral"
   TestAssert "each question has the script it went with", TestMessageOf(3, 1) is TestMessageOf(1, 1) \
         and TestMessageOf(3, 3) contains "   beep 2\nend mouseUp" and TestMessageOf(3, 5) contains "is as I last sent it" \
         and TestCount(TestMessagesOf(3), "```livecodescript") is 2
   TestAssert "neither answer goes with its thinking: the second was made with other things before it", TestThinkingSent(3) is empty
   TestAssert "but as a text", xtaJsonRaw(tBody, xtaJsonGet(tDoc, "messages/2/content")) is TestQ("It beeps.") \
         and xtaJsonRaw(tBody, xtaJsonGet(tDoc, "messages/4/content")) is TestQ("Answer 2.")
   TestAskWithTheScript "And last?", tSecond
   put TestBodyOf(sRequests[4]) into tBody
   TestDiagnostic TestThinkingSent(4)
   TestAssert "the third answer, made there, goes back with its thinking", TestThinkingSent(4) is "3"
   put true into tSame
   repeat with tIndex = 1 to 5
      if TestMessageOf(4, tIndex) is not TestMessageOf(3, tIndex) then
         put false into tSame
      end if
   end repeat
   TestAssert "and what was sent before it goes again as it went", tSame

   -- The other way round: a conversation begun at a base URL
   put TestStartServer("200 OK", TestSignedAnswer("It beeps.", 1)) into tPort
   repeat with tIndex = 2 to 5
      TestQueueAnswer "200 OK", TestSignedAnswer("Answer" && tIndex & ".", tIndex)
   end repeat
   revIDESetPreference "cXTalkAssistant,baseUrl,anthropic", "http://127.0.0.1:" & tPort
   dispatch "xtaNewConversation" to stack kMain
   TestAsAtABaseUrlAgain
   TestAskWithTheScript "What does it do?", tFirst
   TestAsAtTheProvidersOwnAddress
   TestAskWithTheScript "And now?", tSecond
   put TestBodyOf(sRequests[2]) into tBody
   TestAssert "begun at a base URL, its answer goes to the provider as a text", \
         xtaJsonRaw(tBody, xtaJsonGet(xtaJsonParse(tBody), "messages/2/content")) is TestQ("It beeps.") and TestThinkingSent(2) is empty
   TestAssert "each question with its script", TestCount(TestMessagesOf(2), "```livecodescript") is 2
   TestAskWithTheScript "And then?", tSecond
   TestDiagnostic TestThinkingSent(3)
   TestAssert "the answer made at the provider's own address goes back with its thinking", TestThinkingSent(3) is "2"
   TestAsAtABaseUrlAgain
   TestAskWithTheScript "And last?", tFirst
   put TestMessagesOf(4) into tBody
   TestAssert "and back at the base URL none does", TestThinkingSent(4) is empty and not (tBody contains "thinking") \
         and TestCount(tBody, TestQ("content") & ":[") is 0
   TestAssert "nor any script but the latest", TestCount(tBody, "```livecodescript") is 1 and TestMessageOf(4, 7) contains "   beep\nend mouseUp"
   TestCloseScriptEditor
   delete stack "xtaTestWork"
end TestTheAddressChangesInAConversation

--------------------------------------------------------------------------------
-- Calls in an answer that simply ended. A server of the user's own that
-- speaks Anthropic's API may say "end_turn" of every answer, also of one
-- that asks for a tool: its calls are carried out, as they always were.
-- An answer that ended for a reason that is no plain end keeps its calls
-- undone, and the window says so.

on TestAnAnswerThatEndedHasItsCallsCarriedOut
   local tPort, tNote, tConversation, tDoc
   set the caseSensitive to true
   put TestStoppedCall("Let me look.", "end_turn") into tPort
   TestOpenTheWindow "http://127.0.0.1:" & tPort
   put "What does put do?" into field "Prompt" of stack kWindow
   dispatch "xtaSendPrompt" to stack kMain
   put field "Conversation" of stack kWindow into tConversation
   TestDiagnostic tConversation
   TestAssert "the call is carried out, and the model is asked to go on", sServed is 2 and tConversation contains "Looked up" \
         and "It places a value." is among the lines of tConversation
   put xtaJsonParse(TestBodyOf(sRequests[2])) into tDoc
   TestAssert "with the result of the call", xtaJsonText(xtaJsonGet(tDoc, "messages/2/content/2/type")) is "tool_use" \
         and xtaJsonText(xtaJsonGet(tDoc, "messages/3/content/1/tool_use_id")) is "toolu_1" \
         and xtaJsonText(xtaJsonGet(tDoc, "messages/3/content/1/content")) contains "put <value> into <container>"
   TestAssert "nothing says it was not done", not (tConversation contains "nothing it asked for was done") \
         and not (tConversation contains "Go on")

   put TestStoppedCall("Here.", "stop_sequence") into tPort
   revIDESetPreference "cXTalkAssistant,baseUrl,anthropic", "http://127.0.0.1:" & tPort
   dispatch "xtaNewConversation" to stack kMain
   put "What does put do?" into field "Prompt" of stack kWindow
   dispatch "xtaSendPrompt" to stack kMain
   put field "Conversation" of stack kWindow into tConversation
   TestDiagnostic tConversation
   TestAssert "an answer that ended for another reason is not carried out", sServed is 1 and not (tConversation contains "Looked up")
   put "The model asked for lookup_dictionary, but the provider ended the answer there (stop_sequence) and did not wait for it," && \
         "so nothing it asked for was done. Ask the assistant to go on." into tNote
   TestAssert "and the window says so", tNote is among the lines of tConversation
end TestAnAnswerThatEndedHasItsCallsCarriedOut

--------------------------------------------------------------------------------
-- The dialogs of the "answer" command. The test engine has none of the
-- IDE's, so the engine shows nothing; a stack of the dialog's name is
-- opened as the IDE's would be, and keeps what it was given to say.

-- From now on, every "answer" is answered with pReply (a button's name)
private command TestCatchDialogs pReply
   local tStub
   -- (a browser's page and a phone show dialogs of their own, which no
   -- stack stands in for, and wait for an answer)
   TestSkipIfNot "desktop"
   put "local sShown" & return & \
         "on openStack" & return & "put the dialogData & numToChar(1) after sShown" & return & \
         "set the dialogData to the cReply of me" & return & "close stack `Answer Dialog`" & return & "end openStack" & return & \
         "function xtaTestShown" & return & "return sShown" & return & "end xtaTestShown" into tStub
   replace "`" with quote in tStub
   TestCatchNoMoreDialogs
   create invisible stack "Answer Dialog"
   set the cReply of stack "Answer Dialog" to pReply
   set the script of stack "Answer Dialog" to tStub
end TestCatchDialogs

private command TestCatchNoMoreDialogs
   if there is a stack "Answer Dialog" then
      delete stack "Answer Dialog"
   end if
end TestCatchNoMoreDialogs

-- What the dialogs said since TestCatchDialogs: each its kind, its title,
-- its text and its buttons, a NUL between them, and numToChar(1) after it
private function TestDialogs
   dispatch function "xtaTestShown" to stack "Answer Dialog"
   return the result
end TestDialogs

-- With no model chosen, Send asks the provider for its models first. Stop
-- ends that request, and the user is shown no error for it: up to 0.2.9
-- the list was waited for, and Stop said nothing either.
on TestStopWhileTheModelsAreFetchedEndsQuietly
   local tPort, tShown
   put TestStartServer("200 OK", TestModelList()) into tPort
   TestQueueAnswer "500 Internal Server Error", "{" & TestQ("error") & ":{" & TestQ("message") & ":" & TestQ("The list is lost.") & "}}"
   TestQueueAnswer "200 OK", TestModelList()
   TestQueueAnswer "200 OK", TestAnswer("Hello.")
   put 1500 into sDelay
   TestOpenTheWindow "http://127.0.0.1:" & tPort
   revIDESetPreference "cXTalkAssistant,model,anthropic", empty
   set the label of button "Model" of stack kWindow to empty
   TestCatchDialogs "OK"
   put "Hi there" into field "Prompt" of stack kWindow
   TestPressStopIn 300
   dispatch "xtaSendPrompt" to stack kMain
   put TestDialogs() into tShown
   TestDiagnostic sDuring[1]["stopped"]["status"] && "/" && field "Status" of stack kWindow && "/" && tShown
   TestAssert "the models were asked for, and Stop was pressed meanwhile", sServed is 1 and sRequests[1] begins with "GET /v1/models" \
         and sDuring[1]["before stop"]["send"] is "Stop"
   TestAssert "no dialog comes up", tShown is empty
   TestAssert "the window is ready again, and says so", the label of button "Send" of stack kWindow is "Send" \
         and the enabled of button "Send" of stack kWindow and not (field "Status" of stack kWindow contains "Stopping")
   TestAssert "the question is still in the prompt, and not in the conversation", field "Prompt" of stack kWindow is "Hi there" \
         and not (field "Conversation" of stack kWindow contains "Hi there")

   -- (the dialog is there for a list that failed, and is seen here)
   put 0 into sDelay
   dispatch "xtaSendPrompt" to stack kMain
   put TestDialogs() into tShown
   TestAssert "a list that failed is still told of", sServed is 2 and tShown contains "The list is lost."
   TestAssert "and the question waits", field "Prompt" of stack kWindow is "Hi there"
   dispatch "xtaSendPrompt" to stack kMain
   TestAssert "Send asks for the models again, and then the question", sServed is 4 and sRequests[3] begins with "GET /v1/models" \
         and field "Conversation" of stack kWindow contains "Hello."
end TestStopWhileTheModelsAreFetchedEndsQuietly

-- Before it is turned on, the user is told all that is sent. The text said
-- that what was typed and the open script are, "and nothing else is":
-- every request also has the notes of its Memory and a line that names the
-- IDE, its version and the kind of system, and the model is given what its
-- tools read.
on TestTheUserIsToldWhatIsSentBeforeTurningItOn
   local tShown, tPart, tMissing, tPort
   TestCatchDialogs "Cancel"
   dispatch "xtalkAssistantMenuPick" to stack kMain
   put TestDialogs() into tShown
   TestDiagnostic tShown
   repeat for each line tPart in ("what you typed is sent to that provider" & return & \
         "with the script open in the Script Editor while" && quote & "Include the open script" & quote && "is ticked (it is to begin with)" & return & \
         "the notes in its Memory, the name and version of this IDE and the kind of system it runs on." & return & \
         "The model can ask for the last error the IDE showed you, and is sent it." & return & \
         "It can ask to read your stacks, to change them and to run code: that happens only if you allow it, and what comes of it is sent too." & return & \
         "Using it may cost money on your account with the provider.")
      if not (tShown contains tPart) then
         put tPart & return after tMissing
      end if
   end repeat
   TestDiagnostic "missing:" && tMissing
   TestAssert "the question names all that is sent", tMissing is empty
   TestAssert "and does not say that nothing else is", not (tShown contains "nothing else")
   TestAssert "Cancel leaves it off", there is not a stack kWindow and revIDEGetPreference("cXTalkAssistant,enabled") is not true

   -- What the text names is what a question brings along
   put TestStartServer("200 OK", TestAnswer("Hello.")) into tPort
   put "# memory" & return & "[you]" & return & "- Prefers short answers." & return into url ("file:" & sPrefsFolder & "/xTalk Assistant Memory.txt")
   TestOpenTheWindow "http://127.0.0.1:" & tPort
   put "Hi there" into field "Prompt" of stack kWindow
   dispatch "xtaSendPrompt" to stack kMain
   TestAssert "a request has the notes, and the line about the IDE", sRequests[1] contains "Prefers short answers." and sRequests[1] contains xtaHostLine()
end TestTheUserIsToldWhatIsSentBeforeTurningItOn

-- With no key pasted, the key in the environment is used, whatever the
-- address: chosen from Services, or typed, that can be another company's.
-- The dialog says so as soon as the address is there, and names both. (It
-- said "Paste your Groq API key here", and OpenAI's key went to Groq.)
on TestTheSettingsSayWhereAnEnvironmentKeyGoes
   local tLine, tHost, tNote, tUsed, tWrong, tCutOff
   put "sk-openai-env-7777" into $OPENAI_API_KEY
   put "sk-ant-env-8888" into $ANTHROPIC_API_KEY
   revIDESetPreference "cXTalkAssistant,enabled", true
   revIDESetPreference "cXTalkAssistant,provider", "openai"
   revIDESetPreference "cXTalkAssistant,baseUrl,openai", empty
   revIDESetPreference "cXTalkAssistant,baseUrl,anthropic", empty
   revIDESetPreference "cXTalkAssistant,model,openai", "gpt-6.1-sol"
   dispatch "xtaSettingsPrepare" to stack kMain with empty
   put "The key in the environment variable OPENAI_API_KEY is used." into tUsed
   TestAssert "at OpenAI's own address the note is as it was", field "Key Note" of stack kSettings begins with tUsed

   repeat for each line tLine in xtaOnlineServices()
      set the itemDelimiter to tab
      dispatch "menuPick" to button "Services" of stack kSettings with item 1 of tLine
      put item 2 of tLine into tHost
      set the itemDelimiter to slash
      put item 3 of tHost into tHost
      put field "Key Note" of stack kSettings into tNote
      if tNote is not ("The key in the environment variable OPENAI_API_KEY will be sent to" && tHost & ". Paste that service's own key here to use it instead.") then
         put tHost & ":" && tNote & return after tWrong
      end if
      if the formattedHeight of field "Key Note" of stack kSettings > the height of field "Key Note" of stack kSettings then
         put tHost & ":" && the formattedHeight of field "Key Note" of stack kSettings && "of" && the height of field "Key Note" of stack kSettings & return after tCutOff
      end if
   end repeat
   TestDiagnostic tWrong & "/" && tCutOff
   TestAssert "with every service, the note names the variable and the host", tNote is not empty and tWrong is empty
   TestAssert "and is not cut off", tCutOff is empty
   TestAssert "the key itself is not shown", not (tNote contains "7777")
   TestAssert "the dialog still says where to make a key", field "Result" of stack kSettings contains "paste your API key (make one at"

   -- A local server, chosen, and addresses typed
   dispatch "menuPick" to button "Local" of stack kSettings with "LM Studio (localhost:1234)"
   TestAssert "a server on this computer: as it was", field "Key Note" of stack kSettings begins with tUsed
   put empty into tWrong
   repeat for each line tLine in ("https://gateway.example.com:8443/v1" & tab & "gateway.example.com:8443" & return & \
         "https://me:secret@gateway.example.com/v1" & tab & "gateway.example.com" & return & \
         "http://203.0.113.9:8000/v1" & tab & "203.0.113.9:8000" & return & \
         "https://api.openai.com.example.com/v1" & tab & "api.openai.com.example.com" & return & \
         "https://not-openai.com/v1" & tab & "not-openai.com" & return & \
         "https://api.openai.com/v1" & return & "https://eu.api.openai.com/v1" & return & \
         "http://localhost:8000/v1" & return & "http://127.0.0.1:8000/v1" & return & "http://192.168.1.20:8000/v1" & return & \
         "http://10.0.0.4/v1" & return & "http://172.20.1.1:1234/v1" & return & "http://[::1]:1234/v1" & return & \
         "http://workshop:1234/v1" & return & "http://workshop.local:1234/v1" & return & " ")
      set the itemDelimiter to tab
      put item 1 of tLine into field "Base URL" of stack kSettings
      send "textChanged" to field "Base URL" of stack kSettings
      put field "Key Note" of stack kSettings into tNote
      if item 2 of tLine is empty then
         get tNote begins with tUsed
      else
         get tNote begins with ("The key in the environment variable OPENAI_API_KEY will be sent to" && item 2 of tLine & ". Paste")
      end if
      if not it then
         put item 1 of tLine & ":" && tNote & return after tWrong
      end if
   end repeat
   TestDiagnostic tWrong
   TestAssert "an address typed is told of when it is another's, and only then", tWrong is empty

   -- Saved without a key: said again when the dialog is opened again
   dispatch "menuPick" to button "Services" of stack kSettings with "Groq"
   send "mouseUp 1" to button "Save" of stack kSettings
   dispatch function "xtaSettingsDone" to stack kMain
   TestAssert "Save takes it, as it did", the result is true
   dispatch "xtaSettingsPrepare" to stack kMain with empty
   TestAssert "the note is there when the dialog opens", field "Key Note" of stack kSettings contains "OPENAI_API_KEY will be sent to api.groq.com."

   -- The other provider, at an address of the user's
   dispatch "menuPick" to button "Provider" of stack kSettings with "Anthropic"
   TestAssert "Anthropic's own address", field "Key Note" of stack kSettings begins with "The key in the environment variable ANTHROPIC_API_KEY is used."
   put "https://gateway.example.com" into field "Base URL" of stack kSettings
   send "textChanged" to field "Base URL" of stack kSettings
   TestAssert "and another", field "Key Note" of stack kSettings contains "ANTHROPIC_API_KEY will be sent to gateway.example.com."
   dispatch "menuPick" to button "Provider" of stack kSettings with "OpenAI (or compatible)"
   TestAssert "each has its own note", field "Key Note" of stack kSettings contains "OPENAI_API_KEY will be sent to api.groq.com."

   -- A key typed and taken out again
   put "gsk-typed-1234" into field "Key" of stack kSettings
   send "textChanged" to field "Key" of stack kSettings
   put "https://gateway.example.com/v1" into field "Base URL" of stack kSettings
   send "textChanged" to field "Base URL" of stack kSettings
   TestAssert "with a key in the dialog, the environment's goes nowhere", not (field "Key Note" of stack kSettings contains "will be sent to")
   put empty into field "Key" of stack kSettings
   send "textChanged" to field "Key" of stack kSettings
   TestAssert "without it again, it does", field "Key Note" of stack kSettings contains "OPENAI_API_KEY will be sent to gateway.example.com."

   -- A key pasted for the service is the one used
   put "gsk-typed-1234" into field "Key" of stack kSettings
   send "mouseUp 1" to button "Save" of stack kSettings
   dispatch function "xtaSettingsDone" to stack kMain
   dispatch "xtaSettingsPrepare" to stack kMain with empty
   TestAssert "with a key pasted the note is about that one", field "Key Note" of stack kSettings begins with ("A key is set, ending in" && quote & "1234" & quote)
   put "https://gateway.example.com/v1" into field "Base URL" of stack kSettings
   send "textChanged" to field "Base URL" of stack kSettings
   TestAssert "at any address", field "Key Note" of stack kSettings begins with ("A key is set, ending in" && quote & "1234" & quote)
   -- Another service: the pasted key is given up, so the environment's goes
   dispatch "menuPick" to button "Services" of stack kSettings with "Mistral"
   TestAssert "chosen after that, another service gets the environment's again", field "Key Note" of stack kSettings contains "OPENAI_API_KEY will be sent to api.mistral.ai."
   dispatch "menuPick" to button "Local" of stack kSettings with "LM Studio (localhost:1234)"
   TestAssert "and so does a server on this computer", field "Key Note" of stack kSettings begins with tUsed

   -- Without one in the environment the dialog says what it said
   put empty into $OPENAI_API_KEY
   dispatch "menuPick" to button "Services" of stack kSettings with "Groq"
   TestAssert "none in the environment: as it was", field "Key Note" of stack kSettings begins with "Paste your Groq API key here."
   put "https://gateway.example.com/v1" into field "Base URL" of stack kSettings
   send "textChanged" to field "Base URL" of stack kSettings
   TestAssert "also after an address is typed", field "Key Note" of stack kSettings begins with "Paste your Groq API key here."
   send "mouseUp 1" to button "Cancel" of stack kSettings
   dispatch function "xtaSettingsDone" to stack kMain
end TestTheSettingsSayWhereAnEnvironmentKeyGoes

-- What the user and the model are told when the bar got no answer: that
-- the window was closed, when that is why (both were told that the user
-- pressed Stop), and that Stop was pressed when it was, also when the
-- window was closed after it
on TestAClosedWindowIsNotCalledStop
   local tPort, tCalls, tConversation, tCase, tSafety, tWhy, tSay
   put "make_changes" into tCalls[1]["name"]
   put "{" & TestQ("changes") & ":[{" & TestQ("action") & ":" & TestQ("create") & "," & TestQ("kind") & ":" & TestQ("stack") & "," & \
         TestQ("name") & ":" & TestQ("xtaTestNewOne") & "}]}" into tCalls[1]["input"]
   repeat for each item tCase in "closed,stopped,stopped and then closed"
      put TestStartServer("200 OK", TestToolAnswer(tCalls)) into tPort
      TestQueueAnswer "200 OK", TestAnswer("Then I leave it.")
      TestOpenTheWindow "http://127.0.0.1:" & tPort
      dispatch "xtaNewConversation" to stack kMain
      put "Make me a stack" into field "Prompt" of stack kWindow
      if tCase begins with "stopped" then
         send ("xtaTestStopOnceAsked" && (tCase contains "closed")) to me in 20 milliseconds
         put "you pressed Stop" into tWhy
         put "the user pressed Stop" into tSay
      else
         send "xtaTestCloseQuietlyAndSayYes" to me in 20 milliseconds
         put "the assistant's window was closed" into tWhy
         put tWhy into tSay
      end if
      send "xtaTestPressStop" to me in 5000 milliseconds
      put the result into tSafety
      dispatch "xtaSendPrompt" to stack kMain
      cancel tSafety
      TestTheEngineIsIdle
      dispatch "xtalkAssistantMenuPick" to stack kMain
      put field "Conversation" of stack kWindow into tConversation
      TestDiagnostic tConversation
      TestAssert tCase & ": the user is told which", ("Did not apply the changes:" && tWhy) is among the lines of tConversation
      put "Go on" into field "Prompt" of stack kWindow
      dispatch "xtaSendPrompt" to stack kMain
      TestAssert tCase & ": and the model", sServed is 2 and TestBodyOf(sRequests[2]) contains ("Nothing was changed:" && tSay & ".")
      TestAssert tCase & ": nothing was made", there is not a stack "xtaTestNewOne"
   end repeat
end TestAClosedWindowIsNotCalledStop

-- Stop, as soon as the bar asks; then, with pClose, the window is closed
on xtaTestStopOnceAsked pClose
   if there is not a stack kWindow then
      exit xtaTestStopOnceAsked
   end if
   if not the visible of graphic "AskPanel" of stack kWindow then
      send ("xtaTestStopOnceAsked" && pClose) to me in 20 milliseconds
      exit xtaTestStopOnceAsked
   end if
   dispatch "xtaSendOrStop" to stack kMain
   if pClose is true then
      lock messages
      close stack kWindow
      unlock messages
   end if
end xtaTestStopOnceAsked

-- An answer with no words that asks for nothing: the window says so (it
-- said only how long the answer took), and the next question goes as
-- before, without it
on TestAnAnswerWithNoWordsIsToldOf
   local tPort, tLine, tCalls, tConversation, tDoc, tCase
   put "The model answered with no words." into tLine
   put TestStartServer("200 OK", TestContentAnswer("[]", "end_turn")) into tPort
   TestQueueAnswer "200 OK", TestAnswer("Here I am.")
   TestQueueAnswer "200 OK", TestContentAnswer("[" & TestTextBlock("  " & return & " ") & "]", "end_turn")
   put "lookup_dictionary" into tCalls[1]["name"]
   put "{" & TestQ("term") & ":" & TestQ("put") & "}" into tCalls[1]["input"]
   TestQueueAnswer "200 OK", TestToolAnswer(tCalls)
   TestQueueAnswer "200 OK", TestContentAnswer("[]", "end_turn")
   TestQueueAnswer "200 OK", TestAnswer("Noted." & return & TestBlock("memory", "you: Likes short answers."))
   TestQueueAnswer "200 OK", TestAnswer(TestBlock("memory", "you: Builds for Windows only."))
   TestOpenTheWindow "http://127.0.0.1:" & tPort
   put "Are you there?" into field "Prompt" of stack kWindow
   dispatch "xtaSendPrompt" to stack kMain
   put field "Conversation" of stack kWindow into tConversation
   TestDiagnostic tConversation
   TestAssert "the window says so, once", TestCount(tConversation, tLine) is 1
   TestAssert "under the assistant's name", line lineOffset(tLine, tConversation) - 1 of tConversation is "xTalk Assistant"
   TestAssert "and offers to go on, as after an answer that was cut off", line lineOffset(tLine, tConversation) + 1 of tConversation is "Go on"

   put "Hello?" into field "Prompt" of stack kWindow
   dispatch "xtaSendPrompt" to stack kMain
   put xtaJsonParse(TestBodyOf(sRequests[2])) into tDoc
   TestDiagnostic TestMessagesOf(2)
   TestAssert "the next question goes with the one before, and no empty answer", xtaJsonCount(xtaJsonMember(tDoc, "messages")) is 2 \
         and TestMessagesOf(2) contains "Are you there?" and not (TestMessagesOf(2) contains "no words")
   TestAssert "an answer with words has no such line", TestCount(field "Conversation" of stack kWindow, tLine) is 1

   repeat for each item tCase in "blank text,nothing after a tool"
      put tCase into field "Prompt" of stack kWindow
      dispatch "xtaSendPrompt" to stack kMain
   end repeat
   put field "Conversation" of stack kWindow into tConversation
   TestDiagnostic tConversation
   TestAssert "blank text, and nothing after a tool, are told of too", sServed is 5 and TestCount(tConversation, tLine) is 3
   TestAssert "what the tool did has no such line", tConversation contains ("Looked up" && quote & "put" & quote && "in the Dictionary" & return & tLine)

   repeat 2 times
      put "Remember that" into field "Prompt" of stack kWindow
      dispatch "xtaSendPrompt" to stack kMain
   end repeat
   TestAssert "an answer of a note to keep is not an empty one", sServed is 7 and TestCount(field "Conversation" of stack kWindow, tLine) is 3

   -- The other provider, whose answer has a text that is empty, or none
   put TestStartServer("200 OK", "{" & TestQ("choices") & ":[{" & TestQ("message") & ":{" & TestQ("role") & ":" & TestQ("assistant") & "," & \
         TestQ("content") & ":" & TestQ("") & "}," & TestQ("finish_reason") & ":" & TestQ("stop") & "}]}") into tPort
   TestQueueAnswer "200 OK", "{" & TestQ("choices") & ":[{" & TestQ("message") & ":{" & TestQ("role") & ":" & TestQ("assistant") & "," & \
         TestQ("content") & ":null}," & TestQ("finish_reason") & ":" & TestQ("stop") & "}]}"
   revIDESetPreference "cXTalkAssistant,provider", "openai"
   revIDESetPreference "cXTalkAssistant,model,openai", "test-model"
   revIDESetPreference "cXTalkAssistant,baseUrl,openai", "http://127.0.0.1:" & tPort
   dispatch "xtaNewConversation" to stack kMain
   repeat 2 times
      put "Are you there?" into field "Prompt" of stack kWindow
      dispatch "xtaSendPrompt" to stack kMain
   end repeat
   TestDiagnostic field "Conversation" of stack kWindow
   TestAssert "with OpenAI's API too", sServed is 2 and TestCount(field "Conversation" of stack kWindow, tLine) is 2
end TestAnAnswerWithNoWordsIsToldOf

-- A count of tokens that is not a number: the answer is shown, and the
-- counts of the question's other requests are added up without it (the
-- question ended with an error, and the answer was lost)
on TestAnOddTokenCountDoesNotLoseTheAnswer
   local tPort, tCalls, tConversation
   put "lookup_dictionary" into tCalls[1]["name"]
   put "{" & TestQ("term") & ":" & TestQ("put") & "}" into tCalls[1]["input"]
   put TestStartServer("200 OK", TestToolAnswer(tCalls)) into tPort
   TestQueueAnswer "200 OK", "{" & TestQ("content") & ":[" & TestTextBlock("It places a value.") & "]," & TestQ("stop_reason") & ":" & TestQ("end_turn") & "," & \
         TestQ("usage") & ":{" & TestQ("input_tokens") & ":" & TestQ("many") & "," & TestQ("output_tokens") & ":7}}"
   TestOpenTheWindow "http://127.0.0.1:" & tPort
   TestCatchDialogs "OK"
   put "What does put do?" into field "Prompt" of stack kWindow
   dispatch "xtaSendPrompt" to stack kMain
   put field "Conversation" of stack kWindow into tConversation
   TestDiagnostic tConversation & "/" && field "Status" of stack kWindow & "/" && TestDialogs()
   TestAssert "the answer is shown", sServed is 2 and tConversation contains "It places a value."
   TestAssert "with no error", TestDialogs() is empty and not (tConversation contains "Stopped here")
   TestAssert "the other counts are added up", field "Status" of stack kWindow contains "10 tokens in, 27 out"
end TestAnOddTokenCountDoesNotLoseTheAnswer

--------------------------------------------------------------------------------
-- The Dictionary: a search of several words, what it warns of before a
-- script is replaced, an index that follows the Dictionary, names as they
-- are written, and a library's entry of a name xTalk Script has too

-- A search of several words lists the entries that have some of them too,
-- and its first line says how many of the words the entries have
on TestASearchListsTheEntriesWithSomeOfTheWords
   local tAnswer, tText
   -- (the window's opening loads the core, which has the lookup)
   TestOpenTheWindow "http://127.0.0.1:1"
   TestMakeDictionary
   put xtaDictionaryLookup(empty, "parse json text") into tAnswer
   put tAnswer["text"] into tText
   TestDiagnostic tText
   TestAssert "the entry with every word first, then those with some", tAnswer["found"] is 3 and tAnswer["error"] is false \
         and line 1 of tText is ("3 entries of the Dictionary for" && quote & "parse json text" & quote & ", best first:") \
         and line 2 of tText begins with "JsonImport (handler, JSON Library)" and line 3 of tText begins with "JsonExport (handler, JSON Library)" \
         and line 4 of tText begins with "ArrayToJSON (function, xTalk Script)"
   TestAssert "which the window counts", tAnswer["summary"] is ("Searched the Dictionary for" && quote & "parse json text" & quote & ": 3 entries")
   put xtaDictionaryLookup(empty, "parse json banana") into tAnswer
   put tAnswer["text"] into tText
   TestDiagnostic tText
   TestAssert "no entry with every word: it says how many of them the entries have at most", \
         line 1 of tText is ("No entry of the Dictionary has all of the words" && quote & "parse json banana" & quote & ". 3 entries with 2 of them or fewer, best first:") \
         and line 2 of tText begins with "JsonImport" and line 3 of tText begins with "ArrayToJSON" and line 4 of tText begins with "JsonExport"
   put xtaDictionaryLookup(empty, "json banana") into tAnswer
   TestAssert "and plainly how many when every entry has as many", \
         line 1 of tAnswer["text"] is ("No entry of the Dictionary has all of the words" && quote & "json banana" & quote & ". 3 entries with 1 of them, best first:")
   put xtaDictionaryLookup(empty, "how do I parse the json") into tAnswer
   TestAssert "the words that say nothing are not looked for", line 1 of tAnswer["text"] begins with "3 entries of the Dictionary for" \
         and line 2 of tAnswer["text"] begins with "JsonImport"
   TestRemoveDictionary
end TestASearchListsTheEntriesWithSomeOfTheWords

-- The answer of a search that lists more than it shows says how to have
-- fewer: with several words, in quotes
on TestALongListSaysThatQuotesAskForEveryWord
   local tAnswer, tText, tIndex
   TestOpenTheWindow "http://127.0.0.1:1"
   TestMakeDictionary
   repeat with tIndex = 1 to 30
      dictTestAdd "Made Up Library", "sample" & tIndex, "handler", "Does thing" && tIndex & ".", empty, empty
   end repeat
   dictTestAdd "Made Up Library", "sampleParser", "handler", "Parse a thing.", empty, empty
   put xtaDictionaryLookup(empty, "sample parse") into tAnswer
   put tAnswer["text"] into tText
   TestDiagnostic tText
   TestAssert "several words: how many more, and that quotes leave only the entries with them all", \
         line 1 of tText is ("33 entries of the Dictionary for" && quote & "sample parse" & quote & ", best first. The first 25:") \
         and line 27 of tText is "And 8 more. Give a type or a library to narrow it, or put the words in quotes for only the entries that have them all."
   put xtaDictionaryLookup(empty, quote & "sample parse" & quote) into tAnswer
   TestDiagnostic tAnswer["text"]
   TestAssert "and so they do", tAnswer["found"] is 1 and line 1 of tAnswer["text"] begins with "1 entry of the Dictionary for" \
         and line 2 of tAnswer["text"] begins with "sampleParser (handler, Made Up Library)"
   put xtaDictionaryLookup(empty, "sample banana") into tAnswer
   TestAssert "no entry has them all: nothing is said of quotes, which would leave as many", \
         line 27 of tAnswer["text"] is "And 6 more. Give a type or a library to narrow it, or other words to bring other entries first."
   TestRemoveDictionary
end TestALongListSaysThatQuotesAskForEveryWord

--------------------------------------------------------------------------------
-- What the bar says before a script is replaced that is not what the
-- model last saw
--
-- The bar warned of a script the model was shown only the first part of,
-- and of nothing else: a script the user had changed since the model read
-- it, or one it never read, was replaced with no word, and the user's
-- newer lines were gone.

-- The stack xtaTestWork with the button "One", whose script is pScript.
-- Returns the button's id.
private function TestMakeWorkWithAScript pScript
   local tOldDefault
   put the defaultStack into tOldDefault
   create stack "xtaTestWork"
   go stack "xtaTestWork"
   set the defaultStack to "xtaTestWork"
   create button "One"
   set the defaultStack to tOldDefault
   set the script of button "One" of stack "xtaTestWork" to pScript
   return the id of button "One" of stack "xtaTestWork"
end TestMakeWorkWithAScript

-- A question that the model answers with the call pName (pInput is its
-- input, JSON), then with a word; pAnswers are the user's, for the bar
private command TestAskForACall pPrompt, pName, pInput, pAnswers
   local tCalls
   put pName into tCalls[1]["name"]
   put pInput into tCalls[1]["input"]
   TestQueueAnswer "200 OK", TestToolAnswer(tCalls)
   TestQueueAnswer "200 OK", TestAnswer("Done.")
   put pPrompt into field "Prompt" of stack kWindow
   TestAnswerAsks pAnswers
   dispatch "xtaSendPrompt" to stack kMain
   TestDiagnostic sAsked
end TestAskForACall

-- What the bar says first of a script, and how many lines it has and would
-- have
private function TestReplacesScriptOf pButton, pNow, pAfter
   return "Careful: this replaces the whole script of button" && quote & pButton & quote & "; which has" && pNow && "now and would have" && pAfter & "."
end TestReplacesScriptOf

-- The model reads a script whole, and the user then adds to it by hand:
-- the bar says so before it is replaced, until the model has read it as
-- it is now. A script the assistant wrote and the user then changed is
-- the same.
on TestAScriptChangedSinceItWasReadIsNotReplacedUnnoticed
   local tId, tRead, tScript
   put TestMakeWorkWithAScript("on mouseUp" & return & "end mouseUp") into tId
   put "{" & TestQ("id") & ":" & tId & "}" into tRead
   TestOpenTheWindow "http://127.0.0.1:" & TestStartServer("200 OK", TestAnswer("Hello."))
   put "Hello" into field "Prompt" of stack kWindow
   dispatch "xtaSendPrompt" to stack kMain
   TestAskForACall "Read my button", "read_stack", tRead, "yes"
   TestAssert "the script was read", field "Conversation" of stack kWindow contains ("Read button" && quote & "One" & quote)

   -- The user's own lines, since
   put "on mouseUp" & return & "   myWork" & return & "end mouseUp" & return & return & "on myWork" & return & "   beep" & return & "end myWork" into tScript
   set the script of button "One" of stack "xtaTestWork" to tScript
   TestAskForACall "Make it beep", "make_changes", TestSetScriptCall(tId, "on mouseUp" & return & "   beep" & return & "end mouseUp"), "no"
   TestAssert "the bar says first that the script has changed since it was read, and how long it is and would be", item 2 of line 1 of sAsked begins with \
         (TestReplacesScriptOf("One", "7 lines", "3") && "It has changed since the assistant read it.\n\nChange button")
   TestAssert "Don't Apply: the user's lines stay", the script of button "One" of stack "xtaTestWork" begins with tScript

   -- Read again, it is what the model knows
   TestAskForACall "Read it again", "read_stack", tRead, empty
   TestAskForACall "Make it beep", "make_changes", TestSetScriptCall(tId, "on mouseUp" & return & "   beep" & return & "end mouseUp"), "yes"
   TestAssert "read as it is now: no warning", item 2 of line 1 of sAsked begins with ("Change button" && quote & "One" & quote) \
         and the number of lines of the script of button "One" of stack "xtaTestWork" is 3

   -- Undo puts back what the model has read
   dispatch "xtaConversationLink" to stack kMain with "undo,1"
   TestAssert "Undo puts the user's lines back", the script of button "One" of stack "xtaTestWork" begins with tScript
   TestAskForACall "Make it beep after all", "make_changes", TestSetScriptCall(tId, "on mouseUp" & return & "   beep" & return & "end mouseUp"), "yes"
   TestAssert "which the model has read: no warning", item 2 of line 1 of sAsked begins with ("Change button" && quote & "One" & quote) \
         and the number of lines of the script of button "One" of stack "xtaTestWork" is 3

   -- The assistant wrote it, and the user changed it
   set the script of button "One" of stack "xtaTestWork" to "on mouseUp" & return & "   beep 3" & return & "end mouseUp" & return
   TestAskForACall "Beep twice", "make_changes", TestSetScriptCall(tId, "on mouseUp" & return & "   beep 2" & return & "end mouseUp"), "yes"
   TestAssert "a script the assistant wrote and the user changed", item 2 of line 1 of sAsked begins with \
         (TestReplacesScriptOf("One", "3 lines", "3") && "It has changed since the assistant wrote it.")

   -- Its own script again, and then the one that is there already, which
   -- loses nothing
   TestAskForACall "Beep twice, please", "make_changes", TestSetScriptCall(tId, "on mouseUp" & return & "   beep 2" & return & "end mouseUp"), "yes"
   TestAssert "what the assistant wrote and nobody changed: no warning", item 2 of line 1 of sAsked begins with ("Change button" && quote & "One" & quote)
   set the script of button "One" of stack "xtaTestWork" to "on mouseUp" & return & "   beep 9" & return & "end mouseUp"
   TestAskForACall "Beep nine times", "make_changes", TestSetScriptCall(tId, "on mouseUp" & return & "   beep 9" & return & "end mouseUp"), "no"
   TestAssert "the same script as it has now: nothing is lost, and nothing is said", item 2 of line 1 of sAsked begins with ("Change button" && quote & "One" & quote)
   delete stack "xtaTestWork"
end TestAScriptChangedSinceItWasReadIsNotReplacedUnnoticed

-- The model saw the outline, which says only how long a script is, and
-- sets a script it never read
on TestAScriptNeverReadIsNotReplacedUnnoticed
   local tId, tOldDefault, tNone
   put TestMakeWorkWithAScript("on mouseUp" & return & "   beep" & return & "end mouseUp") into tId
   put the defaultStack into tOldDefault
   set the defaultStack to "xtaTestWork"
   create button "None"
   set the defaultStack to tOldDefault
   put the id of button "None" of stack "xtaTestWork" into tNone
   TestOpenTheWindow "http://127.0.0.1:" & TestStartServer("200 OK", TestAnswer("Hello."))
   put "Hello" into field "Prompt" of stack kWindow
   dispatch "xtaSendPrompt" to stack kMain
   TestAskForACall "What is in my stack?", "read_stack", "{}", "yes"
   TestAskForACall "Make it beep twice", "make_changes", TestSetScriptCall(tId, "on mouseUp" & return & "   beep" & return & "   beep" & return & "end mouseUp"), "no"
   TestAssert "the bar says first that the script was never read, and how long it is and would be", item 2 of line 1 of sAsked begins with \
         (TestReplacesScriptOf("One", "3 lines", "4") && "The assistant has not read it in this conversation.\n\nChange button")
   TestAssert "Don't Apply: the script stays", the number of lines of the script of button "One" of stack "xtaTestWork" is 3
   TestAskForACall "Take its script out", "make_changes", TestSetScriptCall(tId, empty), "no"
   TestAssert "a script that goes altogether", item 2 of line 1 of sAsked begins with (TestReplacesScriptOf("One", "3 lines", "none") && "The assistant has not read it")
   TestAskForACall "And the other button", "make_changes", TestSetScriptCall(tNone, "on mouseUp" & return & "   beep" & return & "end mouseUp"), "yes"
   TestAssert "a script for a button that had none: no warning", item 2 of line 1 of sAsked begins with ("Change button" && quote & "None" & quote) \
         and the script of button "None" of stack "xtaTestWork" contains "beep"
   -- What it knew is forgotten with the conversation
   dispatch "xtaNewConversation" to stack kMain
   TestAskForACall "Beep twice", "make_changes", TestSetScriptCall(tNone, "on mouseUp" & return & "   beep 2" & return & "end mouseUp"), "no"
   TestAssert "in a new conversation the assistant has not read what it wrote in the last", item 2 of line 1 of sAsked begins with \
         (TestReplacesScriptOf("None", "3 lines", "3") && "The assistant has not read it in this conversation.")
   delete stack "xtaTestWork"
end TestAScriptNeverReadIsNotReplacedUnnoticed

-- A script the model has seen the whole of as it is now, by any way, is
-- replaced with no warning, whatever else it saw only in part: the open
-- script went whole with the question and read_stack then gave its first
-- part; the open script had changes not applied yet; the user wrote it in
-- the question; code that ran gave it.
on TestAScriptSeenWholeIsReplacedWithNoWarning
   local tId, tButton, tScript, tIndex, tNew
   repeat with tIndex = 1 to 350
      put "on longHandler" & tIndex & return & "   put" && tIndex && "into field 1 -- a line of some length" & return & "end longHandler" & tIndex & return after tScript
   end repeat
   delete the last char of tScript
   put TestMakeWorkWithAScript(tScript) into tId
   put the long id of button "One" of stack "xtaTestWork" into tButton
   put "on mouseUp" & return & "   beep" & return & "end mouseUp" into tNew
   TestOpenTheWindow "http://127.0.0.1:" & TestStartServer("200 OK", TestAnswer("Hello."))
   TestDiagnostic the number of chars of tScript && "characters"

   -- Whole with the question, then in part by read_stack
   TestOpenInScriptEditor tButton, tScript
   put "What does this script do?" into field "Prompt" of stack kWindow
   dispatch "xtaSendPrompt" to stack kMain
   TestCloseScriptEditor
   TestAskForACall "Read the button too", "read_stack", "{" & TestQ("id") & ":" & tId & "}", "yes"
   TestAssert "read_stack gave its first part", TestLastResult(3, 1) contains "You were shown only the first part of this script"
   TestAskForACall "Make it beep", "make_changes", TestSetScriptCall(tId, tNew), "no"
   TestAssert "it went whole with the question: no warning", item 2 of line 1 of sAsked begins with ("Change button" && quote & "One" & quote)

   -- Changes in the Script Editor that are not applied yet: the model has
   -- a newer script than the button
   set the script of tButton to "on mouseUp" & return & "   -- to do" & return & "end mouseUp"
   TestOpenInScriptEditor tButton, "on mouseUp" & return & "   beep 4" & return & "end mouseUp"
   TestAskForACall "Correct this script", "make_changes", TestSetScriptCall(tId, tNew), "no"
   TestAssert "the open script is newer than the button's: no warning", item 2 of line 1 of sAsked begins with ("Change button" && quote & "One" & quote)
   TestCloseScriptEditor
   set the script of tButton to "on mouseUp" & return & "   beep 4" & return & "end mouseUp"
   TestAskForACall "Correct it", "make_changes", TestSetScriptCall(tId, tNew), "no"
   TestAssert "nor once it is applied", item 2 of line 1 of sAsked begins with ("Change button" && quote & "One" & quote)
   set the script of tButton to "on mouseUp" & return & "   beep 5" & return & "end mouseUp"
   TestAskForACall "Correct it, please", "make_changes", TestSetScriptCall(tId, tNew), "no"
   TestAssert "a change since is warned of", item 2 of line 1 of sAsked begins with (TestReplacesScriptOf("One", "3 lines", "3") && "It has changed since the assistant read it.")

   -- The user gives it in the question
   TestAskForACall "My button has this:" & return & the script of tButton & return & "Beep once.", "make_changes", TestSetScriptCall(tId, tNew), "no"
   TestAssert "the script was in the question: no warning", item 2 of line 1 of sAsked begins with ("Change button" && quote & "One" & quote)

   -- Code that ran gave it
   set the script of tButton to "on mouseUp" & return & "   beep 6" & return & "end mouseUp"
   TestAskForACall "Read it with code", "run_code", "{" & TestQ("where") & ":" & TestQ("stack") & "," & \
         TestQ("code") & ":" & TestQ("put the script of button" && quote & "One" & quote) & "}", "yes"
   TestDiagnostic TestLastResult(the number of elements of sRequests, 1)
   TestAskForACall "Beep once", "make_changes", TestSetScriptCall(tId, tNew), "no"
   TestAssert "code that ran gave it whole: no warning", item 2 of line 1 of sAsked begins with ("Change button" && quote & "One" & quote)
   delete stack "xtaTestWork"
end TestAScriptSeenWholeIsReplacedWithNoWarning

-- A script the assistant gave an object it made is one it knows, also
-- after the stack was saved for the first time, which gives the object
-- another long id; and one that the user changed since is told as one it
-- wrote
on TestAScriptOfAnObjectTheAssistantMadeIsKnownToIt
   local tFile, tCreate, tBeep, tId, tNew
   put specialFolderPath("temporary") & "/xta-test-made-" & the milliseconds & ".livecode" into tFile
   put "on mouseUp" & return & "   beep" & return & "end mouseUp" into tBeep
   get TestMakeWorkWithAScript(empty)
   TestOpenTheWindow "http://127.0.0.1:" & TestStartServer("200 OK", TestAnswer("Hello."))
   put "Hello" into field "Prompt" of stack kWindow
   dispatch "xtaSendPrompt" to stack kMain
   put "{" & TestQ("changes") & ":[{" & TestQ("action") & ":" & TestQ("create") & "," & TestQ("kind") & ":" & TestQ("button") & "," & \
         TestQ("name") & ":" & TestQ("Made") & "," & TestQ("script") & ":" & TestQ(tBeep) & "}]}" into tCreate
   TestAskForACall "Make a button that beeps", "make_changes", tCreate, "yes"
   TestAssert "a new object needs no warning", item 2 of line 1 of sAsked begins with ("Create a button" && quote & "Made" & quote)
   put the id of button "Made" of stack "xtaTestWork" into tId
   TestAskForACall "Beep twice", "make_changes", TestSetScriptCall(tId, "on mouseUp" & return & "   beep 2" & return & "end mouseUp"), "yes"
   TestAssert "the assistant wrote its script: no warning", item 2 of line 1 of sAsked begins with ("Change button" && quote & "Made" & quote)

   -- A card with no name is made with a script, and the user changes that
   put "{" & TestQ("changes") & ":[{" & TestQ("action") & ":" & TestQ("create") & "," & TestQ("kind") & ":" & TestQ("card") & "," & \
         TestQ("script") & ":" & TestQ("on openCard" & return & "end openCard") & "}]}" into tNew
   TestAskForACall "Make a card", "make_changes", tNew, "yes"
   TestDiagnostic TestLastResult(the number of elements of sRequests, 1)
   set the script of card 2 of stack "xtaTestWork" to "on openCard" & return & "   beep" & return & "end openCard"
   TestAskForACall "Beep twice there", "make_changes", TestSetScriptCall(the short id of card 2 of stack "xtaTestWork", \
         "on openCard" & return & "   beep 2" & return & "end openCard"), "no"
   TestAssert "a card with no name that the assistant made", item 2 of line 1 of sAsked begins with "Careful: this replaces the whole script of card id" \
         and item 2 of line 1 of sAsked contains "It has changed since the assistant wrote it."
   go card 1 of stack "xtaTestWork"

   -- The user saves the stack for the first time and works on the script
   set the fileName of stack "xtaTestWork" to tFile
   save stack "xtaTestWork"
   set the script of button "Made" of stack "xtaTestWork" to "on mouseUp" & return & "   beep 2" & return & "   myWork" & return & "end mouseUp"
   TestAskForACall "Beep once", "make_changes", TestSetScriptCall(tId, tBeep), "no"
   TestAssert "the stack was saved since: it is still the script the assistant wrote", item 2 of line 1 of sAsked begins with \
         (TestReplacesScriptOf("Made", "4 lines", "3") && "It has changed since the assistant wrote it.")
   delete stack "xtaTestWork"
   delete file tFile

   -- A new stack, and a button in it that gets its script by its ref
   put "{" & TestQ("changes") & ":[{" & TestQ("action") & ":" & TestQ("create") & "," & TestQ("kind") & ":" & TestQ("stack") & "," & \
         TestQ("name") & ":" & TestQ("xtaTestNew") & "," & TestQ("script") & ":" & TestQ("on openStack" & return & "end openStack") & "},{" & \
         TestQ("action") & ":" & TestQ("create") & "," & TestQ("kind") & ":" & TestQ("button") & "," & TestQ("name") & ":" & TestQ("Two (id 7)") & "," & \
         TestQ("ref") & ":" & TestQ("two") & "," & TestQ("script") & ":" & TestQ(tBeep) & "},{" & TestQ("action") & ":" & TestQ("set") & "," & \
         TestQ("object") & ":" & TestQ("two") & "," & TestQ("script") & ":" & TestQ("on mouseUp" & return & "   beep 7" & return & "end mouseUp") & "}]}" into tNew
   TestAskForACall "Make a new stack", "make_changes", tNew, "yes"
   TestDiagnostic TestLastResult(the number of elements of sRequests, 1)
   put the id of button "Two (id 7)" of stack "xtaTestNew" into tId
   TestAssert "the new stack is there", the script of button "Two (id 7)" of stack "xtaTestNew" contains "beep 7"
   set the script of button "Two (id 7)" of stack "xtaTestNew" to "on mouseUp" & return & "   myWork" & return & "end mouseUp"
   TestAskForACall "Beep once", "make_changes", TestSetScriptCall(tId, tBeep), "no"
   TestAssert "a script given by ref in a new stack", item 2 of line 1 of sAsked contains "It has changed since the assistant wrote it."
   set the script of stack "xtaTestNew" to "on openStack" & return & "   beep" & return & "end openStack"
   TestAskForACall "Beep when it opens", "make_changes", TestSetScriptCall(TestQ("stack"), "on openStack" & return & "end openStack"), "no"
   TestAssert "and the new stack's own", item 2 of line 1 of sAsked begins with ("Careful: this replaces the whole script of stack" && quote & "xtaTestNew" & quote) \
         and item 2 of line 1 of sAsked contains "It has changed since the assistant wrote it."
   delete stack "xtaTestNew"
end TestAScriptOfAnObjectTheAssistantMadeIsKnownToIt

-- A search and a list have the comparison operators under the names a
-- script has them by, and so has a lookup in a library: "<" with library
-- "xTalk Script" was said to have no entry there.
on TestTheDictionaryListsTheComparisonOperatorsAsTheyAreWritten
   local tAnswer, tAlone
   -- (the window's opening loads the core, which has the lookup)
   TestOpenTheWindow "http://127.0.0.1:1"
   TestMakeDictionary
   dictTestAdd "LiveCode Script", "&lt;", "operator", "True if the first value is less than the second.", empty, "1.0"
   dictTestAdd "LiveCode Script", "&gt;=", "operator", "True if the first value is greater than or equal to the second.", empty, "1.0"
   dictTestAdd "LiveCode Script", "&lt;&gt;", "operator", "True if two values are not equal.", empty, "1.0"
   xtaDictionaryForget
   put xtaDictionaryLookup("<>") into tAlone
   TestDiagnostic tAlone["text"]
   TestAssert "the entry has the name it was asked for by", tAlone["found"] is 1 and "<> (operator)" is among the lines of tAlone["text"] \
         and not (tAlone["text"] contains "&lt;")
   put xtaDictionaryLookup("<>", empty, empty, "xTalk Script") into tAnswer
   TestAssert "with xTalk Script as its library: the same entry", tAnswer["found"] is 1 and tAnswer["text"] is tAlone["text"]
   put xtaDictionaryLookup("&lt;&gt;", empty, empty, "xTalk Script") into tAnswer
   TestAssert "and by the name the Dictionary files it under", tAnswer["found"] is 1 and "<> (operator)" is among the lines of tAnswer["text"]
   put xtaDictionaryLookup("is less than") into tAnswer
   TestDiagnostic tAnswer["text"]
   TestAssert "among the nearest entries", "< (operator, xTalk Script): True if the first value is less than the second." is among the lines of tAnswer["text"] \
         and not (tAnswer["text"] contains "&lt;")
   put xtaDictionaryLookup(empty, "<") into tAnswer
   TestDiagnostic tAnswer["text"]
   TestAssert "a search for the sign", tAnswer["found"] is 2 and line 2 of tAnswer["text"] begins with "< (operator, xTalk Script)" \
         and line 3 of tAnswer["text"] begins with "<> (operator, xTalk Script)"
   put xtaDictionaryLookup(empty, "&gt;=") into tAnswer
   TestAssert "also as the Dictionary writes it", tAnswer["found"] is 1 and line 2 of tAnswer["text"] begins with ">= (operator, xTalk Script)"
   TestRemoveDictionary
end TestTheDictionaryListsTheComparisonOperatorsAsTheyAreWritten

-- A name that xTalk Script has, and a library has too: the entry was xTalk
-- Script's, and nothing said that there was another
on TestATermOfXTalkScriptTellsOfALibrarysEntryOfTheName
   local tAnswer, tText
   -- (the window's opening loads the core, which has the lookup)
   TestOpenTheWindow "http://127.0.0.1:1"
   TestMakeDictionary
   dictTestAdd "LiveCode Script", "browser", "glossary", "A program that shows web pages.", empty, empty
   dictTestAdd "Browser", "browser", "widget", "Shows a web page in a stack.", empty, empty
   dictTestAdd "Browser", "browser", "message", "Another entry of the name.", empty, empty
   dictTestAdd "LiveCode Script", "enabled", "property", "Whether a control reacts.", empty, "1.0"
   dictTestAdd "Switch Button", "enabled", "property", "Whether the switch can be changed.", empty, empty
   dictTestAdd "Header Bar", "enabled", "property", "Whether the bar reacts.", empty, empty
   put xtaDictionaryText("browser", ideDocsFetchLCSData("browser")) into tText
   put xtaDictionaryLookup("browser") into tAnswer
   TestDiagnostic tAnswer["text"]
   TestAssert "the entry is xTalk Script's, as it was", tAnswer["found"] is 1 and tAnswer["text"] begins with tText \
         and "browser (glossary)" is among the lines of tText
   TestAssert "after it, one line says which library has the name too and how to read that one", \
         char the number of chars of tText + 1 to -1 of tAnswer["text"] is (return & "The library" && quote & "Browser" & quote && "has an entry named" && \
         quote & "browser" & quote && "too. To read it, give library" && quote & "Browser" & quote && "with the term.")
   put xtaDictionaryLookup("browser", empty, empty, "Browser") into tAnswer
   TestDiagnostic tAnswer["text"]
   TestAssert "doing so gives it, with no such line", tAnswer["found"] is 2 and "browser (widget, Browser)" is among the lines of tAnswer["text"] \
         and not (tAnswer["text"] contains "To read it")
   put xtaDictionaryLookup("the enabled") into tAnswer
   TestAssert "two libraries: both, by name", line -1 of tAnswer["text"] is ("Other libraries have an entry named" && quote & "enabled" & quote && \
         "too: Header Bar, Switch Button. To read one, give its library with the term.")
   put xtaDictionaryLookup("enabled", empty, empty, "json") into tAnswer
   TestDiagnostic tAnswer["text"]
   TestAssert "also when the library asked for has none", tAnswer["text"] contains "too: Header Bar, Switch Button." \
         and line -1 of tAnswer["text"] begins with ("No library named like" && quote & "json" & quote)
   put xtaDictionaryLookup("enabled", empty, empty, "xTalk Script") into tAnswer
   TestAssert "xTalk Script asked for by name: its entry alone", tAnswer["text"] is xtaDictionaryText("enabled", ideDocsFetchLCSData("enabled"))
   put xtaDictionaryLookup("put") into tAnswer
   TestAssert "a name only xTalk Builder has too, which no script can use: nothing is said", tAnswer["text"] is xtaDictionaryText("put", ideDocsFetchLCSData("put"))
   dictTestSetOlder true
   put xtaDictionaryLookup("browser") into tAnswer
   TestAssert "an IDE that reads xTalk Script alone gives its entry as it was", tAnswer["error"] is false and tAnswer["text"] is tText
   TestRemoveDictionary
end TestATermOfXTalkScriptTellsOfALibrarysEntryOfTheName

-- The index of the Dictionary was made again only when the names of the
-- libraries changed, so an entry that a new version of an extension
-- brought to a library it had was not found until the IDE was started
-- again. The index is made again when the file the IDE keeps its
-- documentation in has changed.
on TestTheDictionaryIsReadAgainWhenItsFileHasChanged
   local tFolder, tFile, tAnswer, tStub
   -- (the window's opening loads the core, which has the lookup)
   TestOpenTheWindow "http://127.0.0.1:1"
   TestMakeDictionary
   put specialFolderPath("temporary") & "/xta-test-docs-" & the milliseconds into tFolder
   create folder tFolder
   put tFolder & "/api.sqlite" into tFile
   put "function revIDESpecialFolderPath pKey" & return & "if pKey is `documentation cache` then return the cFolder of me" & return & \
         "return empty" & return & "end revIDESpecialFolderPath" into tStub
   replace "`" with quote in tStub
   create invisible stack "xtaTestDocsFolder"
   set the script of stack "xtaTestDocsFolder" to tStub
   set the _ideoverride of stack "xtaTestDocsFolder" to true
   set the cFolder of stack "xtaTestDocsFolder" to tFolder
   start using stack "xtaTestDocsFolder"

   -- Written, read and written again within a second: neither its size nor
   -- its time tells the second from the first
   put "one" into url ("binfile:" & tFile)
   put xtaDictionaryLookup(empty, "json") into tAnswer
   TestAssert "the Dictionary is read", tAnswer["found"] is 3
   dictTestAdd "JSON Library", "JsonPretty", "handler", "Format JSON text for reading.", empty, empty
   put "two" into url ("binfile:" & tFile)
   put xtaDictionaryLookup(empty, "json") into tAnswer
   TestAssert "an entry added in the second the index was made in is found", tAnswer["found"] is 4 and tAnswer["text"] contains "JsonPretty (handler, JSON Library)"

   -- A file that has rested is read once
   wait 2200 milliseconds with messages
   put xtaDictionaryLookup(empty, "json") into tAnswer
   dictTestForgetCalls
   put xtaDictionaryLookup(empty, "json") into tAnswer
   put xtaDictionaryLookup("zzzzzz") into tAnswer
   TestDiagnostic dictTestCalls()
   TestAssert "a file that has not changed is not read again", not (dictTestCalls() contains "LibraryEntries")

   -- An entry more, in a library it knows, and the file as long as it was
   dictTestAdd "JSON Library", "JsonMinify", "handler", "Format JSON text in one line.", empty, empty
   put "six" into url ("binfile:" & tFile)
   put xtaDictionaryLookup(empty, "json") into tAnswer
   TestDiagnostic tAnswer["text"]
   TestAssert "an entry added to a library it knows is found", tAnswer["found"] is 5 and tAnswer["text"] contains "JsonMinify (handler, JSON Library)"
   put xtaDictionaryLookup("JsonMinify", empty, empty, "json") into tAnswer
   TestAssert "and read with its library", tAnswer["found"] is 1 and "JsonMinify (handler, JSON Library)" is among the lines of tAnswer["text"]

   -- (a file dated years ahead, as one copied from a clock that is wrong:
   -- it must not be read at every lookup from then on)
   if the platform is among the items of "MacOS,Linux" then
      get shell("touch -t 203501010000" && quote & tFile & quote)
      put xtaDictionaryLookup(empty, "json") into tAnswer
      dictTestForgetCalls
      put xtaDictionaryLookup(empty, "json") into tAnswer
      TestAssert "nor is one dated in the future", tAnswer["found"] is 5 and not (dictTestCalls() contains "LibraryEntries")
   end if

   stop using stack "xtaTestDocsFolder"
   delete stack "xtaTestDocsFolder"
   delete file tFile
   delete folder tFolder
   TestRemoveDictionary
end TestTheDictionaryIsReadAgainWhenItsFileHasChanged

-- A stack that the stack worked on lists in its stackFiles is one of the
-- user's program, named by its name alone. The bar asks about its file as
-- about one given by its path, a no leaves it alone, and after a yes
-- read_stack reads it. When the file is no stack, or is one of the IDE's,
-- read_stack says that: it asked to read the stack worked on, and then
-- said that it has no substack of that name.
on TestAListedStackIsAskedAboutAndReadByItsName
   local tPort, tCalls, tFile, tNotes, tFolder, tPalette, tText
   put sPrefsFolder & "/xtaTestOnDisk.livecode" into tFile
   put sPrefsFolder & "/xtaTestNotes.livecode" into tNotes
   put sPrefsFolder & "/Toolset" into tFolder
   put tFolder & "/xtaTestPaletteOnDisk.livecode" into tPalette
   put "read_stack" into tCalls[1]["name"]
   put "{" & TestQ("stack") & ":" & TestQ("xtaTestOnDisk") & "}" into tCalls[1]["input"]
   put tCalls[1] into tCalls[2]
   put "read_stack" into tCalls[3]["name"]
   put "{" & TestQ("stack") & ":" & TestQ("xtaTestNotes") & "}" into tCalls[3]["input"]
   put "read_stack" into tCalls[4]["name"]
   put "{" & TestQ("stack") & ":" & TestQ("xtaTestPaletteOnDisk") & "}" into tCalls[4]["input"]
   put TestStartServer("200 OK", TestToolAnswer(tCalls)) into tPort
   TestQueueAnswer "200 OK", TestAnswer("It has one button.")
   TestOpenTheWindow "http://127.0.0.1:" & tPort
   create folder tFolder
   xtaBuildTestOnlyIDEFolders tFolder
   TestMakeStackFile "xtaTestOnDisk", tFile
   TestMakeStackFile "xtaTestPaletteOnDisk", tPalette
   put "These are notes, and no stack." into url ("file:" & tNotes)
   create stack "xtaTestWork"
   set the stackFiles of stack "xtaTestWork" to "xtaTestOnDisk," & tFile & return & "xtaTestNotes," & tNotes & return & \
         "xtaTestPaletteOnDisk," & tPalette
   go stack "xtaTestWork"
   put "Read the stacks my stack uses" into field "Prompt" of stack kWindow
   -- (Don't Open, then Open and Allow for the first stack, Open for the
   -- notes, and two that no question should be left to take)
   TestAnswerAsks "no,yes,yes,yes,yes,yes"
   dispatch "xtaSendPrompt" to stack kMain
   TestDiagnostic sAsked
   TestAssert "the bar asks about the file of the listed stack", \
         item 1 of line 1 of sAsked is ("Open the stack file" && quote & "xtaTestOnDisk.livecode" & quote & "?")
   put TestToolResult(1) into tText
   TestDiagnostic tText
   TestAssert "Don't Open: the model is told that the user said no", TestToolResultIsError(1) \
         and tText contains "xtaTestOnDisk.livecode was not opened: the user said no."
   TestAssert "after Open, reading the stack is asked about as for any stack", item 1 of line 2 of sAsked is item 1 of line 1 of sAsked \
         and item 1 of line 3 of sAsked is ("Let the assistant read your stack" && quote & "xtaTestOnDisk" & quote & "?")
   put TestToolResult(2) into tText
   TestDiagnostic tText
   TestAssert "and the stack is read, with its script", not TestToolResultIsError(2) and tText contains (quote & "xtaTestOnDisk" & quote) \
         and tText contains "on xtaTestOnDisk"
   put TestToolResult(3) into tText
   TestDiagnostic tText
   TestAssert "a listed file that is no stack is asked about, and said to be none", TestToolResultIsError(3) \
         and item 1 of line 4 of sAsked is ("Open the stack file" && quote & "xtaTestNotes.livecode" & quote & "?") \
         and tText contains "xtaTestNotes.livecode is not a stack file."
   put TestToolResult(4) into tText
   TestDiagnostic tText
   TestAssert "one of the IDE's is refused as such, and nobody is asked", TestToolResultIsError(4) and tText contains "is one of the IDE's" \
         and the number of lines of sAsked is 4 and "xtaTestPaletteOnDisk" is not among the lines of the mainStacks
   put empty into sAnswers
   delete stack "xtaTestWork"
   repeat for each item tText in "xtaTestOnDisk,xtaTestPaletteOnDisk"
      if tText is among the lines of the mainStacks then
         delete stack tText
      end if
   end repeat
   xtaBuildTestOnlyStackFileRule empty
   xtaBuildTestOnlyIDEFolders empty
   delete file tFile
   delete file tNotes
   delete file tPalette
   delete folder tFolder
end TestAListedStackIsAskedAboutAndReadByItsName

--------------------------------------------------------------------------------
-- Undo: what the window says

-- The line of the conversation that begins with pBegins (the last one)
private function TestConversationLine pBegins
   local tLine, tFound
   repeat for each line tLine in field "Conversation" of stack kWindow
      if tLine begins with pBegins then
         put tLine into tFound
      end if
   end repeat
   return tFound
end TestConversationLine

-- What cannot be undone any more kept no word about it: once the copy
-- saved before a run was gone, or the stack was closed, the line of the
-- conversation lost its Undo and said nothing. It says so now, and the
-- model is not told that it was undone.
on TestTheConversationSaysWhatCannotBeUndone
   local tPort, tCalls, tFile, tFolder, tName, tText
   create stack "xtaTestWork"
   go stack "xtaTestWork"
   put "run_code" into tCalls[1]["name"]
   put "{" & TestQ("where") & ":" & TestQ("stack") & "," & TestQ("code") & ":" & TestQ("set the cCount of this stack to 5") & "}" into tCalls[1]["input"]
   put TestStartServer("200 OK", TestToolAnswer(tCalls)) into tPort
   TestQueueAnswer "200 OK", TestAnswer("The count is 5.")
   TestQueueAnswer "200 OK", TestToolAnswer(tCalls)
   TestQueueAnswer "200 OK", TestAnswer("It is 5 again.")
   TestOpenTheWindow "http://127.0.0.1:" & tPort
   put "Set the count to 5" into field "Prompt" of stack kWindow
   TestAnswerAsks "yes"
   dispatch "xtaSendPrompt" to stack kMain
   TestAssert "a run changed the stack, with Undo", the cCount of stack "xtaTestWork" is 5 \
         and TestConversationLine("Ran the code on the stack") ends with "Undo"
   -- The copies saved before runs are taken away, as a clean-up of the
   -- temporary folder does (one saved here shows where they are)
   put xtaCheckpointSave(the long id of stack "xtaTestWork") into tFile
   set the itemDelimiter to "/"
   put item 1 to -2 of tFile into tFolder
   set the itemDelimiter to comma
   repeat for each line tName in files(tFolder)
      delete file (tFolder & "/" & tName)
   end repeat
   dispatch "xtaConversationLink" to stack kMain with "undo,1"
   TestDiagnostic field "Status" of stack kWindow
   TestAssert "Undo says that it could not, and why", field "Status" of stack kWindow contains "could not be undone" \
         and field "Status" of stack kWindow contains "saved before the run is gone"
   TestDiagnostic TestConversationLine("Ran the code on the stack")
   TestAssert "the conversation says so in place of Undo", TestConversationLine("Ran the code on the stack") ends with "(cannot be undone)"
   TestAssert "what the run did stays", the cCount of stack "xtaTestWork" is 5
   set the cCount of stack "xtaTestWork" to 4
   put "And again" into field "Prompt" of stack kWindow
   TestAnswerAsks "yes"
   dispatch "xtaSendPrompt" to stack kMain
   put TestRequestBody() into tText
   TestAssert "the model is not told that it was undone", not (tText contains "I undid what follows")
   TestAssert "a second run has its Undo", TestConversationLine("Ran the code on the stack") ends with "Undo"
   -- The stack is closed
   lock messages
   delete stack "xtaTestWork"
   unlock messages
   xtaBuildStackGone "xtaTestWork"
   dispatch "xtaConversationLink" to stack kMain with "undo,2"
   TestDiagnostic TestConversationLine("Ran the code on the stack")
   TestAssert "nor can what was done to a stack that was closed", TestConversationLine("Ran the code on the stack") ends with "(cannot be undone)" \
         and field "Status" of stack kWindow contains "was closed"
end TestTheConversationSaysWhatCannotBeUndone

-- What the user is asked when they changed some of what Undo takes back
-- (the dialog itself is the IDE's): it said nothing of the later changes
-- that go with the one they clicked
on TestTheQuestionBeforeAnUndoSaysHowManyGo
   local tResult, tText
   put "button " & quote & "First" & quote into tResult["changed"]
   put 38 into tResult["count"]
   dispatch function "xtaUndoQuestion" to stack kMain with tResult, false
   put the result into tText
   TestDiagnostic tText
   TestAssert "what the user changed, and that it goes too", tText begins with ("You have changed some of this since the assistant did it:" & return & tResult["changed"]) \
         and tText contains "what you changed goes too."
   TestAssert "how many sets of changes go", tText ends with "This undoes 38 sets of changes: this one, and the 37 made after it on the same stack."
   put 1 into tResult["count"]
   dispatch function "xtaUndoQuestion" to stack kMain with tResult, false
   put the result into tText
   TestAssert "one alone", tText ends with "what you changed goes too. This undoes 1 set of changes."
   put 5 into tResult["count"]
   dispatch function "xtaUndoQuestion" to stack kMain with tResult, true
   put the result into tText
   TestDiagnostic tText
   TestAssert "Undo All: all of them, on whichever stack", tText ends with "This undoes 5 sets of changes." and tText begins with "You have changed some of it"
end TestTheQuestionBeforeAnUndoSaysHowManyGo

--------------------------------------------------------------------------------
-- "Allow on This Stack" covers the stack's own handlers

-- The model's call of run_code for pCode on the user's stack
private function TestRunOnTheStack pCode
   local tCalls
   put "run_code" into tCalls[1]["name"]
   put "{" & TestQ("where") & ":" & TestQ("stack") & "," & TestQ("code") & ":" & TestQ(pCode) & "}" into tCalls[1]["input"]
   return TestToolAnswer(tCalls)
end TestRunOnTheStack

-- What the model was told of its run number pRun
private function TestToldOfRun pRun
   return xtaJsonText(xtaJsonGet(xtaJsonParse(TestBodyOf(sRequests[pRun + 1])), "messages/" & (pRun * 2 + 1) & "/content/1/content"))
end TestToldOfRun

private command TestMakeStackWithHandlers
   local tScript
   create stack "xtaTestWork"
   put "function Twice pN" & return & "return pN * 2" & return & "end Twice" & return & "on doIt" & return & "put 5" & return & "end doIt" into tScript
   set the script of stack "xtaTestWork" to tScript
   go stack "xtaTestWork"
end TestMakeStackWithHandlers

-- Five runs that read the stack and call its own handlers ask once
on TestAllowOnThisStackAsksOnce
   local tPort, tTold
   TestMakeStackWithHandlers
   put TestStartServer("200 OK", TestRunOnTheStack("put the number of controls of this card")) into tPort
   TestQueueAnswer "200 OK", TestRunOnTheStack("put the number of cards of this stack")
   TestQueueAnswer "200 OK", TestRunOnTheStack("put Twice(4)")
   TestQueueAnswer "200 OK", TestRunOnTheStack("doIt")
   TestQueueAnswer "200 OK", TestRunOnTheStack("put the name of me")
   TestQueueAnswer "200 OK", TestAnswer("Done.")
   TestOpenTheWindow "http://127.0.0.1:" & tPort
   put "Run things on my stack" into field "Prompt" of stack kWindow
   TestAnswerAsks "session,no,no,no,no"
   dispatch "xtaSendPrompt" to stack kMain
   TestDiagnostic sAsked
   TestAssert "five runs ask once", the number of lines of sAsked is 1 and item 1 of line 1 of sAsked contains "xtaTestWork"
   TestAssert "a function of the stack ran", TestToldOfRun(3) contains "It put into the Message Box:" & return & "8"
   TestAssert "a command of the stack ran", TestToldOfRun(4) contains "It put into the Message Box:" & return & "5"
   TestAssert "the last one too", TestToldOfRun(5) contains "xtaTestWork" or TestToldOfRun(5) contains "card id"
   delete stack "xtaTestWork"
end TestAllowOnThisStackAsksOnce

-- A call that the stack's own handlers do not answer is asked about each
-- time, and the question says which; one that uses the stack's handlers
-- says which they are, and can be allowed
on TestAllowOnThisStackSaysWhatItDoesNotCover
   local tPort, tText
   TestMakeStackWithHandlers
   put TestStartServer("200 OK", TestRunOnTheStack("put Twice(4)")) into tPort
   TestQueueAnswer "200 OK", TestRunOnTheStack("doIt" & return & "xtaTestLibraryOnly 2")
   TestQueueAnswer "200 OK", TestRunOnTheStack("doIt" & return & "put url " & quote & "https://example.com/" & quote & " into tPage")
   TestQueueAnswer "200 OK", TestRunOnTheStack("send " & quote & "doIt" & quote & " to me")
   TestQueueAnswer "200 OK", TestAnswer("Done.")
   TestOpenTheWindow "http://127.0.0.1:" & tPort
   put "Run things on my stack" into field "Prompt" of stack kWindow
   TestAnswerAsks "session,no,no,no"
   dispatch "xtaSendPrompt" to stack kMain
   TestDiagnostic sAsked
   TestAssert "three of the four are asked about", the number of lines of sAsked is 3
   TestAssert "the first says which handlers of the stack it uses", item 2 of line 1 of sAsked contains "It uses handlers of this stack; which are not shown here (Twice)."
   TestAssert "and can be allowed for the session", item 3 of line 1 of sAsked is true
   put item 2 of line 2 of sAsked into tText
   TestAssert "a handler that is not the stack's is asked about, and named", tText contains "It is asked about each time" \
         and tText contains "it calls handlers that are not in this code (xtaTestLibraryOnly)."
   TestAssert "with no button to allow it", item 3 of line 2 of sAsked is false
   put item 2 of line 3 of sAsked into tText
   TestAssert "a risk is asked about, whatever handlers it is with", tText begins with "Careful: it uses the network" \
         and not (tText contains "not in this code") and item 3 of line 3 of sAsked is false
   TestAssert "Don't Run: neither ran", TestToldOfRun(2) contains "chose not to run" and TestToldOfRun(3) contains "chose not to run"
   TestAssert "a message to the stack ran unasked", TestToldOfRun(4) contains "It put into the Message Box:" & return & "5"
   delete stack "xtaTestWork"
end TestAllowOnThisStackSaysWhatItDoesNotCover

--------------------------------------------------------------------------------
-- The stack a question is about, renamed or closed meanwhile

-- What the user does with the stack xtaTestWork while the bar asks
-- (xtaTestDoWhileAsked): "rename", "close" (removed from memory) or "save"
-- (for the first time); and whether that was done
local sDoWhileAsked, sDoAfter

on xtaTestDoWhileAsked
   if there is not a stack kWindow then
      exit xtaTestDoWhileAsked
   end if
   if not the visible of graphic "AskPanel" of stack kWindow then
      send "xtaTestDoWhileAsked" to me in 20 milliseconds
      exit xtaTestDoWhileAsked
   end if
   switch sDoWhileAsked
      case "rename"
         set the name of stack "xtaTestWork" to "xtaTestRenamed"
         break
      case "close"
         delete stack "xtaTestWork"
         break
      case "save"
         set the fileName of stack "xtaTestWork" to TestGetEngineTempFile("xtaTestSaved.livecode")
         save stack "xtaTestWork"
         break
   end switch
   put true into sDoAfter
   TestAnswerAsks "yes,yes,yes,yes,yes,yes"
end xtaTestDoWhileAsked

private function TestGetEngineTempFile pName
   return the temporary folder & slash & the milliseconds & "-" & pName
end TestGetEngineTempFile

-- A model that asks for pCalls (an array of names and inputs), then says
-- that it is done, on the stack xtaTestWork with xtaTestOther behind it,
-- while the user does pWhat as the bar asks
private command TestAskWhile pWhat, pCalls
   local tPort
   create stack "xtaTestOther"
   go stack "xtaTestOther"
   create stack "xtaTestWork"
   go stack "xtaTestWork"
   put TestStartServer("200 OK", TestToolAnswer(pCalls)) into tPort
   TestQueueAnswer "200 OK", TestAnswer("Done.")
   TestOpenTheWindow "http://127.0.0.1:" & tPort
   put pWhat into sDoWhileAsked
   put false into sDoAfter
   put "Do it" into field "Prompt" of stack kWindow
   send "xtaTestDoWhileAsked" to me in 20 milliseconds
   dispatch "xtaSendPrompt" to stack kMain
   TestAssert "the bar asked:" && pWhat, sDoAfter is true
   TestDiagnostic sAsked
end TestAskWhile

private function TestAddAButton pName, pStack
   local tInput
   put "{" & TestQ("changes") & ":[{" & TestQ("action") & ":" & TestQ("create") & "," & TestQ("kind") & ":" & TestQ("button") & "," & \
         TestQ("name") & ":" & TestQ(pName) & "}]" into tInput
   if pStack is not empty then
      put "," & TestQ("stack") & ":" & TestQ(pStack) after tInput
   end if
   return tInput & "}"
end TestAddAButton

-- What the model was told of the call number pCall of its first answer
private function TestToldOfCall pCall
   return xtaJsonText(xtaJsonGet(xtaJsonParse(TestBodyOf(sRequests[2])), "messages/3/content/" & pCall & "/content"))
end TestToldOfCall

private command TestDeleteStacks pNames
   local tName
   repeat for each item tName in pNames
      if tName is among the lines of the mainStacks then
         delete stack tName
      end if
   end repeat
end TestDeleteStacks

on TestAStackRenamedWhileTheBarAsksIsNotChanged
   local tCalls
   put "make_changes" into tCalls[1]["name"]
   put TestAddAButton("Hello") into tCalls[1]["input"]
   put "make_changes" into tCalls[2]["name"]
   put TestAddAButton("World") into tCalls[2]["input"]
   put "make_changes" into tCalls[3]["name"]
   put TestAddAButton("Named", "xtaTestRenamed") into tCalls[3]["input"]
   TestAskWhile "rename", tCalls
   TestDiagnostic TestToldOfCall(1)
   TestDiagnostic TestToldOfCall(2)
   TestAssert "nothing was made in the renamed stack by the batch asked about", there is not a button "Hello" of stack "xtaTestRenamed"
   TestAssert "the model is told why", TestToldOfCall(1) begins with ("Nothing was changed: the stack" && quote & "xtaTestWork" & quote && "was renamed or closed")
   TestAssert "the next batch does not go to the stack in front", there is not a button "World" of stack "xtaTestRenamed" \
         and the number of buttons of stack "xtaTestOther" is 0
   TestAssert "and the model is told that the question's stack is gone", TestToldOfCall(2) begins with ("Nothing was done: the stack" && quote & "xtaTestWork" & quote)
   TestAssert "a stack that the model names is worked on", there is a button "Named" of stack "xtaTestRenamed" and TestToldOfCall(3) begins with "Applied 1 change"
   TestAssert "the window says it", field "Conversation" of stack kWindow contains ("Did not apply the changes: the stack" && quote & "xtaTestWork" & quote && "was renamed or closed") \
         and field "Conversation" of stack kWindow contains ("Did nothing: the stack" && quote & "xtaTestWork" & quote)
   TestDeleteStacks "xtaTestRenamed,xtaTestOther,xtaTestWork"
end TestAStackRenamedWhileTheBarAsksIsNotChanged

on TestAStackClosedWhileTheBarAsksIsNotRunOn
   local tCalls
   put "run_code" into tCalls[1]["name"]
   put "{" & TestQ("where") & ":" & TestQ("stack") & "," & TestQ("code") & ":" & TestQ("set the cRan of this stack to true") & "}" into tCalls[1]["input"]
   put tCalls[1] into tCalls[2]
   put "read_stack" into tCalls[3]["name"]
   put "{}" into tCalls[3]["input"]
   put "run_code" into tCalls[4]["name"]
   put "{" & TestQ("code") & ":" & TestQ("put 6 * 7") & "}" into tCalls[4]["input"]
   TestAskWhile "close", tCalls
   TestAssert "nothing ran", the cRan of stack "xtaTestOther" is empty and "xtaTestWork" is not among the lines of the mainStacks
   TestAssert "the model is told why", TestToldOfCall(1) begins with ("Nothing ran: the stack" && quote & "xtaTestWork" & quote && "was renamed or closed")
   TestAssert "the next run does not go to the stack in front", TestToldOfCall(2) begins with ("Nothing was done: the stack" && quote & "xtaTestWork" & quote)
   TestAssert "nor is that stack read", TestToldOfCall(3) begins with ("Nothing was done: the stack" && quote & "xtaTestWork" & quote)
   TestAssert "a run in the sandbox needs no stack", TestToldOfCall(4) contains "42"
   TestDeleteStacks "xtaTestOther,xtaTestWork"
end TestAStackClosedWhileTheBarAsksIsNotRunOn

-- One that the user saves as a file meanwhile has another id: the call
-- that was asked about says so, and the next one finds the stack
on TestAStackSavedWhileTheBarAsksIsAskedAboutAgain
   local tCalls, tFile
   put "run_code" into tCalls[1]["name"]
   put "{" & TestQ("where") & ":" & TestQ("stack") & "," & TestQ("code") & ":" & TestQ("set the cRan of this stack to true") & "}" into tCalls[1]["input"]
   put "make_changes" into tCalls[2]["name"]
   put TestAddAButton("Hello") into tCalls[2]["input"]
   TestAskWhile "save", tCalls
   put the effective fileName of stack "xtaTestWork" into tFile
   TestDiagnostic TestToldOfCall(1)
   TestAssert "the model is told that it was saved", tFile is not empty and TestToldOfCall(1) begins with \
         ("Nothing ran: the stack" && quote & "xtaTestWork" & quote && "was saved as another file") and the cRan of stack "xtaTestWork" is empty
   TestAssert "and the next call works on it", there is a button "Hello" of stack "xtaTestWork" and TestToldOfCall(2) begins with "Applied 1 change"
   TestDeleteStacks "xtaTestOther,xtaTestWork"
   delete file tFile
end TestAStackSavedWhileTheBarAsksIsAskedAboutAgain

-- A run on a stack that changes another one: the question says that the
-- other is saved first, and the conversation has an Undo for each
on TestAStackRunThatChangedAnotherHasUndoForEach
   local tPort, tConversation, tLine, tUndoLine
   create stack "xtaTestOther"
   create stack "xtaTestWork"
   go stack "xtaTestWork"
   put TestStartServer("200 OK", TestRunOnTheStack("set the cCount of this stack to 5" & return & "set the cCount of stack " & quote & "xtaTestOther" & quote & " to 5")) into tPort
   TestQueueAnswer "200 OK", TestAnswer("Both counts are 5.")
   TestOpenTheWindow "http://127.0.0.1:" & tPort
   put "Set both counts to 5" into field "Prompt" of stack kWindow
   TestAnswerAsks "yes"
   dispatch "xtaSendPrompt" to stack kMain
   TestDiagnostic sAsked
   TestAssert "the question says that the other stack is saved first", item 2 of line 1 of sAsked begins with \
         "Careful: it uses your open stacks. A copy of each one it can change is saved first (3 at most)" and not (line 1 of sAsked contains "cannot be undone")
   TestAssert "both changed", the cCount of stack "xtaTestWork" is 5 and the cCount of stack "xtaTestOther" is 5
   put field "Conversation" of stack kWindow into tConversation
   repeat for each line tLine in tConversation
      if tLine begins with ("Ran the code on the stack" && quote & "xtaTestWork" & quote) then
         put tLine into tUndoLine
      end if
   end repeat
   TestAssert "each stack has its own Undo, with its name" & " (" & tUndoLine & ")", tUndoLine contains ("Undo" && quote & "xtaTestWork" & quote) \
         and tUndoLine contains ("Undo" && quote & "xtaTestOther" & quote)
   dispatch "xtaConversationLink" to stack kMain with "undo,2"
   TestAssert "one Undo takes its own stack back", the cCount of stack "xtaTestOther" is empty and the cCount of stack "xtaTestWork" is 5
   dispatch "xtaConversationLink" to stack kMain with "undo,1"
   TestAssert "and the other the run's own", the cCount of stack "xtaTestWork" is empty
   TestDeleteStacks "xtaTestWork,xtaTestOther"
end TestAStackRunThatChangedAnotherHasUndoForEach

-- A run that went beyond the stack's own handlers without a question is
-- stopped, and the same code, sent again, is asked about
on TestARunThatWasStoppedIsAskedAboutNextTime
   local tPort, tCode, tScript
   create stack "xtaTestOther"
   create button "Far" in card 1 of stack "xtaTestOther"
   put "on mouseUp" & return & "set the cReached of this stack to true" & return & "end mouseUp" into tScript
   set the script of it to tScript
   create stack "xtaTestWork"
   create button "Near" in card 1 of stack "xtaTestWork"
   set the script of it to "on mouseUp" & return & "end mouseUp"
   set the script of stack "xtaTestWork" to "on goThere" & return & "go stack " & quote & "xtaTestOther" & quote & return & "end goThere"
   go stack "xtaTestWork"
   put "goThere" & return & "send " & quote & "mouseUp" & quote & " to button 1" into tCode
   put TestStartServer("200 OK", TestRunOnTheStack("put 1")) into tPort
   TestQueueAnswer "200 OK", TestRunOnTheStack(tCode)
   TestQueueAnswer "200 OK", TestRunOnTheStack(tCode)
   TestQueueAnswer "200 OK", TestAnswer("Done.")
   TestOpenTheWindow "http://127.0.0.1:" & tPort
   put "Go there and click" into field "Prompt" of stack kWindow
   -- (more answers than are asked for: a question too many fails the test,
   -- and does not leave it waiting)
   TestAnswerAsks "session,yes,no,no"
   dispatch "xtaSendPrompt" to stack kMain
   TestDiagnostic sAsked
   TestAssert "the first time it is stopped, unasked", TestToldOfRun(2) contains "mouseUp was stopped on its way to the stack"
   TestAssert "the second time it is asked about", the number of lines of sAsked is 2 and item 2 of line 2 of sAsked contains "It was stopped when it ran without a question" \
         and item 3 of line 2 of sAsked is false
   TestAssert "and runs when the user says so", TestToldOfRun(3) contains "no error" and the cReached of stack "xtaTestOther" is true
   TestDeleteStacks "xtaTestWork,xtaTestOther"
end TestARunThatWasStoppedIsAskedAboutNextTime
