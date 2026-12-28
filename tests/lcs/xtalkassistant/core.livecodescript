script "TestXTalkAssistantCore"
-- OXT-Beyond: tests of the xTalk Assistant plugin's core
-- (ide/Extensions/org.openxtalk.plugin.xtalkassistant/xtalkassistant-core.livecodescript):
-- its JSON reader and writer, the requests and answers of both providers,
-- and whole round trips through libURL to a server of this process that
-- answers as the providers do. No key and no internet are needed.

-- The test server's answer, the request it read, and how long libURL
-- would wait for the answer to it (the socketTimeoutInterval then)
local sResponse, sRequest, sWaitDuring
-- The routed test server (TestStartRoutes): its answers by request line
-- ("GET /api/v1/models"), the request lines it read, one per line, and
-- the body of each, by number
local sRoutes, sRouteLog, sRouteBodies
-- The ports of the test servers that this test started, one per line, so
-- that TestTearDown closes them: the tests run in one process (on Android,
-- every file of the suite in one app), and a server left listening stayed
-- open until the process ended
local sServers

on TestSetup
   local tCore, tLibUrl
   put TestGetIDERepositoryPath() & "/Extensions/org.openxtalk.plugin.xtalkassistant/xtalkassistant-core.livecodescript" into tCore
   start using stack tCore
   if not TestIsInStandalone() then
      put TestGetEngineRepositoryPath() & "/ide-support/revliburl.livecodescript" into tLibUrl
      send "extensionInitialize" to stack tLibUrl
   end if
end TestSetup

on TestTearDown
   get TestStopServers()
end TestTearDown

--------------------------------------------------------------------------------
-- JSON

on TestJsonStringEscapes
   local tText, tJson
   TestAssert "plain text", xtaJsonString("abc") is (quote & "abc" & quote)
   put quote & numToChar(92) & numToChar(10) & numToChar(13) & numToChar(9) & numToChar(1) into tText
   put xtaJsonString(tText) into tJson
   TestDiagnostic tJson
   TestAssert "quote, backslash and control characters escaped", \
         tJson is (quote & numToChar(92) & quote & numToChar(92) & numToChar(92) & \
         numToChar(92) & "n" & numToChar(92) & "r" & numToChar(92) & "t" & \
         numToChar(92) & "u0001" & quote)
   -- A quote with a combining mark after it is still escaped
   put "a" & quote & numToCodepoint(769) & "b" into tText
   TestAssert "quote before a combining mark", xtaJsonText(xtaJsonParse(xtaJsonString(tText))) is tText
   put "caf" & numToCodepoint(233) & " " & numToCodepoint(128512) into tText
   TestAssert "non-ASCII text goes as it is", xtaJsonString(tText) is (quote & tText & quote)
   TestAssert "round trip", xtaJsonText(xtaJsonParse(xtaJsonString(tText))) is tText
end TestJsonStringEscapes

on TestJsonParseValues
   local tJson, tDoc, tList, tB
   put numToChar(92) into tB
   put "{ " & quote & "a" & quote & ": [1, -2.5e3, true, false, null, " & quote & "x" & tB & "n" & tB & quote & "y" & quote & "], " & \
         quote & "b" & quote & ":{" & quote & "c" & quote & ":" & quote & tB & "u00e9" & tB & "ud83d" & tB & "ude00" & quote & "}," & \
         quote & "z" & quote & ":" & quote & quote & "}" into tJson
   put xtaJsonParse(tJson) into tDoc
   TestAssert "an object", xtaJsonType(tDoc) is "object"
   TestAssert "three members", xtaJsonCount(tDoc) is 3
   TestAssert "member order", tDoc["names"][1] is "a" and tDoc["names"][2] is "b" and tDoc["names"][3] is "z"
   put xtaJsonMember(tDoc, "a") into tList
   TestAssert "an array of six", xtaJsonType(tList) is "array" and xtaJsonCount(tList) is 6
   TestAssert "integer", xtaJsonText(xtaJsonItem(tList, 1)) is "1"
   TestAssert "number as written", xtaJsonText(xtaJsonItem(tList, 2)) is "-2.5e3"
   TestAssert "true", xtaJsonType(xtaJsonItem(tList, 3)) is "boolean" and xtaJsonText(xtaJsonItem(tList, 3)) is "true"
   TestAssert "false", xtaJsonText(xtaJsonItem(tList, 4)) is "false"
   TestAssert "null", xtaJsonType(xtaJsonItem(tList, 5)) is "null"
   TestAssert "escapes", xtaJsonText(xtaJsonItem(tList, 6)) is ("x" & numToChar(10) & quote & "y")
   TestAssert "\u escapes and a surrogate pair", \
         xtaJsonText(xtaJsonGet(tDoc, "b/c")) is (numToCodepoint(233) & numToCodepoint(128512))
   TestAssert "empty string", xtaJsonType(xtaJsonMember(tDoc, "z")) is "string" and xtaJsonText(xtaJsonMember(tDoc, "z")) is empty
   TestAssert "path into an array", xtaJsonText(xtaJsonGet(tDoc, "a/6")) is ("x" & numToChar(10) & quote & "y")
   TestAssert "missing member", xtaJsonType(xtaJsonGet(tDoc, "b/nope")) is "missing"
   TestAssert "missing item", xtaJsonType(xtaJsonGet(tDoc, "a/7")) is "missing"
   TestAssert "raw text of a value", xtaJsonRaw(tJson, xtaJsonMember(tDoc, "b")) is \
         ("{" & quote & "c" & quote & ":" & quote & tB & "u00e9" & tB & "ud83d" & tB & "ude00" & quote & "}")
   TestAssert "a lone surrogate", xtaJsonText(xtaJsonParse(quote & tB & "ud83d" & quote)) is numToCodepoint(65533)
   TestAssert "text before and after a long run without escapes", \
         xtaJsonText(xtaJsonParse(quote & "abc" & tB & tB & "def" & quote)) is ("abc" & tB & "def")
end TestJsonParseValues

on TestJsonParseRejects
   local tBad, tCount, tError, tItem
   put "{" & return & "{" & quote & "a" & quote & "}" & return & quote & "abc" & return & "[1,]" & return & \
         "[1 2]" & return & "{" & quote & "a" & quote & ":1,}" & return & "tru" & return & "01" & return & "1." & return & \
         "{" & quote & "a" & quote & ":1} x" & return & quote & numToChar(92) & "q" & quote & return & "[" & return & \
         "{1:2}" & return & quote & numToChar(92) & "u12" & quote into tBad
   put 0 into tCount
   repeat for each line tItem in tBad
      put empty into tError
      try
         get xtaJsonParse(tItem)
      catch tError
      end try
      if tError begins with "xTalk Assistant: the JSON is not valid" then
         add 1 to tCount
      else
         TestDiagnostic "accepted:" && tItem
      end if
   end repeat
   TestAssert "every malformed text refused", tCount is the number of lines of tBad
   put empty into tError
   try
      get xtaJsonParse(empty)
   catch tError
   end try
   TestAssert "empty text refused", tError begins with "xTalk Assistant: the JSON is not valid"
end TestJsonParseRejects

on TestJsonParseLongText
   local tText, tDoc
   repeat 20000
      put "line of text " & quote & "quoted" & quote & numToChar(10) after tText
   end repeat
   put xtaJsonParse("{" & quote & "t" & quote & ":" & xtaJsonString(tText) & "}") into tDoc
   TestAssert "a long string round trip", xtaJsonText(xtaJsonMember(tDoc, "t")) is tText
end TestJsonParseLongText

--------------------------------------------------------------------------------
-- Requests

private function TestTurns
   local tTurns
   put "user" into tTurns[1]["role"]
   put "Write a mouseUp handler" into tTurns[1]["text"]
   put "assistant" into tTurns[2]["role"]
   put empty into tTurns[2]["text"]
   put "assistant" into tTurns[3]["role"]
   put "on mouseUp" & return & "end mouseUp" into tTurns[3]["text"]
   put "user" into tTurns[4]["role"]
   put "Thanks" into tTurns[4]["text"]
   return tTurns
end TestTurns

on TestRequestBodyAnthropic
   local tBody, tDoc, tMessages
   put xtaRequestBody("anthropic", " some-model ", "Be brief.", TestTurns(), empty) into tBody
   TestDiagnostic tBody
   put xtaJsonParse(tBody) into tDoc
   TestAssert "model, trimmed", xtaJsonText(xtaJsonMember(tDoc, "model")) is "some-model"
   TestAssert "max_tokens is a number", xtaJsonType(xtaJsonMember(tDoc, "max_tokens")) is "number"
   TestAssert "max_tokens default", xtaJsonText(xtaJsonMember(tDoc, "max_tokens")) is 16000
   TestAssert "system", xtaJsonText(xtaJsonMember(tDoc, "system")) is "Be brief."
   put xtaJsonMember(tDoc, "messages") into tMessages
   TestAssert "the empty turn is left out", xtaJsonCount(tMessages) is 3
   TestAssert "roles", xtaJsonText(xtaJsonGet(tMessages, "1/role")) is "user" \
         and xtaJsonText(xtaJsonGet(tMessages, "2/role")) is "assistant" \
         and xtaJsonText(xtaJsonGet(tMessages, "3/role")) is "user"
   TestAssert "text with a return", xtaJsonText(xtaJsonGet(tMessages, "2/content")) is ("on mouseUp" & return & "end mouseUp")
   put xtaRequestBody("anthropic", "m", empty, TestTurns(), 1000) into tBody
   put xtaJsonParse(tBody) into tDoc
   TestAssert "max_tokens given", xtaJsonText(xtaJsonMember(tDoc, "max_tokens")) is 1000
   TestAssert "no system when there is none", xtaJsonType(xtaJsonMember(tDoc, "system")) is "missing"
end TestRequestBodyAnthropic

on TestRequestBodyOpenAI
   local tBody, tDoc, tMessages
   put xtaRequestBody("openai", "some-model", "Be brief.", TestTurns(), 1000) into tBody
   TestDiagnostic tBody
   put xtaJsonParse(tBody) into tDoc
   put xtaJsonMember(tDoc, "messages") into tMessages
   TestAssert "the system prompt is the first message", xtaJsonText(xtaJsonGet(tMessages, "1/role")) is "system" \
         and xtaJsonText(xtaJsonGet(tMessages, "1/content")) is "Be brief."
   TestAssert "then the three turns", xtaJsonCount(tMessages) is 4
   TestAssert "the limit as OpenAI's API takes it", xtaJsonText(xtaJsonMember(tDoc, "max_completion_tokens")) is 1000 \
         and xtaJsonType(xtaJsonMember(tDoc, "max_tokens")) is "missing"
   TestAssert "no system member", xtaJsonType(xtaJsonMember(tDoc, "system")) is "missing"
   -- No limit set: none sent, as before; a local server's name for it
   put xtaJsonParse(xtaRequestBody("openai", "some-model", "Be brief.", TestTurns(), empty)) into tDoc
   TestAssert "no limit set, none sent", xtaJsonType(xtaJsonMember(tDoc, "max_completion_tokens")) is "missing" \
         and xtaJsonType(xtaJsonMember(tDoc, "max_tokens")) is "missing"
   put xtaJsonParse(xtaRequestBody("openai", "some-model", "Be brief.", TestTurns(), 500, empty, "max_tokens")) into tDoc
   TestAssert "a local server's", xtaJsonText(xtaJsonMember(tDoc, "max_tokens")) is 500
end TestRequestBodyOpenAI

-- The longest answer a request asks for: what the user set, otherwise
-- Anthropic's default, and none for OpenAI, whose model decides. The
-- default leaves room to think: Anthropic's models think before they
-- answer, the thinking counts toward the limit, and with 0.2.5-rc.4's
-- 4096 a question that built a stack came back empty.
on TestMaxTokens
   TestAssert "anthropic, none set", xtaMaxTokens("anthropic", empty) is 16000
   TestAssert "anthropic, set", xtaMaxTokens("anthropic", 2048) is 2048
   TestAssert "a limit that is not one is none", xtaMaxTokens("anthropic", "lots") is 16000 \
         and xtaMaxTokens("anthropic", 0) is 16000 and xtaMaxTokens("anthropic", -5) is 16000
   TestAssert "openai, none set", xtaMaxTokens("openai", empty) is empty
   TestAssert "openai, set", xtaMaxTokens("openai", 500) is 500
end TestMaxTokens

-- How long a request may go without data: what the user set, otherwise
-- ten minutes, and longer for an answer given more room than Anthropic's
-- libraries would wait ten minutes for, up to an hour
on TestRequestWait
   TestAssert "what the user set", xtaRequestWait(60, 32000) is 60
   TestAssert "ten minutes by default", xtaRequestWait(empty, empty) is 600 and xtaRequestWait(empty, 16000) is 600
   TestAssert "longer for more room", xtaRequestWait(empty, 32000) is 900
   TestAssert "up to an hour", xtaRequestWait(empty, 1000000) is 3600
   TestAssert "a wait that is not one is none", xtaRequestWait("soon", 16000) is 600 and xtaRequestWait(0, 32000) is 900
end TestRequestWait

-- The guide is marked for Anthropic's cache, and the notes after it are not
private function TestSystemParts
   local tSystem
   put "The guide." into tSystem[1]["text"]
   put true into tSystem[1]["cache"]
   put "The notes." into tSystem[2]["text"]
   put false into tSystem[2]["cache"]
   put empty into tSystem[3]["text"]
   return tSystem
end TestSystemParts

on TestRequestBodySystemParts
   local tBody, tDoc, tSystem
   put xtaRequestBody("anthropic", "m", TestSystemParts(), TestTurns(), empty) into tBody
   TestDiagnostic tBody
   put xtaJsonParse(tBody) into tDoc
   put xtaJsonMember(tDoc, "system") into tSystem
   TestAssert "anthropic: the system is two blocks (the empty part is left out)", \
         xtaJsonType(tSystem) is "array" and xtaJsonCount(tSystem) is 2
   TestAssert "anthropic: the guide first, as text", xtaJsonText(xtaJsonGet(tSystem, "1/type")) is "text" \
         and xtaJsonText(xtaJsonGet(tSystem, "1/text")) is "The guide."
   TestAssert "anthropic: the guide is marked for the cache", xtaJsonText(xtaJsonGet(tSystem, "1/cache_control/type")) is "ephemeral"
   TestAssert "anthropic: the notes are not", xtaJsonText(xtaJsonGet(tSystem, "2/text")) is "The notes." \
         and xtaJsonType(xtaJsonGet(tSystem, "2/cache_control")) is "missing"

   put xtaRequestBody("openai", "m", TestSystemParts(), TestTurns(), empty) into tBody
   put xtaJsonParse(tBody) into tDoc
   TestAssert "openai: one system message, the parts joined in order", \
         xtaJsonText(xtaJsonGet(tDoc, "messages/1/content")) is ("The guide." & return & return & "The notes.")
   TestAssert "openai: no cache marks", not (tBody contains "cache_control")

   -- One part that is not to be cached goes as the plain string it always was
   put empty into tSystem
   put "Be brief." into tSystem[1]["text"]
   TestAssert "one part, not cached: as a text", \
         xtaRequestBody("anthropic", "m", tSystem, TestTurns(), empty) is xtaRequestBody("anthropic", "m", "Be brief.", TestTurns(), empty)
end TestRequestBodySystemParts

on TestRequestBodyNeedsModel
   local tError
   try
      get xtaRequestBody("anthropic", "  ", empty, TestTurns(), empty)
   catch tError
   end try
   TestAssert "no model is refused", tError contains "no model"
end TestRequestBodyNeedsModel

-- A question, an answer that asked for two tools, their results (the
-- second failed), the answer after them, and an answer whose call has no
-- result, with an id and arguments no API takes
private function TestToolTurns
   local tTurns
   put "user" into tTurns[1]["role"]
   put "What does put do?" into tTurns[1]["text"]
   put "assistant" into tTurns[2]["role"]
   put "Let me look." into tTurns[2]["text"]
   put "toolu_01" into tTurns[2]["calls"][1]["id"]
   put "lookup_dictionary" into tTurns[2]["calls"][1]["name"]
   put "{" & TestQ("term") & ":" & TestQ("put") & "}" into tTurns[2]["calls"][1]["input"]
   put "toolu_02" into tTurns[2]["calls"][2]["id"]
   put "check_code" into tTurns[2]["calls"][2]["name"]
   put "{" & TestQ("code") & ":" & TestQ("put 1") & "}" into tTurns[2]["calls"][2]["input"]
   put "user" into tTurns[3]["role"]
   put "tools" into tTurns[3]["kind"]
   put "put: places a value" into tTurns[3]["results"][1]["text"]
   put false into tTurns[3]["results"][1]["error"]
   put "does not compile" into tTurns[3]["results"][2]["text"]
   put true into tTurns[3]["results"][2]["error"]
   put "assistant" into tTurns[4]["role"]
   put "It places a value." into tTurns[4]["text"]
   put "user" into tTurns[5]["role"]
   put "And my stack?" into tTurns[5]["text"]
   put "assistant" into tTurns[6]["role"]
   put empty into tTurns[6]["text"]
   put "bad id!" into tTurns[6]["calls"][1]["id"]
   put "read_stack" into tTurns[6]["calls"][1]["name"]
   put "not json" into tTurns[6]["calls"][1]["input"]
   put "user" into tTurns[7]["role"]
   put "Thanks" into tTurns[7]["text"]
   return tTurns
end TestToolTurns

private function TestTools
   local tTools
   put "lookup_dictionary" into tTools[1]["name"]
   put "Looks up the Dictionary." into tTools[1]["description"]
   put "{" & TestQ("type") & ":" & TestQ("object") & "," & TestQ("properties") & ":{" & TestQ("term") & ":{" & TestQ("type") & ":" & TestQ("string") & "}}}" into tTools[1]["schema"]
   put "last_error" into tTools[2]["name"]
   put "The last error." into tTools[2]["description"]
   put "{" & TestQ("type") & ":" & TestQ("object") & "," & TestQ("properties") & ":{}}" into tTools[2]["schema"]
   return tTools
end TestTools

on TestRequestBodyToolsAnthropic
   local tBody, tDoc, tMessages, tTools
   put xtaRequestBody("anthropic", "m", "Be brief.", TestToolTurns(), empty, TestTools()) into tBody
   TestDiagnostic tBody
   put xtaJsonParse(tBody) into tDoc
   put xtaJsonMember(tDoc, "tools") into tTools
   TestAssert "the tools, with their schemas", xtaJsonCount(tTools) is 2 and xtaJsonText(xtaJsonGet(tTools, "1/name")) is "lookup_dictionary" \
         and xtaJsonText(xtaJsonGet(tTools, "1/description")) is "Looks up the Dictionary." \
         and xtaJsonText(xtaJsonGet(tTools, "1/input_schema/properties/term/type")) is "string"
   put xtaJsonMember(tDoc, "messages") into tMessages
   -- The results with no call and the question after them are two user
   -- messages, which Anthropic takes as one
   TestAssert "eight messages", xtaJsonCount(tMessages) is 8
   TestAssert "the answer's text, then its calls", xtaJsonText(xtaJsonGet(tMessages, "2/content/1/type")) is "text" \
         and xtaJsonText(xtaJsonGet(tMessages, "2/content/1/text")) is "Let me look." \
         and xtaJsonText(xtaJsonGet(tMessages, "2/content/2/type")) is "tool_use" \
         and xtaJsonText(xtaJsonGet(tMessages, "2/content/2/id")) is "toolu_01" \
         and xtaJsonText(xtaJsonGet(tMessages, "2/content/2/name")) is "lookup_dictionary" \
         and xtaJsonText(xtaJsonGet(tMessages, "2/content/2/input/term")) is "put" \
         and xtaJsonText(xtaJsonGet(tMessages, "2/content/3/id")) is "toolu_02"
   TestAssert "the results, in a user message", xtaJsonText(xtaJsonGet(tMessages, "3/role")) is "user" \
         and xtaJsonText(xtaJsonGet(tMessages, "3/content/1/type")) is "tool_result" \
         and xtaJsonText(xtaJsonGet(tMessages, "3/content/1/tool_use_id")) is "toolu_01" \
         and xtaJsonText(xtaJsonGet(tMessages, "3/content/1/content")) is "put: places a value" \
         and xtaJsonType(xtaJsonGet(tMessages, "3/content/1/is_error")) is "missing"
   TestAssert "a failed tool is an error", xtaJsonText(xtaJsonGet(tMessages, "3/content/2/tool_use_id")) is "toolu_02" \
         and xtaJsonText(xtaJsonGet(tMessages, "3/content/2/is_error")) is "true"
   TestAssert "the answer after them", xtaJsonText(xtaJsonGet(tMessages, "4/content")) is "It places a value."
   TestAssert "an answer of calls alone has no empty text block", xtaJsonCount(xtaJsonGet(tMessages, "6/content")) is 1 \
         and xtaJsonText(xtaJsonGet(tMessages, "6/content/1/type")) is "tool_use"
   TestAssert "an id no API takes is made from where the call is", xtaJsonText(xtaJsonGet(tMessages, "6/content/1/id")) is "call_6_1" \
         and xtaJsonText(xtaJsonGet(tMessages, "7/content/1/tool_use_id")) is "call_6_1"
   TestAssert "arguments that are not an object are none", xtaJsonType(xtaJsonGet(tMessages, "6/content/1/input")) is "object" \
         and xtaJsonCount(xtaJsonGet(tMessages, "6/content/1/input")) is 0
   TestAssert "a call with no result was not run", xtaJsonText(xtaJsonGet(tMessages, "7/content/1/content")) is "Not run." \
         and xtaJsonText(xtaJsonGet(tMessages, "7/content/1/is_error")) is "true"
   TestAssert "and the question after it", xtaJsonCount(xtaJsonGet(tMessages, "7/content")) is 1 \
         and xtaJsonText(xtaJsonGet(tMessages, "8/role")) is "user" and xtaJsonText(xtaJsonGet(tMessages, "8/content")) is "Thanks"
end TestRequestBodyToolsAnthropic

on TestRequestBodyToolsOpenAI
   local tBody, tDoc, tMessages, tTools, tArguments
   put xtaRequestBody("openai", "m", "Be brief.", TestToolTurns(), empty, TestTools()) into tBody
   TestDiagnostic tBody
   put xtaJsonParse(tBody) into tDoc
   put xtaJsonMember(tDoc, "tools") into tTools
   TestAssert "the tools are functions", xtaJsonText(xtaJsonGet(tTools, "1/type")) is "function" \
         and xtaJsonText(xtaJsonGet(tTools, "1/function/name")) is "lookup_dictionary" \
         and xtaJsonText(xtaJsonGet(tTools, "2/function/parameters/type")) is "object"
   put xtaJsonMember(tDoc, "messages") into tMessages
   -- system, question, answer, two results, answer, question, answer, one result, question
   TestAssert "ten messages", xtaJsonCount(tMessages) is 10
   TestAssert "the answer with its calls", xtaJsonText(xtaJsonGet(tMessages, "3/role")) is "assistant" \
         and xtaJsonText(xtaJsonGet(tMessages, "3/content")) is "Let me look." \
         and xtaJsonText(xtaJsonGet(tMessages, "3/tool_calls/1/id")) is "toolu_01" \
         and xtaJsonText(xtaJsonGet(tMessages, "3/tool_calls/1/type")) is "function" \
         and xtaJsonText(xtaJsonGet(tMessages, "3/tool_calls/1/function/name")) is "lookup_dictionary"
   put xtaJsonText(xtaJsonGet(tMessages, "3/tool_calls/1/function/arguments")) into tArguments
   TestAssert "the arguments are JSON in a string", xtaJsonText(xtaJsonMember(xtaJsonParse(tArguments), "term")) is "put"
   TestAssert "a message for each result", xtaJsonText(xtaJsonGet(tMessages, "4/role")) is "tool" \
         and xtaJsonText(xtaJsonGet(tMessages, "4/tool_call_id")) is "toolu_01" \
         and xtaJsonText(xtaJsonGet(tMessages, "4/content")) is "put: places a value" \
         and xtaJsonText(xtaJsonGet(tMessages, "5/tool_call_id")) is "toolu_02" \
         and xtaJsonText(xtaJsonGet(tMessages, "5/content")) is "Error: does not compile"
   TestAssert "an answer of calls alone has an empty text", xtaJsonType(xtaJsonGet(tMessages, "8/content")) is "string" \
         and xtaJsonText(xtaJsonGet(tMessages, "8/content")) is empty \
         and xtaJsonText(xtaJsonGet(tMessages, "8/tool_calls/1/id")) is "call_6_1"
   TestAssert "a call with no result was not run", xtaJsonText(xtaJsonGet(tMessages, "9/tool_call_id")) is "call_6_1" \
         and xtaJsonText(xtaJsonGet(tMessages, "9/content")) is "Error: Not run."
end TestRequestBodyToolsOpenAI

-- A tool's picture (look_at_card's) goes with its result: in the
-- tool_result for Anthropic, after its text; for OpenAI, whose tool
-- messages take text alone, in a user message after the tool messages
on TestRequestBodyPictures
   local tTurns, tDoc, tMessages
   put TestToolTurns() into tTurns
   put "iVBORw0KGgo=" into tTurns[3]["results"][1]["image"]
   put "image/png" into tTurns[3]["results"][1]["imageType"]
   put xtaJsonParse(xtaRequestBody("anthropic", "m", "Be brief.", tTurns, empty, TestTools())) into tDoc
   put xtaJsonMember(tDoc, "messages") into tMessages
   TestDiagnostic xtaJsonText(xtaJsonGet(tMessages, "3/content/1/content/1/text"))
   TestAssert "Anthropic: the text, then the picture, in the result", \
         xtaJsonText(xtaJsonGet(tMessages, "3/content/1/tool_use_id")) is "toolu_01" \
         and xtaJsonText(xtaJsonGet(tMessages, "3/content/1/content/1/type")) is "text" \
         and xtaJsonText(xtaJsonGet(tMessages, "3/content/1/content/1/text")) is "put: places a value" \
         and xtaJsonText(xtaJsonGet(tMessages, "3/content/1/content/2/type")) is "image" \
         and xtaJsonText(xtaJsonGet(tMessages, "3/content/1/content/2/source/type")) is "base64" \
         and xtaJsonText(xtaJsonGet(tMessages, "3/content/1/content/2/source/media_type")) is "image/png" \
         and xtaJsonText(xtaJsonGet(tMessages, "3/content/1/content/2/source/data")) is "iVBORw0KGgo="
   TestAssert "a result without one is a text, as before", xtaJsonText(xtaJsonGet(tMessages, "3/content/2/content")) is "does not compile" \
         and xtaJsonText(xtaJsonGet(tMessages, "3/content/2/is_error")) is "true"
   TestAssert "no other message", xtaJsonCount(tMessages) is 8
   put xtaJsonParse(xtaRequestBody("openai", "m", "Be brief.", tTurns, empty, TestTools())) into tDoc
   put xtaJsonMember(tDoc, "messages") into tMessages
   -- system, question, answer, two results, the pictures, answer,
   -- question, answer, one result, question
   TestAssert "OpenAI: one message more", xtaJsonCount(tMessages) is 11
   TestAssert "the results stay text", xtaJsonText(xtaJsonGet(tMessages, "4/content")) is "put: places a value" \
         and xtaJsonText(xtaJsonGet(tMessages, "5/role")) is "tool"
   TestAssert "then the pictures, from the user", xtaJsonText(xtaJsonGet(tMessages, "6/role")) is "user" \
         and xtaJsonText(xtaJsonGet(tMessages, "6/content/1/type")) is "text" \
         and xtaJsonText(xtaJsonGet(tMessages, "6/content/2/type")) is "image_url" \
         and xtaJsonText(xtaJsonGet(tMessages, "6/content/2/image_url/url")) is "data:image/png;base64,iVBORw0KGgo="
   TestAssert "and the answer after them", xtaJsonText(xtaJsonGet(tMessages, "7/role")) is "assistant" \
         and xtaJsonText(xtaJsonGet(tMessages, "7/content")) is "It places a value."
end TestRequestBodyPictures

-- A server with no tools is sent the conversation without calls or results
on TestRequestBodyWithoutTools
   local tDoc, tMessages
   put xtaJsonParse(xtaRequestBody("anthropic", "m", empty, TestToolTurns(), empty, empty)) into tDoc
   TestAssert "no tools", xtaJsonType(xtaJsonMember(tDoc, "tools")) is "missing"
   put xtaJsonMember(tDoc, "messages") into tMessages
   TestAssert "the texts alone", xtaJsonCount(tMessages) is 5 \
         and xtaJsonText(xtaJsonGet(tMessages, "2/content")) is "Let me look." \
         and xtaJsonText(xtaJsonGet(tMessages, "3/content")) is "It places a value." \
         and xtaJsonText(xtaJsonGet(tMessages, "5/content")) is "Thanks"
   TestAssert "and the same as before there were tools", \
         xtaRequestBody("anthropic", "m", "Be brief.", TestTurns(), empty, empty) is xtaRequestBody("anthropic", "m", "Be brief.", TestTurns(), empty)
end TestRequestBodyWithoutTools

on TestRequestBodyToolWithoutSchema
   local tTools, tError
   put TestTools() into tTools
   put "not json" into tTools[2]["schema"]
   try
      get xtaRequestBody("anthropic", "m", empty, TestTurns(), empty, tTools)
   catch tError
   end try
   TestAssert "a tool with no schema is refused", tError contains "last_error" and tError contains "schema"
end TestRequestBodyToolWithoutSchema

on TestRequestHeaders
   local tHeaders, tError
   put xtaRequestHeaders("anthropic", " sk-test ") into tHeaders
   TestDiagnostic tHeaders
   TestAssert "anthropic key", "x-api-key: sk-test" is among the lines of tHeaders
   TestAssert "anthropic version", "anthropic-version: 2023-06-01" is among the lines of tHeaders
   TestAssert "JSON", "Content-Type: application/json" is among the lines of tHeaders
   put xtaRequestHeaders("openai", "sk-test") into tHeaders
   TestAssert "openai bearer", "Authorization: Bearer sk-test" is among the lines of tHeaders
   TestAssert "no anthropic header for openai", not (tHeaders contains "x-api-key")
   put xtaRequestHeaders("openai", empty) into tHeaders
   TestAssert "no key, no Authorization line", not (tHeaders contains "Authorization")
   try
      get xtaRequestHeaders("openai", "sk" & numToChar(10) & "X-Evil: 1")
   catch tError
   end try
   TestAssert "a key with a line break is refused", tError contains "line break"
end TestRequestHeaders

on TestUrls
   TestAssert "anthropic default", xtaRequestUrl("anthropic", empty) is "https://api.anthropic.com/v1/messages"
   TestAssert "openai default", xtaRequestUrl("openai", empty) is "https://api.openai.com/v1/chat/completions"
   TestAssert "a base URL with a slash", xtaRequestUrl("openai", "http://localhost:11434/v1/") is "http://localhost:11434/v1/chat/completions"
   TestAssert "anthropic models", xtaModelsUrl("anthropic", empty) is "https://api.anthropic.com/v1/models?limit=100"
   TestAssert "openai models", xtaModelsUrl("openai", "https://example.org/v1") is "https://example.org/v1/models"
   TestAssert "unknown provider", xtaRequestUrl("nope", empty) is empty
end TestUrls

--------------------------------------------------------------------------------
-- Answers

private function TestQ pText
   return quote & pText & quote
end TestQ

on TestParseReplyAnthropic
   local tBody, tReply
   put "{" & TestQ("id") & ":" & TestQ("msg_1") & "," & TestQ("type") & ":" & TestQ("message") & "," & \
         TestQ("content") & ":[{" & TestQ("type") & ":" & TestQ("text") & "," & TestQ("text") & ":" & TestQ("Here it is:") & "}," & \
         "{" & TestQ("type") & ":" & TestQ("tool_use") & "," & TestQ("id") & ":" & TestQ("t1") & "," & TestQ("name") & ":" & TestQ("x") & "," & TestQ("input") & ":{}}," & \
         "{" & TestQ("type") & ":" & TestQ("text") & "," & TestQ("text") & ":" & TestQ(" done") & "}]," & \
         TestQ("stop_reason") & ":" & TestQ("end_turn") & "," & \
         TestQ("usage") & ":{" & TestQ("input_tokens") & ":12," & TestQ("output_tokens") & ":34}}" into tBody
   put xtaParseReply("anthropic", 200, tBody) into tReply
   TestAssert "ok", tReply["ok"] is true
   TestAssert "the text parts, in order", tReply["text"] is "Here it is: done"
   TestAssert "stop reason", tReply["stop"] is "end_turn"
   TestAssert "tokens", tReply["inputTokens"] is 12 and tReply["outputTokens"] is 34

   put "{" & TestQ("type") & ":" & TestQ("error") & "," & TestQ("error") & ":{" & TestQ("type") & ":" & TestQ("authentication_error") & "," & TestQ("message") & ":" & TestQ("invalid x-api-key") & "}}" into tBody
   put xtaParseReply("anthropic", 401, tBody) into tReply
   TestAssert "an error is not ok", tReply["ok"] is false
   TestAssert "the key was refused", line 1 of tReply["error"] contains "API key"
   TestAssert "the provider's message", line 2 of tReply["error"] is "invalid x-api-key"

   put xtaParseReply("anthropic", 200, "<html>proxy</html>") into tReply
   TestAssert "an answer that is not JSON", tReply["ok"] is false and tReply["error"] contains "not JSON"
   put xtaParseReply("anthropic", 502, "Bad Gateway") into tReply
   TestAssert "an error status without JSON", tReply["ok"] is false and tReply["error"] contains "502" and tReply["error"] contains "Bad Gateway"
   put xtaParseReply("anthropic", empty, empty) into tReply
   TestAssert "no answer", tReply["ok"] is false and tReply["error"] is not empty
end TestParseReplyAnthropic

-- An answer Anthropic stopped on safety grounds: what was said before
-- it, and the kind of request it was taken for when Anthropic says (its
-- stop_details can be null, or the answer empty)
on TestParseReplyRefusal
   local tBody, tReply
   put "{" & TestQ("content") & ":[{" & TestQ("type") & ":" & TestQ("text") & "," & TestQ("text") & ":" & TestQ("Sure") & "}]," & \
         TestQ("stop_reason") & ":" & TestQ("refusal") & "," & TestQ("stop_details") & ":{" & TestQ("type") & ":" & TestQ("refusal") & "," & \
         TestQ("category") & ":" & TestQ("cyber") & "," & TestQ("explanation") & ":" & TestQ("Declined.") & "}}" into tBody
   put xtaParseReply("anthropic", 200, tBody) into tReply
   TestAssert "an answer", tReply["ok"] is true and tReply["text"] is "Sure"
   TestAssert "stopped as a refusal", tReply["stop"] is "refusal"
   TestAssert "of its category", tReply["category"] is "cyber"
   put "{" & TestQ("content") & ":[]," & TestQ("stop_reason") & ":" & TestQ("refusal") & "," & TestQ("stop_details") & ":null}" into tBody
   put xtaParseReply("anthropic", 200, tBody) into tReply
   TestAssert "an empty one, with no details", tReply["ok"] is true and tReply["stop"] is "refusal" \
         and tReply["category"] is empty and tReply["text"] is empty
   put "{" & TestQ("content") & ":[{" & TestQ("type") & ":" & TestQ("text") & "," & TestQ("text") & ":" & TestQ("Hi") & "}]," & \
         TestQ("stop_reason") & ":" & TestQ("end_turn") & "}" into tBody
   put xtaParseReply("anthropic", 200, tBody) into tReply
   TestAssert "an answer that was not stopped has none", tReply["stop"] is "end_turn" and tReply["category"] is empty
end TestParseReplyRefusal

on TestParseReplyCachedTokens
   local tBody, tReply
   put "{" & TestQ("content") & ":[{" & TestQ("type") & ":" & TestQ("text") & "," & TestQ("text") & ":" & TestQ("x") & "}]," & \
         TestQ("usage") & ":{" & TestQ("input_tokens") & ":12," & TestQ("cache_read_input_tokens") & ":3000," & \
         TestQ("output_tokens") & ":34}}" into tBody
   put xtaParseReply("anthropic", 200, tBody) into tReply
   -- (Anthropic's input_tokens leaves out what it read from its cache: the
   -- input is both. Up to 0.2.9 inputTokens was the 12 alone.)
   TestAssert "anthropic: read from the cache", tReply["cachedTokens"] is 3000 and tReply["inputTokens"] is 3012
   put "{" & TestQ("choices") & ":[{" & TestQ("message") & ":{" & TestQ("content") & ":" & TestQ("x") & "}}]," & \
         TestQ("usage") & ":{" & TestQ("prompt_tokens") & ":2000," & TestQ("completion_tokens") & ":7," & \
         TestQ("prompt_tokens_details") & ":{" & TestQ("cached_tokens") & ":1024}}}" into tBody
   put xtaParseReply("openai", 200, tBody) into tReply
   TestAssert "openai: read from the cache", tReply["cachedTokens"] is 1024 and tReply["inputTokens"] is 2000
end TestParseReplyCachedTokens

on TestParseReplyOpenAI
   local tBody, tReply
   put "{" & TestQ("choices") & ":[{" & TestQ("index") & ":0," & TestQ("message") & ":{" & TestQ("role") & ":" & TestQ("assistant") & "," & \
         TestQ("content") & ":" & TestQ("Hello") & "}," & TestQ("finish_reason") & ":" & TestQ("stop") & "}]," & \
         TestQ("usage") & ":{" & TestQ("prompt_tokens") & ":5," & TestQ("completion_tokens") & ":7}}" into tBody
   put xtaParseReply("openai", 200, tBody) into tReply
   TestAssert "ok", tReply["ok"] is true
   TestAssert "text", tReply["text"] is "Hello"
   TestAssert "finish reason", tReply["stop"] is "stop"
   TestAssert "tokens", tReply["inputTokens"] is 5 and tReply["outputTokens"] is 7

   put "{" & TestQ("error") & ":{" & TestQ("message") & ":" & TestQ("Incorrect API key provided") & "," & TestQ("type") & ":" & TestQ("invalid_request_error") & "}}" into tBody
   put xtaParseReply("openai", 401, tBody) into tReply
   TestAssert "error message", tReply["ok"] is false and line 2 of tReply["error"] is "Incorrect API key provided"
   put "{" & TestQ("error") & ":" & TestQ("model not found") & "}" into tBody
   put xtaParseReply("openai", 404, tBody) into tReply
   TestAssert "an error as a plain string", tReply["ok"] is false and line 2 of tReply["error"] is "model not found"
   put xtaParseReply("openai", 200, "{" & TestQ("choices") & ":[]}") into tReply
   TestAssert "no message", tReply["ok"] is false
end TestParseReplyOpenAI

-- A local model's thinking, written in its answer, is not shown; a tag
-- anywhere but at the start is the answer's own
on TestWithoutThinking
   local tBody, tReply
   TestAssert "an answer without thinking is as it was", xtaWithoutThinking("Hello" & return & "there") is ("Hello" & return & "there")
   TestAssert "the thinking goes", xtaWithoutThinking("<think>" & return & "They want a loop." & return & "</think>" & return & return & "Use repeat.") is "Use repeat."
   TestAssert "after white space too", xtaWithoutThinking(space & return & "<think>x</think>Answer") is "Answer"
   TestAssert "with code drafted in it", xtaWithoutThinking("<think>```" & return & "put 1" & return & "```</think>" & return & "Done.") is "Done."
   TestAssert "thinking that never closes leaves nothing", xtaWithoutThinking("<think>" & return & "Let me see") is empty
   TestAssert "a tag later on stays", xtaWithoutThinking("Qwen writes <think>...</think> first.") is "Qwen writes <think>...</think> first."
   TestAssert "a closing tag alone stays", xtaWithoutThinking("Close it with </think>.") is "Close it with </think>."
   TestAssert "nothing is nothing", xtaWithoutThinking(empty) is empty
   put "{" & TestQ("choices") & ":[{" & TestQ("message") & ":{" & TestQ("role") & ":" & TestQ("assistant") & "," & \
         TestQ("content") & ":" & TestQ("<think>\nHmm.\n</think>\n\nHello") & "}," & TestQ("finish_reason") & ":" & TestQ("stop") & "}]}" into tBody
   put xtaParseReply("openai", 200, tBody) into tReply
   TestAssert "an OpenAI-style answer is read without it", tReply["ok"] is true and tReply["text"] is "Hello"
end TestWithoutThinking

-- What a server of the user's own is told to try
on TestLocalServerHint
   local tHint
   TestAssert "the local servers", line 1 to 2 of xtaLocalServers() is ("LM Studio" & tab & "http://localhost:1234/v1" & return & "Ollama" & tab & "http://localhost:11434/v1")
   TestAssert "and the others", ("llama.cpp" & tab & "http://localhost:8080/v1") is among the lines of xtaLocalServers() \
         and ("Jan" & tab & "http://localhost:1337/v1") is among the lines of xtaLocalServers()
   TestAssert "nothing for the providers' own", xtaLocalServerHint(empty, empty, "The server could not be reached: error") is empty
   put xtaLocalServerHint("http://localhost:1234/v1", empty, "The server could not be reached: error Connection refused") into tHint
   TestDiagnostic tHint
   TestAssert "a server that is not running", tHint begins with "Is the server running?" and tHint contains "LM Studio"
   put xtaLocalServerHint("http://localhost:1234/v1", 400, "The provider answered with an error (400)." & return & \
         "Trying to keep the first 9000 tokens when context the overflows. However, the model is loaded with context length of only 4096 tokens") into tHint
   TestAssert "a context too short", tHint contains "context is too short" and tHint contains "Short guide"
   TestAssert "never says tool (xtaToolsRefused)", not (tHint contains "tool")
   TestAssert "nothing for another error", xtaLocalServerHint("http://localhost:1234/v1", 404, "The provider has no such address or model (404).") is empty
end TestLocalServerHint

-- The online services: a name, a base URL on https and a page for a key
-- each, and no name the start of another's (Services matches by name)
on TestOnlineServices
   local tLine, tNames, tOk
   put true into tOk
   set the itemDelimiter to tab
   repeat for each line tLine in xtaOnlineServices()
      if the number of items of tLine is not 3 or not (item 2 of tLine begins with "https://") \
            or not (item 3 of tLine begins with "https://") or item 1 of tLine is among the lines of tNames then
         TestDiagnostic tLine
         put false into tOk
      end if
      put item 1 of tLine & return after tNames
   end repeat
   TestAssert "each has a name, a base URL and a key page", tOk
   TestAssert "OpenRouter's", line 1 of xtaOnlineServices() is ("OpenRouter" & tab & "https://openrouter.ai/api/v1" & tab & "https://openrouter.ai/keys")
   TestAssert "ten of them", the number of lines of xtaOnlineServices() is 10
end TestOnlineServices

on TestParseReplyToolCalls
   local tInput, tBody, tReply
   put "{" & TestQ("term") & ": " & TestQ("put") & ", " & TestQ("n") & ": [1, 2.5]}" into tInput
   put "{" & TestQ("content") & ":[{" & TestQ("type") & ":" & TestQ("text") & "," & TestQ("text") & ":" & TestQ("Let me look.") & "}," & \
         "{" & TestQ("type") & ":" & TestQ("tool_use") & "," & TestQ("id") & ":" & TestQ("toolu_01") & "," & TestQ("name") & ":" & TestQ("lookup_dictionary") & "," & \
         TestQ("input") & ":" & tInput & "}," & \
         "{" & TestQ("type") & ":" & TestQ("tool_use") & "," & TestQ("id") & ":" & TestQ("toolu_02") & "," & TestQ("name") & ":" & TestQ("last_error") & "," & \
         TestQ("input") & ":{}}]," & TestQ("stop_reason") & ":" & TestQ("tool_use") & "}" into tBody
   put xtaParseReply("anthropic", 200, tBody) into tReply
   TestAssert "anthropic: ok, with its text", tReply["ok"] is true and tReply["text"] is "Let me look." and tReply["stop"] is "tool_use"
   TestAssert "anthropic: two calls", the number of elements of tReply["calls"] is 2
   TestAssert "anthropic: the first", tReply["calls"][1]["id"] is "toolu_01" and tReply["calls"][1]["name"] is "lookup_dictionary"
   TestAssert "anthropic: its arguments exactly as they came", tReply["calls"][1]["input"] is tInput
   TestAssert "anthropic: the second", tReply["calls"][2]["name"] is "last_error" and tReply["calls"][2]["input"] is "{}"
   TestAssert "the status", tReply["status"] is 200

   put "{" & TestQ("choices") & ":[{" & TestQ("message") & ":{" & TestQ("role") & ":" & TestQ("assistant") & "," & TestQ("content") & ":null," & \
         TestQ("tool_calls") & ":[{" & TestQ("id") & ":" & TestQ("call_1") & "," & TestQ("type") & ":" & TestQ("function") & "," & \
         TestQ("function") & ":{" & TestQ("name") & ":" & TestQ("check_code") & "," & TestQ("arguments") & ":" & \
         xtaJsonString("{" & TestQ("code") & ":" & TestQ("beep") & "}") & "}}," & \
         "{" & TestQ("id") & ":" & TestQ("call_2") & "," & TestQ("type") & ":" & TestQ("function") & "," & \
         TestQ("function") & ":{" & TestQ("name") & ":" & TestQ("read_stack") & "," & TestQ("arguments") & ":{" & TestQ("id") & ":1004}}}]}," & \
         TestQ("finish_reason") & ":" & TestQ("tool_calls") & "}]}" into tBody
   TestDiagnostic tBody
   put xtaParseReply("openai", 200, tBody) into tReply
   TestAssert "openai: ok, with no text", tReply["ok"] is true and tReply["text"] is empty and tReply["stop"] is "tool_calls"
   TestAssert "openai: two calls", the number of elements of tReply["calls"] is 2
   TestAssert "openai: the arguments from their string", tReply["calls"][1]["id"] is "call_1" and tReply["calls"][1]["name"] is "check_code" \
         and xtaJsonText(xtaJsonMember(xtaJsonParse(tReply["calls"][1]["input"]), "code")) is "beep"
   TestAssert "openai: or sent as an object", tReply["calls"][2]["input"] is ("{" & TestQ("id") & ":1004}")

   put xtaParseReply("anthropic", 400, "{" & TestQ("error") & ":{" & TestQ("message") & ":" & TestQ("bad") & "}}") into tReply
   TestAssert "an error keeps its status", tReply["ok"] is false and tReply["status"] is 400
end TestParseReplyToolCalls

on TestParseModels
   local tBody, tResult
   put "{" & TestQ("data") & ":[{" & TestQ("id") & ":" & TestQ("model-a") & "},{" & TestQ("id") & ":" & TestQ("model-b") & "}]," & TestQ("has_more") & ":false}" into tBody
   put xtaParseModels("anthropic", 200, tBody) into tResult
   TestAssert "two models", tResult["models"] is ("model-a" & return & "model-b")
   TestAssert "the default is the first listed, without a Sonnet", tResult["default"] is "model-a"
   put xtaParseModels("openai", 200, "{" & TestQ("data") & ":[]}") into tResult
   TestAssert "none", tResult["error"] is not empty
   -- OpenAI's list, in no order, with when each model was made
   put "{" & TestQ("data") & ":[" & TestModelEntry("text-embedding-3-small", 1705948997) & "," & \
         TestModelEntry("gpt-5.1", 1762000000) & "," & TestModelEntry("gpt-4o", 1715367049) & "," & \
         TestModelEntry("gpt-5.2-mini", 1765000000) & "," & TestModelEntry("tts-1", 1681940951) & "]}" into tBody
   put xtaParseModels("openai", 200, tBody) into tResult
   TestAssert "OpenAI: every model is listed", the number of lines of tResult["models"] is 5
   TestAssert "OpenAI: the newest that is just gpt- and a version", tResult["default"] is "gpt-5.1"
end TestParseModels

-- The model the window begins with when the user has chosen none: a family,
-- never a name built in
on TestDefaultModel
   local tCreated
   TestAssert "Anthropic: the newest Sonnet (its list is newest first)", \
         xtaDefaultModel("anthropic", "claude-opus-9" & return & "claude-sonnet-9" & return & "claude-haiku-9" & return & "claude-sonnet-8", tCreated) is "claude-sonnet-9"
   TestAssert "Anthropic: else the first listed", \
         xtaDefaultModel("anthropic", "claude-opus-9" & return & "claude-haiku-9", tCreated) is "claude-opus-9"
   put 300 into tCreated["gpt-4o"]
   put 200 into tCreated["gpt-5"]
   put 400 into tCreated["gpt-5-mini"]
   put 100 into tCreated["o3"]
   TestAssert "OpenAI: the newest gpt- and a version, not a mini", \
         xtaDefaultModel("openai", "o3" & return & "gpt-5" & return & "gpt-5-mini" & return & "gpt-4o", tCreated) is "gpt-4o"
   TestAssert "a local server: the first listed", \
         xtaDefaultModel("openai", "llama3.2:latest" & return & "qwen2.5-coder:7b", tCreated) is "llama3.2:latest"
   TestAssert "OpenAI without the dates: the first gpt- and a version", \
         xtaDefaultModel("openai", "whisper-1" & return & "gpt-4.1" & return & "gpt-5", empty) is "gpt-4.1"
   TestAssert "OpenAI: its suggested model first, when it lists it", \
         xtaDefaultModel("openai", "gpt-6-astra" & return & "gpt-5" & return & "gpt-6.1-sol", tCreated) is "gpt-6.1-sol"
   TestAssert "a local server: not a model that only makes embeddings (LM Studio comes with one)", \
         xtaDefaultModel("openai", "text-embedding-nomic-embed-text-v1.5" & return & "qwen/qwen3-coder-30b", empty) is "qwen/qwen3-coder-30b"
   TestAssert "a local server with nothing else: the first listed", \
         xtaDefaultModel("openai", "text-embedding-nomic-embed-text-v1.5", empty) is "text-embedding-nomic-embed-text-v1.5"
end TestDefaultModel

-- The model menu: the providers' current recommendations before the list
-- has come, then those it lists first and the rest in order
on TestModelMenu
   TestAssert "Anthropic's, before its list", xtaModelMenu("anthropic", empty) is \
         ("claude-sonnet-5-6" & return & "claude-opus-5-6" & return & "claude-haiku-5-5" & return & "claude-fable-5-2")
   TestAssert "OpenAI's", xtaModelMenu("openai", empty) is ("gpt-6.1-sol" & return & "gpt-6-astra" & return & "gpt-6-luna")
   -- (Anthropic's list is no longer ordered by the suggestions, which
   -- grow old, but by its own: family by family, in the list's order,
   -- which is newest first; TestModelMenuFromTheList has the rest)
   TestAssert "Anthropic's list by family, each in the list's order, then the rest sorted", \
         xtaModelMenu("anthropic", "claude-opus-5-5" & return & "claude-opus-5" & return & "zeta" & return & "claude-haiku-4-5" & return & "claude-sonnet-5-5" & return & "alpha") is \
         ("claude-sonnet-5-5" & return & "claude-opus-5-5" & return & "claude-opus-5" & return & "claude-haiku-4-5" & return & "alpha" & return & "zeta")
   TestAssert "a local server's list, sorted", xtaModelMenu("openai", "qwen2.5-coder:7b" & return & "llama3.2:latest") is \
         ("llama3.2:latest" & return & "qwen2.5-coder:7b")
   TestAssert "Anthropic's default model is listed first", line 1 of xtaSuggestedModels("anthropic") is \
         xtaDefaultModel("anthropic", xtaSuggestedModels("anthropic"), empty)
end TestModelMenu

private function TestModelEntry pId, pCreated
   return "{" & TestQ("id") & ":" & TestQ(pId) & "," & TestQ("object") & ":" & TestQ("model") & "," & TestQ("created") & ":" & pCreated & "}"
end TestModelEntry

on TestCodeBlocks
   local tText, tBlocks
   put "Put this in the button:" & return & "```livecodescript" & return & "on mouseUp" & return & return & "   beep" & return & "end mouseUp" & return & "```" & return & \
         "and then" & return & "  ``` " & return & "put 1" & return & "```" & return & "```lcs" & return & "unclosed" into tText
   put xtaCodeBlocks(tText) into tBlocks
   TestAssert "three blocks", the number of elements of tBlocks is 3
   TestAssert "language", tBlocks[1]["lang"] is "livecodescript"
   TestAssert "code with an empty line", tBlocks[1]["code"] is ("on mouseUp" & return & return & "   beep" & return & "end mouseUp")
   TestAssert "no language", tBlocks[2]["lang"] is empty and tBlocks[2]["code"] is "put 1"
   TestAssert "an unclosed block", tBlocks[3]["lang"] is "lcs" and tBlocks[3]["code"] is "unclosed"
end TestCodeBlocks

on TestXTalkBlocks
   local tBlocks, tXTalk
   put "livecodescript" into tBlocks[1]["lang"]
   put "on a" & return & "end a" into tBlocks[1]["code"]
   put "python" into tBlocks[2]["lang"]
   put "print(1)" into tBlocks[2]["code"]
   put empty into tBlocks[3]["lang"]
   put "put 1" into tBlocks[3]["code"]
   put "memory" into tBlocks[4]["lang"]
   put "you: x" into tBlocks[4]["code"]
   put "LiveCode" into tBlocks[5]["lang"]
   put "beep" into tBlocks[5]["code"]
   put "lcs" into tBlocks[6]["lang"]
   put "  " into tBlocks[6]["code"]
   put xtaXTalkBlocks(tBlocks) into tXTalk
   TestAssert "three xTalk blocks", the number of elements of tXTalk is 3
   TestAssert "in their order", tXTalk[1]["code"] is ("on a" & return & "end a") and tXTalk[2]["code"] is "put 1" \
         and tXTalk[3]["code"] is "beep"
   TestAssert "LiveCode Builder is not xTalk", not xtaIsXTalkLang("livecodebuilder")
   TestAssert "nor a shell", not xtaIsXTalkLang("sh")
   TestAssert "a block with no language is", xtaIsXTalkLang(empty)
end TestXTalkBlocks

--------------------------------------------------------------------------------
-- Checking code

on TestCheckScriptCompiles
   local tCheck
   put xtaCheckScript("local sCount" & return & "-- counts" & return & "on mouseUp pButton" & return & \
         "   local tName" & return & "   put pButton into tName" & return & "   add 1 to sCount" & return & \
         "   repeat with i = 1 to 3" & return & "   end repeat" & return & "end mouseUp", empty) into tCheck
   TestDiagnostic tCheck["issues"]
   TestAssert "whole handlers that compile", tCheck["ok"] is true and tCheck["issues"] is empty
   put xtaCheckScript("put 1 into tX" & return & "answer tX", empty) into tCheck
   TestAssert "statements for the Message Box", tCheck["ok"] is true
   put xtaCheckScript("script " & quote & "MyLib" & quote & return & "on a" & return & "end a", empty) into tCheck
   TestAssert "a script-only stack's first line", tCheck["ok"] is true
   put xtaCheckScript("on a" & return & "   local tX" & return & "   put " & quote & "-- # // not comments" & quote & " into tX" & return & "end a", empty) into tCheck
   TestDiagnostic tCheck["issues"]
   TestAssert "comment marks inside a string", tCheck["ok"] is true
end TestCheckScriptCompiles

on TestCheckScriptCompileErrors
   local tCheck
   put xtaCheckScript("on mouseUp" & return & "   put 1 inot tX" & return & "end mouseUp", empty) into tCheck
   TestDiagnostic tCheck["issues"]
   TestAssert "a compile error", tCheck["ok"] is false
   TestAssert "with its line and column", line 1 of tCheck["issues"] begins with "line 2, column 8:"
   TestAssert "and what is wrong (the message, or in a standalone its number)", line 1 of tCheck["issues"] contains "302"
   TestAssert "near what", line 1 of tCheck["issues"] contains (quote & "inot" & quote)
   put xtaCheckScript("beep" & return & "put 1 inot tX", empty) into tCheck
   TestDiagnostic tCheck["issues"]
   TestAssert "the line of a statement, counted in the block", line 1 of tCheck["issues"] begins with "line 2,"
   put xtaCheckScript("on a" & return & "   refreshList()" & return & "end a", empty) into tCheck
   TestAssert "a command called with brackets (engine note 3.3)", tCheck["ok"] is false
   put xtaCheckScript("function a" & return & "   return 1" & return & "end b", empty) into tCheck
   TestAssert "an end that does not match", tCheck["ok"] is false
end TestCheckScriptCompileErrors

-- A name, a path or code in a question to the user is somebody else's, and
-- cannot pass for the question's own words
on TestWhatIsShownInAQuestion
   local tMark, tCode, tText, tPath
   put numToCodepoint(65533) into tMark
   put "a" & return & "b" & tab & "c" into tText
   TestAssert "returns and tabs stay", xtaShownText(tText) is tText
   repeat for each item tCode in "11,12,13,27,133,8232,8233,8206,8207,8234,8238,8294,8297"
      TestAssert "character" && tCode && "is seen", xtaShownText("ab" & numToCodepoint(tCode) & "cd") is ("ab" & tMark & "cd")
   end repeat
   put numToCodepoint(233) & numToCodepoint(26085) & numToCodepoint(128512) into tText
   TestAssert "letters of any script stay", xtaShownText(tText) is tText
   TestAssert "a path is on one line", xtaShownPath("/a/b" & return & "Yes, open it") is ("/a/b" & tMark & "Yes, open it")
   put "/start" into tPath
   repeat 100 times
      put "/a long folder name" after tPath
   end repeat
   put "/end.livecode" after tPath
   put xtaShownPath(tPath) into tText
   TestAssert "a very long one has its beginning and its end", the number of chars of tText < 420 and tText begins with "/start/" and tText ends with "/end.livecode" and tText contains " [...] "
end TestWhatIsShownInAQuestion

-- What is written in a text over several lines (OXT-Beyond's three quotes)
-- is no code: its lines are made empty, and no other
on TestTheTextsOfAScriptAreNoCode
   local tCode, tOut
   put "on one|  put ```|on two /* |end one|  ``` & ```|text|``` into x|end one|-- ```|on three|end three" into tCode
   replace "|" with return in tCode
   replace "`" with quote in tCode
   put xtaWithoutTexts(tCode) into tOut
   TestDiagnostic tOut
   TestAssert "its lines stay as many", the number of lines of tOut is the number of lines of tCode
   TestAssert "what is in the texts is gone", line 3 of tOut is empty and line 4 of tOut is empty and line 6 of tOut is empty
   TestAssert "the code is not", line 1 of tOut is "on one" and line 8 of tOut is "end one" and line 9 to 11 of tOut is line 9 to 11 of tCode
   TestAssert "a script without any is the same", xtaWithoutTexts("on one" & return & "end one") is ("on one" & return & "end one")
end TestTheTextsOfAScriptAreNoCode

-- For who compares two scripts: whether it compiles, how many statements
-- are outside any handler, and what is declared there, by line
on TestACheckSaysWhatIsOutsideTheHandlers
   local tScript, tCheck
   put "local sOne, sTwo|constant kC = 1||on one|  local tX|  put sOne into tX|end one||put 1 into x|global gD" into tScript
   replace "|" with return in tScript
   put xtaCheckScript(tScript, empty) into tCheck
   TestDiagnostic tCheck["topLines"]
   TestAssert "it compiles", tCheck["compiles"] is true
   TestAssert "one statement", tCheck["statements"] is 1
   TestAssert "the names and their lines", word 1 to -1 of tCheck["topLines"] is ("sOne" & tab & 1 & return & "sTwo" & tab & 1 & return & "kC" & tab & 2 & return & "gD" & tab & 10)
   put xtaCheckScript("on one" & return & "put" & return & "end one", empty) into tCheck
   TestAssert "one that does not", tCheck["compiles"] is false
end TestACheckSaysWhatIsOutsideTheHandlers

on TestCheckScriptWhatTheEngineDoesNotSay
   local tCheck
   put xtaCheckScript("on a" & return & "end a" & return & "put 1 into tX" & return & "on b" & return & "end b", empty) into tCheck
   TestDiagnostic tCheck["issues"]
   TestAssert "a line outside any handler", tCheck["ok"] is false and tCheck["issues"] contains "line 3: this line is outside any handler"
   put xtaCheckScript("on a" & return & "end a" & return & "command a" & return & "end a" & return & "function a" & return & "end a", empty) into tCheck
   TestDiagnostic tCheck["issues"]
   TestAssert "a handler defined twice", tCheck["ok"] is false and tCheck["issues"] contains "line 3: the command handler a is defined twice (also at line 1)"
   TestAssert "a function of the same name is not a duplicate", the number of lines of tCheck["issues"] is 1
   put xtaCheckScript("on a" & return & "   answer " & numToCodepoint(8220) & "hi" & numToCodepoint(8221) & return & "end a", empty) into tCheck
   TestDiagnostic tCheck["issues"]
   TestAssert "curly quotes (engine note 1.4)", tCheck["ok"] is false and tCheck["issues"] contains "line 2: curly quotes"
   put xtaCheckScript("on a" & return & "/* on b" & return & "end b */" & return & "end a" & return & "on b" & return & "end b", empty) into tCheck
   TestAssert "a handler in a comment is not a handler", tCheck["ok"] is true
   -- OXT-Beyond: the lines of a multi-line text are text, not code
   local tQuotes
   put quote & quote & quote into tQuotes
   put xtaCheckScript("on a" & return & "   local tText" & return & "   put " & tQuotes & return & "   end a" & return & "   on b" & return & \
         "   " & numToCodepoint(8220) & "hi" & numToCodepoint(8221) & return & "   " & tQuotes & " into tText" & return & \
         "   put tText" & return & "end a" & return & "on b" & return & "end b", empty) into tCheck
   TestDiagnostic tCheck["issues"]
   TestAssert "a handler in a multi-line text is not a handler", tCheck["ok"] is true
   put xtaCheckScript("on a" & return & "   local tText" & return & "   put " & tQuotes & return & "   x" & return & \
         "   " & tQuotes & " & " & tQuotes & return & "   end a" & return & "   on b" & return & "   " & tQuotes & \
         " into tText" & return & "end a" & return & "on b" & return & "end b", empty) into tCheck
   TestDiagnostic tCheck["issues"]
   TestAssert "a text a closer's line opens is text too", tCheck["ok"] is true
   put xtaCheckScript("on a" & return & "end a" & return & "put " & tQuotes & return & "  text" & return & "  " & tQuotes & " into tX" & \
         return & "on b" & return & "end b", empty) into tCheck
   TestDiagnostic tCheck["issues"]
   TestAssert "a text outside any handler is one line outside it", tCheck["ok"] is false and \
         tCheck["issues"] contains "line 3: this line is outside any handler" and the number of lines of tCheck["issues"] is 1
end TestCheckScriptWhatTheEngineDoesNotSay

on TestCheckScriptUndeclared
   local tCheck, tScript
   put "on a" & return & "   put sTotal + 1 into tSum" & return & "end a" into tScript
   put xtaCheckScript(tScript, empty) into tCheck
   TestDiagnostic tCheck["issues"]
   TestAssert "a name that is not declared (engine note 2.1)", tCheck["ok"] is false and tCheck["issues"] contains "explicitVariables"
   TestAssert "on its line", line 1 of tCheck["issues"] begins with "line 2"
   put xtaCheckScript("local tSum" & return & tScript, "sTotal") into tCheck
   TestDiagnostic tCheck["issues"]
   TestAssert "names the user's script declares count", tCheck["ok"] is true
   put xtaCheckScript("on a" & return & "   set the style of button 1 to checkbox" & return & "end a", empty) into tCheck
   TestAssert "a literal that is not quoted", tCheck["ok"] is false
   put xtaCheckScript("local sTotal" & return & "on a" & return & "   local tSum" & return & "   put sTotal into tSum" & return & "end a", "sTotal" & return & "tSum") into tCheck
   TestDiagnostic tCheck["issues"]
   TestAssert "a name both declare is not declared twice", tCheck["ok"] is true
   put xtaCheckScript("put tNever into tX", empty) into tCheck
   TestAssert "statements for the Message Box need no declarations", tCheck["ok"] is true
end TestCheckScriptUndeclared

-- A whole script somebody else wrote, compiled as the engine compiles it
-- (the MCP Bridge's set_script_from_file): xtaCheckScript, for code the
-- model wrote, refuses what old scripts have and the engine allows
on TestCompileProblemIsOnlyTheEngines
   local tScript, tOld, tCheck
   put the explicitVariables into tOld
   put "put 1 into gLoose" & return & "on a" & return & "   put sTotal + 1 into tSum" & return & "end a" into tScript
   put xtaCheckScript(tScript, empty) into tCheck
   TestAssert "the check for the model's code refuses it", tCheck["ok"] is false
   TestAssert "the engine takes it: names not declared, a line outside a handler", xtaCompileProblem(tScript) is empty
   replace return with crlf in tScript
   TestAssert "with Windows's line ends too", xtaCompileProblem(tScript) is empty
   TestAssert "and an empty script", xtaCompileProblem(empty) is empty
   put "on a" & return & "   put 1 +" & return & "end a" into tScript
   TestDiagnostic xtaCompileProblem(tScript)
   TestAssert "what the engine refuses, with its line", xtaCompileProblem(tScript) begins with "line 2"
   TestAssert "nothing said of the explicitVariables, which were off", not (xtaCompileProblem(tScript) contains "explicitVariables")
   TestAssert "which are as they were", the explicitVariables is tOld
   TestAssert "the scratch button keeps no script", the script of button "Check" of stack "revXTalkAssistantCheck" is empty
   xtaCheckCleanup
end TestCompileProblemIsOnlyTheEngines

on TestCheckLeavesNothingBehind
   local tOld, tTop, tDefault
   put the explicitVariables into tOld
   put the long id of the topStack into tTop
   put the defaultStack into tDefault
   get xtaCheckScript("on a" & return & "   put x into y" & return & "end a", empty)
   TestAssert "the explicitVariables are put back", the explicitVariables is tOld
   TestAssert "the scratch button keeps no script", the script of button "Check" of stack "revXTalkAssistantCheck" is empty
   TestAssert "its stack is hidden", not the visible of stack "revXTalkAssistantCheck"
   -- Open, even hidden, it became the topStack, which the IDE takes for
   -- the user's stack
   TestAssert "and not open", "revXTalkAssistantCheck" is not among the lines of the openStacks
   TestAssert "the topStack is the same", the long id of the topStack is tTop
   TestAssert "and the defaultStack", the defaultStack is tDefault
   xtaCheckCleanup
   TestAssert "and deleted when the assistant is done", there is not a stack "revXTalkAssistantCheck"
   get xtaCheckScript("on a" & return & "end a", empty)
   TestAssert "made again when needed", there is a stack "revXTalkAssistantCheck"
   xtaCheckCleanup
end TestCheckLeavesNothingBehind

on TestCheckBlocks
   local tBlocks, tCheck
   put "on a" & return & "end a" into tBlocks[1]["code"]
   put "on b" & return & "   put 1 inot x" & return & "end b" into tBlocks[2]["code"]
   put xtaCheckBlocks(tBlocks, empty) into tCheck
   TestDiagnostic tCheck["report"]
   TestAssert "one of two fails", tCheck["ok"] is false and tCheck["blocks"] is 2 and tCheck["failed"] is 1
   TestAssert "the report names the block and the line", line 1 of tCheck["report"] begins with "Compile check:" \
         and line 2 of tCheck["report"] is "In xTalk block 2:" and line 3 of tCheck["report"] begins with "- line 2,"
   TestAssert "and asks for every block again", the last line of tCheck["report"] contains "every block again"
   TestAssert "the summary says which", tCheck["summary"] contains "block 2"
   TestAssert "the code, to tell a correction from a repeat", tCheck["code"] contains "inot"
   delete variable tBlocks[2]
   put xtaCheckBlocks(tBlocks, empty) into tCheck
   TestAssert "one block that compiles", tCheck["ok"] is true and tCheck["summary"] is "Compile check: the code compiles." \
         and tCheck["report"] is empty
end TestCheckBlocks

on TestDeclaredNames
   local tNames
   put xtaDeclaredNames("local sA, sB = 5" & return & "global gPrefs" & return & "constant kMax = " & quote & "a,b" & quote & ", kMin = 1" & return & \
         "on a pX" & return & "   local tInside" & return & "end a" & return & "local sAfter") into tNames
   TestDiagnostic tNames
   TestAssert "the script's declarations", tNames is ("sA" & return & "sB" & return & "gPrefs" & return & "kMax" & return & "kMin" & return & "sAfter" & return)
   -- OXT-Beyond: a multi-line text's lines declare nothing, and the code
   -- after its closing quotes carries on the declaration
   local tQuotes
   put quote & quote & quote into tQuotes
   put xtaDeclaredNames("constant kText = " & tQuotes & return & "  local sNotOne" & return & "  " & tQuotes & ", kAfter = 1" & return & \
         "local sLast") into tNames
   TestDiagnostic tNames
   TestAssert "a text's declarations", tNames is ("kText" & return & "kAfter" & return & "sLast" & return)
   -- the code after a closer's quotes can open the next text
   put xtaDeclaredNames("constant kTwo = " & tQuotes & return & "  a" & return & "  " & tQuotes & " & " & tQuotes & return & \
         "local sNotTwo" & return & "  " & tQuotes & return & "local sEnd") into tNames
   TestDiagnostic tNames
   TestAssert "a text a closer's line opens declares nothing", tNames is ("kTwo" & return & "sEnd" & return)
end TestDeclaredNames

--------------------------------------------------------------------------------
-- Memory

private function TestMemoryText
   return "# a comment" & return & "[you]" & return & "- Builds for Windows and Linux only." & return & "- Names globals with g." & return & \
         "not a note" & return & "[stack /home/ann/My Stack [1].livecode]" & return & "- The log is in field " & quote & "Log" & quote & "." & return & \
         "[something else]" & return & "- ignored"
end TestMemoryText

on TestMemoryParseAndFormat
   local tMemory, tAgain
   put xtaMemoryParse(TestMemoryText()) into tMemory
   TestAssert "notes about the user", tMemory["you"] is ("Builds for Windows and Linux only." & return & "Names globals with g.")
   TestAssert "notes about a stack, by its path", tMemory["stacks"]["/home/ann/My Stack [1].livecode"] is ("The log is in field " & quote & "Log" & quote & ".")
   TestAssert "nothing else", the number of elements of tMemory["stacks"] is 1
   put xtaMemoryParse(xtaMemoryFormat(tMemory)) into tAgain
   TestAssert "a round trip", tAgain["you"] is tMemory["you"] and tAgain["stacks"]["/home/ann/My Stack [1].livecode"] is tMemory["stacks"]["/home/ann/My Stack [1].livecode"]
   TestAssert "notes about one stack", xtaMemoryNotes(tMemory, "stack", "/home/ann/My Stack [1].livecode") contains "Log"
   TestAssert "no path, no stack notes", xtaMemoryNotes(tMemory, "stack", empty) is empty
end TestMemoryParseAndFormat

on TestMemoryFile
   local tPath, tMemory, tAgain
   put specialFolderPath("temporary") & "/xta-test-memory.txt" into tPath
   if there is a file tPath then
      delete file tPath
   end if
   TestAssert "no file, no notes", xtaMemoryLoad(tPath) is empty
   put xtaMemoryParse(TestMemoryText()) into tMemory
   put "caf" & numToCodepoint(233) into line 3 of tMemory["you"]
   xtaMemorySave tPath, tMemory
   TestAssert "saved", the result is empty and there is a file tPath
   put xtaMemoryLoad(tPath) into tAgain
   TestAssert "read back, in UTF-8", tAgain["you"] is tMemory["you"]
   put empty into tMemory
   xtaMemorySave tPath, tMemory
   TestAssert "no notes, no file", there is not a file tPath
end TestMemoryFile

on TestMemoryNotes
   local tMemory, tLong
   xtaMemorySetNotes tMemory, "you", empty, "  first  " & return & return & "second" & tab & "note"
   TestAssert "notes set, trimmed, without empty lines", the result is empty and tMemory["you"] is ("first" & return & "second note")
   xtaMemoryAdd tMemory, "you", empty, "first"
   TestAssert "a note that is there already is not added again", tMemory["you"] is ("first" & return & "second note")
   xtaMemoryAdd tMemory, "stack", "/a/b.livecode", "about b"
   TestAssert "a note about a stack", tMemory["stacks"]["/a/b.livecode"] is "about b"
   xtaMemoryAdd tMemory, "stack", empty, "about nothing"
   TestAssert "a stack never saved has no notes", the result is not empty
   xtaMemoryAdd tMemory, "you", empty, "My key is sk-ant-api03-abcdefghijklmnop"
   TestAssert "a key is refused", the result contains "key" and not (tMemory["you"] contains "sk-ant")
   TestAssert "a password too", xtaMemoryNoteProblem("password: hunter2") is not empty
   TestAssert "a long run of letters and digits too", xtaMemoryNoteProblem("token 3f9a8b7c6d5e4f3a2b1c0d9e8f7a6b5c4d3e") is not empty
   TestAssert "a long name is not a key", xtaMemoryNoteProblem("Calls inventoryRefreshEverythingOnTheMainCard first") is empty
   TestAssert "a path is not a key", xtaMemoryNoteProblem("Data is in /Users/ann/Documents/Inventory2024/items.csv") is empty
   repeat 31
      put "0123456789" after tLong
   end repeat
   TestAssert "a long note is refused", xtaMemoryNoteProblem("a " & tLong) is not empty
   repeat 12
      xtaMemoryAdd tMemory, "you", empty, "note" && the number of lines of tMemory["you"] && char 1 to 250 of ("x x " & tLong)
   end repeat
   TestAssert "the notes about the user are kept short", the number of chars of tMemory["you"] <= 3000
end TestMemoryNotes

on TestMemoryPrompt
   local tMemory, tPrompt
   TestAssert "no notes, nothing to say", xtaMemoryPrompt(tMemory, empty, empty) is empty
   put xtaMemoryParse(TestMemoryText()) into tMemory
   put xtaMemoryPrompt(tMemory, "/home/ann/My Stack [1].livecode", "My Stack") into tPrompt
   TestDiagnostic tPrompt
   TestAssert "a heading the guide names", line 1 of tPrompt is "## Notes to keep in mind"
   TestAssert "about the user", tPrompt contains ("About the user:" & return & "- Builds for Windows and Linux only.")
   TestAssert "about the stack, by its name", tPrompt contains ("About the stack " & quote & "My Stack" & quote)
   TestAssert "not its path", not (tPrompt contains "/home/ann")
   put xtaMemoryPrompt(tMemory, "/other.livecode", "Other") into tPrompt
   TestAssert "another stack's notes are not sent", not (tPrompt contains "Log")
end TestMemoryPrompt

on TestMemoryProposals
   local tText, tNotes, tShown
   put "Done." & return & "```livecodescript" & return & "on a" & return & "end a" & return & "```" & return & \
         "```memory" & return & "you: Builds for Windows only." & return & "- stack: Log goes to field " & quote & "Log" & quote & "." & return & \
         return & "Prefers short answers." & return & "```" into tText
   put xtaMemoryProposals(tText) into tNotes
   TestAssert "three notes proposed", the number of elements of tNotes is 3
   TestAssert "about the user", tNotes[1]["scope"] is "you" and tNotes[1]["note"] is "Builds for Windows only."
   TestAssert "about the stack", tNotes[2]["scope"] is "stack" and tNotes[2]["note"] is ("Log goes to field " & quote & "Log" & quote & ".")
   TestAssert "no scope, about the user", tNotes[3]["scope"] is "you" and tNotes[3]["note"] is "Prefers short answers."
   put xtaWithoutMemoryBlocks(tText) into tShown
   TestDiagnostic tShown
   TestAssert "the memory block is not shown", not (tShown contains "Builds for") and not (tShown contains "```memory")
   TestAssert "the rest is", tShown is ("Done." & return & "```livecodescript" & return & "on a" & return & "end a" & return & "```")
end TestMemoryProposals

on TestSystemPrompt
   local tPrompt
   put xtaSystemPrompt() into tPrompt
   TestAssert "names the language as OXT-Beyond does", tPrompt contains "Write xTalk Script for this engine" \
         and tPrompt contains "Call it xTalk Script when you write to the user"
   TestAssert "plain ASCII", not matchText(tPrompt, "[^\x09\x0A\x20-\x7E]")
end TestSystemPrompt

--------------------------------------------------------------------------------
-- What the tools read

-- An entry as the IDE's ideDocsFetchLCSData gives it (the shape the IDE's
-- documentation library had when this was written)
private function TestDictionaryEntry pName, pType
   local tEntry
   put pName into tEntry["display name"]
   put pType into tEntry["Type"]
   put "Places a <value> into a <container>." into tEntry["Summary"]
   put "put <value> [{before | into | after} <container>]" into tEntry["Syntax"][1]
   put "put <value> into URL <destinationURL>" into tEntry["Syntax"][2]
   put "value" into tEntry["params"][1]["name"]
   put "string" into tEntry["params"][1]["type"]
   put "container" into tEntry["params"][2]["name"]
   put "Where the <value> goes." & return & "A variable or a field." into tEntry["params"][2]["description"]
   put "Set to an error when writing a URL fails." into tEntry["value"]["The result"]["description"]
   put "Use the <put> command to set the value of a <variable>." into tEntry["Description"]
   put "put " & quote & "ABC" & quote into tEntry["Example"][1]
   put "local tX" & return & "put 3 into tX" into tEntry["Example"][2]
   put "URL" into tEntry["References"]["keyword"][1]
   put "binfile" into tEntry["References"]["keyword"][2]
   put "URL" into tEntry["References"]["keyword"][3]
   put "result" into tEntry["References"]["function"][1]
   put "1.0" into tEntry["Introduced"]
   return tEntry
end TestDictionaryEntry

on TestDictionaryText
   local tEntries, tText, tIndex
   put TestDictionaryEntry("put", "command") into tEntries[1]
   put xtaDictionaryText("put", tEntries) into tText
   TestDiagnostic tText
   TestAssert "names the entry", line 1 of tText begins with "The Dictionary's entry for" and "put (command)" is among the lines of tText
   TestAssert "the summary", "Summary: Places a <value> into a <container>." is among the lines of tText
   TestAssert "every syntax", "    put <value> [{before | into | after} <container>]" is among the lines of tText \
         and "    put <value> into URL <destinationURL>" is among the lines of tText
   TestAssert "the parameters", "    value (string)" is among the lines of tText \
         and "    container: Where the <value> goes." is among the lines of tText \
         and "    A variable or a field." is among the lines of tText
   TestAssert "what it returns", "    The result: Set to an error when writing a URL fails." is among the lines of tText
   TestAssert "the description", "Use the <put> command to set the value of a <variable>." is among the lines of tText
   TestAssert "the examples, indented", "    put " & quote & "ABC" & quote is among the lines of tText and "    put 3 into tX" is among the lines of tText
   TestAssert "see also, each once", "See also: function result, keyword URL, keyword binfile" is among the lines of tText
   TestAssert "when it came", "Introduced in 1.0." is among the lines of tText

   put xtaDictionaryText("nosuch", empty) into tText
   TestAssert "no entry says so", tText contains "no entry for" & quote & "nosuch" & quote or tText contains ("no entry for" && quote & "nosuch" & quote)

   repeat with tIndex = 1 to 6
      put TestDictionaryEntry("put", "command") into tEntries[tIndex]
   end repeat
   put "keyword" into tEntries[6]["Type"]
   put xtaDictionaryText("put", tEntries) into tText
   TestAssert "many entries: the first whole, the rest named", line 1 of tText begins with "The Dictionary has 6 entries" \
         and "Also: put (keyword)" is among the lines of tText
end TestDictionaryText

on TestErrorText
   local tTrace, tText, tWhere
   put "91,6,11,field" & return & "241,6,1,mouseUp" & return & "353,0,0,button id 1003 of card id 1002 of stack " & quote & "Demo" & quote into tTrace
   put xtaErrorText(tTrace) into tText
   TestDiagnostic tText
   TestAssert "one line for each", the number of lines of tText is 3
   TestAssert "the code, line, column and hint", line 1 of tText begins with "- " and line 1 of tText contains "error 91" \
         and line 1 of tText ends with ", line 6, column 11, near" && quote & "field" & quote
   TestAssert "the handler", line 2 of tText contains "error 241" and line 2 of tText contains ("near" && quote & "mouseUp" & quote)
   TestAssert "the object", line 3 of tText is ("- in the script of button id 1003 of card id 1002 of stack" && quote & "Demo" & quote)
   put xtaErrorWhere(tTrace) into tWhere
   TestAssert "where: the object and the line", tWhere["object"] is ("button id 1003 of card id 1002 of stack" && quote & "Demo" & quote) \
         and tWhere["line"] is 6
   TestAssert "an error the script threw", xtaErrorText("Out of paper") is "- thrown by the script: Out of paper"
   put xtaErrorWhere("Out of paper") into tWhere
   TestAssert "a trace with no line", tWhere["line"] is empty and tWhere["object"] is empty
end TestErrorText

on TestScriptExcerpt
   local tScript, tIndex, tText
   repeat with tIndex = 1 to 20
      put "line" && tIndex & return after tScript
   end repeat
   put xtaScriptExcerpt(tScript, 10) into tText
   TestDiagnostic tText
   TestAssert "five lines on each side", the number of lines of tText is 11 and line 1 of tText is " 5: line 5" and line -1 of tText is " 15: line 15"
   TestAssert "the line marked", line 6 of tText is ">10: line 10"
   TestAssert "at the top", line 1 of xtaScriptExcerpt(tScript, 1) is ">1: line 1"
   TestAssert "a line that is not there", xtaScriptExcerpt(tScript, 99) is empty and xtaScriptExcerpt(tScript, "x") is empty
end TestScriptExcerpt

-- The lines around an error are those of the script as it was then
on TestErrorScriptText
   local tThen, tNow, tText
   put "on mouseUp" & return & "   frob" & return & "end mouseUp" & return into tThen
   put "-- a note" & return & tThen into tNow
   put xtaErrorScriptText("a button", tThen, tThen, 2) into tText
   TestAssertIs "a script as it was", tText, "The script of a button, around line 2:" & return & xtaScriptExcerpt(tThen, 2)
   TestAssertIs "one that could not be read then", xtaErrorScriptText("a button", empty, tThen, 2), tText
   put xtaErrorScriptText("a button", tThen, tNow, 2) into tText
   TestAssert "one that has changed since says so", line 1 of tText contains "The script of a button has changed since the error"
   TestAssertIs "   and is shown as it was", line 2 to -1 of tText, xtaScriptExcerpt(tThen, 2)
   TestAssert "a letter's case is a change too", xtaErrorScriptText("a button", tThen, toUpper(tThen), 2) contains "has changed since the error"
   TestAssert "a line that is not there", xtaErrorScriptText("a button", tThen, tNow, 99) is empty
end TestErrorScriptText

-- A stack to read: two cards sharing a group, a substack, scripts
private command TestMakeStackToRead
   local tOldDefault
   put the defaultStack into tOldDefault
   create invisible stack "xtaReadMain"
   set the defaultStack to "xtaReadMain"
   set the script of stack "xtaReadMain" to "on openStack" & return & "end openStack"
   set the name of card 1 to "Main"
   create button "OK"
   set the rect of button "OK" to 10, 10, 110, 33
   set the script of button "OK" to "on mouseUp" & return & "   beep" & return & "end mouseUp"
   set the cSecret of button "OK" to "not shown"
   create field "Name"
   put "Ann" into field "Name"
   create group "Bar"
   create button "Inner" in group "Bar"
   set the backgroundBehavior of group "Bar" to true
   create card "Two"
   create invisible stack "xtaReadSub"
   set the mainStack of stack "xtaReadSub" to "xtaReadMain"
   set the defaultStack to "xtaReadSub"
   create button "Deep"
   set the defaultStack to tOldDefault
end TestMakeStackToRead

on TestStackOutline
   local tText
   TestMakeStackToRead
   put xtaStackOutline(the long id of stack "xtaReadMain") into tText
   TestDiagnostic tText
   TestAssert "the stack, its cards and its script", line 1 of tText begins with ("Stack" && quote & "xtaReadMain" & quote) \
         and line 1 of tText contains "2 cards" and line 1 of tText ends with ", script: 2 lines"
   TestAssert "the first card", ("  card" && quote & "Main" & quote && "(id" && the id of card "Main" of stack "xtaReadMain" & ")") is among the lines of tText
   TestAssert "a control, with its id, rect and script", \
         ("    button" && quote & "OK" & quote && "(id" && the id of button "OK" of card "Main" of stack "xtaReadMain" & ") at 10,10,110,33, script: 3 lines") is among the lines of tText
   TestAssert "a group's control under it", tText contains ("      button" && quote & "Inner" & quote)
   TestAssert "the group on the second card, listed once", tText contains ("): also on card" && quote & "Main" & quote & ", with its controls") \
         and the number of chars of tText - the number of chars of replaceText(tText, "Inner", "") is 5
   TestAssert "the substack", tText contains ("Substack" && quote & "xtaReadSub" & quote) and tText contains ("button" && quote & "Deep" & quote)
   TestAssert "a card with no name, by its id", ("  card id" && the id of card 1 of stack "xtaReadSub") is among the lines of tText
   delete stack "xtaReadMain"
end TestStackOutline

on TestObjectText
   local tText
   TestMakeStackToRead
   put xtaObjectText(the long id of button "OK" of card "Main" of stack "xtaReadMain") into tText
   TestDiagnostic tText
   TestAssert "what and where", line 1 of tText is ("button" && quote & "OK" & quote && "(id" && the id of button "OK" of card "Main" of stack "xtaReadMain" & ") on card" && \
         quote & "Main" & quote && "of stack" && quote & "xtaReadMain" & quote)
   TestAssert "its properties", "  rect: 10,10,110,33" is among the lines of tText and "  name: OK" is among the lines of tText
   TestAssert "custom properties by name only", "Custom properties (names only): cSecret" is among the lines of tText and not (tText contains "not shown")
   TestAssert "its script", tText contains ("```livecodescript" & return & "on mouseUp" & return & "   beep" & return & "end mouseUp" & return & "```")
   put xtaObjectText(the long id of field "Name" of card "Main" of stack "xtaReadMain") into tText
   TestAssert "a field's text", tText contains ("Text:" & return & "Ann") and tText ends with "No script."
   put xtaObjectText(the long id of card "Main" of stack "xtaReadMain") into tText
   TestAssert "a card's controls", tText contains ("Controls:" & return & "  button" && quote & "OK" & quote)
   put xtaObjectText(the long id of stack "xtaReadSub" of stack "xtaReadMain") into tText
   TestAssert "a substack", line 1 of tText contains ", a substack of" && quote & "xtaReadMain" & quote and tText contains "Cards:"
   delete stack "xtaReadMain"
end TestObjectText

-- Lean (the MCP bridge's read_stack): only what a new object of the
-- type would not have, and the custom properties' values
on TestObjectTextLean
   local tText, tFull
   TestMakeStackToRead
   put xtaObjectText(the long id of button "OK" of card "Main" of stack "xtaReadMain", true) into tText
   TestDiagnostic tText
   TestAssert "what it has of its own", "  rect: 10,10,110,33" is among the lines of tText and "  name: OK" is among the lines of tText
   TestAssert "custom properties with their values", "  cSecret: not shown" is among the lines of tText
   put xtaObjectText(the long id of button "OK" of card "Main" of stack "xtaReadMain") into tFull
   TestAssert "not lean, as before", "Custom properties (names only): cSecret" is among the lines of tFull
   TestAssert "not what every new button has", tText contains "that a new button does not have" \
         and the number of lines of tText * 2 < the number of lines of tFull
   delete stack "xtaReadMain"
end TestObjectTextLean

on TestNearest
   TestAssert "a letter or two away, nearest first", line 1 of xtaNearest("lable", "name" & return & "label" & return & "labels", 2) is "label"
   TestAssert "at most as many as asked", the number of lines of xtaNearest("lable", "label" & return & "labels" & return & "table", 2) is 2
   TestAssert "a name that holds it, before one it holds", xtaNearest("topstack", "stack" & return & "the topStack", 3) is ("the topStack" & return & "stack")
   TestAssert "nothing near", xtaNearest("zzzzzz", "label" & return & "name", 3) is empty
end TestNearest

--------------------------------------------------------------------------------
-- The context a local model is loaded with

-- Only a plain http:// base URL ending in /v1 is a server that may speak
-- LM Studio's own API: an online service is never asked
on TestLocalServerRoot
   TestAssert "LM Studio's", xtaLocalServerRoot("http://localhost:1234/v1") is "http://localhost:1234"
   TestAssert "with a slash after it", xtaLocalServerRoot(" http://192.168.1.5:1234/v1/ ") is "http://192.168.1.5:1234"
   TestAssert "not https", xtaLocalServerRoot("https://openrouter.ai/api/v1") is empty
   TestAssert "not without /v1", xtaLocalServerRoot("http://localhost:1234") is empty
   TestAssert "not Google's /v1beta", xtaLocalServerRoot("http://example.com/v1beta/openai") is empty
   TestAssert "not empty", xtaLocalServerRoot(empty) is empty
   TestAssert "not /v1 alone", xtaLocalServerRoot("http:///v1") is empty
end TestLocalServerRoot

-- An LM Studio model list with one model, pKey, its most context pMost
-- and its loaded instances pInstances (id <tab> context, one per line)
private function TestModelList pKey, pMost, pInstances
   local tLine, tList
   set the itemDelimiter to tab
   repeat for each line tLine in pInstances
      if tList is not empty then
         put comma after tList
      end if
      put "{" & TestQ("id") & ":" & TestQ(item 1 of tLine) & "," & TestQ("config") & ":{" & \
            TestQ("context_length") & ":" & item 2 of tLine & "," & TestQ("flash_attention") & ":true}}" after tList
   end repeat
   return "{" & TestQ("models") & ":[{" & TestQ("type") & ":" & TestQ("embedding") & "," & TestQ("key") & ":" & TestQ("text-embed") & "," & \
         TestQ("loaded_instances") & ":[]}," & "{" & TestQ("type") & ":" & TestQ("llm") & "," & TestQ("key") & ":" & TestQ(pKey) & "," & \
         TestQ("variants") & ":[" & TestQ(pKey & "@q4_k_m") & "," & TestQ(pKey & "@q8_0") & "]," & \
         TestQ("loaded_instances") & ":[" & tList & "]," & TestQ("max_context_length") & ":" & pMost & "}]}"
end TestModelList

private function TestAction pPlan
   return pPlan["action"]
end TestAction

on TestContextPlan
   local tPlan
   put xtaContextPlan(TestModelList("qwen/qwen3-8b", 32768, empty), "qwen/qwen3-8b", 16384) into tPlan
   TestAssert "not loaded: load it", tPlan["action"] is "load" and tPlan["context"] is 16384 and tPlan["loaded"] is empty
   put xtaContextPlan(TestModelList("qwen/qwen3-8b", 32768, "qwen/qwen3-8b" & tab & 4096), "qwen/qwen3-8b", 16384) into tPlan
   TestDiagnostic tPlan["action"] && tPlan["loaded"] && tPlan["unload"]
   TestAssert "loaded with less: reload it", tPlan["action"] is "reload" and tPlan["loaded"] is 4096 \
         and tPlan["unload"] is "qwen/qwen3-8b" and tPlan["context"] is 16384
   put xtaContextPlan(TestModelList("qwen/qwen3-8b", 32768, "qwen/qwen3-8b" & tab & 16384), "qwen/qwen3-8b", 16384) into tPlan
   TestAssert "loaded with as much: nothing", tPlan["action"] is "none" and tPlan["loaded"] is 16384
   put xtaContextPlan(TestModelList("qwen/qwen3-8b", 32768, "qwen/qwen3-8b" & tab & 32768), "qwen/qwen3-8b", 16384) into tPlan
   TestAssert "loaded with more: nothing (never made shorter)", tPlan["action"] is "none"
   put xtaContextPlan(TestModelList("qwen/qwen3-8b", 8192, empty), "qwen/qwen3-8b", 16384) into tPlan
   TestAssert "no more than the model takes", tPlan["action"] is "load" and tPlan["context"] is 8192
   put xtaContextPlan(TestModelList("qwen/qwen3-8b", 8192, "qwen/qwen3-8b" & tab & 8192), "qwen/qwen3-8b", 16384) into tPlan
   TestAssert "already all it takes: nothing", tPlan["action"] is "none"
   put xtaContextPlan(TestModelList("qwen/qwen3-8b", 32768, empty), "qwen/qwen3-8b@q8_0", 16384) into tPlan
   TestAssert "a variant is the model's", tPlan["action"] is "load"
   put xtaContextPlan(TestModelList("qwen/qwen3-8b", 32768, "qwen/qwen3-8b" & tab & 32768 & return & "qwen/qwen3-8b:2" & tab & 4096), "qwen/qwen3-8b:2", 16384) into tPlan
   TestDiagnostic tPlan["action"] && tPlan["loaded"] && tPlan["key"] && tPlan["unload"]
   TestAssert "a loaded copy named, with less: only it counts, and it is left loaded", tPlan["action"] is "instance" \
         and tPlan["loaded"] is 4096 and tPlan["key"] is "qwen/qwen3-8b" and tPlan["unload"] is empty
   put xtaContextPlan(TestModelList("qwen/qwen3-8b", 32768, "qwen/qwen3-8b" & tab & 4096 & return & "qwen/qwen3-8b:2" & tab & 32768), "qwen/qwen3-8b:2", 16384) into tPlan
   TestAssert "a loaded copy named, with enough: nothing", tPlan["action"] is "none" and tPlan["loaded"] is 32768
   put xtaContextPlan(TestModelList("qwen/qwen3-8b", 32768, "my-qwen" & tab & 4096), "my-qwen", 16384) into tPlan
   TestAssert "a loaded copy under a name of the user's own, with less: left loaded", tPlan["action"] is "instance" \
         and tPlan["key"] is "qwen/qwen3-8b" and tPlan["unload"] is empty
   put xtaContextPlan(TestModelList("qwen/qwen3-8b", 32768, "qwen/qwen3-8b@q8_0" & tab & 4096), "qwen/qwen3-8b@q8_0", 16384) into tPlan
   TestAssert "a variant's own name is the model's: reloaded", tPlan["action"] is "reload" and tPlan["unload"] is "qwen/qwen3-8b@q8_0"
   put xtaContextPlan(TestModelList("qwen/qwen3-8b", 32768, "qwen/qwen3-8b" & tab & 4096 & return & "qwen/qwen3-8b:2" & tab & 32768), "qwen/qwen3-8b", 16384) into tPlan
   TestAssert "the instance the request names has less: only it is reloaded", tPlan["action"] is "reload" and tPlan["unload"] is "qwen/qwen3-8b"
   put xtaContextPlan(TestModelList("qwen/qwen3-8b", 32768, "qwen/qwen3-8b:1" & tab & 4096 & return & "qwen/qwen3-8b:2" & tab & 32768), "qwen/qwen3-8b", 16384) into tPlan
   TestAssert "none named, one of the model's has enough: nothing", tPlan["action"] is "none" and tPlan["loaded"] is 32768
   put xtaContextPlan(TestModelList("qwen/qwen3-8b", 32768, empty), "another-model", 16384) into tPlan
   TestAssert "a model not in the list: unknown", tPlan["action"] is "unknown"
   TestAssert "an answer that is not LM Studio's: unknown", TestAction(xtaContextPlan("{" & TestQ("data") & ":[]}", "m", 16384)) is "unknown"
   TestAssert "an answer that is not JSON: unknown", TestAction(xtaContextPlan("<html>404</html>", "m", 16384)) is "unknown"
   TestAssert "no context asked for: nothing", TestAction(xtaContextPlan(TestModelList("m", 32768, empty), "m", empty)) is "none"
end TestContextPlan

-- Nothing is asked of the server but the request when no context length
-- is set, for Anthropic, or for a base URL that is not a server of the
-- user's own: requests go exactly as before
on TestEnsureContextAsksNothingWithoutIt
   local tSettings
   put "openai" into tSettings["provider"]
   put "http://127.0.0.1:1/v1" into tSettings["baseUrl"]
   put "m" into tSettings["model"]
   TestAssert "no context length", TestAction(xtaEnsureContext(tSettings)) is "none"
   put "lots" into tSettings["contextLength"]
   TestAssert "not a number", TestAction(xtaEnsureContext(tSettings)) is "none"
   put 16384 into tSettings["contextLength"]
   put "anthropic" into tSettings["provider"]
   TestAssert "not for Anthropic", TestAction(xtaEnsureContext(tSettings)) is "none"
   put "openai" into tSettings["provider"]
   put "https://openrouter.ai/api/v1" into tSettings["baseUrl"]
   TestAssert "not for an online service", TestAction(xtaEnsureContext(tSettings)) is "none"
   put empty into tSettings["baseUrl"]
   TestAssert "not for OpenAI's own", TestAction(xtaEnsureContext(tSettings)) is "none"
end TestEnsureContextAsksNothingWithoutIt

--------------------------------------------------------------------------------
-- Round trips through libURL to a server of this process

-- A phone's engine makes the assistant's requests itself, not through
-- libURL: it gives neither the text nor the headers of an answer that is an
-- error, follows a redirect by itself, and ends no request that is on its
-- way. The assistant is part of the IDE, which runs on no phone.
private command TestNeedsLibURL
   TestSkipIf "mobile"
end TestNeedsLibURL

private function TestStartServer pStatus, pBody
   local tBytes
   put textEncode(pBody, "UTF-8") into tBytes
   put "HTTP/1.1" && pStatus & crlf & "Content-Type: application/json" & crlf & \
         "Content-Length:" && the number of bytes of tBytes & crlf & "Connection: close" & crlf & crlf & tBytes into sResponse
   put empty into sRequest
   TestSkipIfNot "sockets"
   accept connections on port 0 with message "xtaTestServerAccept"
   put it & return after sServers
   return it
end TestStartServer

-- Closes the test servers that this test started (TestStartServer,
-- TestStartRoutes) and returns the ports of any still open after it,
-- one per line: empty when every one was closed
private function TestStopServers
   local tPort, tLeft
   repeat for each line tPort in sServers
      if tPort is among the lines of the openSockets then
         close socket tPort
      end if
   end repeat
   repeat for each line tPort in sServers
      if tPort is among the lines of the openSockets then
         put tPort & return after tLeft
      end if
   end repeat
   put empty into sServers
   return tLeft
end TestStopServers

-- What came back from a round trip, for the log: the server's port,
-- whether the reply was ok, its error, and the socketTimeoutInterval the
-- server saw while the client waited
private function TestReplySeen pPort, pReply
   return "port" && pPort & ": ok" && pReply["ok"] & ", waited" && sWaitDuring && "ms, error:" && pReply["error"]
end TestReplySeen

on xtaTestServerAccept pSocket
   read from socket pSocket until crlf & crlf with message "xtaTestServerHeaders"
end xtaTestServerAccept

on xtaTestServerHeaders pSocket, pData
   local tLength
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
   put pData after sRequest
   put the socketTimeoutInterval into sWaitDuring
   write sResponse to socket pSocket
   close socket pSocket
end xtaTestServerBody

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
   local tAt
   put offset(crlf & crlf, sRequest) into tAt
   return textDecode(char tAt + 4 to -1 of sRequest, "UTF-8")
end TestRequestBody

on TestAskAnthropic
   local tPort, tSettings, tReply, tDoc, tOldHeaders, tOldTimeout
   put TestStartServer("200 OK", "{" & TestQ("content") & ":[{" & TestQ("type") & ":" & TestQ("text") & "," & \
         TestQ("text") & ":" & TestQ("Hi " & numToCodepoint(233)) & "}]," & TestQ("stop_reason") & ":" & TestQ("end_turn") & "}") into tPort
   put "anthropic" into tSettings["provider"]
   put "http://127.0.0.1:" & tPort into tSettings["baseUrl"]
   put "sk-local" into tSettings["key"]
   put "test-model" into tSettings["model"]
   set the httpHeaders to "X-Before: 1"
   put the socketTimeoutInterval into tOldTimeout
   put xtaAsk(tSettings, "System text", TestTurns()) into tReply
   TestDiagnostic sRequest
   TestAssert "the request went to /v1/messages", sRequest begins with "POST /v1/messages HTTP/1.1"
   TestAssert "the key", TestRequestHeader("x-api-key") is "sk-local"
   TestAssert "the version", TestRequestHeader("anthropic-version") is "2023-06-01"
   TestAssert "JSON", TestRequestHeader("Content-Type") is "application/json"
   put xtaJsonParse(TestRequestBody()) into tDoc
   TestAssert "the body", xtaJsonText(xtaJsonMember(tDoc, "model")) is "test-model" \
         and xtaJsonText(xtaJsonMember(tDoc, "system")) is "System text" \
         and xtaJsonCount(xtaJsonMember(tDoc, "messages")) is 3
   TestAssert "the answer", tReply["ok"] is true and tReply["text"] is ("Hi " & numToCodepoint(233))
   TestAssert "the httpHeaders are put back", the httpHeaders is "X-Before: 1"
   TestAssert "the timeout is put back", the socketTimeoutInterval is tOldTimeout
   set the httpHeaders to empty
end TestAskAnthropic

-- libURL waits ten minutes for an answer, or longer for one given more
-- room, as it arrives whole when the model is done; or as long as the user
-- said
on TestAskWaitsForTheAnswer
   local tPort, tSettings, tReply, tOldTimeout, tBody
   put "{" & TestQ("content") & ":[{" & TestQ("type") & ":" & TestQ("text") & "," & TestQ("text") & ":" & TestQ("Hi") & "}]," & \
         TestQ("stop_reason") & ":" & TestQ("end_turn") & "}" into tBody
   put the socketTimeoutInterval into tOldTimeout
   put TestStartServer("200 OK", tBody) into tPort
   put "anthropic" into tSettings["provider"]
   put "http://127.0.0.1:" & tPort into tSettings["baseUrl"]
   put "sk-local" into tSettings["key"]
   put "test-model" into tSettings["model"]
   put xtaAsk(tSettings, empty, TestTurns()) into tReply
   -- (it failed once on Android with the 9.6.3 engine and passed on its
   -- run again: what came back, when the assertion that failed cannot say)
   TestDiagnostic TestReplySeen(tPort, tReply)
   TestAssert "ten minutes for the default room", tReply["ok"] is true and sWaitDuring is 600000
   TestAssert "its server is closed", TestStopServers() is empty
   put TestStartServer("200 OK", tBody) into tPort
   put "http://127.0.0.1:" & tPort into tSettings["baseUrl"]
   put 32000 into tSettings["maxTokens"]
   put xtaAsk(tSettings, empty, TestTurns()) into tReply
   TestDiagnostic TestReplySeen(tPort, tReply)
   TestAssert "fifteen for twice as much", tReply["ok"] is true and sWaitDuring is 900000 \
         and xtaJsonText(xtaJsonMember(xtaJsonParse(TestRequestBody()), "max_tokens")) is 32000
   TestAssert "its server is closed", TestStopServers() is empty
   put TestStartServer("200 OK", tBody) into tPort
   put "http://127.0.0.1:" & tPort into tSettings["baseUrl"]
   put 60 into tSettings["timeout"]
   put xtaAsk(tSettings, empty, TestTurns()) into tReply
   TestDiagnostic TestReplySeen(tPort, tReply)
   TestAssert "as long as the user said", tReply["ok"] is true and sWaitDuring is 60000
   TestAssert "and the engine's is put back", the socketTimeoutInterval is tOldTimeout
   TestAssert "its server is closed", TestStopServers() is empty
end TestAskWaitsForTheAnswer

on TestAskOpenAI
   local tPort, tSettings, tReply, tDoc
   put TestStartServer("200 OK", "{" & TestQ("choices") & ":[{" & TestQ("message") & ":{" & TestQ("role") & ":" & TestQ("assistant") & "," & \
         TestQ("content") & ":" & TestQ("Hello") & "}," & TestQ("finish_reason") & ":" & TestQ("stop") & "}]}") into tPort
   put "openai" into tSettings["provider"]
   put "http://127.0.0.1:" & tPort & "/v1/" into tSettings["baseUrl"]
   put "sk-local" into tSettings["key"]
   put "test-model" into tSettings["model"]
   put xtaAsk(tSettings, "System text", TestTurns()) into tReply
   TestDiagnostic sRequest
   TestAssert "the request went to /v1/chat/completions", sRequest begins with "POST /v1/chat/completions HTTP/1.1"
   TestAssert "the bearer token", TestRequestHeader("Authorization") is "Bearer sk-local"
   put xtaJsonParse(TestRequestBody()) into tDoc
   TestAssert "the system prompt is the first message", xtaJsonText(xtaJsonGet(tDoc, "messages/1/content")) is "System text"
   TestAssert "the answer", tReply["ok"] is true and tReply["text"] is "Hello"
end TestAskOpenAI

on TestAskRefusedKey
   local tPort, tSettings, tReply
   TestNeedsLibURL
   put TestStartServer("401 Unauthorized", "{" & TestQ("type") & ":" & TestQ("error") & "," & TestQ("error") & ":{" & TestQ("type") & ":" & \
         TestQ("authentication_error") & "," & TestQ("message") & ":" & TestQ("invalid x-api-key") & "}}") into tPort
   put "anthropic" into tSettings["provider"]
   put "http://127.0.0.1:" & tPort into tSettings["baseUrl"]
   put "wrong" into tSettings["key"]
   put "test-model" into tSettings["model"]
   put xtaAsk(tSettings, empty, TestTurns()) into tReply
   TestDiagnostic tReply["error"]
   TestAssert "not ok", tReply["ok"] is false
   TestAssert "says the key was refused", tReply["error"] contains "API key" and tReply["error"] contains "invalid x-api-key"
end TestAskRefusedKey

on TestAskNoServer
   local tPort, tSettings, tReply
   -- A port that was open a moment ago and is closed now
   accept connections on port 0 with message "xtaTestServerAccept"
   put it into tPort
   close socket tPort
   put "openai" into tSettings["provider"]
   put "http://127.0.0.1:" & tPort into tSettings["baseUrl"]
   put "test-model" into tSettings["model"]
   put xtaAsk(tSettings, empty, TestTurns()) into tReply
   TestDiagnostic tReply["error"]
   TestAssert "not ok", tReply["ok"] is false
   TestAssert "says why", tReply["error"] is not empty
   TestAssert "and what to try, for a server of the user's own", line 2 of tReply["error"] begins with "Is the server running?"
   put "anthropic" into tSettings["provider"]
   put xtaAsk(tSettings, empty, TestTurns()) into tReply
   TestAssert "not for Anthropic's API", the number of lines of tReply["error"] is 1
end TestAskNoServer

on TestListModels
   local tPort, tSettings, tResult
   put TestStartServer("200 OK", "{" & TestQ("data") & ":[{" & TestQ("id") & ":" & TestQ("model-a") & "}]}") into tPort
   put "anthropic" into tSettings["provider"]
   put "http://127.0.0.1:" & tPort into tSettings["baseUrl"]
   put "sk-local" into tSettings["key"]
   put xtaListModels(tSettings) into tResult
   TestDiagnostic sRequest
   TestAssert "asked for the models", sRequest begins with "GET /v1/models?limit=100 HTTP/1.1"
   TestAssert "with the key", TestRequestHeader("x-api-key") is "sk-local"
   TestAssert "the list", tResult["models"] is "model-a"
end TestListModels

--------------------------------------------------------------------------------
-- Round trips to a server that answers each request line as it was told

private function TestStartRoutes
   put empty into sRouteLog
   put empty into sRouteBodies
   TestSkipIfNot "sockets"
   accept connections on port 0 with message "xtaTestRouteAccept"
   put it & return after sServers
   return it
end TestStartRoutes

private command TestRoute pRequestLine, pStatus, pBody
   local tBytes
   put textEncode(pBody, "UTF-8") into tBytes
   put "HTTP/1.1" && pStatus & crlf & "Content-Type: application/json" & crlf & \
         "Content-Length:" && the number of bytes of tBytes & crlf & "Connection: close" & crlf & crlf & tBytes into sRoutes[pRequestLine]
end TestRoute

on xtaTestRouteAccept pSocket
   read from socket pSocket until crlf & crlf with message "xtaTestRouteHeaders"
end xtaTestRouteAccept

on xtaTestRouteHeaders pSocket, pData
   local tLength, tLine
   put word 1 to 2 of line 1 of pData & return after sRouteLog
   repeat for each line tLine in pData
      if tLine begins with "Content-Length:" then
         put word 2 of tLine into tLength
      end if
   end repeat
   if tLength is an integer and tLength > 0 then
      read from socket pSocket for tLength bytes with message "xtaTestRouteBody"
   else
      xtaTestRouteBody pSocket, empty
   end if
end xtaTestRouteHeaders

on xtaTestRouteBody pSocket, pData
   local tLine, tResponse
   put the number of lines of sRouteLog into tLine
   put textDecode(pData, "UTF-8") into sRouteBodies[tLine]
   put sRoutes[line tLine of sRouteLog] into tResponse
   if tResponse is empty then
      put "HTTP/1.1 404 Not Found" & crlf & "Content-Length: 0" & crlf & "Connection: close" & crlf & crlf into tResponse
   end if
   write tResponse to socket pSocket
   close socket pSocket
end xtaTestRouteBody

private function TestChatAnswer
   return "{" & TestQ("choices") & ":[{" & TestQ("message") & ":{" & TestQ("role") & ":" & TestQ("assistant") & "," & \
         TestQ("content") & ":" & TestQ("Hello") & "}," & TestQ("finish_reason") & ":" & TestQ("stop") & "}]}"
end TestChatAnswer

private function TestLocalSettings pPort, pContext
   local tSettings
   put "openai" into tSettings["provider"]
   put "http://127.0.0.1:" & pPort & "/v1" into tSettings["baseUrl"]
   put "qwen/qwen3-8b" into tSettings["model"]
   put pContext into tSettings["contextLength"]
   return tSettings
end TestLocalSettings

-- Without a context length, only the request goes, as before
on TestAskLocalWithoutContextLength
   local tPort, tReply
   delete variable sRoutes
   put TestStartRoutes() into tPort
   TestRoute "POST /v1/chat/completions", "200 OK", TestChatAnswer()
   TestRoute "GET /api/v1/models", "200 OK", TestModelList("qwen/qwen3-8b", 32768, "qwen/qwen3-8b" & tab & 4096)
   put xtaAsk(TestLocalSettings(tPort, empty), "System text", TestTurns()) into tReply
   close socket tPort
   TestDiagnostic sRouteLog
   TestAssert "the answer", tReply["ok"] is true and tReply["text"] is "Hello"
   TestAssert "only the request", sRouteLog is ("POST /v1/chat/completions" & return)
   TestAssert "and the request has no new member", not (sRouteBodies[1] contains "context")
end TestAskLocalWithoutContextLength

-- LM Studio has the model loaded with less: it is unloaded and loaded with
-- the context the user set, then the request goes
on TestAskLocalReloadsWithTheContext
   local tPort, tReply, tDoc
   delete variable sRoutes
   put TestStartRoutes() into tPort
   TestRoute "GET /api/v1/models", "200 OK", TestModelList("qwen/qwen3-8b", 32768, "qwen/qwen3-8b" & tab & 4096)
   TestRoute "POST /api/v1/models/unload", "200 OK", "{" & TestQ("instance_id") & ":" & TestQ("qwen/qwen3-8b") & "}"
   TestRoute "POST /api/v1/models/load", "200 OK", "{" & TestQ("type") & ":" & TestQ("llm") & "," & TestQ("instance_id") & ":" & TestQ("qwen/qwen3-8b") & "," & TestQ("status") & ":" & TestQ("loaded") & "}"
   TestRoute "POST /v1/chat/completions", "200 OK", TestChatAnswer()
   put xtaAsk(TestLocalSettings(tPort, 16384), "System text", TestTurns()) into tReply
   close socket tPort
   TestDiagnostic sRouteLog
   TestAssert "the answer", tReply["ok"] is true and tReply["text"] is "Hello"
   TestAssert "asked for the list, unloaded, loaded, then asked", sRouteLog is \
         ("GET /api/v1/models" & return & "POST /api/v1/models/unload" & return & "POST /api/v1/models/load" & return & "POST /v1/chat/completions" & return)
   TestAssert "unloaded the instance with less", xtaJsonText(xtaJsonMember(xtaJsonParse(sRouteBodies[2]), "instance_id")) is "qwen/qwen3-8b"
   put xtaJsonParse(sRouteBodies[3]) into tDoc
   TestAssert "loaded the model with the context", xtaJsonText(xtaJsonMember(tDoc, "model")) is "qwen/qwen3-8b" \
         and xtaJsonText(xtaJsonMember(tDoc, "context_length")) is 16384
   TestAssert "and the request has no new member", not (sRouteBodies[4] contains "context")
end TestAskLocalReloadsWithTheContext

-- Loaded with enough: only the list is asked for
on TestAskLocalAlreadyLoaded
   local tPort, tReply
   delete variable sRoutes
   put TestStartRoutes() into tPort
   TestRoute "GET /api/v1/models", "200 OK", TestModelList("qwen/qwen3-8b", 32768, "qwen/qwen3-8b" & tab & 16384)
   TestRoute "POST /v1/chat/completions", "200 OK", TestChatAnswer()
   put xtaAsk(TestLocalSettings(tPort, 16384), empty, TestTurns()) into tReply
   close socket tPort
   TestAssert "the answer", tReply["ok"] is true
   TestAssert "nothing loaded", sRouteLog is ("GET /api/v1/models" & return & "POST /v1/chat/completions" & return)
end TestAskLocalAlreadyLoaded

-- A server with no such list (Ollama, llama.cpp: 404) is left as it is
on TestAskLocalServerWithoutTheList
   local tPort, tReply
   delete variable sRoutes
   put TestStartRoutes() into tPort
   TestRoute "POST /v1/chat/completions", "200 OK", TestChatAnswer()
   put xtaAsk(TestLocalSettings(tPort, 16384), empty, TestTurns()) into tReply
   close socket tPort
   TestAssert "the answer", tReply["ok"] is true and tReply["text"] is "Hello"
   TestAssert "the list was asked for, nothing loaded", sRouteLog is ("GET /api/v1/models" & return & "POST /v1/chat/completions" & return)
end TestAskLocalServerWithoutTheList

-- The model is chosen by the name of a loaded copy (LM Studio names a
-- second copy of a model "<model>:2", and the user can name one), and
-- that copy has less. LM Studio loads a model by the model's own name
-- and names the copy itself, so a copy unloaded could not be had back
-- under its name: it is left loaded, the request goes to it as before,
-- and when the request is refused the error says which name to choose
on TestAskLocalNamedCopyIsLeftLoaded
   local tPort, tReply, tSettings
   delete variable sRoutes
   put TestStartRoutes() into tPort
   TestRoute "GET /api/v1/models", "200 OK", TestModelList("qwen/qwen3-8b", 32768, "qwen/qwen3-8b" & tab & 32768 & return & "qwen/qwen3-8b:2" & tab & 4096)
   TestRoute "POST /api/v1/models/unload", "200 OK", "{" & TestQ("instance_id") & ":" & TestQ("qwen/qwen3-8b:2") & "}"
   TestRoute "POST /api/v1/models/load", "404 Not Found", "{" & TestQ("error") & ":{" & TestQ("message") & ":" & TestQ("Model not found") & "}}"
   TestRoute "POST /v1/chat/completions", "400 Bad Request", "{" & TestQ("error") & ":" & TestQ("the model is loaded with context length of only 4096 tokens") & "}"
   put TestLocalSettings(tPort, 16384) into tSettings
   put "qwen/qwen3-8b:2" into tSettings["model"]
   put xtaAsk(tSettings, empty, TestTurns()) into tReply
   close socket tPort
   TestDiagnostic sRouteLog
   TestDiagnostic tReply["error"]
   TestAssert "the list was asked for, nothing unloaded or loaded, then the request", sRouteLog is \
         ("GET /api/v1/models" & return & "POST /v1/chat/completions" & return)
   TestAssert "the request names the copy, as before", xtaJsonText(xtaJsonMember(xtaJsonParse(sRouteBodies[2]), "model")) is "qwen/qwen3-8b:2"
   TestAssert "not ok", tReply["ok"] is false
   TestAssert "says what it is loaded with, and which name to choose", tReply["error"] contains "qwen/qwen3-8b:2" \
         and tReply["error"] contains "4096 tokens" and tReply["error"] contains "Choose qwen/qwen3-8b in the Settings"
   -- (and a request that is answered is the answer, with nothing added)
   delete variable sRoutes
   put TestStartRoutes() into tPort
   TestRoute "GET /api/v1/models", "200 OK", TestModelList("qwen/qwen3-8b", 32768, "qwen/qwen3-8b" & tab & 32768 & return & "qwen/qwen3-8b:2" & tab & 4096)
   TestRoute "POST /v1/chat/completions", "200 OK", TestChatAnswer()
   put TestLocalSettings(tPort, 16384) into tSettings
   put "qwen/qwen3-8b:2" into tSettings["model"]
   put xtaAsk(tSettings, empty, TestTurns()) into tReply
   close socket tPort
   TestAssert "answered: the answer", tReply["ok"] is true and tReply["text"] is "Hello" and tReply["error"] is empty
   TestAssert "answered: nothing unloaded or loaded", sRouteLog is ("GET /api/v1/models" & return & "POST /v1/chat/completions" & return)
end TestAskLocalNamedCopyIsLeftLoaded

-- The model could not be loaded with the context, and the request was
-- refused: the error says why it was not loaded
on TestAskLocalLoadFails
   local tPort, tReply
   TestNeedsLibURL
   delete variable sRoutes
   put TestStartRoutes() into tPort
   TestRoute "GET /api/v1/models", "200 OK", TestModelList("qwen/qwen3-8b", 32768, empty)
   TestRoute "POST /api/v1/models/load", "500 Internal Server Error", "{" & TestQ("error") & ":{" & TestQ("message") & ":" & TestQ("Not enough memory") & "}}"
   TestRoute "POST /v1/chat/completions", "400 Bad Request", "{" & TestQ("error") & ":" & TestQ("the model is loaded with context length of only 4096 tokens") & "}"
   put xtaAsk(TestLocalSettings(tPort, 16384), empty, TestTurns()) into tReply
   close socket tPort
   TestDiagnostic tReply["error"]
   TestAssert "not ok", tReply["ok"] is false
   TestAssert "says the model could not be loaded, and why", tReply["error"] contains "could not load qwen/qwen3-8b with a context of 16384 tokens" \
         and tReply["error"] contains "Not enough memory"
end TestAskLocalLoadFails

--------------------------------------------------------------------------------
-- The Dictionary, every library of it: the index, and the ranking of its
-- own that the lookup has for the entries nearest a term (xtaNearest stays
-- as it is, for misspelt properties). Pure functions, on an index made up
-- here: xTalk Script, four libraries of extensions and xTalk Builder.

private function TestDictionaryIndexLines
   local tLines
   put xtaDictionaryIndexLine("URL", "glossary", "LiveCode Script", "The address of a file or of something on the internet.") & return into tLines
   put xtaDictionaryIndexLine("URL", "keyword", "LiveCode Script", "Designates a container that is a file or on the internet.", empty, empty, "1.0") & return after tLines
   put xtaDictionaryIndexLine("put", "statement", "LiveCode Builder", "Puts a value into a container.") & return after tLines
   put xtaDictionaryIndexLine("put", "command", "LiveCode Script", "Places a <value> into a <container>.", empty, "text processing", "1.0") & return after tLines
   put xtaDictionaryIndexLine("length", "function", "LiveCode Script", "<return|Returns> the number of <character(glossary)> in a string.", "len", "text processing", "1.0") & return after tLines
   put xtaDictionaryIndexLine("height", "property", "LiveCode Script", "Specifies the distance from an object's top edge to its bottom edge.", empty, "ui", "1.0") & return after tLines
   put xtaDictionaryIndexLine("icon", "property", "LiveCode Script", "Specifies an image to display in a button.", empty, "ui", "1.0") & return after tLines
   put xtaDictionaryIndexLine("asin", "function", "LiveCode Script", "Returns the arc sine of a number, in radians.", empty, "math", "1.0") & return after tLines
   put xtaDictionaryIndexLine("on", "control structure", "LiveCode Script", "Defines a message handler.", empty, empty, "1.0") & return after tLines
   put xtaDictionaryIndexLine("ArrayToJSON", "function", "LiveCode Script", "Parse an array to JSON", empty, empty, "6.7") & return after tLines
   put xtaDictionaryIndexLine("revZipOpenArchive", "command", "LiveCode Script", "Opens a zip archive for processing.", empty, empty, "2.7.3") & return after tLines
   put xtaDictionaryIndexLine("microseconds", "function", "LiveCode Script", "<return|Returns> the number of microseconds since the start of the" & return & "<eon>.", \
         "microsecond, microsec, microsecs", "math", "9.7.1") & return after tLines
   put xtaDictionaryIndexLine("matches", "operator", "LiveCode Script", "Returns true if a string matches a wildcard pattern.", empty, empty, "9.7.1") & return after tLines
   put xtaDictionaryIndexLine("JsonImport", "handler", "JSON Library", "Parse JSON text into a LiveCode value.", empty, "json, library") & return after tLines
   put xtaDictionaryIndexLine("JsonExport", "handler", "JSON Library", "Format a LiveCode value as JSON text", empty, "json, library") & return after tLines
   put xtaDictionaryIndexLine("dgData", "property", "Data Grid", "Get or set the data array that the data grid will display.") & return after tLines
   put xtaDictionaryIndexLine("tsNetGet", "command", "tsNet", "Gets a URL without blocking.") & return after tLines
   put xtaDictionaryIndexLine("lenDecode", "handler", "Made Up Library", "Decodes a made-up thing.") after tLines
   return tLines
end TestDictionaryIndexLines

-- The names of ranked index lines, with commas between them
private function TestDictionaryNames pRanked
   local tNames, tLine
   set the itemDelimiter to tab
   repeat for each line tLine in pRanked["lines"]
      put item 1 of tLine & comma after tNames
   end repeat
   delete the last char of tNames
   return tNames
end TestDictionaryNames

on TestDictionaryIndexLine
   local tLine
   put xtaDictionaryIndexLine("put", "command", "LiveCode Script", "Places a value" & return & "into a" & tab & "container. ", "set, place", "text", "1.0") into tLine
   TestDiagnostic tLine
   set the itemDelimiter to tab
   TestAssert "one line, seven parts", the number of lines of tLine is 1 and the number of items of tLine is 7
   TestAssert "name, type, library", item 1 to 3 of tLine is ("put" & tab & "command" & tab & "LiveCode Script")
   TestAssert "synonyms, introduced, tags", item 4 to 6 of tLine is ("set, place" & tab & "1.0" & tab & "text")
   TestAssert "the summary, on one line", item 7 of tLine is "Places a value into a container."
end TestDictionaryIndexLine

-- The entries nearest a term that has none. With xtaNearest, "json" gave
-- asin, icon and on, and "zip" no revZip command at all.
on TestDictionaryRankNearATerm
   local tLines, tRanked, tNames
   put TestDictionaryIndexLines() into tLines
   put xtaDictionaryRank(tLines, "json", empty, empty, false, true) into tRanked
   put TestDictionaryNames(tRanked) into tNames
   TestDiagnostic tNames
   TestAssert "json: the names that begin with it, then one that holds it", tNames is "JsonExport,JsonImport,ArrayToJSON"
   TestAssert "json: nothing a letter or two away", not ("asin" is among the items of tNames) and not ("icon" is among the items of tNames) \
         and not ("on" is among the items of tNames)
   TestAssert "json: how many", tRanked["count"] is 3 and tRanked["words"] is 1 and tRanked["matched"] is 1

   put TestDictionaryNames(xtaDictionaryRank(tLines, "zip", empty, empty, false, true)) into tNames
   TestDiagnostic tNames
   TestAssert "zip: the name that holds it", tNames is "revZipOpenArchive"

   put TestDictionaryNames(xtaDictionaryRank(tLines, "lenght", empty, empty, false, true)) into tNames
   TestDiagnostic tNames
   TestAssert "two letters changed places", tNames is "length"
   put TestDictionaryNames(xtaDictionaryRank(tLines, "heigth", empty, empty, false, true)) into tNames
   TestAssert "the same for another word", tNames is "height"
   put TestDictionaryNames(xtaDictionaryRank(tLines, "icom", empty, empty, false, true)) into tNames
   TestAssert "a letter away, for a short word", tNames is "icon"
   put TestDictionaryNames(xtaDictionaryRank(tLines, "ocom", empty, empty, false, true)) into tNames
   TestAssert "but not two", tNames is empty
   put TestDictionaryNames(xtaDictionaryRank(tLines, "mikrosekonds", empty, empty, false, true)) into tNames
   TestAssert "two letters away, for a long word", tNames is "microseconds"

   put TestDictionaryNames(xtaDictionaryRank(tLines, "microsec", empty, empty, false, true)) into tNames
   TestAssert "a synonym", tNames is "microseconds"
   put TestDictionaryNames(xtaDictionaryRank(tLines, "len", empty, empty, false, true)) into tNames
   TestDiagnostic tNames
   TestAssert "a synonym comes before a name that begins with the word", tNames is "length,lenDecode"

   put TestDictionaryNames(xtaDictionaryRank(tLines, "tsNetGetSync", empty, empty, false, true)) into tNames
   TestAssert "a name the term holds", tNames is "tsNetGet"
   put TestDictionaryNames(xtaDictionaryRank(tLines, "button", empty, empty, false, true)) into tNames
   TestAssert "a word of a summary", tNames is "icon"
   put TestDictionaryNames(xtaDictionaryRank(tLines, "math", empty, empty, false, true)) into tNames
   TestDiagnostic tNames
   TestAssert "a tag", tNames is "asin,microseconds"
   put TestDictionaryNames(xtaDictionaryRank(tLines, "zzzzzz", empty, empty, false, true)) into tNames
   TestAssert "nothing near", tNames is empty

   -- A name that is the word comes first, xTalk Script's before xTalk
   -- Builder's, and an entry of the language before the glossary's
   put xtaDictionaryRank(tLines, "put", empty, empty, false, true) into tRanked
   set the itemDelimiter to tab
   TestDiagnostic tRanked["lines"]
   TestAssert "xTalk Script's entry before xTalk Builder's", item 1 to 3 of line 1 of tRanked["lines"] is ("put" & tab & "command" & tab & "LiveCode Script") \
         and item 1 to 3 of line 2 of tRanked["lines"] is ("put" & tab & "statement" & tab & "LiveCode Builder")
   put xtaDictionaryRank(tLines, "url", empty, empty, false, true) into tRanked
   TestDiagnostic tRanked["lines"]
   TestAssert "the keyword before the glossary's entry", item 2 of line 1 of tRanked["lines"] is "keyword" and item 2 of line 2 of tRanked["lines"] is "glossary"
   TestAssert "then the entries that speak of it", item 1 of line 3 of tRanked["lines"] is "tsNetGet"
end TestDictionaryRankNearATerm

on TestDictionaryListLine
   local tLines, tLong
   put TestDictionaryIndexLines() into tLines
   TestAssert "an entry of xTalk Script", xtaDictionaryListLine(line lineOffset("put" & tab & "command", tLines) of tLines) \
         is "put (command, xTalk Script): Places a value into a container."
   TestAssert "the marks round other entries' names are gone, and it is one line", \
         xtaDictionaryListLine(line lineOffset("microseconds" & tab, tLines) of tLines) \
         is "microseconds (function, xTalk Script): Returns the number of microseconds since the start of the eon."
   TestAssert "a mark that names a kind of entry", xtaDictionaryListLine(line lineOffset("length" & tab, tLines) of tLines) \
         is "length (function, xTalk Script): Returns the number of character in a string."
   TestAssert "an entry of a library", xtaDictionaryListLine(line lineOffset("JsonImport" & tab, tLines) of tLines) \
         is "JsonImport (handler, JSON Library): Parse JSON text into a LiveCode value."
   TestAssert "an entry of xTalk Builder", xtaDictionaryListLine(line lineOffset("put" & tab & "statement", tLines) of tLines) \
         is "put (statement, xTalk Builder): Puts a value into a container."
   TestAssert "a name alone", xtaDictionaryListLine(xtaDictionaryIndexLine("mergJSON")) is "mergJSON"
   repeat 60
      put "word " after tLong
   end repeat
   put xtaDictionaryListLine(xtaDictionaryIndexLine("x", "command", "Lib", tLong)) into tLong
   TestAssert "a long summary is cut", tLong begins with "x (command, Lib): word word" and tLong ends with " ..." and the number of chars of tLong < 240
end TestDictionaryListLine

-- An entry of a library other than xTalk Script names its library; one of
-- xTalk Script reads as it always did
on TestDictionaryTextNamesTheLibrary
   local tEntries, tText, tBefore, tIndex
   put TestDictionaryEntry("put", "command") into tEntries[1]
   put xtaDictionaryText("put", tEntries) into tBefore
   put "LiveCode Script" into tEntries[1]["library"]
   put xtaDictionaryText("put", tEntries) into tText
   TestAssert "xTalk Script's entry is as it was", tText is tBefore and "put (command)" is among the lines of tText
   put "JSON Library" into tEntries[1]["library"]
   put "JsonImport" into tEntries[1]["display name"]
   put "handler" into tEntries[1]["Type"]
   put xtaDictionaryText("JsonImport", tEntries) into tText
   TestDiagnostic line 1 to 4 of tText
   TestAssert "a library's entry names it", "JsonImport (handler, JSON Library)" is among the lines of tText \
         and line 1 of tText begins with ("The Dictionary's entry for" && quote & "JsonImport" & quote)
   TestAssert "and the rest is the same", line 4 to -1 of tText is line 4 to -1 of tBefore
   put "LiveCode Builder" into tEntries[1]["library"]
   put xtaDictionaryText("JsonImport", tEntries) into tText
   TestAssert "xTalk Builder's entry says what xTalk Builder is", "JsonImport (handler, xTalk Builder)" is among the lines of tText \
         and line -1 of tText begins with "xTalk Builder is the language extensions are written in"
   -- More entries than are given whole
   repeat with tIndex = 1 to 6
      put TestDictionaryEntry("put", "command") into tEntries[tIndex]
   end repeat
   put "Data Grid" into tEntries[6]["library"]
   put xtaDictionaryText("put", tEntries) into tText
   TestAssert "the entries only named name their library too", "Also: put (command)" is among the lines of tText \
         and "Also: put (command, Data Grid)" is among the lines of tText
end TestDictionaryTextNamesTheLibrary

-- A search of the Dictionary: the entries that have the words, the best
-- first, and what type, library and new_only leave of them

private function TestDictionaryCount pRanked
   return pRanked["count"]
end TestDictionaryCount

on TestDictionaryRankASearch
   local tLines, tRanked, tNames
   put TestDictionaryIndexLines() into tLines
   put xtaDictionaryRank(tLines, "json", empty, empty, false, false) into tRanked
   TestAssert "one word", TestDictionaryNames(tRanked) is "JsonExport,JsonImport,ArrayToJSON" and tRanked["count"] is 3
   put xtaDictionaryRank(tLines, "parse json", empty, empty, false, false) into tRanked
   TestDiagnostic TestDictionaryNames(tRanked)
   TestAssert "two words: the entries that have both, then the one that has one", TestDictionaryNames(tRanked) is "JsonImport,ArrayToJSON,JsonExport" \
         and tRanked["words"] is 2 and tRanked["matched"] is 2
   put xtaDictionaryRank(tLines, "json banana", empty, empty, false, false) into tRanked
   TestAssert "no entry has both: those with one", TestDictionaryNames(tRanked) is "JsonExport,JsonImport,ArrayToJSON" \
         and tRanked["words"] is 2 and tRanked["matched"] is 1
   put xtaDictionaryRank(tLines, "the URL of a file", empty, empty, false, false) into tRanked
   set the itemDelimiter to tab
   TestDiagnostic tRanked["lines"]
   TestAssert "little words are left out", tRanked["words"] is 2 and tRanked["count"] is 3 \
         and item 1 to 2 of line 1 of tRanked["lines"] is ("URL" & tab & "keyword") and item 1 to 2 of line 2 of tRanked["lines"] is ("URL" & tab & "glossary") \
         and item 1 of line 3 of tRanked["lines"] is "tsNetGet"
   TestAssert "a word of two letters alone is a name or the start of one", TestDictionaryNames(xtaDictionaryRank(tLines, "on", empty, empty, false, false)) is "on"
   TestAssert "a word spelt wrong finds nothing in a search", TestDictionaryCount(xtaDictionaryRank(tLines, "lenght", empty, empty, false, false)) is 0
   TestAssert "nothing asked for, nothing given", TestDictionaryCount(xtaDictionaryRank(empty, "json", empty, empty, false, false)) is 0

   -- The type
   put TestDictionaryNames(xtaDictionaryRank(tLines, "json", "handler", empty, false, false)) into tNames
   TestAssert "of a type", tNames is "JsonExport,JsonImport"
   put TestDictionaryNames(xtaDictionaryRank(tLines, "json", "Functions", empty, false, false)) into tNames
   TestAssert "a library's handler is a function too, and a plural is its type", tNames is "JsonExport,JsonImport,ArrayToJSON"
   put TestDictionaryNames(xtaDictionaryRank(tLines, "json", "property", empty, false, false)) into tNames
   TestAssert "none of that type", tNames is empty
   put TestDictionaryNames(xtaDictionaryRank(tLines, empty, "control", empty, false, false)) into tNames
   TestAssert "part of a type's name, and no word: every entry of it", tNames is "on"

   -- The library
   put xtaDictionaryRank(tLines, empty, empty, "json", false, false) into tRanked
   TestAssert "of a library, by name", TestDictionaryNames(tRanked) is "JsonExport,JsonImport" and tRanked["words"] is 0
   TestAssert "a library's name without its space", TestDictionaryNames(xtaDictionaryRank(tLines, empty, empty, "datagrid", false, false)) is "dgData"
   TestAssert "xTalk Script by the name the model is told", TestDictionaryCount(xtaDictionaryRank(tLines, empty, empty, "xtalk script", false, false)) is 12
   TestAssert "and by the name the IDE files it under", TestDictionaryCount(xtaDictionaryRank(tLines, empty, empty, "LiveCode Script", false, false)) is 12
   TestAssert "xTalk Builder", TestDictionaryNames(xtaDictionaryRank(tLines, "put", empty, "builder", false, false)) is "put"
   TestAssert "a word of a library's name finds its entries, after the rest", \
         TestDictionaryNames(xtaDictionaryRank(tLines, "grid", empty, empty, false, false)) is "dgData"

   -- New in OXT-Beyond's engine
   put TestDictionaryNames(xtaDictionaryRank(tLines, empty, empty, empty, true, false)) into tNames
   TestAssert "the new entries, by name", tNames is "matches,microseconds"
   TestAssert "a word among the new", TestDictionaryNames(xtaDictionaryRank(tLines, "micro", empty, empty, true, false)) is "microseconds"
   TestAssert "a library's entry is not taken for new", TestDictionaryCount(xtaDictionaryRank(tLines, "json", empty, empty, true, false)) is 0
   TestAssert "all three", TestDictionaryNames(xtaDictionaryRank(tLines, "string", "operator", "script", true, false)) is "matches"
end TestDictionaryRankASearch

on TestDictionaryIsNew
   TestAssert "version 9.7.1", xtaDictionaryIsNew("9.7.1") is true
   TestAssert "version 9.7", xtaDictionaryIsNew("9.7") is true
   TestAssert "a build of 9.7", xtaDictionaryIsNew("9.7.0-dp-1") is true
   TestAssert "version 9.10", xtaDictionaryIsNew("9.10") is true
   TestAssert "version 10.0", xtaDictionaryIsNew("10.0") is true
   TestAssert "version 9.6.3 is LiveCode's", xtaDictionaryIsNew("9.6.3") is false
   TestAssert "version 9 alone", xtaDictionaryIsNew("9") is false
   TestAssert "version 1.0", xtaDictionaryIsNew("1.0") is false
   TestAssert "no version", xtaDictionaryIsNew(empty) is false
   TestAssert "not a version", xtaDictionaryIsNew("?.?") is false
end TestDictionaryIsNew

--------------------------------------------------------------------------------
-- What a request leaves to other scripts, and how it ends
--
-- A server of this process that can hold its answer to the assistant
-- while other scripts make requests of their own, each to a server of its
-- own (two more ports: libURL sends the loads for one server one after
-- another, and ends one only when the requests begun after it have
-- ended): the three ports; the head of every request read, by number, and
-- how many; which request each socket brought; the answers to the
-- assistant's requests, in order (the last one again when they run out);
-- which of them to hold, and the socket held; and what the other script
-- saw

local sLoopPort, sLoopEarlyPort, sLoopLatePort, sLoopHeads, sLoopCount, sLoopOf, sLoopAnswers, sLoopAsked
local sLoopHold, sLoopHeld, sLoopSeen

-- A whole answer of the server: pHeaders are more header lines, or empty
private function TestLoopAnswer pStatus, pBody, pHeaders
   local tBytes, tHead, tLine
   put textEncode(pBody, "UTF-8") into tBytes
   put "HTTP/1.1" && pStatus & crlf & "Content-Type: application/json" & crlf into tHead
   repeat for each line tLine in pHeaders
      put tLine & crlf after tHead
   end repeat
   return tHead & "Content-Length:" && the number of bytes of tBytes & crlf & "Connection: close" & crlf & crlf & tBytes
end TestLoopAnswer

-- An answer of Anthropic's API that says pText
private function TestLoopHello pText
   return "{" & TestQ("content") & ":[{" & TestQ("type") & ":" & TestQ("text") & "," & TestQ("text") & ":" & TestQ(pText) & "}]," & \
         TestQ("stop_reason") & ":" & TestQ("end_turn") & "}"
end TestLoopHello

private function TestLoopServer
   delete variable sLoopHeads
   delete variable sLoopOf
   delete variable sLoopAnswers
   delete variable sLoopSeen
   put 0 into sLoopCount
   put 0 into sLoopAsked
   put empty into sLoopHold
   put empty into sLoopHeld
   TestSkipIfNot "sockets"
   accept connections on port 0 with message "xtaTestLoopAccept"
   put it into sLoopEarlyPort
   put it & return after sServers
   accept connections on port 0 with message "xtaTestLoopAccept"
   put it into sLoopLatePort
   put it & return after sServers
   accept connections on port 0 with message "xtaTestLoopAccept"
   put it into sLoopPort
   put it & return after sServers
   return it
end TestLoopServer

private function TestLoopSettings
   local tSettings
   put "anthropic" into tSettings["provider"]
   put "http://127.0.0.1:" & sLoopPort into tSettings["baseUrl"]
   put "sk-loop-secret" into tSettings["key"]
   put "test-model" into tSettings["model"]
   return tSettings
end TestLoopSettings

-- The head of the request for pPath, or empty when none came
private function TestLoopHead pPath
   local tNumber
   repeat with tNumber = 1 to sLoopCount
      if word 2 of sLoopHeads[tNumber] is pPath then
         return sLoopHeads[tNumber]
      end if
   end repeat
   return empty
end TestLoopHead

-- Waits until the requests for pPaths (items) have come, 5 seconds at most.
-- One can come after the assistant has its answer: now and then the engine
-- holds a socket's message back until the wait under way has ended.
private command TestLoopAwait pPaths
   local tPath, tStart
   put the milliseconds into tStart
   repeat for each item tPath in pPaths
      repeat while TestLoopHead(tPath) is empty and the milliseconds - tStart < 5000
         wait 20 milliseconds with messages
      end repeat
   end repeat
end TestLoopAwait

on xtaTestLoopAccept pSocket
   read from socket pSocket until crlf & crlf with message "xtaTestLoopHead"
end xtaTestLoopAccept

on xtaTestLoopHead pSocket, pData
   local tLine, tLength
   add 1 to sLoopCount
   put pData into sLoopHeads[sLoopCount]
   put sLoopCount into sLoopOf[pSocket]
   repeat for each line tLine in pData
      if tLine begins with "Content-Length:" then
         put word 2 of tLine into tLength
      end if
   end repeat
   if tLength is an integer and tLength > 0 then
      read from socket pSocket for tLength bytes with message "xtaTestLoopBody"
   else
      xtaTestLoopBody pSocket, empty
   end if
end xtaTestLoopHead

on xtaTestLoopBody pSocket, pData
   local tHead
   put sLoopHeads[sLoopOf[pSocket]] into tHead
   if word 2 of tHead begins with "/other" then
      -- another script's request: answered at once (and one that libURL
      -- sent on from the assistant's, refused for want of a key)
      if word 2 of tHead begins with "/other-denied" then
         write TestLoopAnswer("401 Unauthorized", TestLoopError("authentication_error", "no key")) to socket pSocket
      else
         write TestLoopAnswer("200 OK", "other") to socket pSocket
      end if
      close socket pSocket
      if TestLoopHead("/other-early") is not empty and TestLoopHead("/other-late") is not empty then
         send "xtaTestLoopRelease" to me in 50 milliseconds
      end if
      exit xtaTestLoopBody
   end if
   add 1 to sLoopAsked
   if sLoopHold is sLoopAsked then
      -- the assistant's request waits for its answer, and meanwhile
      -- another script does what scripts do
      put pSocket into sLoopHeld
      send "xtaTestLoopMeanwhile" to me in 0 milliseconds
      send "xtaTestLoopRelease" to me in 5 seconds
      exit xtaTestLoopBody
   end if
   write TestLoopNext() to socket pSocket
   close socket pSocket
end xtaTestLoopBody

private function TestLoopNext
   if sLoopAnswers[sLoopAsked] is not empty then
      return sLoopAnswers[sLoopAsked]
   end if
   return sLoopAnswers[the number of elements of sLoopAnswers]
end TestLoopNext

on xtaTestLoopRelease
   local tSocket
   if sLoopHeld is empty then
      exit xtaTestLoopRelease
   end if
   put sLoopHeld into tSocket
   put empty into sLoopHeld
   if tSocket is among the lines of the openSockets then
      write TestLoopNext() to socket tSocket
      close socket tSocket
   end if
end xtaTestLoopRelease

-- Another script, while the assistant waits for its answer: a request that
-- does not wait, one that does, and a look at the httpHeaders
on xtaTestLoopMeanwhile
   put the httpHeaders into sLoopSeen["headers"]
   if sLoopSeen["stop"] is true then
      -- (TestStopEndsTheRequest) Stop, as the user presses it
      put xtaHttpCancel() into sLoopSeen["cancelled"]
      exit xtaTestLoopMeanwhile
   end if
   if sLoopSeen["again"] is true then
      -- (TestAskWhileAnotherRequestWaits)
      put xtaAsk(TestLoopSettings(), empty, TestTurns()) into sLoopSeen["reply"]
      put the httpHeaders into sLoopSeen["headersAfter"]
      xtaTestLoopRelease
      exit xtaTestLoopMeanwhile
   end if
   load url ("http://127.0.0.1:" & sLoopLatePort & "/other-late") with message "xtaTestLoopLoaded"
   get url ("http://127.0.0.1:" & sLoopLatePort & "/other-waits")
   put the result into sLoopSeen["waits"]
end xtaTestLoopMeanwhile

-- Another script whose message was due before the assistant's request began
on xtaTestLoopEarly
   load url ("http://127.0.0.1:" & sLoopEarlyPort & "/other-early") with message "xtaTestLoopLoaded"
end xtaTestLoopEarly

on xtaTestLoopLoaded pUrl, pStatus
   put pUrl && pStatus & return after sLoopSeen["loaded"]
end xtaTestLoopLoaded

-- The httpHeaders carry the key only until libURL has its copy: a request
-- that another script starts while the assistant waits for its answer goes
-- with the user's own headers, as it would with no assistant. They used to
-- stay set until the answer came, and "load url" took the key along.
on TestAskKeepsTheKeyToItself
   local tPort, tReply, tHead
   put TestLoopServer() into tPort
   put TestLoopAnswer("200 OK", TestLoopHello("Hi")) into sLoopAnswers[1]
   put 1 into sLoopHold
   set the httpHeaders to "X-Before: 1"
   send "xtaTestLoopEarly" to me in 0 milliseconds
   put xtaAsk(TestLoopSettings(), "System text", TestTurns()) into tReply
   TestLoopAwait "/other-early,/other-late"
   TestDiagnostic "loaded:" && sLoopSeen["loaded"]
   TestDiagnostic "the request that waits:" && sLoopSeen["waits"]
   TestAssert "the answer came", tReply["ok"] is true and tReply["text"] is "Hi"
   put TestLoopHead("/v1/messages") into tHead
   TestAssert "the assistant's request carried the key", tHead contains "x-api-key: sk-loop-secret"
   put TestLoopHead("/other-early") into tHead
   TestDiagnostic tHead
   TestAssert "a request that was due when the assistant's began came", tHead is not empty
   TestAssert "without the key", not (tHead contains "sk-loop-secret") and not (tHead contains "x-api-key")
   TestAssert "with the user's own headers", tHead contains "X-Before: 1"
   put TestLoopHead("/other-late") into tHead
   TestDiagnostic tHead
   TestAssert "a request begun during the wait came", tHead is not empty
   TestAssert "without the key", not (tHead contains "sk-loop-secret") and not (tHead contains "x-api-key")
   TestAssert "with the user's own headers", tHead contains "X-Before: 1"
   TestAssert "a script that looked during the wait saw the user's own headers", sLoopSeen["headers"] is "X-Before: 1"
   TestAssert "and they are there afterwards", the httpHeaders is "X-Before: 1"
   set the httpHeaders to empty
   unload url ("http://127.0.0.1:" & sLoopEarlyPort & "/other-early")
   unload url ("http://127.0.0.1:" & sLoopLatePort & "/other-late")
end TestAskKeepsTheKeyToItself

-- libURL waits for one answer at a time. A request made while another
-- waits is refused at once: the user is told so in plain words, the
-- headers of neither stay behind, and the first request is not harmed.
on TestAskWhileAnotherRequestWaits
   local tPort, tReply, tAgain
   TestNeedsLibURL
   put TestLoopServer() into tPort
   put TestLoopAnswer("200 OK", TestLoopHello("First")) into sLoopAnswers[1]
   put 1 into sLoopHold
   put true into sLoopSeen["again"]
   set the httpHeaders to "X-Before: 1"
   put xtaAsk(TestLoopSettings(), empty, TestTurns()) into tReply
   put sLoopSeen["reply"] into tAgain
   TestDiagnostic tAgain["error"]
   TestAssert "the second request is not sent", tAgain["ok"] is false and sLoopAsked is 1
   TestAssert "and says the IDE is waiting for another", tAgain["error"] contains "still waiting for the answer to another request"
   TestAssert "in a sentence of its own", not (tAgain["error"] contains "could not be reached") \
         and not (tAgain["error"] contains "Previous request")
   TestAssert "its headers did not stay", sLoopSeen["headersAfter"] is "X-Before: 1"
   TestAssert "the first request got its answer", tReply["ok"] is true and tReply["text"] is "First"
   TestAssert "and the user's headers are there afterwards", the httpHeaders is "X-Before: 1"
   set the httpHeaders to empty
end TestAskWhileAnotherRequestWaits

-- libURL keeps the head of the last request it wrote, and any script may
-- ask for it: the key is taken out of that too
on TestAskLeavesNoKeyInTheLastHeaders
   local tPort, tReply, tLast, tSettings
   if TestIsInStandalone() then
      TestSkip "the last request's headers", "libURL's own record, of the IDE's libURL"
      exit TestAskLeavesNoKeyInTheLastHeaders
   end if
   put TestLoopServer() into tPort
   put TestLoopAnswer("200 OK", TestLoopHello("Hi")) into sLoopAnswers[1]
   put xtaAsk(TestLoopSettings(), empty, TestTurns()) into tReply
   put libURLLastHTTPHeaders() into tLast
   TestDiagnostic tLast
   TestAssert "the answer came", tReply["ok"] is true
   TestAssert "the record is of this request", tLast contains "POST /v1/messages"
   TestAssert "without the key", not (tLast contains "sk-loop-secret") and not (tLast contains "x-api-key")
   put TestLoopSettings() into tSettings
   put "openai" into tSettings["provider"]
   put xtaAsk(tSettings, empty, TestTurns()) into tReply
   put libURLLastHTTPHeaders() into tLast
   TestDiagnostic tLast
   TestAssert "nor the bearer token", tLast contains "POST /chat/completions" \
         and not (tLast contains "sk-loop-secret") and not (tLast contains "Authorization")
end TestAskLeavesNoKeyInTheLastHeaders

-- A request the provider could not take just then is asked again after a
-- moment; one it refused is not
on TestRetryWait
   local tReply
   put false into tReply["ok"]
   put true into tReply["retry"]
   TestAssert "after 2, 4 and 8 seconds", xtaRetryWait(tReply, 0) is 2 and xtaRetryWait(tReply, 1) is 4 and xtaRetryWait(tReply, 2) is 8
   TestAssert "three times, and no more", xtaRetryWait(tReply, 3) is empty and xtaRetryWait(tReply, 9) is empty
   TestAssert "from the first, when it is not said which", xtaRetryWait(tReply, empty) is 2
   put 7 into tReply["retryAfter"]
   TestAssert "as long as the provider says", xtaRetryWait(tReply, 0) is 7 and xtaRetryWait(tReply, 2) is 7
   put 0.2 into tReply["retryAfter"]
   TestAssert "a second at least", xtaRetryWait(tReply, 0) is 1
   put 7.5 into tReply["retryAfter"]
   TestAssert "in whole seconds, rounded up", xtaRetryWait(tReply, 0) is 8
   put 60 into tReply["retryAfter"]
   TestAssert "up to a minute", xtaRetryWait(tReply, 0) is 60
   put 61 into tReply["retryAfter"]
   TestAssert "not when it says longer: the user is told instead", xtaRetryWait(tReply, 0) is empty
   put empty into tReply["retryAfter"]
   put false into tReply["retry"]
   TestAssert "not a request that was refused", xtaRetryWait(tReply, 0) is empty
   put true into tReply["retry"]
   put true into tReply["ok"]
   TestAssert "nor one that was answered", xtaRetryWait(tReply, 0) is empty
   TestAssert "nor nothing at all", xtaRetryWait(empty, 0) is empty
end TestRetryWait

-- An error of the provider as JSON, with pMessage as what it says
private function TestLoopError pType, pMessage
   return "{" & TestQ("type") & ":" & TestQ("error") & "," & TestQ("error") & ":{" & TestQ("type") & ":" & TestQ(pType) & "," & \
         TestQ("message") & ":" & TestQ(pMessage) & "}}"
end TestLoopError

-- What xtaAsk says of an answer of pStatus (with pHeaders as more header
-- lines and pBody, or an error of Anthropic's when empty): whether to ask
-- again, a comma, and how long the provider said to wait
private function TestLoopRetry pStatus, pHeaders, pBody
   local tReply
   if pBody is empty then
      put TestLoopError("api_error", "Something") into pBody
   end if
   put sLoopAsked + 1 into tReply
   put TestLoopAnswer(pStatus, pBody, pHeaders) into sLoopAnswers[tReply]
   put xtaAsk(TestLoopSettings(), empty, TestTurns()) into tReply
   TestDiagnostic pStatus & ":" && tReply["retry"] & "," & tReply["retryAfter"] && "/" && tReply["error"]
   return (tReply["retry"] is true) & comma & tReply["retryAfter"] & comma & (tReply["ok"] is true)
end TestLoopRetry

on TestAskSaysWhetherToAskAgain
   local tPort, tReply
   TestNeedsLibURL
   put TestLoopServer() into tPort
   TestAssert "an overloaded provider (529)", TestLoopRetry("529 Overloaded") is "true,,false"
   TestAssert "too many requests (429), and how long to wait", TestLoopRetry("429 Too Many Requests", "retry-after: 7") is "true,7,false"
   TestAssert "in milliseconds too", TestLoopRetry("429 Too Many Requests", "retry-after-ms: 1500" & return & "retry-after: 2") is "true,1.5,false"
   TestAssert "an error of the provider's own (500)", TestLoopRetry("500 Internal Server Error") is "true,,false"
   TestAssert "also 502, 503 and 504", TestLoopRetry("502 Bad Gateway") is "true,,false" \
         and TestLoopRetry("503 Service Unavailable", empty, "{" & TestQ("error") & ":" & TestQ("Loading model") & "}") is "true,,false" \
         and TestLoopRetry("504 Gateway Timeout") is "true,,false"
   TestAssert "not a request it could not read (400)", TestLoopRetry("400 Bad Request") is "false,,false"
   TestAssert "nor a key it did not accept (401)", TestLoopRetry("401 Unauthorized") is "false,,false"
   TestAssert "nor 403 and 404", TestLoopRetry("403 Forbidden") is "false,,false" and TestLoopRetry("404 Not Found") is "false,,false"
   TestAssert "even when it says to", TestLoopRetry("400 Bad Request", "x-should-retry: true") is "false,,false"
   TestAssert "its x-should-retry decides the others", TestLoopRetry("529 Overloaded", "x-should-retry: false") is "false,,false" \
         and TestLoopRetry("409 Conflict", "X-Should-Retry: true") is "true,,false"
   TestAssert "not an account that is out of credit", \
         TestLoopRetry("429 Too Many Requests", empty, TestLoopError("insufficient_quota", "You exceeded your current quota")) is "false,,false"
   put TestLoopAnswer("429 Too Many Requests", TestLoopError("rate_limit_error", "Slow down"), "retry-after: 300") into sLoopAnswers[sLoopAsked + 1]
   put xtaAsk(TestLoopSettings(), empty, TestTurns()) into tReply
   TestDiagnostic tReply["error"]
   TestAssert "a wait too long to sit through is told to the user", xtaRetryWait(tReply, 0) is empty \
         and tReply["error"] contains "The provider says to wait 300 seconds before the next request."
   put TestLoopAnswer("200 OK", TestLoopHello("Hi")) into sLoopAnswers[sLoopAsked + 1]
   put xtaAsk(TestLoopSettings(), empty, TestTurns()) into tReply
   TestAssert "an answer says nothing of it", tReply["ok"] is true and tReply["retry"] is empty
   close socket tPort
   put xtaAsk(TestLoopSettings(), empty, TestTurns()) into tReply
   TestDiagnostic tReply["error"]
   TestAssert "a server that is not there is not asked again", tReply["ok"] is false and tReply["retry"] is not true
end TestAskSaysWhetherToAskAgain

-- Stop ends the request that waits for its answer: it returns at once, as
-- stopped, and the next request goes as any other. Before, there was no
-- way to end one but to wait for its answer.
on TestStopEndsTheRequest
   local tPort, tReply, tStart, tTook
   TestNeedsLibURL
   put TestLoopServer() into tPort
   put TestLoopAnswer("200 OK", TestLoopHello("Too late")) into sLoopAnswers[1]
   put TestLoopAnswer("200 OK", TestLoopHello("Next")) into sLoopAnswers[2]
   put 1 into sLoopHold
   put true into sLoopSeen["stop"]
   set the httpHeaders to "X-Before: 1"
   TestAssert "nothing to end before a request", xtaHttpCancel() is false
   put the milliseconds into tStart
   put xtaAsk(TestLoopSettings(), empty, TestTurns()) into tReply
   put the milliseconds - tStart into tTook
   TestDiagnostic "took" && tTook && "ms:" && tReply["error"]
   TestAssert "libURL was asked to end it", sLoopSeen["cancelled"] is true
   TestAssert "the request ended, stopped", tReply["ok"] is false and tReply["stopped"] is true
   -- (the server would have answered after five seconds)
   TestAssert "at once", tTook < 3000
   TestAssert "it is not to be asked again", xtaRetryWait(tReply, 0) is empty
   TestAssert "the user's headers are there", the httpHeaders is "X-Before: 1"
   TestAssert "nothing to end after it", xtaHttpCancel() is false
   put empty into sLoopSeen["stop"]
   put xtaAsk(TestLoopSettings(), empty, TestTurns()) into tReply
   TestDiagnostic tReply["error"]
   TestAssert "the next request is answered", tReply["ok"] is true and tReply["text"] is "Next"
   set the httpHeaders to empty
end TestStopEndsTheRequest

-- A request the server sends on to another address is followed by libURL
-- with a request of its own. The key went along to wherever the server
-- said; now it does not, and the user is told the address
on TestARedirectDoesNotCarryTheKey
   local tPort, tAnswer, tHead, tThere
   TestNeedsLibURL
   put TestLoopServer() into tPort
   put "http://127.0.0.1:" & sLoopLatePort & "/other-denied" into tThere
   put TestLoopAnswer("302 Found", "{}", "Location:" && tThere) into sLoopAnswers[1]
   set the httpHeaders to "X-Before: 1"
   put xtaHttpGet("http://127.0.0.1:" & tPort & "/v1/models", "x-api-key: sk-loop-secret", 5) into tAnswer
   TestDiagnostic tAnswer["error"]
   put TestLoopHead("/v1/models") into tHead
   TestAssert "the request carried the key", tHead contains "x-api-key: sk-loop-secret"
   put TestLoopHead("/other-denied") into tHead
   TestAssert "it was sent on", tHead is not empty
   TestAssert "without the key", not (tHead contains "sk-loop-secret") and not (tHead contains "x-api-key")
   TestAssert "with the user's own headers", tHead contains "X-Before: 1"
   TestAssert "no answer is made of it", tAnswer["status"] is empty and tAnswer["stopped"] is not true
   TestAssert "the user is told where it was sent", tAnswer["error"] contains ("sent the request on to another address," && tThere & ",")
   TestAssert "and what to do", tAnswer["error"] contains "change the base URL in the settings"
   TestAssert "the user's headers are there afterwards", the httpHeaders is "X-Before: 1"
   set the httpHeaders to empty
end TestARedirectDoesNotCarryTheKey

-- A "too many requests" that names the billing page as the place to raise
-- the limit is still one to wait for: it was taken for an account out of
-- credit, and not asked again
on TestARateLimitThatNamesTheBillingPage
   local tPort
   TestNeedsLibURL
   put TestLoopServer() into tPort
   TestAssert "it is asked again", TestLoopRetry("429 Too Many Requests", empty, \
         TestLoopError("rate_limit_exceeded", "Rate limit reached. You can raise it at https://example.com/account/billing.")) is "true,,false"
   TestAssert "an account whose billing is not active is not", TestLoopRetry("429 Too Many Requests", empty, \
         TestLoopError("billing_not_active", "Your account is not active, please check your billing details.")) is "false,,false"
end TestARateLimitThatNamesTheBillingPage

--------------------------------------------------------------------------------
-- Claude's models that think: an answer goes back as it came, with its
-- thinking; what a request asks of the model beyond the conversation

-- An answer of Anthropic's with its thinking before a call, spaced and
-- escaped as no writer of ours would write it, so that a test sees that
-- it is not rebuilt
private function TestThinkingContent
   return "[ {" & TestQ("type") & ":" & TestQ("thinking") & "," & TestQ("thinking") & ":" & TestQ("") & "," & TestQ("signature") & ":" & TestQ("c2lnMQ==") & "} ," & \
         "{" & TestQ("type") & " : " & TestQ("text") & "," & TestQ("text") & ":" & TestQ("Caf" & numToChar(92) & "u00e9: let me look.") & "}," & \
         "{" & TestQ("type") & ":" & TestQ("tool_use") & "," & TestQ("id") & ":" & TestQ("toolu_01") & "," & TestQ("name") & ":" & TestQ("lookup_dictionary") & "," & \
         TestQ("input") & ":{ " & TestQ("term") & " : " & TestQ("put") & " }} ]"
end TestThinkingContent

on TestParseReplyKeepsTheBlocks
   local tBody, tReply
   set the caseSensitive to true
   put "{" & TestQ("content") & ":" & TestThinkingContent() & "," & TestQ("stop_reason") & ":" & TestQ("tool_use") & "}" into tBody
   put xtaParseReply("anthropic", 200, tBody) into tReply
   TestDiagnostic tReply["blocks"]
   TestAssert "the content, exactly as it came", tReply["blocks"] is TestThinkingContent()
   TestAssert "its text and its call are read as before", tReply["text"] is ("Caf" & numToCodepoint(233) & ": let me look.") \
         and tReply["calls"][1]["id"] is "toolu_01" and tReply["calls"][1]["input"] is ("{ " & TestQ("term") & " : " & TestQ("put") & " }")
   TestAssert "thinking that comes back empty is no summary", tReply["thinking"] is empty
   -- Asked for a summary, the model says what it thought
   put "{" & TestQ("content") & ":[{" & TestQ("type") & ":" & TestQ("thinking") & "," & TestQ("thinking") & ":" & TestQ("The Dictionary has it.") & "," & \
         TestQ("signature") & ":" & TestQ("c2ln") & "},{" & TestQ("type") & ":" & TestQ("redacted_thinking") & "," & TestQ("data") & ":" & TestQ("eHg=") & "}," & \
         "{" & TestQ("type") & ":" & TestQ("thinking") & "," & TestQ("thinking") & ":" & TestQ("Then I answer.") & "," & TestQ("signature") & ":" & TestQ("c2ln") & "}," & \
         "{" & TestQ("type") & ":" & TestQ("text") & "," & TestQ("text") & ":" & TestQ("Hi") & "}]}" into tBody
   put xtaParseReply("anthropic", 200, tBody) into tReply
   TestAssert "the summary of the thinking, a line a part", tReply["thinking"] is ("The Dictionary has it." & return & "Then I answer.")
   TestAssert "and the thinking is no part of the answer's text", tReply["text"] is "Hi"
   TestAssert "blocks of a kind not known here are kept too", tReply["blocks"] contains "redacted_thinking"
   -- Anthropic can give an empty text block, and refuses one sent to it
   put "{" & TestQ("content") & ":[{" & TestQ("type") & ":" & TestQ("text") & "," & TestQ("text") & ":" & TestQ("") & "}," & \
         "{" & TestQ("type") & ":" & TestQ("text") & "," & TestQ("text") & ":" & TestQ("Hi") & "}]}" into tBody
   put xtaParseReply("anthropic", 200, tBody) into tReply
   TestAssert "an answer with an empty text block cannot go back as it came", tReply["blocks"] is empty and tReply["text"] is "Hi"
   put xtaParseReply("anthropic", 200, "{" & TestQ("content") & ":[]}") into tReply
   TestAssert "nor one with no content", tReply["blocks"] is empty
   put "{" & TestQ("choices") & ":[{" & TestQ("message") & ":{" & TestQ("content") & ":" & TestQ("x") & "}}]}" into tBody
   put xtaParseReply("openai", 200, tBody) into tReply
   TestAssert "OpenAI's answers have none", tReply["blocks"] is empty and tReply["thinking"] is empty
end TestParseReplyKeepsTheBlocks

-- The conversation of TestToolTurns, its answers with their content as
-- it came and the key of the request that made them (pKey)
private function TestBlockTurns pKey
   local tTurns
   put TestToolTurns() into tTurns
   put TestThinkingContent() into tTurns[2]["blocks"]
   put pKey into tTurns[2]["blocksKey"]
   put "[{" & TestQ("type") & ":" & TestQ("thinking") & "," & TestQ("thinking") & ":" & TestQ("") & "," & TestQ("signature") & ":" & TestQ("c2lnMg==") & "}," & \
         "{" & TestQ("type") & ":" & TestQ("text") & "," & TestQ("text") & ":" & TestQ("It places a value.") & "}]" into tTurns[4]["blocks"]
   put pKey into tTurns[4]["blocksKey"]
   return tTurns
end TestBlockTurns

on TestRequestBodySendsTheBlocksBack
   local tBody, tDoc, tMessages, tKey, tOther, tTurns, tOptions
   set the caseSensitive to true
   get xtaRequestBody("anthropic", "m", "Be brief.", TestToolTurns(), empty, TestTools())
   put xtaLastPrefixKey() into tKey
   TestDiagnostic tKey
   TestAssert "a request has a key", tKey is not empty
   put TestBlockTurns(tKey) into tTurns
   put xtaRequestBody("anthropic", "m", "Be brief.", tTurns, empty, TestTools()) into tBody
   TestDiagnostic tBody
   put xtaJsonParse(tBody) into tDoc
   put xtaJsonMember(tDoc, "messages") into tMessages
   TestAssert "an answer with calls goes back as it came, thinking first", xtaJsonRaw(tBody, xtaJsonGet(tMessages, "2/content")) is TestThinkingContent()
   TestAssert "its results after it, as before", xtaJsonText(xtaJsonGet(tMessages, "3/content/1/tool_use_id")) is "toolu_01" \
         and xtaJsonText(xtaJsonGet(tMessages, "3/content/2/is_error")) is "true"
   TestAssert "and so does an answer of text", xtaJsonRaw(tBody, xtaJsonGet(tMessages, "4/content")) is tTurns[4]["blocks"]
   TestAssert "eight messages still", xtaJsonCount(tMessages) is 8
   TestAssert "an answer with no blocks goes as it did", xtaJsonText(xtaJsonGet(tMessages, "6/content/1/id")) is "call_6_1"
   TestAssert "no budget, no thinking turned off, no temperature", not (tBody contains "budget_tokens") and not (tBody contains "disabled") \
         and not (tBody contains "temperature") and not (tBody contains "top_p") and not (tBody contains "top_k")
   TestAssert "and nothing about thinking unless asked", xtaJsonType(xtaJsonMember(tDoc, "thinking")) is "missing"

   -- Told something else first, or given other tools, the model would
   -- refuse the thinking: the answers go as their text and calls
   put xtaRequestBody("anthropic", "m", "Be long.", tTurns, empty, TestTools()) into tBody
   put xtaLastPrefixKey() into tOther
   TestAssert "another system prompt is another key", tOther is not tKey
   TestAssert "and the thinking is left out", not (tBody contains "signature") \
         and xtaJsonText(xtaJsonGet(xtaJsonParse(tBody), "messages/2/content/1/text")) is "Let me look." \
         and xtaJsonText(xtaJsonGet(xtaJsonParse(tBody), "messages/2/content/2/id")) is "toolu_01" \
         and xtaJsonText(xtaJsonGet(xtaJsonParse(tBody), "messages/4/content")) is "It places a value."
   put TestTools() into tDoc
   put "Looks it up." into tDoc[1]["description"]
   put xtaRequestBody("anthropic", "m", "Be brief.", tTurns, empty, tDoc) into tBody
   TestAssert "a tool described otherwise: left out too", not (tBody contains "signature") and xtaLastPrefixKey() is not tKey
   put "pictures" into tOptions["mode"]
   put xtaRequestBody("anthropic", "m", "Be brief.", tTurns, empty, TestTools(), empty, tOptions) into tBody
   TestAssert "and when the caller sends its turns another way", not (tBody contains "signature") and xtaLastPrefixKey() is (tKey & "pictures")
   put xtaRequestBody("anthropic", "other-model", "Be brief.", tTurns, 500, TestTools()) into tBody
   TestAssert "another model or room for the answer changes nothing", xtaLastPrefixKey() is tKey and tBody contains "c2lnMQ==" and tBody contains "c2lnMg=="

   -- Thinking may be left out of the oldest answers, never of one between
   -- two that have it: an answer made with another key takes those before
   -- it along
   put tOther into tTurns[4]["blocksKey"]
   put xtaRequestBody("anthropic", "m", "Be brief.", tTurns, empty, TestTools()) into tBody
   TestAssert "an older answer goes without, with the one that must", not (tBody contains "signature")
   put xtaRequestBody("anthropic", "m", "Be long.", tTurns, empty, TestTools()) into tBody
   TestAssert "the newer one keeps its own", tBody contains "c2lnMg==" and not (tBody contains "c2lnMQ==")

   -- Calls that had to be mended, or that go without results
   put TestBlockTurns(tKey) into tTurns
   put "bad id!" into tTurns[2]["calls"][1]["id"]
   put xtaRequestBody("anthropic", "m", "Be brief.", tTurns, empty, TestTools()) into tBody
   put xtaJsonParse(tBody) into tDoc
   TestAssert "a call whose id was mended is written anew, as its result names it", xtaJsonText(xtaJsonGet(tDoc, "messages/2/content/2/id")) is "call_2_1" \
         and xtaJsonText(xtaJsonGet(tDoc, "messages/3/content/1/tool_use_id")) is "call_2_1" and not (tBody contains "c2lnMQ==")
   get xtaRequestBody("anthropic", "m", "Be brief.", TestToolTurns(), empty)
   put TestBlockTurns(xtaLastPrefixKey()) into tTurns
   put xtaRequestBody("anthropic", "m", "Be brief.", tTurns, empty) into tBody
   put xtaJsonParse(tBody) into tDoc
   TestAssert "without tools an answer with calls goes as its text", xtaJsonText(xtaJsonGet(tDoc, "messages/2/content")) is "Let me look." \
         and not (tBody contains "tool_use")
   TestAssert "and one without calls as it came", tBody contains "c2lnMg=="
   put xtaRequestBody("openai", "m", "Be brief.", TestBlockTurns(tKey), empty, TestTools()) into tBody
   TestAssert "OpenAI is sent no blocks", not (tBody contains "signature") and not (tBody contains "thinking")

   -- The options can come with the conversation
   put TestBlockTurns(tKey) into tTurns
   put "summarized" into tTurns["options"]["thinking"]
   put xtaRequestBody("anthropic", "m", "Be brief.", tTurns, empty, TestTools()) into tBody
   put xtaJsonParse(tBody) into tDoc
   TestDiagnostic tBody
   TestAssert "asked for a summary of the thinking", xtaJsonText(xtaJsonGet(tDoc, "thinking/type")) is "adaptive" \
         and xtaJsonText(xtaJsonGet(tDoc, "thinking/display")) is "summarized" and xtaJsonCount(xtaJsonMember(tDoc, "thinking")) is 2
   TestAssert "the options are no turn", xtaJsonCount(xtaJsonMember(tDoc, "messages")) is 8
   put xtaRequestBody("openai", "m", "Be brief.", tTurns, empty, TestTools()) into tBody
   TestAssert "OpenAI is not asked", not (tBody contains "thinking") and xtaJsonCount(xtaJsonMember(xtaJsonParse(tBody), "messages")) is 10
end TestRequestBodySendsTheBlocksBack

private function TestOptionsFor pProvider, pBaseUrl, pModel
   local tSettings
   put pProvider into tSettings["provider"]
   put pBaseUrl into tSettings["baseUrl"]
   put pModel into tSettings["model"]
   put "sk-secret" into tSettings["key"]
   return xtaRequestOptions(tSettings)
end TestOptionsFor

on TestRequestOptionsThinking
   local tModel, tOptions
   repeat for each item tModel in "claude-sonnet-5-6,claude-opus-5-6,claude-fable-5-2,claude-haiku-5-5,claude-opus-5,claude-sonnet-5-5, claude-mythos-5-2 ,claude-opus-5-6-20261101"
      put TestOptionsFor("anthropic", empty, tModel) into tOptions
      TestAssert tModel & " thinks, and is asked for a summary", tOptions["thinking"] is "summarized"
   end repeat
   repeat for each item tModel in "claude-haiku-4-5,claude-sonnet-4-6,claude-opus-4-8,claude-3-5-sonnet-20241022,test-model,gpt-6-luna"
      put TestOptionsFor("anthropic", empty, tModel) into tOptions
      TestAssert tModel & " is not asked", tOptions["thinking"] is empty
   end repeat
   put TestOptionsFor("anthropic", "http://localhost:4000", "claude-sonnet-5-6") into tOptions
   TestAssert "a server of the user's own gets the request it always got", tOptions["thinking"] is empty
   put TestOptionsFor("openai", empty, "claude-sonnet-5-6") into tOptions
   TestAssert "OpenAI is not asked", tOptions["thinking"] is empty
   put TestOptionsFor("anthropic", empty, "claude-sonnet-5-6") into tOptions
   TestAssert "the key is no option", tOptions["key"] is empty and not (the keys of tOptions contains "key")
end TestRequestOptionsThinking

--------------------------------------------------------------------------------
-- Anthropic's cache: the conversation is kept in it, and what was read
-- from it and written to it is counted as input

on TestParseReplyCountsTheCache
   local tBody, tReply
   put "{" & TestQ("content") & ":[{" & TestQ("type") & ":" & TestQ("text") & "," & TestQ("text") & ":" & TestQ("x") & "}]," & \
         TestQ("usage") & ":{" & TestQ("input_tokens") & ":12," & TestQ("cache_creation_input_tokens") & ":400," & \
         TestQ("cache_read_input_tokens") & ":3000," & TestQ("output_tokens") & ":34}}" into tBody
   put xtaParseReply("anthropic", 200, tBody) into tReply
   TestAssert "the input is what was read anew, written to the cache and read from it", tReply["inputTokens"] is 3412
   TestAssert "read from the cache", tReply["cachedTokens"] is 3000
   TestAssert "written to it", tReply["cacheWriteTokens"] is 400
   TestAssert "the output is as it was", tReply["outputTokens"] is 34
   put "{" & TestQ("content") & ":[{" & TestQ("type") & ":" & TestQ("text") & "," & TestQ("text") & ":" & TestQ("x") & "}]," & \
         TestQ("usage") & ":{" & TestQ("input_tokens") & ":12," & TestQ("cache_creation_input_tokens") & ":0," & \
         TestQ("cache_read_input_tokens") & ":0," & TestQ("output_tokens") & ":34}}" into tBody
   put xtaParseReply("anthropic", 200, tBody) into tReply
   TestAssert "nothing cached: the input alone", tReply["inputTokens"] is 12 and tReply["cachedTokens"] is 0
   put "{" & TestQ("content") & ":[{" & TestQ("type") & ":" & TestQ("text") & "," & TestQ("text") & ":" & TestQ("x") & "}]}" into tBody
   put xtaParseReply("anthropic", 200, tBody) into tReply
   TestAssert "an answer that does not say counts nothing", tReply["inputTokens"] is empty and tReply["cacheWriteTokens"] is empty
end TestParseReplyCountsTheCache

on TestRequestBodyCachesTheConversation
   local tBody, tDoc, tOptions
   put true into tOptions["cache"]
   put xtaRequestBody("anthropic", "m", TestSystemParts(), TestTurns(), empty, TestTools(), empty, tOptions) into tBody
   TestDiagnostic tBody
   put xtaJsonParse(tBody) into tDoc
   TestAssert "the conversation is marked for the cache, at the top of the request", \
         xtaJsonText(xtaJsonGet(tDoc, "cache_control/type")) is "ephemeral" and xtaJsonCount(xtaJsonMember(tDoc, "cache_control")) is 1
   TestAssert "and the guide keeps its own mark", xtaJsonText(xtaJsonGet(tDoc, "system/1/cache_control/type")) is "ephemeral"
   put xtaRequestBody("anthropic", "m", TestSystemParts(), TestTurns(), empty, TestTools()) into tBody
   TestAssert "not unless asked", xtaJsonType(xtaJsonMember(xtaJsonParse(tBody), "cache_control")) is "missing"
   put xtaRequestBody("openai", "m", TestSystemParts(), TestTurns(), empty, TestTools(), empty, tOptions) into tBody
   TestAssert "OpenAI caches by itself", not (tBody contains "cache_control")
   put TestOptionsFor("anthropic", empty, "test-model") into tOptions
   TestAssert "Anthropic's own address is asked to, whatever the model", tOptions["cache"] is true
   put TestOptionsFor("anthropic", "http://localhost:4000", "claude-sonnet-5-6") into tOptions
   TestAssert "a server of the user's own is not", tOptions["cache"] is not true
   put TestOptionsFor("openai", empty, "gpt-6-luna") into tOptions
   TestAssert "nor OpenAI", tOptions["cache"] is not true
end TestRequestBodyCachesTheConversation

--------------------------------------------------------------------------------
-- Claude's models: what the provider's list says of them, the menu made
-- from it, and how hard they are asked to work

-- An entry of Anthropic's list: pEfforts are the efforts it takes, by
-- items ("-" when the list does not say)
private function TestClaudeEntry pId, pCreated, pEfforts
   local tEntry, tLevel
   put "{" & TestQ("type") & ":" & TestQ("model") & "," & TestQ("id") & ":" & TestQ(pId) & "," & TestQ("display_name") & ":" & TestQ("Claude " & pId) & "," & \
         TestQ("created_at") & ":" & TestQ(pCreated) & "," & TestQ("max_input_tokens") & ":1000000," & TestQ("max_tokens") & ":128000" into tEntry
   if pEfforts is not "-" then
      put "," & TestQ("capabilities") & ":{" & TestQ("image_input") & ":{" & TestQ("supported") & ":true}," & \
            TestQ("thinking") & ":{" & TestQ("supported") & ":true," & TestQ("types") & ":{" & TestQ("enabled") & ":{" & TestQ("supported") & ":false}," & \
            TestQ("adaptive") & ":{" & TestQ("supported") & ":true}}}," & TestQ("effort") & ":{" & TestQ("supported") & ":" & (pEfforts is not empty) after tEntry
      repeat for each item tLevel in "low,medium,high,xhigh,max"
         put "," & TestQ(tLevel) & ":{" & TestQ("supported") & ":" & (tLevel is among the items of pEfforts) & "}" after tEntry
      end repeat
      put "}}" after tEntry
   end if
   return tEntry & "}"
end TestClaudeEntry

on TestParseModelsReadsWhatTheListSays
   local tBody, tResult, tInfo
   put "{" & TestQ("data") & ":[" & TestClaudeEntry("claude-fable-5-2", "2026-11-24T00:00:00Z", "low,medium,high,xhigh,max") & "," & \
         TestClaudeEntry("claude-sonnet-4-6", "2026-02-17T00:00:00Z", "low,medium,high,max") & "," & \
         TestClaudeEntry("claude-haiku-4-5", "2025-10-15T00:00:00Z", empty) & "," & \
         TestClaudeEntry("claude-old", "2024-01-01T00:00:00Z", "-") & "]," & TestQ("has_more") & ":false}" into tBody
   put xtaParseModels("anthropic", 200, tBody) into tResult
   TestAssert "the models, and the default, as before", the number of lines of tResult["models"] is 4 and tResult["default"] is "claude-sonnet-4-6"
   put tResult["info"]["claude-fable-5-2"] into tInfo
   TestAssert "when it was made, and its name", tInfo["created"] is "2026-11-24T00:00:00Z" and tInfo["name"] is "Claude claude-fable-5-2"
   TestAssert "how much it can hold, and its longest answer", tInfo["maxInput"] is 1000000 and tInfo["maxOutput"] is 128000
   TestAssert "the efforts it takes", tInfo["effortKnown"] is true and tInfo["effort"] is "low,medium,high,xhigh,max"
   TestAssert "that it thinks as much as a question needs", tInfo["adaptive"] is true
   TestAssert "a model that takes all but one", tResult["info"]["claude-sonnet-4-6"]["effort"] is "low,medium,high,max"
   TestAssert "a model that takes none", tResult["info"]["claude-haiku-4-5"]["effortKnown"] is true and tResult["info"]["claude-haiku-4-5"]["effort"] is empty
   TestAssert "a list that does not say", tResult["info"]["claude-old"]["effortKnown"] is not true and tResult["info"]["claude-old"]["adaptive"] is empty
   put "{" & TestQ("data") & ":[" & TestModelEntry("gpt-5.1", 1762000000) & "]}" into tBody
   put xtaParseModels("openai", 200, tBody) into tResult
   TestAssert "OpenAI's list says when, and no more", tResult["info"]["gpt-5.1"]["created"] is 1762000000 \
         and tResult["info"]["gpt-5.1"]["maxInput"] is empty and tResult["info"]["gpt-5.1"]["effortKnown"] is not true
end TestParseModelsReadsWhatTheListSays

on TestModelMenuFromTheList
   local tBody, tResult, tIds
   -- In no order, to see that the dates order it
   put "{" & TestQ("data") & ":[" & TestClaudeEntry("claude-opus-5-5", "2026-09-20T00:00:00Z", "-") & "," & \
         TestClaudeEntry("claude-sonnet-5-5", "2026-09-27T00:00:00Z", "-") & "," & \
         TestClaudeEntry("claude-fable-5-2", "2026-11-24T00:00:00Z", "-") & "," & \
         TestClaudeEntry("claude-sonnet-5-6", "2026-12-01T00:00:00Z", "-") & "," & \
         TestClaudeEntry("some-other-model", "2026-12-20T00:00:00Z", "-") & "," & \
         TestClaudeEntry("claude-haiku-5-5", "2026-10-13T00:00:00Z", "-") & "," & \
         TestClaudeEntry("claude-mythos-5-2", "2026-11-24T00:00:00Z", "-") & "," & \
         TestClaudeEntry("claude-opus-5-6", "2026-12-01T00:00:00Z", "-") & "," & \
         TestClaudeEntry("claude-opus-4-8", "2026-05-01T00:00:00Z", "-") & "]}" into tBody
   put xtaParseModels("anthropic", 200, tBody) into tResult
   put xtaModelMenu("anthropic", tResult["models"], tResult["info"]) into tIds
   TestDiagnostic tIds
   TestAssert "family by family, the newest of each first, then what is not Claude's", tIds is \
         ("claude-sonnet-5-6" & return & "claude-sonnet-5-5" & return & "claude-opus-5-6" & return & "claude-opus-5-5" & return & "claude-opus-4-8" & return & \
         "claude-haiku-5-5" & return & "claude-fable-5-2" & return & "claude-mythos-5-2" & return & "some-other-model")
   TestAssert "a menu made from a menu is the same", xtaModelMenu("anthropic", tIds) is tIds
   TestAssert "a model the suggestions do not know yet is where its family is", \
         line 1 of xtaModelMenu("anthropic", "claude-opus-9" & return & "claude-sonnet-9" & return & "claude-sonnet-5-6") is "claude-sonnet-9"
   TestAssert "the newest Sonnet of the list is still the one to begin with", tResult["default"] is "claude-sonnet-5-5" \
         and xtaDefaultModel("anthropic", tIds, empty) is "claude-sonnet-5-6"
   TestAssert "OpenAI's list is ordered as it was", xtaModelMenu("openai", "gpt-9" & return & "gpt-6-luna" & return & "gpt-6.1-sol" & return & "abc") is \
         ("gpt-6.1-sol" & return & "gpt-6-luna" & return & "abc" & return & "gpt-9")
end TestModelMenuFromTheList

private function TestEffortOptions pBaseUrl, pModel, pEffort, pInfo
   local tSettings
   put "anthropic" into tSettings["provider"]
   put pBaseUrl into tSettings["baseUrl"]
   put pModel into tSettings["model"]
   put pEffort into tSettings["effort"]
   put pInfo into tSettings["modelInfo"]
   return xtaRequestOptions(tSettings)
end TestEffortOptions

on TestEffort
   local tOptions, tInfo, tBody, tDoc, tSettings
   TestAssert "the efforts, from least to most", xtaEffortNames() is "low,medium,high,xhigh,max"
   TestAssert "by name: the models from 5 take them all", xtaEffortLevels("claude-sonnet-5-6", empty) is "low,medium,high,xhigh,max" \
         and xtaEffortLevels("claude-haiku-5-5", empty) is "low,medium,high,xhigh,max" and xtaEffortLevels("claude-fable-5-2", empty) is "low,medium,high,xhigh,max" \
         and xtaEffortLevels("claude-opus-5", empty) is "low,medium,high,xhigh,max" and xtaEffortLevels("claude-opus-4-8", empty) is "low,medium,high,xhigh,max" \
         and xtaEffortLevels("claude-opus-4-7-20260416", empty) is "low,medium,high,xhigh,max"
   TestAssert "Opus and Sonnet 4.6 all but one", xtaEffortLevels("claude-sonnet-4-6", empty) is "low,medium,high,max" \
         and xtaEffortLevels("claude-opus-4-6", empty) is "low,medium,high,max"
   TestAssert "older ones, and models that are not Claude's, none", xtaEffortLevels("claude-haiku-4-5", empty) is empty \
         and xtaEffortLevels("claude-opus-4-5", empty) is empty and xtaEffortLevels("claude-sonnet-4-20250514", empty) is empty \
         and xtaEffortLevels("claude-3-5-sonnet-20241022", empty) is empty and xtaEffortLevels("test-model", empty) is empty
   put true into tInfo["effortKnown"]
   put "low,medium" into tInfo["effort"]
   TestAssert "what the list says of the model comes first", xtaEffortLevels("claude-sonnet-5-6", tInfo) is "low,medium"

   put TestEffortOptions(empty, "claude-sonnet-5-6", "xhigh", empty) into tOptions
   TestAssert "the effort the user chose is asked for", tOptions["effort"] is "xhigh"
   put TestEffortOptions(empty, "claude-sonnet-5-6", empty, empty) into tOptions
   TestAssert "none chosen: none asked for", tOptions["effort"] is empty
   put TestEffortOptions(empty, "claude-sonnet-4-6", "xhigh", empty) into tOptions
   TestAssert "an effort the model does not take is not asked for", tOptions["effort"] is empty
   put TestEffortOptions(empty, "claude-sonnet-5-6", "high", tInfo) into tOptions
   TestAssert "nor one the list says it does not take", tOptions["effort"] is empty
   put TestEffortOptions(empty, "claude-haiku-4-5", "low", empty) into tOptions
   TestAssert "nor any of a model that takes none", tOptions["effort"] is empty
   put TestEffortOptions(empty, "claude-sonnet-5-6", "extreme", empty) into tOptions
   TestAssert "nor a word that is no effort", tOptions["effort"] is empty
   put TestEffortOptions("http://localhost:4000", "claude-opus-5-6", "low", empty) into tOptions
   TestAssert "the user asked for it: through a server of the user's own too", tOptions["effort"] is "low" and tOptions["thinking"] is empty
   put "openai" into tSettings["provider"]
   put "gpt-6-luna" into tSettings["model"]
   put "high" into tSettings["effort"]
   put xtaRequestOptions(tSettings) into tOptions
   TestAssert "OpenAI's models are not asked", tOptions["effort"] is empty

   put empty into tOptions
   put "max" into tOptions["effort"]
   put xtaRequestBody("anthropic", "m", "Be brief.", TestTurns(), empty, empty, empty, tOptions) into tBody
   TestDiagnostic tBody
   put xtaJsonParse(tBody) into tDoc
   TestAssert "the request carries it", xtaJsonText(xtaJsonGet(tDoc, "output_config/effort")) is "max" \
         and xtaJsonCount(xtaJsonMember(tDoc, "output_config")) is 1
   put xtaRequestBody("anthropic", "m", "Be brief.", TestTurns(), empty) into tBody
   TestAssert "and nothing when none is chosen", not (tBody contains "output_config") and not (tBody contains "effort")
   put "loud" into tOptions["effort"]
   put xtaRequestBody("anthropic", "m", "Be brief.", TestTurns(), empty, empty, empty, tOptions) into tBody
   TestAssert "nor a word that is no effort", not (tBody contains "output_config")
   put "max" into tOptions["effort"]
   put xtaRequestBody("openai", "m", "Be brief.", TestTurns(), empty, empty, empty, tOptions) into tBody
   TestAssert "OpenAI's request has none", not (tBody contains "effort")
end TestEffort

--------------------------------------------------------------------------------
-- OpenAI's current models and the tools. GPT-6 Sol and GPT-6 Luna take
-- them over this API only when told not to reason first; the others from
-- GPT-6 refuse them, and are then asked without them. Up to 0.2.9 such a
-- model answered every question with the provider's error.

on TestToolsWithoutReasoningForOpenAI
   local tOptions, tModel, tBody, tDoc, tPlain
   repeat for each item tModel in "gpt-6-luna,gpt-6-sol,GPT-6-Luna,gpt-6-sol-2026-11-05"
      put TestOptionsFor("openai", empty, tModel) into tOptions
      TestAssert tModel && "is told not to reason", tOptions["toolsReasoning"] is "none"
   end repeat
   repeat for each item tModel in "gpt-6.1-sol,gpt-6-astra,gpt-6.1-terra,gpt-6-solar,gpt-4o,gpt-5,o3"
      put TestOptionsFor("openai", empty, tModel) into tOptions
      TestAssert tModel && "is told nothing", tOptions["toolsReasoning"] is empty
   end repeat
   put TestOptionsFor("openai", "http://127.0.0.1:1234/v1", "gpt-6-luna") into tOptions
   TestAssert "a server of the user's own gets the request it always got", the number of elements of tOptions is 0
   put TestOptionsFor("anthropic", empty, "gpt-6-luna") into tOptions
   TestAssert "nor is Anthropic told", tOptions["toolsReasoning"] is empty

   put TestOptionsFor("openai", empty, "gpt-6-luna") into tOptions
   put xtaRequestBody("openai", "gpt-6-luna", "Be brief.", TestTurns(), empty, TestTools(), empty, tOptions) into tBody
   TestDiagnostic tBody
   put xtaJsonParse(tBody) into tDoc
   TestAssert "it goes with the tools", xtaJsonText(xtaJsonMember(tDoc, "reasoning_effort")) is "none" \
         and xtaJsonCount(xtaJsonMember(tDoc, "tools")) is 2
   put xtaRequestBody("openai", "gpt-6-luna", "Be brief.", TestTurns(), empty, TestTools()) into tPlain
   TestAssert "without the option the request is as it was", not (tPlain contains "reasoning_effort")
   replace "," & TestQ("reasoning_effort") & ":" & TestQ("none") with empty in tBody
   TestAssert "and that is all the difference", tBody is tPlain
   put xtaRequestBody("openai", "gpt-6-luna", "Be brief.", TestTurns(), empty, empty, empty, tOptions) into tBody
   TestAssert "never without the tools", not (tBody contains "reasoning_effort")
   put xtaRequestBody("anthropic", "m", "Be brief.", TestTurns(), empty, TestTools(), empty, tOptions) into tBody
   TestAssert "never to Anthropic", not (tBody contains "reasoning_effort")
end TestToolsWithoutReasoningForOpenAI

private function TestRefusal pStatus, pMessage
   local tReply
   put false into tReply["ok"]
   put pStatus into tReply["status"]
   put "The provider answered with an error (" & pStatus & ")." & return & pMessage into tReply["error"]
   return tReply
end TestRefusal

on TestToolsRefusedBy
   local tReply
   put TestRefusal(400, "Tool calling is not supported with this model over Chat Completions. Use the Responses API.") into tReply
   TestAssert "OpenAI's own address refuses the tools", xtaToolsRefusedBy("openai", empty, tReply)
   TestAssert "Anthropic's own never does", not xtaToolsRefusedBy("anthropic", empty, tReply)
   TestAssert "a server of the user's own, as before", xtaToolsRefusedBy("openai", "http://127.0.0.1:1234/v1", tReply) \
         and xtaToolsRefusedBy("anthropic", "http://127.0.0.1:4000", tReply)
   put TestRefusal(400, "Function calling requires the Responses API for this model.") into tReply
   TestAssert "OpenAI may call them functions", xtaToolsRefusedBy("openai", empty, tReply)
   TestAssert "a server of the user's own is read as before", not xtaToolsRefusedBy("openai", "http://127.0.0.1:1234/v1", tReply)
   put TestRefusal(400, "Unsupported value: 'reasoning_effort' does not support 'none' with this model.") into tReply
   TestAssert "or refuse what went with them", xtaToolsRefusedBy("openai", empty, tReply)
   put TestRefusal(400, "Invalid value for 'max_completion_tokens': must be at least 16.") into tReply
   TestAssert "another error of OpenAI's is one to show", not xtaToolsRefusedBy("openai", empty, tReply)
   put TestRefusal(500, "The server had an error while processing your request about tools.") into tReply
   TestAssert "so is a failure of its server", not xtaToolsRefusedBy("openai", empty, tReply)
   TestAssert "which a server of the user's own may mean it by, as before", xtaToolsRefusedBy("openai", "http://127.0.0.1:1234/v1", tReply)
   put TestRefusal(429, "Too many requests with tools.") into tReply
   TestAssert "and too many requests", not xtaToolsRefusedBy("openai", empty, tReply) \
         and not xtaToolsRefusedBy("openai", "http://127.0.0.1:1234/v1", tReply)
end TestToolsRefusedBy

on TestNoToolsNote
   local tReply, tNote, tLong
   put TestRefusal(400, "Tool calling is not supported with this model." & return & "Use the Responses API.") into tReply
   put xtaNoToolsNote("openai", empty, "gpt-6.1-sol", tReply["error"]) into tNote
   TestDiagnostic tNote
   TestAssert "says the tools were left out, and for which model", tNote begins with "Asked without the tools: OpenAI did not take them with gpt-6.1-sol"
   TestAssert "in the provider's words why", tNote contains "(it said: Tool calling is not supported with this model. Use the Responses API.)" \
         and not (tNote contains "The provider answered")
   TestAssert "what the model could not do", tNote contains "could not look things up, check its code or read your stack"
   TestAssert "and which models take them", tNote ends with "GPT-6 Sol and GPT-6 Luna take the tools."
   TestAssert "on one line", the number of lines of tNote is 1
   put xtaNoToolsNote("openai", empty, "gpt-6-luna", tReply["error"]) into tNote
   TestAssert "not for one of those models", not (tNote contains "take the tools")
   put xtaNoToolsNote("openai", "http://127.0.0.1:11434/v1", "tiny:1b", tReply["error"]) into tNote
   TestDiagnostic tNote
   TestAssert "a server of the user's own is called that", tNote begins with "Asked without the tools: the server did not take them with tiny:1b (it said:" \
         and not (tNote contains "GPT-6")
   put xtaNoToolsNote("anthropic", "http://127.0.0.1:4000", "m", empty) into tNote
   TestAssert "with no words of the server's", tNote begins with "Asked without the tools: the server did not take them with m. The model"
   repeat 40 times
      put "tools are off " after tLong
   end repeat
   put TestRefusal(400, tLong) into tReply
   put xtaNoToolsNote("openai", empty, "gpt-6-astra", tReply["error"]) into tNote
   TestAssert "many words are cut short", tNote contains "...)" and the number of chars of tNote < 420
end TestNoToolsNote

--------------------------------------------------------------------------------
-- About what a request cost, at Anthropic's prices for the model

private function TestUsage pIn, pOut, pRead, pWritten
   local tReply
   put pIn into tReply["inputTokens"]
   put pOut into tReply["outputTokens"]
   put pRead into tReply["cachedTokens"]
   put pWritten into tReply["cacheWriteTokens"]
   return tReply
end TestUsage

on TestReplyCost
   local tReply
   -- 100000 tokens of input as they are, 400000 read from the cache and
   -- 100000 written to it, and 20000 of output
   put TestUsage(600000, 20000, 400000, 100000) into tReply
   TestAssert "Sonnet 5.6", abs(xtaReplyCost("anthropic", "claude-sonnet-5-6", tReply) - 0.69) < 0.000001
   TestAssert "Opus 5.6", abs(xtaReplyCost("anthropic", "claude-opus-5-6", tReply) - 1.38) < 0.000001
   TestAssert "Fable 5.2", abs(xtaReplyCost("anthropic", "claude-fable-5-2", tReply) - 2.68) < 0.000001
   TestAssert "Haiku 5.5, at its price for a long request", abs(xtaReplyCost("anthropic", "claude-haiku-5-5", tReply) - 0.1825) < 0.000001
   put TestUsage(60000, 2000, 40000, 10000) into tReply
   TestAssert "and for a short one", abs(xtaReplyCost("anthropic", "claude-haiku-5-5", tReply) - 0.00365) < 0.000001
   TestAssert "by a name with a date after it", abs(xtaReplyCost("anthropic", "claude-sonnet-5-6-20261101", tReply) - 0.069) < 0.000001
   TestAssert "a model with no price here has no estimate", xtaReplyCost("anthropic", "claude-sonnet-9", tReply) is empty \
         and xtaReplyCost("anthropic", "claude-fable-5-20260801", tReply) is empty \
         and xtaReplyCost("anthropic", "test-model", tReply) is empty
   TestAssert "nor has another provider's", xtaReplyCost("openai", "gpt-6-luna", tReply) is empty \
         and xtaReplyCost("openai", "claude-sonnet-5-6", tReply) is empty
   put TestUsage(1000, 500, empty, empty) into tReply
   TestAssert "nothing from the cache", abs(xtaReplyCost("anthropic", "claude-opus-5-6", tReply) - 0.014) < 0.000001
   put TestUsage(empty, empty, empty, empty) into tReply
   TestAssert "an answer that did not say what it took", xtaReplyCost("anthropic", "claude-opus-5-6", tReply) is empty

   TestAssert "said as about so much", xtaCostText(0.69) is "about $0.69" and xtaCostText(1.38) is "about $1.38" \
         and xtaCostText(12.5) is "about $12.50" and xtaCostText(0.014) is "about $0.01"
   TestAssert "less than a cent", xtaCostText(0.00365) is "under $0.01"
   TestAssert "nothing for nothing", xtaCostText(0) is empty and xtaCostText(empty) is empty
end TestReplyCost

--------------------------------------------------------------------------------
-- What servers on OpenAI's API send that is not as OpenAI sends it. Up to
-- 0.2.9 each of these was an empty answer, or none.

-- An answer on OpenAI's API whose message has the members pMembers (JSON)
private function TestOpenAIMessage pMembers, pStop
   return "{" & TestQ("choices") & ":[{" & TestQ("index") & ":0," & TestQ("message") & ":{" & TestQ("role") & ":" & TestQ("assistant") & "," & \
         pMembers & "}," & TestQ("finish_reason") & ":" & TestQ(pStop) & "}]," & \
         TestQ("usage") & ":{" & TestQ("prompt_tokens") & ":5," & TestQ("completion_tokens") & ":7}}"
end TestOpenAIMessage

on TestParseReplyContentInParts
   local tReply
   put xtaParseReply("openai", 200, TestOpenAIMessage(TestQ("content") & ":[{" & TestQ("type") & ":" & TestQ("text") & "," & \
         TestQ("text") & ":" & TestQ("Hello") & "},{" & TestQ("type") & ":" & TestQ("text") & "," & TestQ("text") & ":" & TestQ(" there.") & "}]", "stop")) into tReply
   TestAssert "the parts of text are the answer, in order", tReply["ok"] is true and tReply["text"] is "Hello there."
   TestAssert "the rest is read as before", tReply["stop"] is "stop" and tReply["inputTokens"] is 5 and tReply["outputTokens"] is 7
   put xtaParseReply("openai", 200, TestOpenAIMessage(TestQ("content") & ":[{" & TestQ("type") & ":" & TestQ("thinking") & "," & \
         TestQ("thinking") & ":[{" & TestQ("type") & ":" & TestQ("text") & "," & TestQ("text") & ":" & TestQ("Let me see.") & "}]},{" & \
         TestQ("type") & ":" & TestQ("text") & "," & TestQ("text") & ":" & TestQ("Four.") & "}]", "stop")) into tReply
   TestAssert "a part of thinking is not the answer", tReply["text"] is "Four."
   put xtaParseReply("openai", 200, TestOpenAIMessage(TestQ("content") & ":[]", "stop")) into tReply
   TestAssert "no parts: an empty answer", tReply["ok"] is true and tReply["text"] is empty
   put xtaParseReply("openai", 200, TestOpenAIMessage(TestQ("content") & ":" & TestQ("Hello"), "stop")) into tReply
   TestAssert "a string as before", tReply["text"] is "Hello" and tReply["thinking"] is empty
end TestParseReplyContentInParts

on TestParseReplyThinkingApart
   local tReply
   put xtaParseReply("openai", 200, TestOpenAIMessage(TestQ("content") & ":" & TestQ(empty) & "," & \
         TestQ("reasoning_content") & ":" & TestQ("The user wants a handler."), "length")) into tReply
   TestAssert "only thinking: no answer, and what was thought", tReply["ok"] is true and tReply["text"] is empty \
         and tReply["thinking"] is "The user wants a handler." and tReply["stop"] is "length"
   put xtaParseReply("openai", 200, TestOpenAIMessage(TestQ("content") & ":" & TestQ("Four.") & "," & \
         TestQ("reasoning") & ":" & TestQ("Two and two."), "stop")) into tReply
   TestAssert "thinking beside the answer, under its other name", tReply["text"] is "Four." and tReply["thinking"] is "Two and two."
   put xtaParseReply("openai", 200, TestOpenAIMessage(TestQ("content") & ":" & TestQ("Four.") & "," & \
         TestQ("reasoning_content") & ":null", "stop")) into tReply
   TestAssert "none", tReply["text"] is "Four." and tReply["thinking"] is empty
end TestParseReplyThinkingApart

on TestParseReplyRefusalApart
   local tReply
   put xtaParseReply("openai", 200, TestOpenAIMessage(TestQ("content") & ":null," & \
         TestQ("refusal") & ":" & TestQ("I can't help with that."), "stop")) into tReply
   TestAssert "what the model said when it refused is its answer", tReply["ok"] is true and tReply["text"] is "I can't help with that."
   put xtaParseReply("openai", 200, TestOpenAIMessage(TestQ("content") & ":" & TestQ("Hello") & "," & \
         TestQ("refusal") & ":null", "stop")) into tReply
   TestAssert "no refusal, as OpenAI sends with every answer", tReply["text"] is "Hello"
   put xtaParseReply("openai", 200, TestOpenAIMessage(TestQ("content") & ":" & TestQ("Hello") & "," & \
         TestQ("refusal") & ":" & TestQ("No."), "stop")) into tReply
   TestAssert "an answer stays the answer", tReply["text"] is "Hello"
end TestParseReplyRefusalApart

on TestParseReplyAfterAByteOrderMark
   local tBody, tReply, tResult
   put TestOpenAIMessage(TestQ("content") & ":" & TestQ("Hello"), "stop") into tBody
   put xtaParseReply("openai", 200, numToCodepoint(65279) & tBody) into tReply
   TestDiagnostic tReply["error"]
   TestAssert "the JSON after the mark is read", tReply["ok"] is true and tReply["text"] is "Hello"
   put xtaParseReply("openai", 200, numToChar(239) & numToChar(187) & numToChar(191) & tBody) into tReply
   TestAssert "also as the bytes it is", tReply["ok"] is true and tReply["text"] is "Hello"
   put "{" & TestQ("content") & ":[{" & TestQ("type") & ":" & TestQ("text") & "," & TestQ("text") & ":" & TestQ("Hi.") & "}]," & \
         TestQ("stop_reason") & ":" & TestQ("end_turn") & "}" into tBody
   put xtaParseReply("anthropic", 200, numToCodepoint(65279) & tBody) into tReply
   TestAssert "Anthropic's API too, the answer kept as it came", tReply["text"] is "Hi." \
         and tReply["blocks"] is "[{" & TestQ("type") & ":" & TestQ("text") & "," & TestQ("text") & ":" & TestQ("Hi.") & "}]"
   put xtaParseModels("openai", 200, numToCodepoint(65279) & "{" & TestQ("data") & ":[{" & TestQ("id") & ":" & TestQ("tiny") & "}]}") into tResult
   TestAssert "and a list of models", tResult["models"] is "tiny"
   put xtaParseReply("openai", 200, "Hello") into tReply
   TestAssert "what is not JSON is still said to be none", tReply["ok"] is false and tReply["error"] contains "not JSON"
end TestParseReplyAfterAByteOrderMark

--------------------------------------------------------------------------------
-- A script too long to give the model whole

-- A long script is cut at the end of a line, the text says how many lines
-- it left out, and xtaScriptShown counts what the model was given, so that
-- the plugin can tell the model and the user
on TestALongScriptIsCutAtALineAndCounted
   local tScript, tIndex, tButton, tText, tShown, tFenced, tFrom, tTo, tPart, tPartLines
   TestMakeStackToRead
   repeat with tIndex = 1 to 900
      put "on longHandler" & tIndex & return & "   put" && tIndex && "into field 1 -- a line of some length" & return & \
            "end longHandler" & tIndex & return after tScript
   end repeat
   put the long id of button "OK" of card "Main" of stack "xtaReadMain" into tButton
   set the script of tButton to tScript
   put xtaObjectText(tButton) into tText
   put xtaScriptShown(tButton) into tShown
   TestDiagnostic tShown["shownChars"] && "of" && tShown["chars"] && "characters," && tShown["shownLines"] && "of" && tShown["lines"] && "lines"
   TestAssert "the whole script is counted", tShown["lines"] is 2700 and tShown["chars"] is the number of chars of tScript - 1
   TestAssert "it is cut", tShown["cut"] is true and tShown["shownChars"] <= 24000 and tShown["shownChars"] > 23000
   -- What the model was given, between the fence and the line that says
   -- what was left out
   put offset("```livecodescript" & return, tText) + the number of chars of "```livecodescript" + 1 into tFrom
   put offset(return & "... (", tText) - 1 into tTo
   put char tFrom to tTo of tText into tFenced
   TestAssert "the text holds what was counted", the number of chars of tFenced is tShown["shownChars"] \
         and the number of lines of tFenced is tShown["shownLines"]
   TestAssert "it is the beginning of the script", tScript begins with tFenced
   TestAssert "it ends at the end of a line", char (tShown["shownChars"] + 1) of tScript is return
   TestAssert "the text says how many lines were left out, as before", \
         tText ends with ("... (" & (2700 - tShown["shownLines"]) && "more lines left out)" & return & "```")
   -- The same cut, for any text and limit
   put xtaCutAtLine(tScript, 1000) into tPart
   put the number of lines of tPart into tPartLines
   TestAssert "a text is cut at the end of a line", the number of chars of tPart <= 1000 and tScript begins with tPart \
         and tPart is line 1 to tPartLines of tScript
   TestAssert "a text that fits is left whole", xtaCutAtLine("one" & return & "two", 1000) is ("one" & return & "two")
   -- A script that fits
   set the script of tButton to "on mouseUp" & return & "   beep" & return & "end mouseUp"
   put xtaScriptShown(tButton) into tShown
   TestAssert "a short script is not cut", tShown["cut"] is false and tShown["shownLines"] is 3 and tShown["lines"] is 3 \
         and tShown["shownChars"] is tShown["chars"]
   put xtaScriptShown(the long id of field "Name" of card "Main" of stack "xtaReadMain") into tShown
   TestAssert "nor is no script", tShown["cut"] is false and tShown["chars"] is 0
   delete stack "xtaReadMain"
end TestALongScriptIsCutAtALineAndCounted

-- A server that keeps its answer back for most of a second, and another
-- script that reads, meanwhile, what libURL recorded of the last request
local sSlowSeen

on xtaTestSlowAccept pSocket
   read from socket pSocket until crlf & crlf with message "xtaTestSlowHead"
end xtaTestSlowAccept

on xtaTestSlowHead pSocket, pData
   local tLine, tLength
   repeat for each line tLine in pData
      if tLine begins with "Content-Length:" then
         put word 2 of tLine into tLength
      end if
   end repeat
   read from socket pSocket for tLength bytes with message "xtaTestSlowBody"
end xtaTestSlowHead

on xtaTestSlowBody pSocket, pData
   put libURLLastHTTPHeaders() into sSlowSeen["written"]
   send "xtaTestSlowPeek" to me in 500 milliseconds
   send "xtaTestSlowAnswer" && quote & pSocket & quote to me in 800 milliseconds
end xtaTestSlowBody

on xtaTestSlowPeek
   put libURLLastHTTPHeaders() into sSlowSeen["waiting"]
end xtaTestSlowPeek

on xtaTestSlowAnswer pSocket
   write TestLoopAnswer("200 OK", TestLoopHello("Hi")) to socket pSocket
   close socket pSocket
end xtaTestSlowAnswer

-- libURL records the head of the request it wrote, key and all, and any
-- script can read it with libURLLastHTTPHeaders(). The key was taken out
-- of the record when the answer had come, which for a long answer is
-- minutes later: it is taken out while the request waits.
on TestTheKeyLeavesLibURLsRecordWhileTheAnswerIsWaitedFor
   local tSettings, tReply
   TestNeedsLibURL
   delete variable sSlowSeen
   TestSkipIfNot "sockets"
   accept connections on port 0 with message "xtaTestSlowAccept"
   put it & return after sServers
   put TestLoopSettings() into tSettings
   put "http://127.0.0.1:" & it into tSettings["baseUrl"]
   put xtaAsk(tSettings, empty, TestTurns()) into tReply
   TestDiagnostic "when the request was written:" && sSlowSeen["written"]
   TestDiagnostic "half a second later:" && sSlowSeen["waiting"]
   TestAssert "the answer came", tReply["ok"] is true and tReply["text"] is "Hi"
   TestAssert "the record is the head of the assistant's request", sSlowSeen["waiting"] begins with "POST /v1/messages"
   TestAssert "the key is not in it while the answer is waited for", not (sSlowSeen["waiting"] contains "sk-loop-secret") \
         and not (sSlowSeen["waiting"] contains "x-api-key")
   TestAssert "nor when the answer has come", not (libURLLastHTTPHeaders() contains "sk-loop-secret")
end TestTheKeyLeavesLibURLsRecordWhileTheAnswerIsWaitedFor

-- Anthropic refuses a text block of nothing but spaces and line breaks,
-- as it refuses an empty one, and a model can write one before its calls.
-- An answer with one went back as it came, in every later request of the
-- conversation. It goes back as its text and calls, the blank text left
-- out, as an answer with an empty text block does.
on TestABlankTextBlockIsNotSentBack
   local tBlank, tContent, tReply, tTurns, tBody, tDoc, tCount
   put " " & numToChar(92) & "n" & numToChar(92) & "n" into tBlank
   put "[{" & TestQ("type") & ":" & TestQ("text") & "," & TestQ("text") & ":" & TestQ(tBlank) & "}," & \
         "{" & TestQ("type") & ":" & TestQ("tool_use") & "," & TestQ("id") & ":" & TestQ("toolu_01") & "," & TestQ("name") & ":" & TestQ("lookup_dictionary") & "," & \
         TestQ("input") & ":{" & TestQ("term") & ":" & TestQ("put") & "}}]" into tContent
   put xtaParseReply("anthropic", 200, "{" & TestQ("content") & ":" & tContent & "," & TestQ("stop_reason") & ":" & TestQ("tool_use") & "}") into tReply
   TestAssert "the answer is read", tReply["ok"] is true and tReply["calls"][1]["id"] is "toolu_01" and tReply["text"] is (space & return & return)
   TestAssert "an answer with a blank text block cannot go back as it came", tReply["blocks"] is empty
   -- Sent back with the results of its calls: no text block
   put TestToolTurns() into tTurns
   put xtaRequestBody("anthropic", "m", "Be brief.", tTurns, empty, TestTools()) into tBody
   put xtaJsonCount(xtaJsonMember(xtaJsonParse(tBody), "messages")) into tCount
   put tReply["text"] into tTurns[2]["text"]
   put xtaRequestBody("anthropic", "m", "Be brief.", tTurns, empty, TestTools()) into tBody
   put xtaJsonParse(tBody) into tDoc
   TestDiagnostic xtaJsonRaw(tBody, xtaJsonGet(tDoc, "messages/2/content"))
   TestAssert "its calls go back without the blank text", xtaJsonCount(xtaJsonGet(tDoc, "messages/2/content")) is 2 \
         and xtaJsonText(xtaJsonGet(tDoc, "messages/2/content/1/type")) is "tool_use"
   -- An answer that is blank text and nothing else is left out, as one
   -- with no text is
   put space & return into tTurns[4]["text"]
   put xtaRequestBody("anthropic", "m", "Be brief.", tTurns, empty, TestTools()) into tBody
   put xtaJsonParse(tBody) into tDoc
   TestDiagnostic xtaJsonRaw(tBody, xtaJsonGet(tDoc, "messages/4"))
   TestAssert "an answer of blank text alone is not sent", xtaJsonCount(xtaJsonMember(tDoc, "messages")) is tCount - 1 \
         and xtaJsonText(xtaJsonGet(tDoc, "messages/4/content")) is "And my stack?"
end TestABlankTextBlockIsNotSentBack

--------------------------------------------------------------------------------
-- A list of models that the server sends on to another address. To another
-- path of the same server the key goes along, as it always did; to any
-- other address it does not.

-- The test server that sends requests on: its "port" and that of another
-- ("elsewhere"), the "status" and the address ("to") it answers the first
-- request with, and those of "/moved" (none: it answers), what came
-- ("asked", a line each: the port and the path, then "key" when the key
-- came with it and "version" when the other headers did), and "stop" to
-- press Stop when a request comes for "/moved"
local sSentOn

private command TestStartSendingOn
   delete variable sSentOn
   TestSkipIfNot "sockets"
   accept connections on port 0 with message "xtaTestSentOnAccept"
   put it into sSentOn["port"]
   put it & return after sServers
   accept connections on port 0 with message "xtaTestSentOnElsewhereAccept"
   put it into sSentOn["elsewhere"]
   put it & return after sServers
end TestStartSendingOn

on xtaTestSentOnAccept pSocket
   put sSentOn["port"] into sSentOn["at"][pSocket]
   read from socket pSocket for 1 char with message "xtaTestSentOnBegins"
end xtaTestSentOnAccept

on xtaTestSentOnElsewhereAccept pSocket
   put sSentOn["elsewhere"] into sSentOn["at"][pSocket]
   read from socket pSocket for 1 char with message "xtaTestSentOnBegins"
end xtaTestSentOnElsewhereAccept

-- (a request over https begins with no letter: this server has none)
on xtaTestSentOnBegins pSocket, pData
   if pData is not "G" then
      put sSentOn["at"][pSocket] && "https" & return after sSentOn["asked"]
      close socket pSocket
      exit xtaTestSentOnBegins
   end if
   read from socket pSocket until crlf & crlf with message "xtaTestSentOnHead"
end xtaTestSentOnBegins

on xtaTestSentOnHead pSocket, pData
   local tPath, tAnswer
   put word 2 of pData into tPath
   put sSentOn["at"][pSocket] && tPath after sSentOn["asked"]
   if pData contains "x-api-key: sk-sent-on" then
      put " key" after sSentOn["asked"]
   end if
   if pData contains "anthropic-version: " and pData contains "Accept: application/json" then
      put " version" after sSentOn["asked"]
   end if
   put return after sSentOn["asked"]
   if tPath begins with "/v1/models" then
      put TestLoopAnswer(sSentOn["status"], "{}", "Location:" && sSentOn["to"]) into tAnswer
   else if tPath begins with "/moved" and sSentOn["again"] is not empty then
      put TestLoopAnswer(sSentOn["status"], "{}", "Location:" && sSentOn["again"]) into tAnswer
   else if pData contains "x-api-key: sk-sent-on" then
      put TestLoopAnswer("200 OK", "{" & TestQ("data") & ":[{" & TestQ("id") & ":" & TestQ("claude-sonnet-9") & "}]}") into tAnswer
   else
      put TestLoopAnswer("401 Unauthorized", TestLoopError("authentication_error", "x-api-key header is required")) into tAnswer
   end if
   if tPath begins with "/moved" and sSentOn["stop"] is true then
      put xtaHttpCancel() into sSentOn["stopped"]
   end if
   write tAnswer to socket pSocket
   close socket pSocket
end xtaTestSentOnHead

-- Asks the test server for its models, sent on with pStatus to pTo (and
-- from "/moved" to pAgain, when given), and gives what xtaListModels does
private function TestListSentOn pStatus, pTo, pAgain
   local tSettings, tResult
   put empty into sSentOn["asked"]
   put pStatus into sSentOn["status"]
   put pTo into sSentOn["to"]
   put pAgain into sSentOn["again"]
   put "anthropic" into tSettings["provider"]
   put "http://127.0.0.1:" & sSentOn["port"] into tSettings["baseUrl"]
   put "sk-sent-on" into tSettings["key"]
   put 5 into tSettings["timeout"]
   put xtaListModels(tSettings) into tResult
   TestDiagnostic pStatus & ", to" && pTo & ":" && tResult["models"] & "/" && tResult["error"]
   TestDiagnostic sSentOn["asked"]
   return tResult
end TestListSentOn

on TestAListSentOnToTheSameServerStillComes
   local tServer, tStatus, tResult, tFirst, tMoved
   TestNeedsLibURL
   TestStartSendingOn
   put "http://127.0.0.1:" & sSentOn["port"] into tServer
   put sSentOn["port"] && "/v1/models?limit=100 key version" into tFirst
   put sSentOn["port"] && "/moved/models" into tMoved
   set the httpHeaders to "X-Before: 1"
   repeat for each item tStatus in "301 Moved Permanently,302 Found,303 See Other,307 Temporary Redirect"
      put TestListSentOn(tStatus, tServer & "/moved/models") into tResult
      TestAssert "after a" && word 1 of tStatus && "the list comes", tResult["error"] is empty and tResult["models"] is "claude-sonnet-9"
      -- (libURL asks first, without the key)
      TestAssert "asked there again, once, with the key and the other headers", sSentOn["asked"] is \
            (tFirst & return & tMoved & return & tMoved && "key version" & return)
   end repeat
   -- (libURL does not follow a 308)
   put TestListSentOn("308 Permanent Redirect", tServer & "/moved/models") into tResult
   TestAssert "after a 308 the list comes", tResult["error"] is empty and tResult["models"] is "claude-sonnet-9"
   TestAssert "asked there once, with the key and the other headers", sSentOn["asked"] is \
         (tFirst & return & tMoved && "key version" & return)
   put TestListSentOn("302 Found", "/moved/models") into tResult
   TestAssert "a path alone is on the same server: the list comes", tResult["models"] is "claude-sonnet-9" \
         and sSentOn["asked"] is (tFirst & return & tMoved && "key version" & return)
   put TestListSentOn("302 Found", "HTTP://127.0.0.1:" & sSentOn["port"] & "/moved/models") into tResult
   TestAssert "the same server in capitals is the same server", tResult["models"] is "claude-sonnet-9"
   TestAssert "the user's headers are there afterwards", the httpHeaders is "X-Before: 1"
   if not TestIsInStandalone() then
      TestAssert "and the key is not in libURL's record", not (libURLLastHTTPHeaders() contains "sk-sent-on")
   end if
   set the httpHeaders to empty
end TestAListSentOnToTheSameServerStillComes

on TestAListSentOnElsewhereDoesNotTakeTheKey
   local tServer, tThere, tResult, tFirst, tKeys, tLine, tTo
   TestNeedsLibURL
   TestStartSendingOn
   put "http://127.0.0.1:" & sSentOn["port"] into tServer
   put sSentOn["port"] && "/v1/models?limit=100 key version" into tFirst
   put "http://127.0.0.1:" & sSentOn["elsewhere"] & "/moved/models" & return & \
         "http://localhost:" & sSentOn["port"] & "/moved/models" & return & \
         "https://127.0.0.1:" & sSentOn["port"] & "/moved/models" & return & \
         "http://127.0.0.1:" & sSentOn["port"] & "@127.0.0.1:" & sSentOn["elsewhere"] & "/moved/models" into tThere
   repeat for each line tTo in tThere
      put TestListSentOn("302 Found", tTo) into tResult
      put empty into tKeys
      repeat for each line tLine in sSentOn["asked"]
         if "key" is among the words of tLine then
            put tLine & return after tKeys
         end if
      end repeat
      TestAssert "only the first request had the key", tKeys is (tFirst & return)
      TestAssert "no list, and the user is told where it was sent and what to do", tResult["models"] is empty \
            and tResult["error"] is ("The server sent the request on to another address," && tTo & ", where it failed. The API key is not sent on to another address: if that address is right, change the base URL in the settings to match it.")
   end repeat
   put TestListSentOn("308 Permanent Redirect", "http://127.0.0.1:" & sSentOn["elsewhere"] & "/moved/models") into tResult
   TestAssert "a 308 to another address is not followed at all", sSentOn["asked"] is (tFirst & return) \
         and tResult["error"] begins with "The provider answered with an error (308)."

   -- One more request, and never a second: the server sends that on too
   put TestListSentOn("302 Found", tServer & "/moved/models", tServer & "/again/models") into tResult
   TestAssert "sent on twice: the second address is not asked with the key", tResult["models"] is empty \
         and (sSentOn["port"] && "/moved/models key version") is among the lines of sSentOn["asked"] \
         and (sSentOn["port"] && "/again/models") is among the lines of sSentOn["asked"] \
         and not (sSentOn["asked"] contains "/again/models key")
   TestAssert "and the user is told that address", tResult["error"] begins with ("The server sent the request on to another address," && tServer & "/again/models,")

   -- Stop, while libURL asks where it was sent on to
   put true into sSentOn["stop"]
   put TestListSentOn("302 Found", tServer & "/moved/models") into tResult
   TestAssert "a request the user stopped is not made again", sSentOn["stopped"] is true and tResult["models"] is empty \
         and not (sSentOn["asked"] contains "/moved/models key")
end TestAListSentOnElsewhereDoesNotTakeTheKey

-- Stop, while the list of models is waited for: the list that did not
-- come is told apart from one that failed
on TestAListOfModelsThatIsStoppedSaysSo
   local tPort, tResult
   TestNeedsLibURL
   put TestLoopServer() into tPort
   put TestLoopAnswer("200 OK", "{" & TestQ("data") & ":[{" & TestQ("id") & ":" & TestQ("claude-sonnet-9") & "}]}") into sLoopAnswers[1]
   put 1 into sLoopHold
   put true into sLoopSeen["stop"]
   put xtaListModels(TestLoopSettings()) into tResult
   TestDiagnostic tResult["stopped"] && "/" && tResult["error"]
   TestAssert "libURL was asked to end it", sLoopSeen["cancelled"] is true
   TestAssert "the list is stopped", tResult["stopped"] is true and tResult["models"] is empty and tResult["error"] is not empty
   put empty into sLoopSeen["stop"]
   put xtaListModels(TestLoopSettings()) into tResult
   TestAssert "one that came is not", tResult["stopped"] is empty and tResult["models"] is "claude-sonnet-9"
   close socket tPort
   put xtaListModels(TestLoopSettings()) into tResult
   TestDiagnostic tResult["stopped"] && "/" && tResult["error"]
   TestAssert "nor one from a server that is not there", tResult["stopped"] is empty and tResult["error"] is not empty
end TestAListOfModelsThatIsStoppedSaysSo

-- A count of tokens that is not a number counts nothing, and the answer is
-- read all the same
on TestATokenCountThatIsNoNumberCountsNothing
   local tCount, tReply, tError, tWrong, tBody
   repeat for each line tCount in (TestQ("many") & return & "true" & return & "[7]" & return & "{" & TestQ("total") & ":7}" & return & TestQ("") & return & "null")
      put "{" & TestQ("content") & ":[{" & TestQ("type") & ":" & TestQ("text") & "," & TestQ("text") & ":" & TestQ("Hello.") & "}]," & \
            TestQ("stop_reason") & ":" & TestQ("end_turn") & "," & TestQ("usage") & ":{" & TestQ("input_tokens") & ":" & tCount & "," & \
            TestQ("output_tokens") & ":" & tCount & "," & TestQ("cache_read_input_tokens") & ":5000," & \
            TestQ("cache_creation_input_tokens") & ":" & tCount & "}}" into tBody
      put empty into tReply
      put empty into tError
      try
         put xtaParseReply("anthropic", 200, tBody) into tReply
      catch tError
      end try
      if tError is not empty or tReply["text"] is not "Hello." or tReply["inputTokens"] is not 5000 or tReply["outputTokens"] is not empty \
            or tReply["cachedTokens"] is not 5000 or tReply["cacheWriteTokens"] is not empty then
         put "anthropic," && tCount & ":" && line 1 of tError && tReply["inputTokens"] & "/" & tReply["outputTokens"] & return after tWrong
      end if
      put "{" & TestQ("choices") & ":[{" & TestQ("message") & ":{" & TestQ("content") & ":" & TestQ("Hello.") & "}," & TestQ("finish_reason") & ":" & TestQ("stop") & "}]," & \
            TestQ("usage") & ":{" & TestQ("prompt_tokens") & ":" & tCount & "," & TestQ("completion_tokens") & ":7," & \
            TestQ("prompt_tokens_details") & ":{" & TestQ("cached_tokens") & ":" & tCount & "}}}" into tBody
      put empty into tReply
      put empty into tError
      try
         put xtaParseReply("openai", 200, tBody) into tReply
      catch tError
      end try
      if tError is not empty or tReply["text"] is not "Hello." or tReply["inputTokens"] is not empty or tReply["outputTokens"] is not 7 \
            or tReply["cachedTokens"] is not empty then
         put "openai," && tCount & ":" && line 1 of tError && tReply["inputTokens"] & "/" & tReply["outputTokens"] & return after tWrong
      end if
   end repeat
   TestDiagnostic tWrong
   TestAssert "the answer is there, and the counts that are numbers", tWrong is empty
   -- One written as a text, or with a fraction or an exponent, is a number
   put xtaParseReply("openai", 200, "{" & TestQ("choices") & ":[{" & TestQ("message") & ":{" & TestQ("content") & ":" & TestQ("Hello.") & "}}]," & \
         TestQ("usage") & ":{" & TestQ("prompt_tokens") & ":" & TestQ("12") & "," & TestQ("completion_tokens") & ":1e3}}") into tReply
   TestAssert "one that is written another way counts as before", tReply["inputTokens"] is 12 and tReply["outputTokens"] is 1000
end TestATokenCountThatIsNoNumberCountsNothing

--------------------------------------------------------------------------------
-- A search of several words finds the plain answer
--
-- The ranking gave only the entries with the most of the words, so "random
-- number" gave RandomNumber of xTalk Builder and randomSeed and never
-- "random", "send email" gave mobileCanSendMail alone, and "go to next
-- card" lost its "go". An entry with some of the words now stays, at a
-- cost for each word it lacks that is higher the fewer entries have the
-- word. The index here is made up: a few entries as the Dictionary has
-- them, and 150 more that make "number", "text", "file" and "field" words
-- that many entries have.

private function TestDictionarySearchLines
   local tLines, tIndex
   put xtaDictionaryIndexLine("random", "function", "LiveCode Script", "<return|Returns> a <random> <integer>.", empty, "math", "1.0") & return into tLines
   put xtaDictionaryIndexLine("randomSeed", "property", "LiveCode Script", "Determines the seed value used to generate random numbers.", empty, "math", "1.0") & return after tLines
   put xtaDictionaryIndexLine("RandomNumber", "expression", "LiveCode Builder", "Generates a pseudo-random number.") & return after tLines
   put xtaDictionaryIndexLine("number", "function", "LiveCode Script", "<return|Returns> the number of <object|objects> of a certain kind.", "num", empty, "1.0") & return after tLines
   put xtaDictionaryIndexLine("revMail", "command", "LiveCode Script", "Opens a new email message in the user's email program.", empty, "networking", "2.0") & return after tLines
   put xtaDictionaryIndexLine("mobileCanSendMail", "function", "LiveCode Script", "Determines if a devices can be used to send emails.", empty, empty, "4.6") & return after tLines
   put xtaDictionaryIndexLine("send", "command", "LiveCode Script", "Sends a <message> to an <object(glossary)>.", empty, "messages", "1.0") & return after tLines
   put xtaDictionaryIndexLine("read from file", "command", "LiveCode Script", "Takes data from a <file> that has been opened with the <open file> <command>.", empty, empty, "1.0") & return after tLines
   put xtaDictionaryIndexLine("open file", "command", "LiveCode Script", "Opens a <file> so its contents can be accessed or modified.", empty, "file system", "1.0") & return after tLines
   put xtaDictionaryIndexLine("write to file", "command", "LiveCode Script", "Places data in a <file> that has been opened with the <open file> <command>.", empty, "file system", "1.0") & return after tLines
   put xtaDictionaryIndexLine("file", "keyword", "LiveCode Script", "Used with the open and write commands to say that a file is meant.", empty, empty, "1.0") & return after tLines
   put xtaDictionaryIndexLine("revXMLCreateTreeFromFile", "function", "LiveCode Script", "Reads an XML file, optionally creating an XML tree.", empty, "text processing", "2.0") & return after tLines
   put xtaDictionaryIndexLine("text", "property", "LiveCode Script", "Specifies the text contained by a button or field.", empty, "ui", "1.0") & return after tLines
   put xtaDictionaryIndexLine("create", "command", "LiveCode Script", "Creates a new object on the current card.", "new", "objects", "1.0") & return after tLines
   put xtaDictionaryIndexLine("field", "keyword", "LiveCode Script", "Designates the Field tool, which is used to create new fields.", empty, "ui", "1.0") & return after tLines
   put xtaDictionaryIndexLine("newField", "message", "LiveCode Script", "Sent to a new field right after it's created.", empty, "ui", "1.0") & return after tLines
   put xtaDictionaryIndexLine("go", "command", "LiveCode Script", "Navigates to another <card> or <stack>.", empty, "navigation", "1.0") & return after tLines
   put xtaDictionaryIndexLine("next", "keyword", "LiveCode Script", "Designates the card after the current card.", empty, "navigation", "1.0") & return after tLines
   put xtaDictionaryIndexLine("card", "object", "LiveCode Script", "A page of a stack.", "cd", "objects", "1.0") & return after tLines
   put xtaDictionaryIndexLine("hide", "command", "LiveCode Script", "Makes an <object(glossary)> invisible.", empty, "ui", "1.0") & return after tLines
   put xtaDictionaryIndexLine("button", "object", "LiveCode Script", "A control that is clickable.", "btn", "objects", "1.0") & return after tLines
   put xtaDictionaryIndexLine("date", "function", "LiveCode Script", "<return|Returns> the current date.", empty, "math", "1.0") & return after tLines
   put xtaDictionaryIndexLine("time", "function", "LiveCode Script", "<return|Returns> the current time.", empty, "math", "1.0") & return after tLines
   put xtaDictionaryIndexLine("dateTime", "keyword", "LiveCode Script", "Used with the sort command to sort by date and time.", empty, empty, "1.0") & return after tLines
   repeat with tIndex = 1 to 150
      put xtaDictionaryIndexLine("madeUp" & tIndex, "function", "Made Up Library", "Returns the number of files and of text fields in thing" && tIndex & ".") & return after tLines
   end repeat
   delete the last char of tLines
   return tLines
end TestDictionarySearchLines

-- The first pCount names of ranked index lines, with commas between them
private function TestDictionaryFirstNames pRanked, pCount
   local tNames, tLine, tAt
   set the itemDelimiter to tab
   put 0 into tAt
   repeat for each line tLine in pRanked["lines"]
      add 1 to tAt
      if tAt > pCount then
         exit repeat
      end if
      put item 1 of tLine & comma after tNames
   end repeat
   delete the last char of tNames
   return tNames
end TestDictionaryFirstNames

on TestASearchOfSeveralWordsFindsThePlainAnswer
   local tLines, tRanked, tNames
   put TestDictionarySearchLines() into tLines

   -- An entry with some of the words stays in the running
   put xtaDictionaryRank(tLines, "random number", empty, empty, false, false) into tRanked
   put TestDictionaryFirstNames(tRanked, 4) into tNames
   TestDiagnostic "random number:" && tNames && "of" && tRanked["count"]
   TestAssert "random number: random comes first, though it says nothing of a number", item 1 of tNames is "random"
   TestAssert "the entries with both words follow, and number itself stays too", tNames is "random,RandomNumber,randomSeed,number"
   TestAssert "every entry with one of the words is counted", tRanked["count"] is 154 and tRanked["words"] is 2 \
         and tRanked["matched"] is 2 and tRanked["least"] is 1

   put xtaDictionaryRank(tLines, "send email", empty, empty, false, false) into tRanked
   put TestDictionaryFirstNames(tRanked, 5) into tNames
   TestDiagnostic "send email:" && tNames
   TestAssert "send email: revMail, which has one of the words, is given", "revMail" is among the items of tNames \
         and "mobileCanSendMail" is among the items of tNames and tRanked["count"] is 3

   put xtaDictionaryRank(tLines, "create a field", empty, empty, false, false) into tRanked
   put TestDictionaryFirstNames(tRanked, 3) into tNames
   TestDiagnostic "create a field:" && tNames
   TestAssert "create a field: create is given, after the entry that has both words", tNames is "field,create,newField"

   put xtaDictionaryRank(tLines, "date and time", empty, empty, false, false) into tRanked
   put TestDictionaryFirstNames(tRanked, 3) into tNames
   TestDiagnostic "date and time:" && tNames
   TestAssert "date and time: date and time, after the name that holds both", tNames is "dateTime,date,time" and tRanked["count"] is 3

   -- A word in the name counts for more than a word in the text
   put xtaDictionaryRank(tLines, "read a text file", empty, empty, false, false) into tRanked
   put TestDictionaryFirstNames(tRanked, 2) into tNames
   TestDiagnostic "read a text file:" && tNames
   TestAssert "read a text file: two words in the name come before all three in the text", tNames is "read from file,revXMLCreateTreeFromFile" \
         and tRanked["matched"] is 3

   -- The fewer entries have a word, the more it costs to lack it
   put xtaDictionaryRank(tLines, "hide a button", empty, empty, false, false) into tRanked
   put TestDictionaryFirstNames(tRanked, 2) into tNames
   TestDiagnostic "hide a button:" && tNames
   TestAssert "hide a button: hide, the word that fewer entries have, before button", tNames is "hide,button" and tRanked["matched"] is 1
   put xtaDictionaryRank(tLines, "file random", empty, empty, false, false) into tRanked
   put TestDictionaryFirstNames(tRanked, 2) into tNames
   TestDiagnostic "file random:" && tNames
   TestAssert "an entry named for the word that fewer entries have comes before one named for the other", tNames is "random,file"

   -- Words that say nothing are not looked for; a short word that is not
   -- one of them is
   put xtaDictionaryRank(tLines, "how do I hide a button in the card", empty, empty, false, false) into tRanked
   TestAssert "how, do, I, a, in and the are not looked for", tRanked["words"] is 3 and TestDictionaryFirstNames(tRanked, 1) is "hide"
   put xtaDictionaryRank(tLines, "go to next card", empty, empty, false, false) into tRanked
   put TestDictionaryFirstNames(tRanked, 3) into tNames
   TestDiagnostic "go to next card:" && tNames
   TestAssert "go to next card: go is looked for, and found", tRanked["words"] is 3 and tNames is "go,next,card"
   put xtaDictionaryRank(tLines, "of", empty, empty, false, false) into tRanked
   TestAssert "a small word alone is looked for", tRanked["words"] is 1
   put xtaDictionaryRank(tLines, "to the", empty, empty, false, false) into tRanked
   TestAssert "and so are small words when there is nothing else", tRanked["words"] is 2

   -- A name that is the words asked for comes first
   put xtaDictionaryRank(tLines, "write to a file", empty, empty, false, false) into tRanked
   put TestDictionaryFirstNames(tRanked, 2) into tNames
   TestDiagnostic "write to a file:" && tNames
   TestAssert "write to a file: the entry named write to file, before the entry named file", tNames is "write to file,file"
   put xtaDictionaryRank(tLines, "open file", empty, empty, false, false) into tRanked
   TestAssert "open file: the entry of that name", TestDictionaryFirstNames(tRanked, 1) is "open file"

   -- One word is ranked as it always was
   put xtaDictionaryRank(tLines, "random", empty, empty, false, false) into tRanked
   TestAssert "one word: as before", TestDictionaryNames(tRanked) is "random,randomSeed,RandomNumber" \
         and tRanked["matched"] is 1 and tRanked["least"] is 1
   put xtaDictionaryRank(tLines, "send", empty, empty, false, false) into tRanked
   TestAssert "and a name that holds it after the name that is it", TestDictionaryNames(tRanked) is "send,mobileCanSendMail"

   -- What narrows a search still does, and the cost of a word is counted
   -- among the entries left
   put xtaDictionaryRank(tLines, "random number", "function", empty, false, false) into tRanked
   put TestDictionaryFirstNames(tRanked, 2) into tNames
   TestAssert "of a type", tNames is "random,number" and tRanked["count"] is 152
   -- (of xTalk Script's 23 entries here, as many speak of a number as of
   -- random, so neither word costs more to lack)
   put xtaDictionaryRank(tLines, "random number", empty, "script", false, false) into tRanked
   TestAssert "of a library", TestDictionaryNames(tRanked) is "number,random,randomSeed"

   -- The nearest entries for a term of several words that has no entry
   put xtaDictionaryRank(tLines, "send an email", empty, empty, false, true) into tRanked
   TestAssert "the nearest entries keep those with one of the words too", "revMail" is among the items of TestDictionaryFirstNames(tRanked, 5) \
         and "send" is among the items of TestDictionaryFirstNames(tRanked, 5)
end TestASearchOfSeveralWordsFindsThePlainAnswer

-- A search for the name of an entry gives that entry first, also when the
-- small words leave only one word of it: "spray can" is an entry, and
-- "can" is not looked for, so the entry spray came before it. A search in
-- quotes gives only the entries that have all of its words, as every
-- search did.
on TestANameAskedForComesFirstAndQuotesAskForEveryWord
   local tLines, tRanked
   put TestDictionarySearchLines() into tLines
   put return & xtaDictionaryIndexLine("spray", "property", "LiveCode Script", "Specifies the shape used for painting with the Spray Can <tool>.", empty, empty, "1.0") after tLines
   put return & xtaDictionaryIndexLine("spray can", "keyword", "LiveCode Script", "Designates the <paint tool> used to add airbrushed color to an <image>.", empty, empty, "1.0") after tLines
   put return & xtaDictionaryIndexLine("is within", "operator", "LiveCode Script", "Compares a point and a rectangle.", empty, empty, "1.0") after tLines
   put return & xtaDictionaryIndexLine("within", "function", "LiveCode Script", "Determines whether a point is inside an object.", empty, empty, "1.0") after tLines
   put xtaDictionaryRank(tLines, "Spray Can", empty, empty, false, false) into tRanked
   TestDiagnostic TestDictionaryNames(tRanked)
   TestAssert "the entry of the name asked for, though one word of it is not looked for", TestDictionaryNames(tRanked) is "spray can,spray"
   put xtaDictionaryRank(tLines, "is within", empty, empty, false, false) into tRanked
   TestAssert "and with its small word first", TestDictionaryFirstNames(tRanked, 2) is "is within,within"
   put xtaDictionaryRank(tLines, "spray", empty, empty, false, false) into tRanked
   TestAssert "one word is still its own entry first", TestDictionaryNames(tRanked) is "spray,spray can"

   put xtaDictionaryRank(tLines, quote & "random number" & quote, empty, empty, false, false) into tRanked
   TestDiagnostic TestDictionaryNames(tRanked)
   TestAssert "in quotes: only the entries that have both words", TestDictionaryNames(tRanked) is "RandomNumber,randomSeed" \
         and tRanked["count"] is 2 and tRanked["matched"] is 2 and tRanked["least"] is 2
   put xtaDictionaryRank(tLines, quote & "open file" & quote, empty, empty, false, false) into tRanked
   TestDiagnostic TestDictionaryNames(tRanked)
   TestAssert "and the entry of that name before the others", TestDictionaryNames(tRanked) is "open file,file,write to file,read from file"
   put xtaDictionaryRank(tLines, quote & "hide button" & quote, empty, empty, false, false) into tRanked
   TestDiagnostic TestDictionaryNames(tRanked)
   TestAssert "no entry has them all: those with the most of them, as before", TestDictionaryNames(tRanked) is "hide,button,text" \
         and tRanked["matched"] is 1 and tRanked["least"] is 1
end TestANameAskedForComesFirstAndQuotesAskForEveryWord

-- The Dictionary files the names of the comparison operators with &lt; for
-- < and &gt; for >, and writes the signs of its syntax and its examples so
-- too. An answer shows them as they are written in a script: a model that
-- copied "if 3 &lt; 4 then beep" wrote a script that does not compile.
on TestTheDictionaryShowsTheSignsOfAScript
   local tEntries, tText
   put "&lt;" into tEntries[1]["display name"]
   put "operator" into tEntries[1]["Type"]
   put "True if the first <value> is less than the second." into tEntries[1]["Summary"]
   put "<value1> &lt; <value2>" into tEntries[1]["Syntax"][1]
   put "Use the <&lt;> (less than) <operator>:" && quote & "a" & quote && "&lt;" && quote & "b" & quote & "." into tEntries[1]["Description"]
   put "if 3 &lt; 4 then beep" into tEntries[1]["Example"][1]
   put "&lt;=" into tEntries[1]["References"]["operator"][1]
   put "&lt;&gt;" into tEntries[1]["References"]["operator"][2]
   put xtaDictionaryText("<", tEntries) into tText
   TestDiagnostic tText
   TestAssert "the name", "< (operator)" is among the lines of tText
   TestAssert "the syntax", "    <value1> < <value2>" is among the lines of tText
   TestAssert "the example", "    if 3 < 4 then beep" is among the lines of tText
   TestAssert "the names it refers to", "See also: operator <=, operator <>" is among the lines of tText
   TestAssert "its text, where the sign is the operator", \
         ("Use the < (less than) <operator>:" && quote & "a" & quote && "<" && quote & "b" & quote & ".") is among the lines of tText

   -- In the text of any other entry <p> would be the name of an entry, so
   -- a sign that is no name stays there as the Dictionary writes it
   put empty into tEntries
   put "HTMLText" into tEntries[1]["display name"]
   put "property" into tEntries[1]["Type"]
   put "pick [, &quot; <music> &quot;]" into tEntries[1]["Syntax"][1]
   put "A line is in a &lt;p&gt; tag. Compare with <&gt;=>, <&lt;&gt;> or <is in>." into tEntries[1]["Description"]
   put "set the HTMLText of field 1 to" && quote & "&lt;p&gt;Hello&lt;/p&gt;" & quote into tEntries[1]["Example"][1]
   put "&#44;" into tEntries[1]["References"]["operator"][1]
   put xtaDictionaryText("HTMLText", tEntries) into tText
   TestDiagnostic tText
   TestAssert "an example of any entry is a script", ("    set the HTMLText of field 1 to" && quote & "<p>Hello</p>" & quote) is among the lines of tText
   TestAssert "so is its syntax", ("    pick [," && quote && "<music>" && quote & "]") is among the lines of tText
   TestAssert "a comma it refers to", "See also: operator ," is among the lines of tText
   TestAssert "its text keeps a tag apart from a name, and has the names of operators as they are", \
         "A line is in a &lt;p&gt; tag. Compare with >=, <> or <is in>." is among the lines of tText
end TestTheDictionaryShowsTheSignsOfAScript

-- A long id is used as a reference only when it reads back as what it
-- names: the engine takes a stack's name in it to end at the first
-- quotation mark, and reads on
on TestWhichLongIdsReadBack
   local tStack, tId, tIds, tBad, tSub, tNames, tName, tExpect, tFile, tError
   put "a` of stack the value of `xtaTestCall()" into tBad
   replace "`" with quote in tBad
   repeat for each line tId in "stack `Main`" & return & "stack `/Users/me/My Stacks/Main (2).livecode`" & return & "stack `C:/Me/Main.livecode`" & return & \
         "stack `Sub, 'one'` of stack `Main`" & return & "card id 1002 of stack `Main`" & return & "button id 1003 of card id 1002 of stack `Sub` of stack `/a b/Main.oxtstack`" & return & \
         "field id 5 of group id 4 of card id 1002 of stack `Main`" & return & "button id 1003 of stack `Tmp`" & return & \
         "bkgnd id 1003 of stack `Main`" & return & "stack ``" & return & "stack `of stack the value of xf()`"
      replace "`" with quote in tId
      TestAssert "reads back:" && tId, xtaIsPlainId(tId)
   end repeat
   repeat for each line tId in "stack `" & tBad & "` of stack `Main`" & return & "stack `The `Big` One`" & return & "stack `The `Big` One` of stack `Main`" & return & \
         "card id 1002 of stack `Sub` of stack `The `Big` One`" & return & "stack `a` of stack xf()" & return & "stack xf()" & return & "xf()" & return & "the target" & return & \
         "stack `a` of stack `b` of stack `c`" & return & "button id xf() of stack `Main`" & return & "card id 1002 of stack `Main` & xf()" & return & "stack `a` of stack `b` && xf()"
      replace "`" with quote in tId
      TestAssert "does not:" && tId, not xtaIsPlainId(tId)
   end repeat
   TestAssert "nor does one with a line break, or nothing", not xtaIsPlainId("stack" && quote & "a" & return & "b" & quote) and not xtaIsPlainId(empty) \
         and not xtaIsPlainId("stack" && quote & "a" & quote & return)

   create stack "xtaTestMain"
   put the long id of stack "xtaTestMain" into tStack
   TestAssert "a stack without substacks has none, and none left out", xtaSubstacks(tStack) is empty and xtaSubstacksLeftOut(tStack) is empty \
         and xtaLeftOutText(tStack) is empty
   put "First" & return & tBad & return & "2024" & return & "of stack the value of xf()" & return & "1.0" & return & "Its 'Last'" into tNames
   repeat for each line tName in tNames
      create invisible stack "xtaTestSub"
      set the mainStack of stack "xtaTestSub" to "xtaTestMain"
      set the name of stack "xtaTestSub" of stack "xtaTestMain" to tName
   end repeat
   repeat for each line tName in xtaSubstacks(tStack)
      put the short name of tName & return after tSub
   end repeat
   put "First" & return & "of stack the value of xf()" & return & "Its 'Last'" & return into tExpect
   TestDiagnostic tSub
   TestAssert "the substacks that can be named", tSub is tExpect
   put tBad & return & "2024" & return & "1.0" into tExpect
   TestDiagnostic xtaSubstacksLeftOut(tStack)
   TestAssert "and the others", ("x" & xtaSubstacksLeftOut(tStack)) is ("x" & tExpect)
   TestDiagnostic xtaLeftOutText(tStack)
   TestAssert "in a sentence", xtaLeftOutText(tStack) begins with ("(Not reached by these tools:" && quote & tBad & quote & "," && quote & "2024" & quote & "," && quote & "1.0" & quote & ".")
   TestAssert "a stack whose own long id does not read back is not asked", xtaSubstacks("stack" && quote & tBad & quote) is empty
   TestAssert "an open one is reached by its main stack", xtaReadableStack(tBad) is tStack and xtaReadableStack("First") is ("stack" && quote & "First" & quote && "of" && tStack) \
         and xtaReadableStack("xtaTestNoSuchStack") is empty

   -- A behavior is kept with the name of its stack
   create button "B" in card 1 of stack "xtaTestMain"
   TestAssert "no behavior", xtaBehaviorOf(the long id of button "B" of card 1 of stack "xtaTestMain") is empty
   create button "Behavior" in card 1 of stack "First" of stack "xtaTestMain"
   set the behavior of button "B" of card 1 of stack "xtaTestMain" to the long id of button "Behavior" of card 1 of stack "First" of stack "xtaTestMain"
   TestAssert "a behavior", xtaBehaviorOf(the long id of button "B" of card 1 of stack "xtaTestMain") is the long id of button "Behavior" of card 1 of stack "First" of stack "xtaTestMain"
   lock messages
   delete stack "xtaTestMain"
   unlock messages
end TestWhichLongIdsReadBack
