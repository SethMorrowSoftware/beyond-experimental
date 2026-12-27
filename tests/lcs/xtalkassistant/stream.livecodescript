script "TestXTalkAssistantStream"
-- OXT-Beyond: tests of the xTalk Assistant's answers as they are written
-- (ide/Extensions/org.openxtalk.plugin.xtalkassistant/xtalkassistant-stream.livecodescript
-- and the core's xtaAsk with it): that the events of both providers come
-- to the answer they would have sent in one piece, wherever the bytes are
-- cut; that a request over a socket of a server of this process says what
-- it has so far, stops at once, and keeps what was written; and that what
-- it cannot do goes through libURL as before. No key and no internet are
-- needed.
--
-- In the answers written here a ' stands for a quote (TestJ).

constant kCore = "org.openxtalk.plugin.xtalkassistant-core"
constant kStream = "org.openxtalk.plugin.xtalkassistant-stream"

-- The test server (TestServe): what it answers to each request, by number:
-- "parts" (the bytes to send, keys 1 to N), "pause" (how many milliseconds
-- between them; empty: none), "late" (before the first) and "end" ("hold":
-- the connection stays open). The last answer is for any request after it.
local sAnswers
-- What it read: how many requests, and the head and the body of each; and
-- which connections are open, so that a request that was given up is seen
local sCount, sHeads, sBodies, sGone
-- Which of them (1, 2 ...) each connection has brought
local sBroughtBy
-- The ports of the test servers, one per line, for TestTearDown
local sServers
-- What the library told (xtaTestTold), by number, when, and what to do
-- when it has told something: "stop", "again", "leave"
local sTold, sToldAt, sToldCount, sOnTold
-- What came of it
local sSeen

on TestSetup
   local tFolder, tLibUrl
   put TestGetIDERepositoryPath() & "/Extensions/org.openxtalk.plugin.xtalkassistant/" into tFolder
   start using stack (tFolder & "xtalkassistant-core.livecodescript")
   start using stack (tFolder & "xtalkassistant-stream.livecodescript")
   if not TestIsInStandalone() then
      put TestGetEngineRepositoryPath() & "/ide-support/revliburl.livecodescript" into tLibUrl
      send "extensionInitialize" to stack tLibUrl
   end if
   delete variable sTold
   delete variable sToldAt
   put 0 into sToldCount
   put empty into sOnTold
   delete variable sSeen
end TestSetup

on TestTearDown
   local tPort
   xtaStreamForget
   repeat for each line tPort in sServers
      if tPort is among the lines of the openSockets then
         close socket tPort
      end if
   end repeat
   put empty into sServers
   set the httpProxy to empty
end TestTearDown

--------------------------------------------------------------------------------
-- What an answer is made of

private function TestJ pText
   replace "'" with quote in pText
   return pText
end TestJ

-- An event as Anthropic sends it: its name, and its data with that name as
-- its "type"
private function TestEvent pName, pMembers
   if pMembers is not empty then
      put "," before pMembers
   end if
   return "event: " & pName & lf & TestJ("data: {'type':'" & pName & "'" & pMembers & "}") & lf & lf
end TestEvent

-- A piece of an answer on OpenAI's API
private function TestPiece pMembers
   return TestJ("data: {'id':'chatcmpl-1','object':'chat.completion.chunk','created':1767000000,'model':'gpt-x'," & pMembers & "}") & lf & lf
end TestPiece

private function TestDelta pDelta, pFinish
   if pFinish is empty then
      put "null" into pFinish
   end if
   return TestPiece("'choices':[{'index':0,'delta':{" & pDelta & "},'finish_reason':" & pFinish & "}]")
end TestDelta

-- What a server sends: the head, and pBody (text) as one body, "chunked"
-- in chunks of pChunk bytes, "length" with its length, or "close"
private function TestResponse pStatus, pType, pBody, pFraming, pChunk
   local tHead, tFrom, tPiece, tOut
   put textEncode(pBody, "UTF-8") into pBody
   put "HTTP/1.1" && pStatus & crlf & "Date: Sun, 27 Dec 2026 10:00:00 GMT" & crlf & "Content-Type:" && pType & crlf & \
         "Connection: close" & crlf into tHead
   switch pFraming
      case "length"
         return tHead & "Content-Length:" && the number of bytes of pBody & crlf & crlf & pBody
      case "close"
         return tHead & crlf & pBody
   end switch
   if pChunk is empty then
      put 1000 into pChunk
   end if
   put tHead & "Transfer-Encoding: chunked" & crlf & crlf into tOut
   put 1 into tFrom
   repeat while tFrom <= the number of bytes of pBody
      put byte tFrom to tFrom + pChunk - 1 of pBody into tPiece
      put baseConvert(the number of bytes of tPiece, 10, 16) & crlf & tPiece & crlf after tOut
      add pChunk to tFrom
   end repeat
   return tOut & "0" & crlf & crlf
end TestResponse

private function TestStream pBody, pFraming, pChunk
   return TestResponse("200 OK", "text/event-stream; charset=utf-8", pBody, pFraming, pChunk)
end TestStream

-- An answer of Anthropic's with everything in it: thinking with its
-- signature, text with characters of every length and every escape, and two
-- calls; pings and comments between
private function TestClaude
   local tOut, tE
   put numToCodepoint(233) into tE
   put TestEvent("message_start", "'message':{'id':'msg_01','type':'message','role':'assistant','model':'claude-opus-5-6'," & \
         "'content':[],'stop_reason':null,'stop_sequence':null,'stop_details':null," & \
         "'usage':{'input_tokens':20,'cache_creation_input_tokens':100,'cache_read_input_tokens':3000," & \
         "'cache_creation':{'ephemeral_5m_input_tokens':100},'output_tokens':1,'service_tier':'standard'}}") into tOut
   put TestEvent("content_block_start", "'index':0,'content_block':{'type':'thinking','thinking':'','signature':''}") after tOut
   put TestEvent("ping") after tOut
   put TestEvent("content_block_delta", "'index':0,'delta':{'type':'thinking_delta','thinking':'They want a caf" & tE & "'}") after tOut
   put ": still here" & lf & lf after tOut
   put TestEvent("content_block_delta", "'index':0,'delta':{'type':'thinking_delta','thinking':' list.\nTwo \u201ctools\u201d.'}") after tOut
   put TestEvent("content_block_delta", "'index':0,'delta':{'type':'signature_delta','signature':'EqQBCgIYAhIM1gbc+Da9G/JwZA2b3h=='}") after tOut
   put TestEvent("content_block_stop", "'index':0") after tOut
   put TestEvent("content_block_start", "'index':1,'content_block':{'type':'text','text':''}") after tOut
   put TestEvent("content_block_delta", "'index':1,'delta':{'type':'text_delta','text':'I\u2019ll look " & tE & " " & numToCodepoint(8364) & " " & numToCodepoint(128512) & "'}") after tOut
   put TestEvent("content_block_delta", "'index':1,'delta':{'type':'text_delta','text':' at \'it\':\n\n```livecodescript\nput \\ tab\there\n```\n'}") after tOut
   put TestEvent("ping") after tOut
   put TestEvent("content_block_stop", "'index':1") after tOut
   put TestEvent("content_block_start", "'index':2,'content_block':{'type':'tool_use','id':'toolu_01','name':'edit_script','input':{}}") after tOut
   put TestEvent("content_block_delta", "'index':2,'delta':{'type':'input_json_delta','partial_json':''}") after tOut
   put TestEvent("content_block_delta", "'index':2,'delta':{'type':'input_json_delta','partial_json':'{\'object\': \'button \\\'OK\\\'\', \'scr'}") after tOut
   put TestEvent("content_block_delta", "'index':2,'delta':{'type':'input_json_delta','partial_json':'ipt\': \'on mouseUp\\n   beep\\nend mouseUp " & tE & "\'}'}") after tOut
   put TestEvent("content_block_stop", "'index':2") after tOut
   put TestEvent("content_block_start", "'index':3,'content_block':{'type':'tool_use','id':'toolu_02','name':'list_stacks','input':{}}") after tOut
   put TestEvent("content_block_stop", "'index':3") after tOut
   put TestEvent("message_delta", "'delta':{'stop_reason':'tool_use','stop_sequence':null},'usage':{'output_tokens':155}") after tOut
   put TestEvent("message_stop") after tOut
   return tOut
end TestClaude

-- The same answer as Anthropic would have sent it in one piece
private function TestClaudeWhole
   local tE
   put numToCodepoint(233) into tE
   return TestJ("{'id':'msg_01','type':'message','role':'assistant','model':'claude-opus-5-6'," & \
         "'content':[{'type':'thinking','thinking':'They want a caf" & tE & " list.\nTwo \u201ctools\u201d.','signature':'EqQBCgIYAhIM1gbc+Da9G/JwZA2b3h=='}," & \
         "{'type':'text','text':'I\u2019ll look " & tE & " " & numToCodepoint(8364) & " " & numToCodepoint(128512) & " at \'it\':\n\n```livecodescript\nput \\ tab\there\n```\n'}," & \
         "{'type':'tool_use','id':'toolu_01','name':'edit_script','input':{'object': 'button \'OK\'', 'script': 'on mouseUp\n   beep\nend mouseUp " & tE & "'}}," & \
         "{'type':'tool_use','id':'toolu_02','name':'list_stacks','input':{}}]," & \
         "'stop_reason':'tool_use','stop_sequence':null,'stop_details':null," & \
         "'usage':{'input_tokens':20,'cache_creation_input_tokens':100,'cache_read_input_tokens':3000," & \
         "'cache_creation':{'ephemeral_5m_input_tokens':100},'output_tokens':155,'service_tier':'standard'}}")
end TestClaudeWhole

-- The same kind of answer on OpenAI's API
private function TestGpt
   local tOut, tE
   put numToCodepoint(233) into tE
   put TestDelta("'role':'assistant','content':'','refusal':null") into tOut
   put TestDelta("'reasoning_content':'A caf" & tE & "'") after tOut
   put ": OPENROUTER PROCESSING" & lf & lf after tOut
   put TestDelta("'reasoning_content':', then.'") after tOut
   put TestDelta("'content':'I\u2019ll look " & tE & " " & numToCodepoint(8364) & " " & numToCodepoint(128512) & "'") after tOut
   put TestDelta("'content':' at \'it\':\n\n```livecodescript\nput \\ tab\there\n```\n'") after tOut
   put TestDelta("'tool_calls':[{'index':0,'id':'call_1','type':'function','function':{'name':'edit_script','arguments':''}}]") after tOut
   put TestDelta("'tool_calls':[{'index':0,'function':{'arguments':'{\'object\': \'button \\\'OK\\\'\', \'scr'}}]") after tOut
   put TestDelta("'tool_calls':[{'index':0,'function':{'arguments':'ipt\': \'on mouseUp\\n   beep\\nend mouseUp " & tE & "\'}'}}]") after tOut
   put TestDelta("'tool_calls':[{'index':1,'id':'call_2','type':'function','function':{'name':'list_stacks','arguments':''}}]") after tOut
   put TestDelta("'tool_calls':[{'index':1,'function':{'arguments':'{}'}}]") after tOut
   put TestDelta(empty, "'tool_calls'") after tOut
   put TestPiece("'choices':[],'usage':{'prompt_tokens':3120,'completion_tokens':155,'total_tokens':3275,'prompt_tokens_details':{'cached_tokens':3000}}") after tOut
   put "data: [DONE]" & lf & lf after tOut
   return tOut
end TestGpt

private function TestGptWhole
   local tE
   put numToCodepoint(233) into tE
   return TestJ("{'id':'chatcmpl-1','object':'chat.completion','created':1767000000,'model':'gpt-x'," & \
         "'choices':[{'index':0,'message':{'role':'assistant'," & \
         "'content':'I\u2019ll look " & tE & " " & numToCodepoint(8364) & " " & numToCodepoint(128512) & " at \'it\':\n\n```livecodescript\nput \\ tab\there\n```\n'," & \
         "'reasoning_content':'A caf" & tE & ", then.'," & \
         "'tool_calls':[{'id':'call_1','type':'function','function':{'name':'edit_script','arguments':'{\'object\': \'button \\\'OK\\\'\', \'script\': \'on mouseUp\\n   beep\\nend mouseUp " & tE & "\'}'}}," & \
         "{'id':'call_2','type':'function','function':{'name':'list_stacks','arguments':'{}'}}]},'finish_reason':'tool_calls'}]," & \
         "'usage':{'prompt_tokens':3120,'completion_tokens':155,'total_tokens':3275,'prompt_tokens_details':{'cached_tokens':3000}}}")
end TestGptWhole

-- A short answer of each
private function TestClaudeSays pText, pStop
   if pStop is empty then
      put "end_turn" into pStop
   end if
   return TestClaudeBegins(pText) & TestEvent("content_block_stop", "'index':0") & \
         TestEvent("message_delta", "'delta':{'stop_reason':'" & pStop & "','stop_sequence':null},'usage':{'output_tokens':7}") & \
         TestEvent("message_stop")
end TestClaudeSays

-- The same, up to the text
private function TestClaudeBegins pText
   return TestEvent("message_start", "'message':{'id':'msg_02','type':'message','role':'assistant','model':'claude-x','content':[]," & \
         "'stop_reason':null,'stop_sequence':null,'usage':{'input_tokens':9,'output_tokens':1}}") & \
         TestEvent("content_block_start", "'index':0,'content_block':{'type':'text','text':''}") & \
         TestEvent("content_block_delta", "'index':0,'delta':{'type':'text_delta','text':" & TestBack(xtaJsonString(pText)) & "}")
end TestClaudeBegins

private function TestBack pText
   replace quote with "'" in pText
   return pText
end TestBack

private function TestGptSays pText
   return TestDelta("'content':" & TestBack(xtaJsonString(pText))) & TestDelta(empty, "'stop'") & "data: [DONE]" & lf & lf
end TestGptSays

-- Whether two replies of xtaParseReply are the same; what differs goes
-- into the log
private function TestSame pOne, pOther
   local tKey, tSame
   put true into tSame
   repeat for each key tKey in pOther
      if pOther[tKey] is not pOne[tKey] and (pOther[tKey] is not empty or pOne[tKey] is not empty) then
         put false into tSame
         if pOther[tKey] is an array then
            TestDiagnostic "differs:" && tKey
         else
            TestDiagnostic "differs:" && tKey & ": [" & pOne[tKey] & "] for [" & pOther[tKey] & "]"
         end if
      end if
   end repeat
   repeat for each key tKey in pOne
      if tKey is not among the keys of pOther then
         put false into tSame
         TestDiagnostic "is more:" && tKey
      end if
   end repeat
   return tSame
end TestSame

--------------------------------------------------------------------------------
-- The answer, cut anywhere

-- The same bytes in pieces of every size are the same answer, and that is
-- what xtaParseReply makes of the answer in one piece
private command TestPieces pName, pProvider, pBytes, pWhole
   local tPiece, tAnswer, tReply, tFirst, tExpected
   put xtaParseReply(pProvider, 200, pWhole) into tExpected
   TestAssert pName & ": the answer in one piece is read", tExpected["ok"] is true and the number of elements of tExpected["calls"] is 2
   repeat for each item tPiece in "1,2,3,7,61,1000000"
      put xtaStreamParse(pProvider, pBytes, tPiece) into tAnswer
      if tAnswer["error"] is not empty then
         TestDiagnostic tAnswer["error"]
      end if
      put xtaParseReply(pProvider, tAnswer["status"], tAnswer["body"]) into tReply
      TestAssert pName & ": in pieces of" && tPiece, tAnswer["status"] is 200 and tAnswer["streamed"] is true and TestSame(tReply, tExpected)
      if tFirst is empty then
         put tAnswer["body"] into tFirst
      end if
      TestAssert pName & ": and to the letter the same as in pieces of 1", tAnswer["body"] is tFirst
   end repeat
   if pProvider is "anthropic" then
      TestAssert pName & ": what goes back to it is what it sent", tReply["blocks"] is tExpected["blocks"] and tReply["blocks"] is not empty
   end if
end TestPieces

on TestStreamAnthropicInPieces
   TestPieces "chunks", "anthropic", TestStream(TestClaude()), TestClaudeWhole()
   TestPieces "small chunks", "anthropic", TestStream(TestClaude(), "chunked", 5), TestClaudeWhole()
   TestPieces "a length", "anthropic", TestStream(TestClaude(), "length"), TestClaudeWhole()
   TestPieces "until it closes", "anthropic", TestStream(TestClaude(), "close"), TestClaudeWhole()
end TestStreamAnthropicInPieces

on TestStreamOpenAIInPieces
   TestPieces "chunks", "openai", TestStream(TestGpt()), TestGptWhole()
   TestPieces "small chunks", "openai", TestStream(TestGpt(), "chunked", 5), TestGptWhole()
   TestPieces "a length", "openai", TestStream(TestGpt(), "length"), TestGptWhole()
   TestPieces "until it closes", "openai", TestStream(TestGpt(), "close"), TestGptWhole()
end TestStreamOpenAIInPieces

-- The three ends a line may have
on TestStreamLineEnds
   local tText
   put TestClaude() into tText
   replace lf with crlf in tText
   TestPieces "CRLF", "anthropic", TestStream(tText), TestClaudeWhole()
   put TestClaude() into tText
   replace lf with numToChar(13) in tText
   TestPieces "CR", "anthropic", TestStream(tText), TestClaudeWhole()
end TestStreamLineEnds

-- What else an event stream may have in it: a byte-order mark, no space
-- after a colon, a data in several lines, fields nobody asked for, a
-- comment within an event, and no blank line at the very end
on TestStreamEventsAsTheStandardHasThem
   local tText, tAnswer, tReply, tPiece
   put numToCodepoint(65279) & ": a comment" & lf & lf & "retry: 3000" & lf & lf into tText
   put "event:message_start" & lf & "id: 1" & lf & TestJ("data:{'type':'message_start',") & lf & ": within" & lf & \
         TestJ("data: 'message':{'role':'assistant','content':[],'usage':{'input_tokens':3}}") & lf & "data:}" & lf & lf after tText
   put "data" & lf & lf & "nothing known" & lf & lf & "event: message_stop" & lf & lf after tText
   put TestEvent("content_block_start", "'index':0,'content_block':{'type':'text','text':'Be'}") after tText
   put TestEvent("content_block_delta", "'index':0,'delta':{'type':'text_delta','text':'gun'}") after tText
   put TestJ("data: {'type':'message_delta','delta':{'stop_reason':'end_turn'},'usage':{'output_tokens':2}}") after tText
   repeat for each item tPiece in "1,4,10000"
      put xtaStreamParse("anthropic", TestStream(tText), tPiece) into tAnswer
      put xtaParseReply("anthropic", tAnswer["status"], tAnswer["body"]) into tReply
      TestDiagnostic tAnswer["error"] && tAnswer["body"]
      TestAssert "pieces of" && tPiece & ": the text", tReply["ok"] is true and tReply["text"] is "Begun"
      TestAssert "and the counts of both events", tReply["inputTokens"] is 3 and tReply["outputTokens"] is 2 and tReply["stop"] is "end_turn"
   end repeat
end TestStreamEventsAsTheStandardHasThem

-- A character that JSON writes as two escapes, split between two events:
-- the answer has the character, whole or stopped after it
on TestStreamCharacterInTwoEvents
   local tText, tAnswer, tReply
   put TestDelta("'content':'a \ud83d'") & TestDelta("'content':'\ude00 b'") into tText
   put xtaStreamParse("openai", TestStream(tText & TestDelta(empty, "'stop'"))) into tAnswer
   put xtaParseReply("openai", tAnswer["status"], tAnswer["body"]) into tReply
   TestAssert "whole", tReply["text"] is ("a " & numToCodepoint(128512) & " b")
   put xtaStreamParse("openai", TestStream(tText)) into tAnswer
   TestAssert "broken off", tAnswer["written"] is ("a " & numToCodepoint(128512) & " b")
end TestStreamCharacterInTwoEvents

-- How a body may come: with a line before it that says to wait, with
-- extensions and lines after its last chunk
on TestStreamFraming
   local tBytes, tAnswer, tPiece, tHead
   put "HTTP/1.1 200 OK" & crlf & "content-type: text/event-stream" & crlf & "transfer-encoding: Chunked" & crlf & crlf into tHead
   repeat for each item tPiece in "1,2,1000"
      put "HTTP/1.1 100 Continue" & crlf & crlf & tHead & TestOneChunk(TestGptSays("Hi"), ";name=" & quote & "x" & quote) & \
            "000" & crlf & "X-After: 1" & crlf & crlf into tBytes
      put xtaStreamParse("openai", tBytes, tPiece) into tAnswer
      TestAssert "pieces of" && tPiece & ": told to wait first, then the answer", \
            tAnswer["status"] is 200 and tAnswer["body"] contains (quote & "Hi" & quote)
      TestAssert "with its own head", line 1 of tAnswer["headers"] is "HTTP/1.1 200 OK" and tAnswer["headers"] contains "transfer-encoding: Chunked"
   end repeat
   -- What is no HTTP, and a chunk with no size
   put xtaStreamParse("openai", "SSH-2.0-OpenSSH_9.6" & crlf) into tAnswer
   TestAssert "no HTTP", tAnswer["status"] is empty and tAnswer["error"] is "The server sent something that could not be read."
   put xtaStreamParse("openai", tHead & "zz" & crlf & "data: x" & crlf) into tAnswer
   TestAssert "a chunk of no size", tAnswer["status"] is empty and tAnswer["error"] is "The server sent something that could not be read."
   put xtaStreamParse("openai", empty) into tAnswer
   TestAssert "nothing at all", tAnswer["status"] is empty and tAnswer["error"] is "The server closed the connection without an answer."
end TestStreamFraming

private function TestOneChunk pText, pExtension
   put textEncode(pText, "UTF-8") into pText
   return "00" & toUpper(baseConvert(the number of bytes of pText, 10, 16)) & pExtension & crlf & pText & crlf
end TestOneChunk

-- A server that does not stream and sends its JSON, whatever it calls it,
-- and one that streams and calls it something else
on TestStreamPlainAnswers
   local tAnswer, tFraming
   repeat for each item tFraming in "chunked,length,close"
      put xtaStreamParse("anthropic", TestResponse("200 OK", "application/json", TestClaudeWhole(), tFraming), 7) into tAnswer
      TestAssert tFraming & ": JSON as it came", tAnswer["status"] is 200 and tAnswer["body"] is TestClaudeWhole() and tAnswer["streamed"] is false
   end repeat
   put xtaStreamParse("openai", TestResponse("200 OK", "text/event-stream", TestGptWhole(), "length"), 7) into tAnswer
   TestAssert "JSON called a stream", tAnswer["body"] is TestGptWhole()
   put xtaStreamParse("openai", TestResponse("200 OK", "application/json", TestGptSays("Hi"), "length"), 7) into tAnswer
   TestAssert "a stream called JSON", tAnswer["streamed"] is true and tAnswer["body"] contains (quote & "Hi" & quote)
   put xtaStreamParse("openai", TestResponse("404 Not Found", "text/plain", "data here is none", "length"), 1) into tAnswer
   TestAssert "an error in plain words", tAnswer["status"] is 404 and tAnswer["body"] is "data here is none"
   put xtaStreamParse("openai", TestResponse("204 No Content", "text/plain", empty, "close"), 7) into tAnswer
   TestAssert "no content", tAnswer["status"] is 200 and tAnswer["body"] is empty
   -- One that is cut off is no answer
   put TestResponse("200 OK", "application/json", TestClaudeWhole(), "length") into tAnswer
   put xtaStreamParse("anthropic", byte 1 to -20 of tAnswer) into tAnswer
   TestAssert "cut off", tAnswer["status"] is empty and tAnswer["lost"] is true and tAnswer["written"] is empty
   TestDiagnostic tAnswer["error"]
end TestStreamPlainAnswers

-- What Anthropic may add: a block of a kind not known here, one with no
-- deltas, citations, an event and a delta not known, a reason to stop with
-- details, and counts that come as null
on TestStreamAnthropicKeepsWhatItDoesNotKnow
   local tText, tAnswer, tDoc, tReply
   put TestEvent("message_start", "'message':{'role':'assistant','content':[],'stop_reason':null,'stop_details':null,'usage':{'input_tokens':9,'output_tokens':1}}") into tText
   put TestEvent("content_block_start", "'index':0,'content_block':{'type':'redacted_thinking','data':'Eua\/YZ=='}") after tText
   put TestEvent("content_block_stop", "'index':0") after tText
   put TestEvent("content_block_start", "'index':1,'content_block':{'type':'new_kind','number':1.50,'list':[1, {'a': null}],'text':'x'}") after tText
   put TestEvent("content_block_stop", "'index':1") after tText
   put TestEvent("something_new", "'index':1,'delta':{'type':'text_delta','text':'no'}") after tText
   put TestEvent("content_block_start", "'index':2,'content_block':{'type':'text','text':'','citations':[]}") after tText
   put TestEvent("content_block_delta", "'index':2,'delta':{'type':'text_delta','text':'As said'}") after tText
   put TestEvent("content_block_delta", "'index':2,'delta':{'type':'citations_delta','citation':{'cited_text':'a'}}") after tText
   put TestEvent("content_block_delta", "'index':2,'delta':{'type':'citations_delta','citation':{'cited_text':'b'}}") after tText
   put TestEvent("content_block_stop", "'index':2") after tText
   put TestEvent("message_delta", "'delta':{'stop_reason':'refusal','stop_details':{'type':'refusal','category':'cyber'}}," & \
         "'usage':{'input_tokens':null,'output_tokens':12},'context_management':{'applied_edits':[]}") after tText
   put TestEvent("message_stop") after tText
   put xtaStreamParse("anthropic", TestStream(tText), 3) into tAnswer
   put xtaJsonParse(tAnswer["body"]) into tDoc
   TestDiagnostic tAnswer["body"]
   TestAssert "the content, every block as it came", xtaJsonRaw(tAnswer["body"], xtaJsonMember(tDoc, "content")) is \
         TestJ("[{'type':'redacted_thinking','data':'Eua\/YZ=='},{'type':'new_kind','number':1.50,'list':[1, {'a': null}],'text':'x'}," & \
         "{'type':'text','text':'As said','citations':[{'cited_text':'a'},{'cited_text':'b'}]}]")
   put xtaParseReply("anthropic", tAnswer["status"], tAnswer["body"]) into tReply
   TestAssert "why it stopped", tReply["stop"] is "refusal" and tReply["category"] is "cyber"
   TestAssert "the counts", tReply["inputTokens"] is 9 and tReply["outputTokens"] is 12
   TestAssert "what else came with them", xtaJsonType(xtaJsonGet(tDoc, "context_management/applied_edits")) is "array"
   TestAssert "nothing was changed", tAnswer["changed"] is false
   -- A delta of a kind not known: the block is not whole without it
   put TestClaudeBegins("Hi") & TestEvent("content_block_delta", "'index':0,'delta':{'type':'new_delta','more':1}") & \
         TestEvent("message_delta", "'delta':{'stop_reason':'end_turn'}") into tText
   put xtaStreamParse("anthropic", TestStream(tText)) into tAnswer
   put xtaParseReply("anthropic", tAnswer["status"], tAnswer["body"]) into tReply
   TestAssert "the text is there", tReply["text"] is "Hi"
   TestAssert "and it says that something is missing", tAnswer["changed"] is true
end TestStreamAnthropicKeepsWhatItDoesNotKnow

-- A server that speaks Anthropic's API and leaves things out: no block
-- begins, and nothing has a number
on TestStreamAnthropicWithoutBlocks
   local tText, tAnswer, tReply
   put TestJ("data: {'type':'content_block_delta','delta':{'type':'thinking_delta','thinking':'Hm'}}") & lf & lf & \
         TestJ("data: {'type':'content_block_stop'}") & lf & lf into tText
   put TestJ("data: {'type':'content_block_start','content_block':{'type':'text','text':''}}") & lf & lf & \
         TestJ("data: {'type':'content_block_delta','delta':{'type':'text_delta','text':'Hi'}}") & lf & lf & \
         TestJ("data: {'type':'message_stop'}") & lf & lf after tText
   put xtaStreamParse("anthropic", TestStream(tText)) into tAnswer
   put xtaParseReply("anthropic", tAnswer["status"], tAnswer["body"]) into tReply
   TestDiagnostic tAnswer["body"]
   TestAssert "the text and the thinking", tReply["ok"] is true and tReply["text"] is "Hi" and tReply["thinking"] is "Hm"
end TestStreamAnthropicWithoutBlocks

-- An input that is not whole JSON is never a call: the answer is broken,
-- but for one that was cut off at its length limit, whose calls the window
-- drops
on TestStreamToolInputNotWhole
   local tText, tAnswer, tReply
   put TestClaudeBegins("Let me see.") & TestEvent("content_block_stop", "'index':0") & \
         TestEvent("content_block_start", "'index':1,'content_block':{'type':'tool_use','id':'t1','name':'run_code','input':{}}") & \
         TestEvent("content_block_delta", "'index':1,'delta':{'type':'input_json_delta','partial_json':'{\'code\': \'put 1'}") into tText
   put xtaStreamParse("anthropic", TestStream(tText & TestEvent("message_delta", "'delta':{'stop_reason':'tool_use'}") & TestEvent("message_stop"))) into tAnswer
   TestDiagnostic tAnswer["error"]
   TestAssert "no answer", tAnswer["status"] is empty and tAnswer["error"] is "The server sent something that could not be read."
   TestAssert "but what was written", tAnswer["written"] is "Let me see."
   put xtaStreamParse("anthropic", TestStream(tText & TestEvent("message_delta", "'delta':{'stop_reason':'max_tokens'}") & TestEvent("message_stop"))) into tAnswer
   put xtaParseReply("anthropic", tAnswer["status"], tAnswer["body"]) into tReply
   TestAssert "cut off at its limit", tReply["ok"] is true and tReply["stop"] is "max_tokens" and tReply["calls"][1]["name"] is "run_code"
   TestAssert "with no input", tReply["calls"][1]["input"] is "{}"
end TestStreamToolInputNotWhole

-- What the servers that speak OpenAI's API send instead: calls without a
-- number, with one number for all, with their ids and names repeated or a
-- new id in every piece, arguments as an object or none; the content as
-- parts; an answer in one piece; no [DONE] at the end
on TestStreamOpenAIAsOthersSendIt
   local tText, tReply
   -- (Gemini's: every call whole, no numbers)
   put TestDelta("'role':'assistant','tool_calls':[{'id':'a','type':'function','function':{'name':'one','arguments':'{\'x\':1}'}}]") & \
         TestDelta("'tool_calls':[{'id':'b','type':'function','function':{'name':'two','arguments':'{\'x\':2}'}}]", "'tool_calls'") into tText
   put TestReplyTo(tText) into tReply
   TestAssert "calls without a number", TestCalls(tReply) is TestJ("a one {'x':1}/b two {'x':2}")
   -- (Ollama's: number 0 for all of them)
   put TestDelta("'tool_calls':[{'index':0,'id':'a','function':{'name':'one','arguments':'{\'x\':1}'}}]") & \
         TestDelta("'tool_calls':[{'index':0,'id':'b','function':{'name':'two','arguments':'{\'x\':2}'}}]") & \
         TestDelta(empty, "'tool_calls'") & "data: [DONE]" & lf & lf into tText
   put TestReplyTo(tText) into tReply
   TestAssert "one number for all", TestCalls(tReply) is TestJ("a one {'x':1}/b two {'x':2}")
   -- (and no ids: each is whole when the next begins)
   put TestDelta("'tool_calls':[{'index':0,'function':{'name':'one','arguments':'{\'x\':1}'}}]") & \
         TestDelta("'tool_calls':[{'index':0,'function':{'name':'one','arguments':'{\'x\':{\'y\''}}]") & \
         TestDelta("'tool_calls':[{'index':0,'function':{'arguments':':2}}'}}]") & \
         TestDelta("'tool_calls':[{'index':0,'function':{'name':'two','arguments':{'z': 3}}}]") & \
         TestDelta("'tool_calls':[{'index':0,'function':{'name':'three','arguments':'{}'}}]") & \
         TestDelta(empty, "'tool_calls'") & "data: [DONE]" & lf & lf into tText
   put TestReplyTo(tText) into tReply
   TestDiagnostic TestCalls(tReply)
   TestAssert "one number for all and no ids", TestCallsNamed(tReply) is TestJ("one {'x':1}/one {'x':{'y':2}}/two {'z': 3}/three {}")
   put TestDelta("'tool_calls':[{'index':0,'function':{'name':'one','arguments':'{\'x\':'}}]") & \
         TestDelta("'tool_calls':[{'index':0,'function':{'name':'one','arguments':'{\'y\':1}'}}]") & \
         TestDelta("'tool_calls':[{'index':0,'function':{'name':'one','arguments':'}'}}]", "'tool_calls'") into tText
   put TestReplyTo(tText) into tReply
   TestAssert "an object within the arguments begins no call", TestCallsNamed(tReply) is TestJ("one {'x':{'y':1}}")
   -- (the name again in every piece, or another id)
   put TestDelta("'tool_calls':[{'index':0,'id':'a','function':{'name':'one','arguments':'{\'x\''}}]") & \
         TestDelta("'tool_calls':[{'index':0,'id':'a','function':{'name':'one','arguments':':1'}}]") & \
         TestDelta("'tool_calls':[{'index':0,'id':'other','function':{'name':null,'arguments':'}'}}]", "'stop'") into tText
   put TestReplyTo(tText) into tReply
   TestAssert "a call that says its name again, and another id", TestCalls(tReply) is TestJ("a one {'x':1}")
   put TestDelta("'tool_calls':[{'index':0,'id':'a','function':{'name':'one','arguments':{'x': 1}}},{'index':1,'id':'b','function':{'name':'two'}}]", "'tool_calls'") into tText
   put TestReplyTo(tText) into tReply
   TestAssert "arguments as an object, and none", TestCalls(tReply) is TestJ("a one {'x': 1}/b two {}")
   -- (Mistral's: the content in parts, its thinking another kind)
   put TestDelta("'content':[{'type':'thinking','thinking':[{'type':'text','text':'Hm'}]}]") & \
         TestDelta("'content':[{'type':'text','text':'One '},'two ']") & TestDelta("'content':'three'", "'stop'") into tText
   put TestReplyTo(tText) into tReply
   TestAssert "the content in parts", tReply["text"] is "One two three" and tReply["thinking"] is empty
   put TestPiece("'choices':[{'index':0,'message':{'role':'assistant','content':'All at once'},'finish_reason':'stop'}]") into tText
   put TestReplyTo(tText) into tReply
   TestAssert "in one piece", tReply["text"] is "All at once" and tReply["stop"] is "stop"
   -- (its pieces under that name, and one that says it all again at the end)
   put TestPiece("'choices':[{'index':0,'message':{'role':'assistant','content':'One '}}]") & \
         TestPiece("'choices':[{'index':0,'message':{'content':'two '}}]") & \
         TestPiece("'choices':[{'index':0,'message':{'content':'three'},'finish_reason':'stop'}]") into tText
   put TestReplyTo(tText) into tReply
   TestAssert "in pieces called messages", tReply["text"] is "One two three" and tReply["stop"] is "stop"
   put TestDelta("'content':'One '") & TestDelta("'content':'two'") & \
         TestPiece("'choices':[{'index':0,'message':{'role':'assistant','content':'One two'},'finish_reason':'stop'}]") into tText
   put TestReplyTo(tText) into tReply
   TestAssert "said again at the end, it is read once", tReply["text"] is "One two" and tReply["stop"] is "stop"
   put TestDelta("'content':null,'refusal':'I can'") & TestDelta("'refusal':'not.'", "'stop'") into tText
   put TestReplyTo(tText) into tReply
   TestAssert "a refusal is what it said", tReply["text"] is "I cannot."
   put TestDelta("'reasoning':'Hm','reasoning_content':'Hm','content':''") & TestDelta("'content':'Yes'", "'stop'") into tText
   put TestReplyTo(tText) into tReply
   TestAssert "the thinking under both names is there once", tReply["text"] is "Yes" and tReply["thinking"] is "Hm"
   put TestDelta("'content':'<think>Let me'") & TestDelta("'content':' see.</think>\n\nYes'") & \
         TestPiece("'choices':[{'index':1,'delta':{'content':'Another answer'}}]") & TestDelta(empty, "'stop'") into tText
   put TestReplyTo(tText) into tReply
   TestAssert "thinking in the text is left out, and so is another answer", tReply["text"] is "Yes"
   -- (the counts so far with every piece; Groq's place for them)
   put TestPiece("'choices':[{'delta':{'content':'Hi'}}],'usage':{'prompt_tokens':5,'completion_tokens':1}") & \
         TestPiece("'choices':[{'delta':{},'finish_reason':'stop'}],'usage':{'prompt_tokens':5,'completion_tokens':2}") into tText
   put TestReplyTo(tText) into tReply
   TestAssert "the last counts", tReply["inputTokens"] is 5 and tReply["outputTokens"] is 2
   put TestDelta("'content':'Hi'") & TestPiece("'choices':[{'index':0,'delta':{},'finish_reason':'stop'}],'x_groq':{'usage':{'prompt_tokens':6,'completion_tokens':3}}") into tText
   put TestReplyTo(tText) into tReply
   TestAssert "counts in a place of its own", tReply["inputTokens"] is 6 and tReply["outputTokens"] is 3
end TestStreamOpenAIAsOthersSendIt

private function TestReplyTo pEvents
   local tAnswer
   put xtaStreamParse("openai", TestStream(pEvents), 11) into tAnswer
   if tAnswer["error"] is not empty then
      TestDiagnostic tAnswer["error"]
   end if
   return xtaParseReply("openai", tAnswer["status"], tAnswer["body"])
end TestReplyTo

private function TestCalls pReply
   local tCall, tOut
   repeat with tCall = 1 to the number of elements of pReply["calls"]
      put pReply["calls"][tCall]["id"] && pReply["calls"][tCall]["name"] && pReply["calls"][tCall]["input"] & "/" after tOut
   end repeat
   return char 1 to -2 of tOut
end TestCalls

private function TestCallsNamed pReply
   local tCall, tOut
   repeat with tCall = 1 to the number of elements of pReply["calls"]
      put pReply["calls"][tCall]["name"] && pReply["calls"][tCall]["input"] & "/" after tOut
   end repeat
   return char 1 to -2 of tOut
end TestCallsNamed

--------------------------------------------------------------------------------
-- Errors, and answers that are not whole

-- A server, or something between, that compresses the answer though it was
-- not asked to: that is said, and not that the connection was lost
on TestStreamCompressed
   local tBytes, tAnswer
   put TestStream(TestClaudeSays("Hi")) into tBytes
   replace "Connection: close" with "Content-Encoding: gzip" in tBytes
   put xtaStreamParse("anthropic", tBytes) into tAnswer
   TestDiagnostic tAnswer["error"]
   TestAssert "it says so", tAnswer["status"] is empty and tAnswer["lost"] is not true and tAnswer["error"] begins with "The server sent its answer compressed (gzip)"
   replace "Content-Encoding: gzip" with "Content-Encoding: identity" in tBytes
   put xtaStreamParse("anthropic", tBytes) into tAnswer
   TestAssert "one that says it did not is read", tAnswer["status"] is 200
end TestStreamCompressed

-- An error in the stream counts as that error would have before it, with
-- the status it would have had; what was written before it is kept
on TestStreamErrorEvents
   local tError, tAnswer, tReply
   put TestEvent("error", "'error':{'type':'overloaded_error','message':'Overloaded'}") into tError
   put xtaStreamParse("anthropic", TestStream(tError)) into tAnswer
   put xtaParseReply("anthropic", tAnswer["status"], tAnswer["body"]) into tReply
   TestDiagnostic tAnswer["status"] && tReply["error"]
   TestAssert "before any text: overloaded", tAnswer["status"] is 529 and tReply["ok"] is false and tReply["error"] contains "overloaded (529)"
   TestAssert "and nothing was written", tAnswer["written"] is empty
   put xtaStreamParse("anthropic", TestStream(TestClaudeBegins("Half an ans") & tError), 5) into tAnswer
   TestAssert "after text: the same error", tAnswer["status"] is 529 and tAnswer["body"] contains "Overloaded"
   TestAssert "and what was written", tAnswer["written"] is "Half an ans"
   -- Its other names for errors
   put xtaStreamParse("anthropic", TestStream(TestEvent("error", "'error':{'type':'api_error','message':'Internal server error'}"))) into tAnswer
   TestAssert "an error of the server's own", tAnswer["status"] is 500
   put xtaStreamParse("anthropic", TestStream(TestEvent("error", "'error':{'type':'not_heard_of','message':'Odd'}"))) into tAnswer
   put xtaParseReply("anthropic", tAnswer["status"], tAnswer["body"]) into tReply
   TestAssert "one that is not known is one to show, not one to try again", tAnswer["status"] is 200 and tReply["ok"] is false and tReply["error"] contains "Odd"
   -- On OpenAI's API
   put xtaStreamParse("openai", TestStream(TestDelta("'content':'Half'") & \
         TestPiece("'error':{'code':'server_error','message':'Provider disconnected'},'choices':[{'index':0,'delta':{'content':''},'finish_reason':'error'}]"))) into tAnswer
   put xtaParseReply("openai", tAnswer["status"], tAnswer["body"]) into tReply
   TestAssert "an error in a piece", tAnswer["status"] is 500 and tReply["error"] contains "Provider disconnected" and tAnswer["written"] is "Half"
   put xtaStreamParse("openai", TestStream(TestJ("error: {'code':503,'message':'Loading model','type':'unavailable_error'}") & lf & lf)) into tAnswer
   put xtaParseReply("openai", tAnswer["status"], tAnswer["body"]) into tReply
   TestAssert "an error in a field of its own", tAnswer["status"] is 503 and tReply["error"] contains "Loading model"
   put xtaStreamParse("openai", TestStream("event: error" & lf & "data: The engine stopped" & lf & lf)) into tAnswer
   put xtaParseReply("openai", tAnswer["status"], tAnswer["body"]) into tReply
   TestAssert "an error in plain words", tReply["ok"] is false and tReply["error"] contains "The engine stopped"
   put xtaStreamParse("openai", TestStream(TestJ("data: {'error':'no memory'}") & lf & lf)) into tAnswer
   put xtaParseReply("openai", tAnswer["status"], tAnswer["body"]) into tReply
   TestAssert "an error that is a text", tReply["error"] contains "no memory"
   put xtaStreamParse("openai", TestStream(TestPiece("'error':null,'choices':[{'delta':{'content':'Fine'},'finish_reason':'stop'}]"))) into tAnswer
   TestAssert "an error that is none", tAnswer["status"] is 200 and tAnswer["body"] contains "Fine"
   -- With an HTTP status of its own, that is what it is
   put xtaStreamParse("openai", TestResponse("400 Bad Request", "text/event-stream", TestJ("data: {'error':{'message':'No such model','type':'server_error'}}") & lf & lf)) into tAnswer
   put xtaParseReply("openai", tAnswer["status"], tAnswer["body"]) into tReply
   TestAssert "an error's answer that is a stream", tAnswer["status"] is 400 and tReply["error"] contains "No such model"
   put xtaStreamParse("anthropic", TestResponse("401 Unauthorized", "application/json", TestJ("{'type':'error','error':{'type':'authentication_error','message':'invalid x-api-key'}}"), "length"), 9) into tAnswer
   put xtaParseReply("anthropic", tAnswer["status"], tAnswer["body"]) into tReply
   TestAssert "an error before the stream", tAnswer["status"] is 401 and tReply["error"] contains "invalid x-api-key" and tAnswer["streamed"] is false
end TestStreamErrorEvents

-- An answer that ends before the model gave its reason to stop broke off,
-- also when the server ended the stream as it should
on TestStreamBrokenOff
   local tAnswer, tFraming
   repeat for each item tFraming in "chunked,length,close"
      put xtaStreamParse("anthropic", TestStream(TestClaudeBegins("Half an ans"), tFraming), 13) into tAnswer
      TestAssert tFraming & ": no answer", tAnswer["status"] is empty and tAnswer["body"] is empty
      TestAssert "it was lost", tAnswer["lost"] is true and tAnswer["error"] is "The connection to the server was lost before the answer was complete."
      TestAssert "what was written", tAnswer["written"] is "Half an ans"
   end repeat
   put xtaStreamParse("openai", TestStream(TestDelta("'content':'<think>Hm'"))) into tAnswer
   TestAssert "thinking alone is nothing written", tAnswer["lost"] is true and tAnswer["written"] is empty
   put xtaStreamParse("openai", TestStream(TestDelta("'reasoning_content':'Hm'"))) into tAnswer
   TestAssert "nor is thinking of its own, which it says", tAnswer["written"] is empty and tAnswer["thinking"] is "Hm"
   put xtaStreamParse("openai", TestStream(TestDelta("'content':'Half'") & "data: {" & quote & "choices" & quote & ":[{" & lf & lf)) into tAnswer
   TestAssert "a piece that cannot be read ends it", tAnswer["status"] is empty and tAnswer["error"] is "The server sent something that could not be read." and tAnswer["written"] is "Half"
   put xtaStreamParse("openai", TestStream("data: hello" & lf & lf & TestGptSays("Hi"))) into tAnswer
   TestAssert "what is no JSON at all is no piece of it", tAnswer["status"] is 200 and tAnswer["body"] contains (quote & "Hi" & quote)
end TestStreamBrokenOff

--------------------------------------------------------------------------------
-- A server of this process

private function TestServe
   local tPort
   put 0 into sCount
   delete variable sHeads
   delete variable sBodies
   put empty into sGone
   delete variable sBroughtBy
   TestSkipIfNot "sockets"
   accept connections on port 0 with message "xtaTestAccept"
   put it into tPort
   put tPort & return after sServers
   return tPort
end TestServe

-- Answer pNumber of the server: pBytes at once, or in pieces of pPiece
-- bytes, pPause milliseconds apart
private command TestAnswer pNumber, pBytes, pPiece, pPause, pEnd, pLate
   local tFrom, tPart
   if pNumber is 1 then
      delete variable sAnswers
   end if
   if pPiece is empty then
      put max(1, the number of bytes of pBytes) into pPiece
   end if
   put 0 into tPart
   repeat with tFrom = 1 to the number of bytes of pBytes step pPiece
      add 1 to tPart
      put byte tFrom to tFrom + pPiece - 1 of pBytes into sAnswers[pNumber]["parts"][tPart]
   end repeat
   put pPause into sAnswers[pNumber]["pause"]
   put pEnd into sAnswers[pNumber]["end"]
   put pLate into sAnswers[pNumber]["late"]
end TestAnswer

-- (Windows gives a connection the name of one that has just ended: what is
-- still to be sent on that one, or its end, is not for the new one)
on xtaTestAccept pSocket
   put empty into sBroughtBy[pSocket]
   read from socket pSocket until crlf & crlf with message "xtaTestHead"
end xtaTestAccept

on xtaTestHead pSocket, pData
   local tLine, tLength
   -- (a connection that ended before its request did asked nothing. Its read is
   -- given what came: in a Windows app always, and everywhere since
   -- 0.2.10-experimental.1)
   if not (pData ends with crlf & crlf) then exit xtaTestHead
   add 1 to sCount
   put pData into sHeads[sCount]
   put 0 into tLength
   repeat for each line tLine in pData
      if tLine begins with "Content-Length:" then
         put word 2 of tLine into tLength
      end if
   end repeat
   if tLength > 0 then
      read from socket pSocket for tLength bytes with message "xtaTestBody"
   else
      xtaTestBody pSocket, empty
   end if
end xtaTestHead

on xtaTestBody pSocket, pData
   local tNumber
   put pData into sBodies[sCount]
   put sCount into sBroughtBy[pSocket]
   put min(sCount, the number of elements of sAnswers) into tNumber
   -- (hears it when the other end goes)
   read from socket pSocket with message "xtaTestMore"
   if sAnswers[tNumber]["late"] is a number then
      send "xtaTestSend pSocket, tNumber, 1, sCount" to me in sAnswers[tNumber]["late"] milliseconds
   else
      xtaTestSend pSocket, tNumber, 1, sCount
   end if
end xtaTestBody

on xtaTestMore pSocket, pData
end xtaTestMore

-- Sends part pPart of answer pNumber to the request pRequest
on xtaTestSend pSocket, pNumber, pPart, pRequest
   if pSocket is not among the lines of the openSockets or sBroughtBy[pSocket] is not pRequest then
      exit xtaTestSend
   end if
   if pPart > the number of elements of sAnswers[pNumber]["parts"] then
      if sAnswers[pNumber]["end"] is not "hold" then
         close socket pSocket
      end if
      if sAnswers[pNumber]["end"] is "stand still" then
         -- (the engine reads what was written, and says so later)
         wait 800 milliseconds
      end if
      exit xtaTestSend
   end if
   write sAnswers[pNumber]["parts"][pPart] to socket pSocket
   if sAnswers[pNumber]["pause"] is a number then
      send "xtaTestSend pSocket, pNumber, pPart + 1, pRequest" to me in sAnswers[pNumber]["pause"] milliseconds
   else
      xtaTestSend pSocket, pNumber, pPart + 1, pRequest
   end if
end xtaTestSend

on socketClosed pSocket
   put pSocket & return after sGone
end socketClosed

on socketError pSocket, pError
   put pSocket && pError & return after sGone
end socketError

-- Waits until the server's end of a connection has seen it go, 5 seconds
-- at most
private command TestAwait
   local tStart
   put the milliseconds into tStart
   repeat until sGone is not empty or the milliseconds - tStart > 5000
      wait 20 milliseconds with messages
   end repeat
end TestAwait

-- What the library tells of the answer so far
on xtaTestTold pSoFar
   local tAgain
   add 1 to sToldCount
   put pSoFar into sTold[sToldCount]
   put the milliseconds into sToldAt[sToldCount]
   switch sOnTold
      case "stop"
         put empty into sOnTold
         put xtaStreamCancel() into sSeen["cancelled"]
         put the milliseconds into sSeen["at"]
         break
      case "again"
         put empty into sOnTold
         put xtaStreamPost("anthropic", sSeen["url"], TestHeaders(), "{}", 5) into sSeen["again"]
         break
      case "leave"
         put empty into sOnTold
         exit to top
   end switch
end xtaTestTold

private function TestTell
   local tTell
   put "xtaTestTold" into tTell["message"]
   put the long id of me into tTell["object"]
   return tTell
end TestTell

private function TestUrl pPort
   return "http://127.0.0.1:" & pPort & "/v1/messages"
end TestUrl

private function TestHeaders
   return xtaRequestHeaders("anthropic", "sk-stream-secret")
end TestHeaders

-- One request over a socket: its answer, and what was told on the way
on TestStreamPost
   local tPort, tAnswer, tReply, tExpected, tBody, tIndex, tFine, tText
   put TestServe() into tPort
   TestAnswer 1, TestStream(TestClaude()), 200, 40
   put "{" & quote & "a" & quote & ":" & quote & numToCodepoint(8364) & quote & "}" into tBody
   put xtaStreamPost("anthropic", TestUrl(tPort), TestHeaders(), tBody, 30, TestTell()) into tAnswer
   TestDiagnostic tAnswer["error"] && tAnswer["unsent"]
   TestAssert "the answer came as a stream", tAnswer["status"] is 200 and tAnswer["streamed"] is true
   put xtaParseReply("anthropic", tAnswer["status"], tAnswer["body"]) into tReply
   put xtaParseReply("anthropic", 200, TestClaudeWhole()) into tExpected
   TestAssert "and is what it would have been in one piece", TestSame(tReply, tExpected)
   TestAssert "one request", sCount is 1
   TestAssert "its body, as UTF-8", sBodies[1] is textEncode(tBody, "UTF-8")
   TestAssert "nothing of the headers is with the engine", the httpHeaders is empty

   put 0 into tIndex
   put true into tFine
   put empty into tText
   repeat with tIndex = 1 to sToldCount
      if not (sTold[tIndex]["text"] begins with tText) or not (tReply["text"] begins with sTold[tIndex]["text"]) then
         put false into tFine
      end if
      put sTold[tIndex]["text"] into tText
      if tIndex > 1 and sToldAt[tIndex] - sToldAt[tIndex - 1] < 140 then
         put false into tFine
         TestDiagnostic "told again after" && sToldAt[tIndex] - sToldAt[tIndex - 1] && "ms"
      end if
   end repeat
   TestDiagnostic "told" && sToldCount && "times"
   TestAssert "told more than once, each time more, and not too often", sToldCount > 1 and tFine
   TestAssert "first that it thinks", sTold[1]["doing"] is "thinking" and sTold[1]["text"] is empty
end TestStreamPost

-- The request is the one libURL would write for it, to the byte
on TestStreamPostIsWhatLibURLWrites
   local tPort, tAnswer, tBody, tProvider
   TestSkipIf "mobile"
   put "{" & quote & "a" & quote & ":" & quote & numToCodepoint(8364) & quote & "}" into tBody
   repeat for each item tProvider in "anthropic,openai"
      put TestServe() into tPort
      TestAnswer 1, TestResponse("200 OK", "application/json", "{}", "length")
      put xtaStreamPost(tProvider, TestUrl(tPort), xtaRequestHeaders(tProvider, "sk-stream-secret"), tBody, 30) into tAnswer
      set the httpHeaders to xtaRequestHeaders(tProvider, "sk-stream-secret")
      post textEncode(tBody, "UTF-8") to url TestUrl(tPort)
      set the httpHeaders to empty
      TestDiagnostic sHeads[1]
      TestAssert tProvider & ": the head", sHeads[1] is sHeads[2] and sHeads[1] contains "sk-stream-secret"
      TestAssert "and the body", sBodies[1] is sBodies[2] and sBodies[1] is textEncode(tBody, "UTF-8")
   end repeat
end TestStreamPostIsWhatLibURLWrites

-- What it says it is doing: thinking, writing, and which tool's call
on TestStreamTellsWhatItDoes
   local tPort, tAnswer, tIndex, tDoing
   put TestServe() into tPort
   TestAnswer 1, TestStream(TestGpt()), 200, 60
   put xtaStreamPost("openai", TestUrl(tPort), TestHeaders(), "{}", 30, TestTell()) into tAnswer
   repeat with tIndex = 1 to sToldCount
      if word -1 of line -1 of tDoing is not word -1 of (sTold[tIndex]["doing"] && sTold[tIndex]["tool"]) then
         put sTold[tIndex]["doing"] && sTold[tIndex]["tool"] & return after tDoing
      end if
   end repeat
   TestDiagnostic tDoing
   TestAssert "thinking, writing, then each call by its name", word 1 to -1 of line 1 of tDoing is "thinking" and \
         word 1 to -1 of line 2 of tDoing is "writing" and tDoing contains "tool edit_script" and tDoing contains "tool list_stacks"
   TestAssert "with the thinking", sTold[1]["thinking"] begins with "A caf"
end TestStreamTellsWhatItDoes

-- A long request is written in parts, and arrives whole
on TestStreamPostLong
   local tPort, tAnswer, tBody
   put TestServe() into tPort
   TestAnswer 1, TestStream(TestClaudeSays("Got it."))
   repeat 12000
      put "0123456789abcdef " & numToCodepoint(8364) after tBody
   end repeat
   put xtaJsonString(tBody) into tBody
   put xtaStreamPost("anthropic", TestUrl(tPort), TestHeaders(), tBody, 30) into tAnswer
   TestDiagnostic the number of bytes of sBodies[1] && "bytes," && tAnswer["error"]
   TestAssert "all of it came", sBodies[1] is textEncode(tBody, "UTF-8") and the number of bytes of sBodies[1] > 200000
   TestAssert "and the answer", tAnswer["status"] is 200 and tAnswer["body"] contains "Got it."
end TestStreamPostLong

-- A server that answers and goes before the request looks for the answer
on TestStreamServerThatGoesAtOnce
   local tPort, tAnswer
   put TestServe() into tPort
   TestAnswer 1, TestResponse("400 Bad Request", "application/json", TestJ("{'error':{'message':'No'}}"), "length")
   put xtaStreamPost("anthropic", TestUrl(tPort), TestHeaders(), "{}", 30) into tAnswer
   TestAssert "its answer", tAnswer["status"] is 400 and tAnswer["body"] contains "No"
end TestStreamServerThatGoesAtOnce

-- An answer that says it is whole ends the wait, though the server leaves
-- the connection open
on TestStreamServerThatDoesNotClose
   local tPort, tAnswer, tStart
   put TestServe() into tPort
   TestAnswer 1, TestStream(TestClaudeSays("Done."), "close"), empty, empty, "hold"
   put the milliseconds into tStart
   put xtaStreamPost("anthropic", TestUrl(tPort), TestHeaders(), "{}", 30) into tAnswer
   TestAssert "the answer", tAnswer["status"] is 200 and tAnswer["body"] contains "Done."
   TestAssert "at once", the milliseconds - tStart < 2500
   TestAwait
   TestAssert "and the connection was closed", sGone is not empty
end TestStreamServerThatDoesNotClose

--------------------------------------------------------------------------------
-- Stop, silence, and a connection that is lost

private command TestStopSoon pMilliseconds
   send "xtaTestStop" to me in pMilliseconds milliseconds
end TestStopSoon

on xtaTestStop
   put xtaStreamCancel() into sSeen["cancelled"]
   put the milliseconds into sSeen["at"]
end xtaTestStop

-- Stop closes the connection at once, whatever has come till then
on TestStreamStop
   local tPort, tAnswer, tWhen
   put TestServe() into tPort
   TestAssert "nothing to stop", xtaStreamCancel() is false
   -- Before the head of the answer
   TestAnswer 1, empty, empty, empty, "hold"
   TestStopSoon 200
   put xtaStreamPost("anthropic", TestUrl(tPort), TestHeaders(), "{}", 30, TestTell()) into tAnswer
   put the milliseconds - sSeen["at"] into tWhen
   TestDiagnostic tWhen && "ms after Stop:" && tAnswer["error"]
   TestAssert "before the head: stopped", sSeen["cancelled"] is true and tAnswer["stopped"] is true and tAnswer["status"] is empty
   TestAssert "in the words of today", tAnswer["error"] is "The request was stopped."
   TestAssert "with nothing written", tAnswer["written"] is empty and tAnswer["unsent"] is not true
   TestAssert "at once", tWhen < 300
   TestAwait
   TestAssert "and its connection is closed", sGone is not empty
   -- Before any text
   TestAnswer 1, TestStream(TestEvent("message_start", "'message':{'content':[]}"), "close"), empty, empty, "hold"
   TestStopSoon 300
   put xtaStreamPost("anthropic", TestUrl(tPort), TestHeaders(), "{}", 30, TestTell()) into tAnswer
   TestAssert "before any text", tAnswer["stopped"] is true and tAnswer["written"] is empty
   -- In the text, from the very message that told it
   TestAnswer 1, TestStream(TestClaudeBegins("Half an answer") & TestEvent("content_block_stop", "'index':0") & \
         TestEvent("content_block_start", "'index':1,'content_block':{'type':'tool_use','id':'t','name':'run_code','input':{}}"), "close"), empty, empty, "hold"
   put empty into sGone
   put "stop" into sOnTold
   put xtaStreamPost("anthropic", TestUrl(tPort), TestHeaders(), "{}", 30, TestTell()) into tAnswer
   TestAssert "in the text", tAnswer["stopped"] is true and tAnswer["written"] is "Half an answer"
   TestAssert "at once", the milliseconds - sSeen["at"] < 300
   TestAwait
   TestAssert "and its connection is closed", sGone is not empty
   -- And the next request works
   TestAnswer 1, TestStream(TestClaudeSays("Again."))
   put xtaStreamPost("anthropic", TestUrl(tPort), TestHeaders(), "{}", 30) into tAnswer
   TestAssert "the next request", tAnswer["status"] is 200 and tAnswer["body"] contains "Again."
end TestStreamStop

-- The keys that stop a script (Control-period, Command-period on a Mac) end
-- the wait for the answer with an error of the engine's, as an error in
-- reading it does: what was written is kept. (Here the library's own
-- script throws them once it has told of the answer.)
on TestStreamInterrupted
   local tPort, tAnswer, tScript, tWas, tError
   put TestServe() into tPort
   put the script of stack kStream into tWas
   repeat for each item tError in "624,77"
      put tWas into tScript
      replace "xtsTell pTell, xState" & return with "xtsTell pTell, xState" & return & "throw " & quote & tError & ",323,1" & quote & return in tScript
      TestAssert "(the script is changed)", tScript is not tWas
      set the script of stack kStream to tScript
      TestAnswer 1, TestStream(TestClaudeBegins("Half an answer"), "close"), empty, empty, "hold"
      put empty into sGone
      put xtaStreamPost("anthropic", TestUrl(tPort), TestHeaders(), "{}", 30, TestTell()) into tAnswer
      TestDiagnostic tError & ":" && tAnswer["error"]
      TestAssert "what was written is kept", tAnswer["written"] is "Half an answer" and tAnswer["status"] is empty and tAnswer["unsent"] is not true
      if tError is 624 then
         TestAssert "the keys are a Stop", tAnswer["stopped"] is true and tAnswer["error"] is "The request was stopped."
      else
         TestAssert "another error is said", tAnswer["stopped"] is not true and tAnswer["error"] is ("The answer could not be read:" && tError & ",323,1")
      end if
      TestAwait
      TestAssert "the connection is closed", sGone is not empty
   end repeat
   -- Before anything was sent, libURL is not to send it instead
   put tWas into tScript
   replace "put xtsUrlParts(pUrl) into tParts" & return with "throw `624,323,1`" & return in tScript
   replace "`" with quote in tScript
   TestAssert "(the script is changed)", tScript is not tWas
   set the script of stack kStream to tScript
   put 0 into sCount
   put xtaStreamPost("anthropic", TestUrl(tPort), TestHeaders(), "{}", 30, TestTell()) into tAnswer
   TestAssert "stopped before it was sent", tAnswer["stopped"] is true and tAnswer["unsent"] is not true and sCount is 0
   set the script of stack kStream to tWas
end TestStreamInterrupted

global gXtaTestHeard

-- The messages about the sockets of other scripts go on to who hears them
on TestStreamLeavesOtherSocketsAlone
   local tPort, tStart
   put TestServe() into tPort
   -- (behind the library, in the order that messages go)
   stop using stack kStream
   create invisible stack "xtaTestHears"
   set the script of stack "xtaTestHears" to "on socketClosed pSocket" & return & "global gXtaTestHeard" & return & "put `closed ` & pSocket & return after gXtaTestHeard" & return & "end socketClosed" & return & \
         "on socketError pSocket" & return & "global gXtaTestHeard" & return & "put `error ` & pSocket & return after gXtaTestHeard" & return & "end socketError" & return & \
         "on socketTimeout pSocket" & return & "global gXtaTestHeard" & return & "put `timeout ` & pSocket & return after gXtaTestHeard" & return & "end socketTimeout"
   get the script of stack "xtaTestHears"
   replace "`" with quote in it
   set the script of stack "xtaTestHears" to it
   start using stack "xtaTestHears"
   start using stack kStream
   create invisible stack "xtaTestOther"
   put empty into gXtaTestHeard
   repeat for each item tStart in "socketClosed,socketError,socketTimeout"
      dispatch tStart to stack "xtaTestOther" with "127.0.0.1:" & tPort & "|other", "reason"
   end repeat
   TestDiagnostic gXtaTestHeard
   TestAssert "each is heard", gXtaTestHeard is ("closed 127.0.0.1:" & tPort & "|other" & return & "error 127.0.0.1:" & tPort & "|other" & return & "timeout 127.0.0.1:" & tPort & "|other" & return)
   stop using stack "xtaTestHears"
   delete stack "xtaTestHears"
   delete stack "xtaTestOther"
end TestStreamLeavesOtherSocketsAlone

-- The time without data is counted from the last byte that came, and the
-- engine's own setting for it is left alone
on TestStreamSilence
   local tPort, tAnswer, tStart, tInterval
   put TestServe() into tPort
   put the socketTimeoutInterval into tInterval
   -- (longer than the limit in all, never as long without a word)
   TestAnswer 1, TestStream(TestClaudeSays("Slow and steady")), 120, 400
   put the milliseconds into tStart
   put xtaStreamPost("anthropic", TestUrl(tPort), TestHeaders(), "{}", 1) into tAnswer
   TestDiagnostic the milliseconds - tStart && "ms:" && tAnswer["error"]
   TestAssert "a slow answer is waited for", tAnswer["status"] is 200 and the milliseconds - tStart > 1500
   TestAnswer 1, TestStream(TestClaudeBegins("And then"), "close"), empty, empty, "hold"
   put the milliseconds into tStart
   put xtaStreamPost("anthropic", TestUrl(tPort), TestHeaders(), "{}", 1) into tAnswer
   put the milliseconds - tStart into tStart
   TestDiagnostic tStart && "ms:" && tAnswer["error"]
   TestAssert "one that falls silent is not", tAnswer["status"] is empty and tAnswer["error"] is "The server did not answer in time."
   TestAssert "after the time that was given", tStart >= 950 and tStart < 3500
   TestAssert "and what was written is there", tAnswer["written"] is "And then"
   TestAnswer 1, empty, empty, empty, "hold"
   put xtaStreamPost("anthropic", TestUrl(tPort), TestHeaders(), "{}", 1) into tAnswer
   TestAssert "nor one that never comes", tAnswer["error"] is "The server did not answer in time." and tAnswer["unsent"] is not true
   TestAssert "the engine's interval is as it was", the socketTimeoutInterval is tInterval
   -- (which it only tells of each time it has gone by: that ends nothing)
   set the socketTimeoutInterval to 300
   TestAnswer 1, TestStream(TestClaudeSays("At last")), empty, empty, empty, 1500
   put xtaStreamPost("anthropic", TestUrl(tPort), TestHeaders(), "{}", 30) into tAnswer
   set the socketTimeoutInterval to tInterval
   TestDiagnostic tAnswer["status"] && tAnswer["error"] && sCount && "requests"
   TestAssert "nor does it end the wait", tAnswer["status"] is 200 and tAnswer["body"] contains "At last"
end TestStreamSilence

-- The server is silent for a while, then gives its answer and closes the
-- connection, and the engine tells of both later than it has read them (the
-- IDE is busy): the socket is not open any more, and the answer is still
-- to come. It was now and then taken for lost.
on TestStreamAnswerAndClosedAtOnce
   local tPort, tAnswer
   put TestServe() into tPort
   TestAnswer 1, TestStream(TestClaudeSays("At last")), empty, empty, "stand still", 1700
   put xtaStreamPost("anthropic", TestUrl(tPort), TestHeaders(), "{}", 30) into tAnswer
   TestDiagnostic tAnswer["status"] && tAnswer["error"] && sCount
   TestAssert "the answer is there", tAnswer["status"] is 200 and tAnswer["body"] contains "At last"
   TestAssert "asked once", sCount is 1
end TestStreamAnswerAndClosedAtOnce

-- Another script closes the connection, and nobody says so (libURL's
-- resetAll does): it is found out, and soon
on TestStreamClosedByAnotherScript
   local tPort, tAnswer, tStart
   put TestServe() into tPort
   TestAnswer 1, TestStream(TestClaudeBegins("Half an answer")), empty, empty, "hold"
   send "xtaTestCloseThemAll" to me in 500 milliseconds
   put the milliseconds into tStart
   put xtaStreamPost("anthropic", TestUrl(tPort), TestHeaders(), "{}", 30) into tAnswer
   TestDiagnostic the milliseconds - tStart && "ms:" && tAnswer["error"]
   TestAssert "it ends", tAnswer["status"] is empty and tAnswer["written"] is "Half an answer"
   TestAssert "long before the limit", the milliseconds - tStart < 10000
end TestStreamClosedByAnotherScript

on xtaTestCloseThemAll
   local tSocket
   repeat for each line tSocket in the openSockets
      if tSocket contains "xtaStream" then
         close socket tSocket
      end if
   end repeat
end xtaTestCloseThemAll

on TestStreamConnectionLost
   local tPort, tAnswer
   put TestServe() into tPort
   TestAnswer 1, TestStream(TestClaudeBegins("Half an answer") & TestEvent("ping") & TestEvent("ping")), 200, 10
   -- (the last piece, with the end of the body, never comes)
   delete variable sAnswers[1]["parts"][the number of elements of sAnswers[1]["parts"]]
   put xtaStreamPost("anthropic", TestUrl(tPort), TestHeaders(), "{}", 30) into tAnswer
   TestAssert "it says so", tAnswer["lost"] is true and tAnswer["status"] is empty and tAnswer["stopped"] is not true
   TestAssert "with what was written", tAnswer["written"] is "Half an answer"
   TestAnswer 1, empty
   put xtaStreamPost("anthropic", TestUrl(tPort), TestHeaders(), "{}", 30) into tAnswer
   TestDiagnostic tAnswer["error"]
   TestAssert "a server that takes the request and goes", tAnswer["status"] is empty and \
         tAnswer["error"] is "The server closed the connection without an answer."
   TestAssert "is not asked again", tAnswer["unsent"] is not true and sCount is 2
end TestStreamConnectionLost

-- A second request while one waits is told so, and the first is not harmed
on TestStreamTwoAtOnce
   local tPort, tAnswer
   put TestServe() into tPort
   put TestUrl(tPort) into sSeen["url"]
   TestAnswer 1, TestStream(TestClaudeSays("The first one")), 100, 50
   put "again" into sOnTold
   put xtaStreamPost("anthropic", TestUrl(tPort), TestHeaders(), "{}", 30, TestTell()) into tAnswer
   TestDiagnostic sSeen["again"]["error"]
   TestAssert "the second is told that another one waits", sSeen["again"]["status"] is empty and sSeen["again"]["error"] contains "still waiting" \
         and sSeen["again"]["unsent"] is not true
   TestAssert "and was not sent", sCount is 1
   TestAssert "the first has its answer", tAnswer["status"] is 200 and tAnswer["body"] contains "The first one"
end TestStreamTwoAtOnce

-- An "exit to top" that ends the handler that waits leaves nothing stuck:
-- its connection is closed, and the next request works
on TestStreamAfterExitToTop
   local tPort, tAnswer
   put TestServe() into tPort
   put TestUrl(tPort) into sSeen["url"]
   TestAnswer 1, TestStream(TestClaudeBegins("Half"), "close"), empty, empty, "hold"
   put "leave" into sOnTold
   send "xtaTestAskAndLeave" to me in 0 milliseconds
   TestAwait
   TestAssert "the request was left", sSeen["asked"] is true and sSeen["left"] is not true
   TestAssert "and its connection was closed", sGone is not empty
   TestAnswer 1, TestStream(TestClaudeSays("After it."))
   put xtaStreamPost("anthropic", TestUrl(tPort), TestHeaders(), "{}", 30) into tAnswer
   TestAssert "the next request works", tAnswer["status"] is 200 and tAnswer["body"] contains "After it."
   -- And one that begins at once, before the connection is looked at
   TestAnswer 1, TestStream(TestClaudeBegins("Half"), "close"), empty, empty, "hold"
   put "leave" into sOnTold
   put empty into sSeen["asked"]
   send "xtaTestAskAndLeave" to me in 0 milliseconds
   wait until sSeen["asked"] is true and sOnTold is empty with messages
   TestAnswer 1, TestStream(TestClaudeSays("Right after it."))
   put xtaStreamPost("anthropic", TestUrl(tPort), TestHeaders(), "{}", 30) into tAnswer
   TestDiagnostic tAnswer["error"]
   TestAssert "at once, too", tAnswer["status"] is 200 and tAnswer["body"] contains "Right after it."
end TestStreamAfterExitToTop

on xtaTestAskAndLeave
   put true into sSeen["asked"]
   get xtaStreamPost("anthropic", sSeen["url"], TestHeaders(), "{}", 30, TestTell())
   put true into sSeen["left"]
end xtaTestAskAndLeave

--------------------------------------------------------------------------------
-- What is libURL's to do

-- A connection that cannot be made, or not be secured, a proxy, and an
-- address that is not a plain one: nothing is sent, and it says so
on TestStreamLeavesToLibURL
   local tPort, tAnswer, tClosed, tUrl
   put TestServe() into tPort
   TestAnswer 1, TestStream(TestClaudeSays("Hi"))
   accept connections on port 0 with message "xtaTestAccept"
   put it into tClosed
   close socket tClosed
   put xtaStreamPost("anthropic", TestUrl(tClosed), TestHeaders(), "{}", 30) into tAnswer
   TestAssert "nobody listens there", tAnswer["unsent"] is true and tAnswer["status"] is empty
   -- A server that does not speak TLS: the key never goes out. (LiveCode's
   -- engine is given all of the request at once, and could still send it.)
   put xtaStreamPost("anthropic", "https://127.0.0.1:" & tPort & "/v1/messages", TestHeaders(), "{}", 2) into tAnswer
   TestDiagnostic "over https:" && tAnswer["unsent"] && tAnswer["error"]
   TestAssert "not a secure one", tAnswer["status"] is empty and (tAnswer["unsent"] is true or \
         (tAnswer["error"] is "The server did not answer in time." and not (the version contains "Beyond")))
   TestAssert "and it was sent nothing it could read", sCount is 0
   set the httpProxy to "127.0.0.1:" & tPort
   put xtaStreamPost("anthropic", TestUrl(tPort), TestHeaders(), "{}", 30) into tAnswer
   TestAssert "a proxy, though the server could be reached", tAnswer["unsent"] is true and sCount is 0
   set the httpProxy to empty
   repeat for each item tUrl in "http://user:pass@127.0.0.1:" & tPort & "/v1/messages,http://[::1]:" & tPort & "/v1,ftp://127.0.0.1/x,file:/tmp/x,"
      put xtaStreamPost("anthropic", tUrl, TestHeaders(), "{}", 30) into tAnswer
      TestAssert "not" && quote & tUrl & quote, tAnswer["unsent"] is true and sCount is 0
   end repeat
   put xtaStreamPost("anthropic", TestUrl(tPort), TestHeaders(), "{}", 30) into tAnswer
   TestAssert "without any of these, it is asked", tAnswer["status"] is 200 and sCount is 1
end TestStreamLeavesToLibURL

-- What the Mac says of its proxies, as libURL reads it
on TestStreamProxySign
   local tNone, tProxy, tFile
   put "<dictionary> {" & return & "  ExceptionsList : <array> {" & return & "    0 : *.local" & return & "    1 : 169.254/16" & return & "  }" & return & \
         "  FTPPassive : 1" & return & "  HTTPEnable : 0" & return & "  HTTPSEnable : 0" & return & "  ProxyAutoConfigEnable : 0" & return & \
         "  ProxyAutoDiscoveryEnable : 0" & return & "}" into tNone
   put tNone into tProxy
   replace "HTTPEnable : 0" with "HTTPEnable : 1" & return & "  HTTPPort : 3128" & return & "  HTTPProxy : proxy.example.com" in tProxy
   put tNone into tFile
   replace "ProxyAutoConfigEnable : 0" with "ProxyAutoConfigEnable : 1" & return & "  ProxyAutoConfigURLString : http://example.com/proxy.pac" in tFile
   TestAssert "none", xtaStreamProxySign(tNone) is false and xtaStreamProxySign(empty) is false
   TestAssert "a proxy", xtaStreamProxySign(tProxy) is true
   TestAssert "a file that says which", xtaStreamProxySign(tFile) is true
end TestStreamProxySign

-- Another address: the key goes to none but the one in the settings
on TestStreamSentOn
   local tPort, tAnswer, tOther
   put TestServe() into tPort
   put "https://example.com/elsewhere" into tOther
   TestAnswer 1, "HTTP/1.1 307 Temporary Redirect" & crlf & "Location:" && tOther & crlf & "Content-Length: 0" & crlf & crlf
   put xtaStreamPost("anthropic", TestUrl(tPort), TestHeaders(), "{}", 30) into tAnswer
   TestDiagnostic tAnswer["error"]
   TestAssert "it says where, and does not go", tAnswer["status"] is empty and tAnswer["error"] contains tOther and \
         tAnswer["error"] contains "The API key is not sent on" and sCount is 1
end TestStreamSentOn

-- Nothing the library keeps has the key in it: not while the request
-- waits, not after an answer, a Stop, or an "exit to top". (Its script is
-- given a handler that says all it keeps.)
on TestStreamKeepsNoKey
   local tPort, tAnswer, tScript, tDump
   put TestServe() into tPort
   put TestUrl(tPort) into sSeen["url"]
   put the script of stack kStream into tScript
   put return & "function xtaTestKept" & return & "local tName, tKeys, tAll" & return & \
         "repeat for each item tName in line 3 of the localNames" & return & \
         "do " & quote & "put xtaTestFlat(" & quote & " & tName & " & quote & ") into tKeys" & quote & return & \
         "put tName & " & quote & ":" & quote & " & tKeys & return after tAll" & return & \
         "end repeat" & return & "return tAll" & return & "end xtaTestKept" & return & \
         "function xtaTestFlat pValue" & return & "local tKey, tAll" & return & "if pValue is not an array then return pValue" & return & \
         "repeat for each key tKey in pValue" & return & "put tKey & " & quote & "=" & quote & " & xtaTestFlat(pValue[tKey]) & return after tAll" & return & \
         "end repeat" & return & "return tAll" & return & "end xtaTestFlat" & return after tScript
   set the script of stack kStream to tScript
   TestAnswer 1, TestStream(TestClaudeSays("Hi")), 100, 50
   send "xtaTestLook" to me in 120 milliseconds
   put xtaStreamPost("anthropic", TestUrl(tPort), TestHeaders(), "{}", 30, TestTell()) into tAnswer
   TestAssert "the server saw the key", sHeads[1] contains "sk-stream-secret" and tAnswer["status"] is 200
   TestDiagnostic sSeen["kept"]
   TestAssert "what it keeps is seen", sSeen["kept"] contains "sSocket:127.0.0.1"
   TestAssert "while it waits, the key is not in it", not (sSeen["kept"] contains "sk-stream-secret")
   put xtaTestKept() into tDump
   TestAssert "nor is it after the answer", not (tDump contains "sk-stream-secret") and not (tDump contains "127.0.0.1")
   TestAnswer 1, TestStream(TestClaudeBegins("Half"), "close"), empty, empty, "hold"
   put "leave" into sOnTold
   send "xtaTestAskAndLeave" to me in 0 milliseconds
   wait 400 milliseconds with messages
   TestAssert "nor when the handler that waited was ended", not (xtaTestKept() contains "sk-stream-secret")
end TestStreamKeepsNoKey

on xtaTestLook
   put xtaTestKept() into sSeen["kept"]
end xtaTestLook

--------------------------------------------------------------------------------
-- What the core asks (xtaAsk)

private function TestSettings pPort, pProvider
   local tSettings
   put pProvider into tSettings["provider"]
   put "http://127.0.0.1:" & pPort into tSettings["baseUrl"]
   if pProvider is "openai" then
      put "/v1" after tSettings["baseUrl"]
   end if
   put "sk-stream-secret" into tSettings["key"]
   put "some-model" into tSettings["model"]
   put 30 into tSettings["timeout"]
   put true into tSettings["stream"]
   put TestTell() into tSettings["tell"]
   return tSettings
end TestSettings

private function TestTurns
   local tTurns
   put "user" into tTurns[1]["role"]
   put TestJ("What does the 'e' in caf" & numToCodepoint(233) & " mean?") into tTurns[1]["text"]
   return tTurns
end TestTurns

private function TestTools
   local tTools
   put "list_stacks" into tTools[1]["name"]
   put "Lists the stacks." into tTools[1]["description"]
   put TestJ("{'type':'object','properties':{}}") into tTools[1]["schema"]
   return tTools
end TestTools

-- With a stream the answer is the one there is without, and what is asked
-- differs only in asking for it. Without, it is what it always was, to the
-- byte.
on TestStreamAsk
   local tPort, tSettings, tStreamed, tPlain, tProvider, tMore, tTokensName, tTurns, tBody
   repeat for each item tProvider in "anthropic,openai"
      put TestServe() into tPort
      if tProvider is "anthropic" then
         TestAnswer 1, TestStream(TestClaude()), 300, 40
         TestAnswer 2, TestResponse("200 OK", "application/json", TestClaudeWhole(), "length")
         put TestJ("'stream':true,") into tMore
         put empty into tTokensName
      else
         TestAnswer 1, TestStream(TestGpt()), 300, 40
         TestAnswer 2, TestResponse("200 OK", "application/json", TestGptWhole(), "length")
         put TestJ("'stream':true,'stream_options':{'include_usage':true},") into tMore
         put "max_tokens" into tTokensName
      end if
      put 0 into sToldCount
      put TestSettings(tPort, tProvider) into tSettings
      put 5000 into tSettings["maxTokens"]
      put xtaAsk(tSettings, "Be brief.", TestTurns(), TestTools()) into tStreamed
      put false into tSettings["stream"]
      put xtaAsk(tSettings, "Be brief.", TestTurns(), TestTools()) into tPlain
      TestDiagnostic tStreamed["error"] && tPlain["error"]
      TestAssert tProvider & ": the same answer", tStreamed["ok"] is true and TestSame(tStreamed, tPlain)
      TestAssert "with its text on the way", sToldCount > 0
      put textEncode(xtaRequestBody(tProvider, "some-model", "Be brief.", TestTurns(), 5000, TestTools(), tTokensName), "UTF-8") into tBody
      TestAssert "without a stream, the request is as it always was", sBodies[2] is tBody and not (tBody contains "stream")
      put textEncode(tMore, "UTF-8") after byte 1 of tBody
      TestAssert "with one, it only asks for that", sBodies[1] is tBody
      TestAssert "one request each", sCount is 2
   end repeat
   -- What came as a stream goes back as it would have
   put TestServe() into tPort
   TestAnswer 1, TestStream(TestClaude())
   put TestSettings(tPort, "anthropic") into tSettings
   put xtaAsk(tSettings, "Be brief.", TestTurns(), TestTools()) into tStreamed
   put TestTurns() into tTurns
   put "assistant" into tTurns[2]["role"]
   put tStreamed["text"] into tTurns[2]["text"]
   put tStreamed["calls"] into tTurns[2]["calls"]
   put tStreamed["blocks"] into tTurns[2]["blocks"]
   put xtaLastPrefixKey() into tTurns[2]["blocksKey"]
   put xtaRequestBody("anthropic", "some-model", "Be brief.", tTurns, 5000, TestTools()) into tBody
   put xtaJsonParse(TestClaudeWhole()) into tPlain
   TestAssert "its thinking and its calls go back to the letter", tBody contains xtaJsonRaw(TestClaudeWhole(), xtaJsonMember(tPlain, "content"))
end TestStreamAsk

-- A server that will not count the tokens of a stream, or not stream, is
-- asked again without, and only once
on TestStreamAskOfAServerThatRefuses
   local tPort, tSettings, tReply
   put TestServe() into tPort
   put TestSettings(tPort, "openai") into tSettings
   TestAnswer 1, TestResponse("422 Unprocessable Entity", "application/json", TestJ("{'detail':[{'type':'extra_forbidden','loc':['body','stream_options'],'msg':'Extra inputs are not permitted'}]}"), "length")
   TestAnswer 2, TestStream(TestGptSays("Fine"))
   put xtaAsk(tSettings, empty, TestTurns()) into tReply
   TestDiagnostic tReply["error"]
   TestAssert "no count: asked again", tReply["ok"] is true and tReply["text"] is "Fine" and sCount is 2
   TestAssert "first with it, then without", sBodies[1] contains "stream_options" and not (sBodies[2] contains "stream_options") and sBodies[2] contains TestJ("'stream':true")
   put xtaAsk(tSettings, empty, TestTurns()) into tReply
   TestAssert "the next time it is not asked for", tReply["ok"] is true and sCount is 3 and not (sBodies[3] contains "stream_options") and sBodies[3] contains TestJ("'stream':true")
   put "other-model" into tSettings["model"]
   put xtaAsk(tSettings, empty, TestTurns()) into tReply
   TestAssert "of another model it is", sCount is 4 and sBodies[4] contains "stream_options"

   -- (OpenAI's own words for it)
   put TestServe() into tPort
   put TestSettings(tPort, "openai") into tSettings
   TestAnswer 1, TestResponse("400 Bad Request", "application/json", TestJ("{'error':{'message':'Your organization must be verified to stream this model.','type':'invalid_request_error','param':'stream','code':'unsupported_value'}}"), "length")
   TestAnswer 2, TestResponse("200 OK", "application/json", TestGptWhole(), "length")
   put xtaAsk(tSettings, empty, TestTurns()) into tReply
   TestAssert "no stream: asked as always", tReply["ok"] is true and tReply["text"] is not empty and sCount is 2 and not (sBodies[2] contains "stream")
   put xtaAsk(tSettings, empty, TestTurns()) into tReply
   TestAssert "and from then on at once", tReply["ok"] is true and sCount is 3 and not (sBodies[3] contains "stream")
   xtaStreamForget
   put xtaAsk(tSettings, empty, TestTurns()) into tReply
   TestAssert "until it is forgotten", sCount is 4 and sBodies[4] contains TestJ("'stream':true")

   -- (a server that says tools and a stream do not go together)
   put TestServe() into tPort
   put TestSettings(tPort, "openai") into tSettings
   TestAnswer 1, TestResponse("500 Internal Server Error", "application/json", TestJ("{'error':{'code':500,'message':'Cannot use tools with stream','type':'server_error'}}"), "length")
   TestAnswer 2, TestResponse("200 OK", "application/json", TestGptWhole(), "length")
   put xtaAsk(tSettings, empty, TestTurns()) into tReply
   TestAssert "not with tools: asked as always", tReply["ok"] is true and sCount is 2 and not (sBodies[2] contains "stream")
end TestStreamAskOfAServerThatRefuses

-- An error that is not about the stream is that error, though it says the
-- request over again
on TestStreamAskGetsAnotherError
   local tPort, tSettings, tReply, tSaid
   put TestServe() into tPort
   put TestSettings(tPort, "openai") into tSettings
   put TestJ("{'error':'Field required: messages','input':{'model':'some-model','stream':true,'stream_options':{'include_usage':true}}}") into tSaid
   TestAnswer 1, TestResponse("400 Bad Request", "application/json", tSaid, "length")
   TestAnswer 2, TestResponse("500 Internal Server Error", "text/plain", "The stream ended early", "length")
   TestAnswer 3, TestResponse("503 Service Unavailable", "text/plain", "upstream connect error", "length")
   put xtaAsk(tSettings, empty, TestTurns()) into tReply
   TestDiagnostic tReply["error"]
   TestAssert "an error that repeats the request", tReply["ok"] is false and tReply["error"] contains "Field required" and sCount is 1
   put xtaAsk(tSettings, empty, TestTurns()) into tReply
   TestAssert "an error of the server's own is one to try again", tReply["ok"] is false and tReply["retry"] is true and sCount is 2
   put xtaAsk(tSettings, empty, TestTurns()) into tReply
   TestAssert "so is one that is not ready", tReply["status"] is 503 and tReply["retry"] is true and sCount is 3
   TestAssert "a stream is still asked for", xtaStreamRefused(tSettings["baseUrl"] & "/chat/completions", "some-model") is empty
end TestStreamAskGetsAnotherError

-- A server that does not know "stream" sends its answer in one piece
on TestStreamAskOfAServerThatDoesNotStream
   local tPort, tSettings, tReply
   put TestServe() into tPort
   put TestSettings(tPort, "openai") into tSettings
   TestAnswer 1, TestResponse("200 OK", "application/json", TestGptWhole(), "length"), 200, 10
   put xtaAsk(tSettings, empty, TestTurns(), TestTools()) into tReply
   TestAssert "the answer", tReply["ok"] is true and TestSame(tReply, xtaParseReply("openai", 200, TestGptWhole()))
   TestAssert "nothing was told", sToldCount is 0
end TestStreamAskOfAServerThatDoesNotStream

-- What was written of an answer that did not get to its end comes with
-- why, and its request is not asked again by itself. With nothing written
-- it is all as without a stream.
on TestStreamAskEndsTooSoon
   local tPort, tSettings, tReply, tError
   put TestServe() into tPort
   put TestSettings(tPort, "anthropic") into tSettings
   put TestEvent("error", "'error':{'type':'overloaded_error','message':'Overloaded'}") into tError
   TestAnswer 1, TestStream(tError)
   put xtaAsk(tSettings, empty, TestTurns()) into tReply
   TestAssert "an error first: as it is without a stream", tReply["ok"] is false and tReply["status"] is 529 and \
         tReply["written"] is empty and xtaRetryWait(tReply, 0) is 2
   TestAnswer 1, TestStream(TestClaudeBegins("Half an answer") & tError)
   put xtaAsk(tSettings, empty, TestTurns()) into tReply
   TestDiagnostic tReply["error"]
   TestAssert "an error after text: the text and the error", tReply["ok"] is false and tReply["written"] is "Half an answer" and \
         tReply["error"] contains "overloaded" and tReply["lost"] is false
   TestAssert "and it is not asked again", xtaRetryWait(tReply, 0) is empty
   TestAnswer 1, TestStream(TestClaudeBegins("Half an answer"))
   put xtaAsk(tSettings, empty, TestTurns()) into tReply
   TestAssert "a connection that is lost", tReply["ok"] is false and tReply["written"] is "Half an answer" and tReply["lost"] is true and tReply["error"] contains "lost"
   put "stop" into sOnTold
   TestAnswer 1, TestStream(TestClaudeBegins("Half an answer"), "close"), empty, empty, "hold"
   put xtaAsk(tSettings, empty, TestTurns()) into tReply
   TestAssert "Stop", tReply["ok"] is false and tReply["stopped"] is true and tReply["written"] is "Half an answer" and tReply["error"] is "The request was stopped."
   -- Before anything was written (and by the core's own handler)
   TestAnswer 1, TestStream(TestEvent("message_start", "'message':{'content':[]}"), "close"), empty, empty, "hold"
   send "xtaTestCoreStop" to me in 200 milliseconds
   put xtaAsk(tSettings, empty, TestTurns()) into tReply
   TestAssert "Stop before that", sSeen["ended"] is true and tReply["stopped"] is true and "written" is not among the keys of tReply
   TestAssert "nothing is left to stop", xtaHttpCancel() is false
end TestStreamAskEndsTooSoon

on xtaTestCoreStop
   put xtaHttpCancel() into sSeen["ended"]
end xtaTestCoreStop

-- An answer with something in it that is not known here does not go back
-- as Anthropic's own words, which it would refuse changed
on TestStreamAskLeavesOutBlocksItCouldNotRead
   local tPort, tReply
   put TestServe() into tPort
   TestAnswer 1, TestStream(TestClaudeBegins("Hi") & TestEvent("content_block_delta", "'index':0,'delta':{'type':'new_delta','more':1}") & \
         TestEvent("message_delta", "'delta':{'stop_reason':'end_turn'}") & TestEvent("message_stop"))
   put xtaAsk(TestSettings(tPort, "anthropic"), empty, TestTurns()) into tReply
   TestAssert "the text without the blocks", tReply["ok"] is true and tReply["text"] is "Hi" and tReply["blocks"] is empty
end TestStreamAskLeavesOutBlocksItCouldNotRead

-- What the library leaves to libURL is asked for as always: with nobody
-- there, in the words there were for it, and through a proxy
on TestStreamAskThroughLibURL
   local tPort, tClosed, tSettings, tReply, tPlain
   TestSkipIf "mobile"
   put TestServe() into tPort
   accept connections on port 0 with message "xtaTestAccept"
   put it into tClosed
   close socket tClosed
   put TestSettings(tClosed, "openai") into tSettings
   put xtaAsk(tSettings, empty, TestTurns()) into tReply
   put false into tSettings["stream"]
   put xtaAsk(tSettings, empty, TestTurns()) into tPlain
   TestDiagnostic tReply["error"]
   TestAssert "nobody there: the same words", tReply["ok"] is false and word 1 to 7 of tReply["error"] is word 1 to 7 of tPlain["error"] and \
         tReply["error"] contains "could not be reached" and tReply["error"] contains "Is the server running?"
   put true into tSettings["stream"]
   TestAnswer 1, TestResponse("200 OK", "application/json", TestGptWhole(), "length")
   set the httpProxy to "127.0.0.1:" & tPort
   put xtaAsk(tSettings, empty, TestTurns()) into tReply
   set the httpProxy to empty
   TestDiagnostic line 1 of sHeads[1]
   TestAssert "a proxy: asked through it, with no stream", tReply["ok"] is true and sHeads[1] contains ("POST http://127.0.0.1:" & tClosed) and not (sBodies[1] contains "stream")
end TestStreamAskThroughLibURL

-- The xTalk MCP Bridge has the core without this library: it asks as
-- always, whatever the settings say, and Stop is as it was
on TestStreamAskWithoutTheLibrary
   local tPort, tReply
   put TestServe() into tPort
   TestAnswer 1, TestResponse("200 OK", "application/json", TestClaudeWhole(), "length")
   stop using stack kStream
   put xtaAsk(TestSettings(tPort, "anthropic"), empty, TestTurns(), TestTools()) into tReply
   TestAssert "nothing to stop", xtaHttpCancel() is false
   start using stack kStream
   TestDiagnostic tReply["error"]
   TestAssert "the answer, with no stream", tReply["ok"] is true and tReply["text"] is not empty and not (sBodies[1] contains "stream")
end TestStreamAskWithoutTheLibrary
