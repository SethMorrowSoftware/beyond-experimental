script "org.openxtalk.plugin.xtalkassistant-core"
-- OXT-Beyond: the core of the xTalk Assistant plugin.
--
-- Everything here works without the IDE: JSON in and out, the requests and
-- answers of the two kinds of provider, the one HTTP call, and the text the
-- assistant shows. The plugin's main stack (xtalkassistant.livecodescript)
-- holds the window, the settings and the IDE glue, and loads this stack with
-- "start using". The engine tests in tests/lcs/xtalkassistant load it the
-- same way and talk to a server of their own, so nothing here needs a key or
-- the internet to be tested.
--
-- Providers:
--    "anthropic"  the Anthropic Messages API (POST <base>/v1/messages, the
--                 key in an x-api-key header). Base: https://api.anthropic.com
--    "openai"     the OpenAI Chat Completions API (POST <base>/chat/completions,
--                 the key as a Bearer token). Base: https://api.openai.com/v1.
--                 Other services and local servers that speak the same API
--                 work with their own base URL; they may need no key. On
--                 this computer, LM Studio's server is at
--                 http://localhost:1234/v1 and Ollama's at
--                 http://localhost:11434/v1 (xtaLocalServers, with
--                 llama.cpp, Jan, vLLM and KoboldCpp); online services
--                 that speak it are in xtaOnlineServices.
--
-- Model names change faster than this IDE does, so the window asks the
-- provider for its list (xtaModelsUrl, xtaParseModels), which also names
-- the model to use when the user has chosen none (xtaDefaultModel). The
-- few names built in (xtaSuggestedModels) are the providers' current
-- recommendations, offered in the model menu before the list has come and
-- put first in it after; a name the user types is used as typed.
--
-- A conversation is an array of turns, keys 1 to N, each with "role"
-- ("user" or "assistant") and "text". An answer may ask for tools: its
-- turn then has "calls" (keys 1 to N, each with "id", "name" and "input",
-- the JSON object of the call's arguments), and the turn after it has
-- "kind" "tools" and "results" (keys 1 to N, one for each call in their
-- order, with "text", and "error" true when the tool could not do it).
--
-- Public handlers:
--    xtaJsonString(pText)                  pText as a JSON string
--    xtaJsonParse(pJSON)                   a parsed value (see "JSON in")
--    xtaJsonType, xtaJsonCount, xtaJsonItem, xtaJsonMember, xtaJsonText,
--    xtaJsonGet, xtaJsonRaw                read a parsed value
--    xtaProviders()                        "anthropic,openai"
--    xtaDefaultBaseUrl(pProvider)
--    xtaRequestUrl(pProvider, pBaseUrl), xtaModelsUrl(pProvider, pBaseUrl)
--    xtaRequestHeaders(pProvider, pKey)    header lines for the httpHeaders
--    xtaRequestBody(pProvider, pModel, pSystem, pTurns, pMaxTokens, pTools,
--                   pTokensName)
--    xtaMaxTokens(pProvider, pMaxTokens)   the longest answer a request
--                                          asks for (empty: none)
--    xtaParseReply(pProvider, pStatus, pBody)
--    xtaWithoutThinking(pText)             an answer without the thinking a
--                                          local model put before it
--    xtaLocalServers()                     the local servers the Settings
--                                          offer, and their base URLs
--    xtaOnlineServices()                   the online services they offer,
--                                          their base URLs and key pages
--    xtaLocalServerHint(pBaseUrl, pStatus, pError)
--                                          what to try when a server of the
--                                          user's own did not answer
--    xtaLocalServerRoot(pBaseUrl), xtaContextPlan(pBody, pModel, pWanted),
--    xtaEnsureContext(pSettings)           a local model loaded with the
--                                          context the user set (see "The
--                                          context a local model is loaded
--                                          with")
--    xtaParseModels(pProvider, pStatus, pBody)
--    xtaDefaultModel(pProvider, pIds, pCreated)  the model to begin with
--    xtaSuggestedModels(pProvider), xtaModelMenu(pProvider, pIds)
--                                          the model menu
--    xtaHttpPost(pUrl, pHeaders, pBody, pTimeout),
--    xtaHttpGet(pUrl, pHeaders, pTimeout)
--    xtaHttpRestore                        a request's message to itself
--                                          (see "HTTP")
--    xtaHttpCancel()                       ends the request that waits for
--                                          its answer, for Stop
--    xtaRetryWait(pReply, pTries)          how long to wait before a failed
--                                          request is tried again, if at all
--    xtaRequestWait(pTimeout, pMaxTokens)  how long a request may go
--                                          without data, in seconds
--    xtaAsk(pSettings, pSystem, pTurns, pTools)  one round trip, as
--                                          xtaParseReply; as a stream when
--                                          the settings ask for one
--    xtaDictionaryText(pTerm, pEntries)    a Dictionary entry, for the model
--    xtaDictionaryLookup(pTerm, pSearch, pType, pLibrary, pNewOnly)
--                                          the Dictionary tool: an entry of
--                                          any library, or a search
--    xtaDictionaryIndex(), xtaDictionaryForget, xtaDictionaryIndexLine,
--    xtaDictionaryRank, xtaDictionaryListLine, xtaDictionaryIsNew
--                                          its index and ranking (see "The
--                                          Dictionary, every library of it")
--    xtaErrorText(pTrace), xtaScriptExcerpt(pScript, pLine),
--    xtaErrorScriptText(pName, pThen, pNow, pLine)
--                                          an error the user hit, for the model
--    xtaStackOutline(pStack), xtaObjectText(pObject, pLean)
--                                          the user's stack, for the model
--    xtaIsPlainId(pId), xtaSubstacks(pStack), xtaSubstacksLeftOut(pStack),
--    xtaLeftOutText(pStack), xtaReadableStack(pName), xtaBehaviorOf(pObject),
--    xtaShownText(pText), xtaShownPath(pPath)
--                                          the stacks and behaviors that a
--                                          tool can name (see "Names that do
--                                          not read back")
--    xtaScriptShown(pObject), xtaCutAtLine(pText, pMax)
--                                          how much of a long script it is given
--    xtaNearest(pWord, pNames, pMax)       the names nearest a misspelt one
--    xtaCodeBlocks(pText)                  the fenced code blocks of a reply
--    xtaIsXTalkLang(pLang), xtaXTalkBlocks(pBlocks)   which blocks are xTalk
--    xtaSystemPrompt()                     the short guide, built in
--    xtaReadGuide(pPath)                   the guide (xtalk-guide.md)
--    xtaGuideForHost(pText), xtaHostLine(), xtaPlatformName(pPlatform)
--                                          the guide as this IDE's model reads it
--    xtaDeclaredNames(pScript)             what a script declares at its top
--    xtaWithoutTexts(pCode)                a script without its multi-line texts
--    xtaScriptCounts(pCode)                its handlers and its statements
--    xtaCheckScript(pCode, pDeclared), xtaCheckBlocks(pBlocks, pDeclared),
--    xtaCheckCleanup                       compile checks (see "Checking code")
--    xtaCompileProblem(pScript)            why a whole script does not compile
--                                          as the engine compiles it, or empty
--    xtaMemoryParse, xtaMemoryFormat, xtaMemoryLoad, xtaMemorySave,
--    xtaMemoryAdd, xtaMemoryNotes, xtaMemorySetNotes, xtaMemoryNoteProblem,
--    xtaMemoryPrompt, xtaMemoryProposals, xtaWithoutMemoryBlocks
--                                          the notes it keeps (see "Memory")

-- Anthropic's API version header; the Messages API has used this one since
-- it was introduced.
constant kAnthropicVersion = "2023-06-01"
constant kAnthropicBaseUrl = "https://api.anthropic.com"
constant kOpenAIBaseUrl = "https://api.openai.com/v1"
-- The servers on the user's own computer that speak OpenAI's API, at the
-- addresses they listen on unless told otherwise
constant kLMStudioBaseUrl = "http://localhost:1234/v1"
constant kOllamaBaseUrl = "http://localhost:11434/v1"
constant kLlamaCppBaseUrl = "http://localhost:8080/v1"
constant kJanBaseUrl = "http://localhost:1337/v1"
constant kVllmBaseUrl = "http://localhost:8000/v1"
constant kKoboldCppBaseUrl = "http://localhost:5001/v1"
-- Anthropic requires max_tokens; this is used when the settings give none.
-- Its models think before they answer (Claude Opus 5.5 always does), and
-- the thinking counts toward max_tokens: with the 4096 of 0.2.5-rc.4 a
-- question that builds a stack could use them all up thinking, and the
-- answer came back empty. 16000 is what Anthropic advises for a request
-- that is not streamed.
constant kDefaultMaxTokens = 16000
-- How hard a model of Claude's works at an answer, from least to most
-- (Anthropic's "effort"), as the Settings offer it
constant kEffortLevels = "low,medium,high,xhigh,max"
-- How long a request may go without data. A (non-streamed) answer arrives
-- whole when the model is done, which for kDefaultMaxTokens can take three
-- minutes or more, and libURL gives up after the engine's
-- socketTimeoutInterval (10 seconds by default). Ten minutes, as
-- Anthropic's own libraries wait; longer for an answer given more room
-- (xtaRequestWait).
constant kRequestTimeoutMilliseconds = 600000
-- How long the longest answer may take, as Anthropic's libraries reckon
-- it: an hour for 128000 tokens
constant kTokensAnHour = 128000
-- Asking for the models takes a moment, so it is not given as long
constant kListTimeoutSeconds = 180
-- A request the provider could not take just then (xtaRetryWait) is tried
-- again this many times, after 2, 4 and 8 seconds or as long as the
-- provider says to wait; when it says more than kRetryLongestSeconds, the
-- user is told instead
constant kRetryTimes = 3
constant kRetryLongestSeconds = 60
-- How long LM Studio's list of the loaded models may take to come, and a
-- model to load (a big one takes a minute or more from a slow disk), when
-- the user set a context length (xtaEnsureContext)
constant kContextAskSeconds = 30
constant kContextLoadSeconds = 600
-- How deeply JSON may nest before the reader refuses it.
constant kJsonMaxDepth = 64
-- The hidden stack whose button the compile checks set the script of. Its
-- name begins with "rev", so the IDE treats it as one of its own.
constant kCheckStack = "revXTalkAssistantCheck"
-- The handler that statements are put in to be compiled
constant kCheckHandler = "xtaCheckStatements"
-- The languages of a fenced block that are xTalk; a block with none is
-- taken for xTalk too
constant kXTalkLangs = "livecodescript,livecode,lcs,xtalk"
-- The longest note the memory keeps, and the most text of notes about the
-- user, or about one stack: all of it goes with every question
constant kMemoryMaxNote = 300
constant kMemoryMaxScope = 3000
-- The most text one tool gives the model (a Dictionary lookup, an outline
-- of a stack, an object), what of a Dictionary entry it gives, and how many
-- lines of a script it shows on each side of an error's line
constant kReadMaxChars = 24000
constant kDictionaryMaxEntries = 4
constant kDictionaryMaxDescription = 6000
constant kDictionaryMaxExamples = 5
constant kExcerptLines = 5
-- The property values shown of an object are those this long at most
constant kMaxPropertyChars = 200
-- The execution error whose hint is the object the error was in
constant kObjectNameError = 353

-- The JSON reader's state while it reads one text: the text, where it is,
-- the length in code units, the nesting depth, and the position of the next
-- backslash at or after sJPos (0 when there is none left, -1 when it has not
-- been looked for yet).
local sJText, sJPos, sJLen, sJDepth, sJNextBackslash

--------------------------------------------------------------------------------
-- JSON out

-- pText as a JSON string, with its quotes. Backslash, quote and the control
-- characters are escaped; everything else goes as it is, and the caller
-- encodes the whole request as UTF-8. The engine's "replace" works on code
-- units, so a quote followed by a combining mark is still found and escaped.
function xtaJsonString pText
   local tOut, tCode
   put pText into tOut
   replace numToChar(92) with numToChar(92) & numToChar(92) in tOut
   replace quote with numToChar(92) & quote in tOut
   replace numToChar(10) with numToChar(92) & "n" in tOut
   replace numToChar(13) with numToChar(92) & "r" in tOut
   replace numToChar(9) with numToChar(92) & "t" in tOut
   repeat with tCode = 0 to 31
      if tCode is 9 or tCode is 10 or tCode is 13 then
         next repeat
      end if
      if numToChar(tCode) is in tOut then
         replace numToChar(tCode) with numToChar(92) & "u00" & xtaHexByte(tCode) in tOut
      end if
   end repeat
   return quote & tOut & quote
end xtaJsonString

private function xtaHexByte pCode
   local tHex
   put toLower(baseConvert(pCode, 10, 16)) into tHex
   if the number of chars of tHex < 2 then
      put "0" before tHex
   end if
   return tHex
end xtaHexByte

private function xtaJsonPair pName, pJson
   return xtaJsonString(pName) & ":" & pJson
end xtaJsonPair

--------------------------------------------------------------------------------
-- JSON in
--
-- A parsed value is an array with "type" ("object", "array", "string",
-- "number", "boolean" or "null"), "from" and "to" (where it is in the text,
-- in code units, so xtaJsonRaw can give it back exactly as it was sent), and
-- by type:
--    object   "count", "names" (1 to count, in the order they came) and
--             "members" (the values, by name)
--    array    "count" and "items" (1 to count)
--    other    "value" ("true" or "false" for a boolean, empty for null, the
--             number as written)
-- The engine's array keys ignore case, so two member names that differ only
-- in case are one member here (the later one wins). The APIs read here use
-- lower-case names.

function xtaJsonParse pJSON
   local tNode
   put pJSON into sJText
   put 1 into sJPos
   put the number of codeunits of pJSON into sJLen
   put 0 into sJDepth
   put -1 into sJNextBackslash
   put xtaJValue() into tNode
   xtaJSkip
   if sJPos <= sJLen then
      xtaJFail "there is more text after the value"
   end if
   put empty into sJText
   return tNode
end xtaJsonParse

private command xtaJFail pWhat
   put empty into sJText
   throw "xTalk Assistant: the JSON is not valid:" && pWhat && "(at character" && sJPos & ")"
end xtaJFail

private command xtaJSkip
   local tC
   repeat while sJPos <= sJLen
      put codeunit sJPos of sJText into tC
      if tC is space or tC is tab or tC is numToChar(10) or tC is numToChar(13) then
         add 1 to sJPos
      else
         exit repeat
      end if
   end repeat
end xtaJSkip

private function xtaJValue
   local tC, tNode
   xtaJSkip
   if sJPos > sJLen then
      xtaJFail "a value is missing"
   end if
   put codeunit sJPos of sJText into tC
   if tC is "{" then
      return xtaJObject()
   end if
   if tC is "[" then
      return xtaJArray()
   end if
   put sJPos into tNode["from"]
   if tC is quote then
      put "string" into tNode["type"]
      put xtaJStringBody() into tNode["value"]
   else if codeunit sJPos to sJPos + 3 of sJText is "true" then
      put "boolean" into tNode["type"]
      put "true" into tNode["value"]
      add 4 to sJPos
   else if codeunit sJPos to sJPos + 4 of sJText is "false" then
      put "boolean" into tNode["type"]
      put "false" into tNode["value"]
      add 5 to sJPos
   else if codeunit sJPos to sJPos + 3 of sJText is "null" then
      put "null" into tNode["type"]
      put empty into tNode["value"]
      add 4 to sJPos
   else
      put "number" into tNode["type"]
      put xtaJNumber() into tNode["value"]
   end if
   put sJPos - 1 into tNode["to"]
   return tNode
end xtaJValue

private function xtaJObject
   local tNode, tName, tCount, tC, tChild
   put "object" into tNode["type"]
   put sJPos into tNode["from"]
   add 1 to sJDepth
   if sJDepth > kJsonMaxDepth then
      xtaJFail "it nests too deeply"
   end if
   add 1 to sJPos
   put 0 into tCount
   xtaJSkip
   if codeunit sJPos of sJText is "}" then
      add 1 to sJPos
   else
      repeat forever
         xtaJSkip
         if sJPos > sJLen or codeunit sJPos of sJText is not quote then
            xtaJFail "a member name must be a string"
         end if
         put xtaJStringBody() into tName
         xtaJSkip
         if sJPos > sJLen or codeunit sJPos of sJText is not ":" then
            xtaJFail "a colon is missing after a member name"
         end if
         add 1 to sJPos
         put xtaJValue() into tChild
         add 1 to tCount
         put tName into tNode["names"][tCount]
         put tChild into tNode["members"][tName]
         xtaJSkip
         if sJPos > sJLen then
            xtaJFail "an object is not closed"
         end if
         put codeunit sJPos of sJText into tC
         add 1 to sJPos
         if tC is "}" then
            exit repeat
         end if
         if tC is not comma then
            xtaJFail "a comma or a closing brace is missing"
         end if
      end repeat
   end if
   put tCount into tNode["count"]
   put sJPos - 1 into tNode["to"]
   subtract 1 from sJDepth
   return tNode
end xtaJObject

private function xtaJArray
   local tNode, tCount, tC, tChild
   put "array" into tNode["type"]
   put sJPos into tNode["from"]
   add 1 to sJDepth
   if sJDepth > kJsonMaxDepth then
      xtaJFail "it nests too deeply"
   end if
   add 1 to sJPos
   put 0 into tCount
   xtaJSkip
   if codeunit sJPos of sJText is "]" then
      add 1 to sJPos
   else
      repeat forever
         put xtaJValue() into tChild
         add 1 to tCount
         put tChild into tNode["items"][tCount]
         xtaJSkip
         if sJPos > sJLen then
            xtaJFail "an array is not closed"
         end if
         put codeunit sJPos of sJText into tC
         add 1 to sJPos
         if tC is "]" then
            exit repeat
         end if
         if tC is not comma then
            xtaJFail "a comma or a closing bracket is missing"
         end if
      end repeat
   end if
   put tCount into tNode["count"]
   put sJPos - 1 into tNode["to"]
   subtract 1 from sJDepth
   return tNode
end xtaJArray

-- The text of the string that starts at sJPos (its opening quote), with its
-- escapes undone; sJPos ends after the closing quote.
private function xtaJStringBody
   local tOut, tQuote, tC, tCode, tLow
   add 1 to sJPos
   put empty into tOut
   repeat forever
      put xtaFindFrom(quote, sJText, sJPos) into tQuote
      if tQuote is 0 then
         xtaJFail "a string is not closed"
      end if
      if sJNextBackslash is not 0 and sJNextBackslash < sJPos then
         put xtaFindFrom(numToChar(92), sJText, sJPos) into sJNextBackslash
      end if
      if sJNextBackslash is 0 or sJNextBackslash > tQuote then
         if tQuote > sJPos then
            put codeunit sJPos to tQuote - 1 of sJText after tOut
         end if
         put tQuote + 1 into sJPos
         return tOut
      end if
      if sJNextBackslash > sJPos then
         put codeunit sJPos to sJNextBackslash - 1 of sJText after tOut
      end if
      put codeunit sJNextBackslash + 1 of sJText into tC
      put sJNextBackslash + 2 into sJPos
      switch tC
         case quote
         case "/"
            put tC after tOut
            break
         case numToChar(92)
            put numToChar(92) after tOut
            break
         case "n"
            put numToChar(10) after tOut
            break
         case "r"
            put numToChar(13) after tOut
            break
         case "t"
            put numToChar(9) after tOut
            break
         case "b"
            put numToChar(8) after tOut
            break
         case "f"
            put numToChar(12) after tOut
            break
         case "u"
            put xtaJHex4(sJPos) into tCode
            add 4 to sJPos
            if tCode >= 55296 and tCode <= 56319 then
               -- A high surrogate: with the low one after it, the two make
               -- one code point; alone, it stands for nothing printable.
               put empty into tLow
               if codeunit sJPos to sJPos + 1 of sJText is (numToChar(92) & "u") then
                  put xtaJHex4(sJPos + 2) into tLow
               end if
               if tLow is an integer and tLow >= 56320 and tLow <= 57343 then
                  put 65536 + (tCode - 55296) * 1024 + (tLow - 56320) into tCode
                  add 6 to sJPos
               else
                  put 65533 into tCode
               end if
            else if tCode >= 56320 and tCode <= 57343 then
               put 65533 into tCode
            end if
            put numToCodepoint(tCode) after tOut
            break
         default
            xtaJFail "a string has an unknown escape"
            break
      end switch
   end repeat
end xtaJStringBody

private function xtaJHex4 pAt
   local tHex
   put codeunit pAt to pAt + 3 of sJText into tHex
   if not matchText(tHex, "^[0-9A-Fa-f]{4}$") then
      xtaJFail "a \u escape needs four hexadecimal digits"
   end if
   return baseConvert(tHex, 16, 10)
end xtaJHex4

private function xtaJNumber
   local tStart, tC, tText
   put sJPos into tStart
   repeat while sJPos <= sJLen
      put codeunit sJPos of sJText into tC
      if tC is empty or tC is not in "0123456789+-.eE" then
         exit repeat
      end if
      add 1 to sJPos
   end repeat
   if sJPos > tStart then
      put codeunit tStart to sJPos - 1 of sJText into tText
   end if
   if not matchText(tText, "^-?(0|[1-9][0-9]*)(\.[0-9]+)?([eE][+-]?[0-9]+)?$") then
      xtaJFail "a value is not a string, number, object, array, true, false or null"
   end if
   return tText
end xtaJNumber

-- Where pNeedle first occurs in pText at or after code unit pStart, or 0.
-- On the 0.2.5-rc.1 engine (Linux), codeunitOffset() answers the position
-- from the start of the text even when it is given a number of code units to
-- skip, unlike offset(), which answers it from the skipped part. Both
-- readings are checked here so that the answer is right either way: a match
-- at a position at or after pStart is the first such match only if the
-- engine counts from the start.
private function xtaFindFrom pNeedle, pText, pStart
   local tFound
   put codeunitOffset(pNeedle, pText, pStart - 1) into tFound
   if tFound is 0 then
      return 0
   end if
   if tFound >= pStart and codeunit tFound to tFound + the number of codeunits of pNeedle - 1 of pText is pNeedle then
      return tFound
   end if
   return tFound + pStart - 1
end xtaFindFrom

-- "missing" for a value that is not there, else its type.
function xtaJsonType pNode
   if pNode is not an array then
      return "missing"
   end if
   if pNode["type"] is empty then
      return "missing"
   end if
   return pNode["type"]
end xtaJsonType

function xtaJsonCount pNode
   if pNode is not an array then
      return 0
   end if
   if pNode["type"] is "object" or pNode["type"] is "array" then
      return pNode["count"]
   end if
   return 0
end xtaJsonCount

-- Item pIndex (1 to count) of an array.
function xtaJsonItem pNode, pIndex
   local tEmpty
   if xtaJsonType(pNode) is not "array" then
      return tEmpty
   end if
   if pIndex is not an integer then
      return tEmpty
   end if
   return pNode["items"][pIndex]
end xtaJsonItem

function xtaJsonMember pNode, pName
   local tEmpty
   if xtaJsonType(pNode) is not "object" then
      return tEmpty
   end if
   return pNode["members"][pName]
end xtaJsonMember

-- A string or number as text, a boolean as "true" or "false"; empty for
-- null, an object, an array or a missing value.
function xtaJsonText pNode
   local tType
   put xtaJsonType(pNode) into tType
   if tType is "string" or tType is "number" or tType is "boolean" then
      return pNode["value"]
   end if
   return empty
end xtaJsonText

-- The value at a "/"-separated path of member names and item numbers, for
-- example "choices/1/message/content".
function xtaJsonGet pNode, pPath
   local tNode, tStep, tEmpty
   put pNode into tNode
   set the itemDelimiter to "/"
   repeat for each item tStep in pPath
      if tStep is empty then
         next repeat
      end if
      if xtaJsonType(tNode) is "array" then
         put xtaJsonItem(tNode, tStep) into tNode
      else if xtaJsonType(tNode) is "object" then
         put xtaJsonMember(tNode, tStep) into tNode
      else
         return tEmpty
      end if
   end repeat
   return tNode
end xtaJsonGet

-- The text a parsed value came from, exactly as it was in pJSON.
function xtaJsonRaw pJSON, pNode
   if xtaJsonType(pNode) is "missing" then
      return empty
   end if
   return codeunit pNode["from"] to pNode["to"] of pJSON
end xtaJsonRaw

--------------------------------------------------------------------------------
-- Providers

function xtaProviders
   return "anthropic,openai"
end xtaProviders

function xtaProviderName pProvider
   switch pProvider
      case "anthropic"
         return "Anthropic"
      case "openai"
         return "OpenAI (or compatible)"
   end switch
   return pProvider
end xtaProviderName

function xtaDefaultBaseUrl pProvider
   switch pProvider
      case "anthropic"
         return kAnthropicBaseUrl
      case "openai"
         return kOpenAIBaseUrl
   end switch
   return empty
end xtaDefaultBaseUrl

private function xtaBase pProvider, pBaseUrl
   local tBase
   put word 1 to -1 of pBaseUrl into tBase
   if tBase is empty then
      put xtaDefaultBaseUrl(pProvider) into tBase
   end if
   repeat while the last char of tBase is "/"
      delete the last char of tBase
   end repeat
   return tBase
end xtaBase

function xtaRequestUrl pProvider, pBaseUrl
   switch pProvider
      case "anthropic"
         return xtaBase(pProvider, pBaseUrl) & "/v1/messages"
      case "openai"
         return xtaBase(pProvider, pBaseUrl) & "/chat/completions"
   end switch
   return empty
end xtaRequestUrl

function xtaModelsUrl pProvider, pBaseUrl
   switch pProvider
      case "anthropic"
         return xtaBase(pProvider, pBaseUrl) & "/v1/models?limit=100"
      case "openai"
         return xtaBase(pProvider, pBaseUrl) & "/models"
   end switch
   return empty
end xtaModelsUrl

-- The header lines of a request, for the httpHeaders. A key with a line
-- break in it is refused: it would add header lines of its own.
function xtaRequestHeaders pProvider, pKey
   local tKey, tHeaders
   put word 1 to -1 of pKey into tKey
   if tKey contains numToChar(10) or tKey contains numToChar(13) then
      throw "xTalk Assistant: the API key has a line break in it."
   end if
   put "Content-Type: application/json" & return & "Accept: application/json" into tHeaders
   -- libURL can stall on a kept-alive connection (oxtbeyondupdater.livecodescript).
   -- OXT-Beyond: in the web IDE the browser makes the request, and a page
   -- may not set Connection (the browser refuses it, and says so in its
   -- console), so it is left out there
   if the platform is not "HTML5" then
      put return & "Connection: close" after tHeaders
   end if
   switch pProvider
      case "anthropic"
         put return & "anthropic-version:" && kAnthropicVersion after tHeaders
         -- OXT-Beyond: in the web IDE the request comes from a web page,
         -- which Anthropic's API answers only when it says it means to
         -- (without this the browser is given no CORS header and blocks
         -- the answer). The key is the user's own, typed into this page.
         if the platform is "HTML5" then
            put return & "anthropic-dangerous-direct-browser-access: true" after tHeaders
         end if
         if tKey is not empty then
            put return & "x-api-key:" && tKey after tHeaders
         end if
         break
      case "openai"
         if tKey is not empty then
            put return & "Authorization: Bearer" && tKey after tHeaders
         end if
         break
   end switch
   return tHeaders
end xtaRequestHeaders

-- The key of the last request made for Anthropic (xtaLastPrefixKey)
local sPrefixKey

-- The JSON of a request. pTurns is the conversation (keys 1 to N, "role" and
-- "text"); turns with no text are left out, as both APIs refuse them.
-- pSystem is what the model is told first: a text, or its parts (keys 1 to
-- N, each with "text", and "cache" true for a part that is the same in
-- every request, such as the guide). Anthropic gets the parts as the
-- blocks of its "system", with a cache breakpoint after each part marked
-- "cache": it then bills that much of the prompt at a fraction of the
-- price while it is in its cache (a part too short to be cached is sent and
-- billed as usual). OpenAI caches the start of a long prompt by itself, so
-- it gets the parts joined, in their order. A text, or one part not marked
-- "cache", goes as a plain string, as it always has.
-- pTools are the tools the model may ask for: keys 1 to N, each with
-- "name", "description" and "schema" (the JSON Schema of its input, a JSON
-- object). An answer that asked for tools goes with the results of the turn
-- after it, a call with no result as one that was not run, since both APIs
-- refuse a call without its result. Without pTools, the calls and results
-- are left out, as a server that has no tools refuses them.
-- An answer of Anthropic's that has its "blocks" (its content exactly as it
-- came, from xtaParseReply) goes back as it came, its thinking blocks in
-- their place: Claude's models that think refuse an answer of theirs sent
-- back without them, or changed. A thinking block is bound to what was
-- sent before it (xtaPrefixKey), and an answer has that in its "blocksKey":
-- when this request sends something else before it, the block would be
-- refused, so that answer and every one before it go as their text and
-- calls alone, which Anthropic takes (the oldest thinking may be left
-- out, never thinking in the middle).
-- pOptions says what else the request carries, when the model and the
-- server take it (xtaRequestOptions): "thinking" as "summarized" asks
-- Anthropic for a summary of the model's thinking; "cache" as true has
-- Anthropic keep the conversation so far in its cache, so that the next
-- request, which begins the same, is billed a fraction for that part
-- (the guide has its own mark, above, as the notes after it change more
-- often than it does); "mode" is whatever else the caller's turns depend
-- on, for xtaPrefixKey. The options may also come with the
-- conversation, as its "options". "effort" (one of xtaEffortNames) is how
-- hard a model of Claude's is to work at the answer, when the user chose
-- that; without it the model works as hard as it does by itself.
-- "toolsReasoning" as "none" tells a model of OpenAI's not to reason
-- first, with the tools only: some of its models take tools only so.
function xtaRequestBody pProvider, pModel, pSystem, pTurns, pMaxTokens, pTools, pTokensName, pOptions
   local tMessages, tIndex, tRole, tMax, tBody, tParts, tBlocks, tWithTools, tResults
   local tKey, tKeepFrom, tAsCame
   if word 1 to -1 of pModel is empty then
      throw "xTalk Assistant: no model is chosen."
   end if
   if pOptions is not an array then
      put pTurns["options"] into pOptions
   end if
   delete variable pTurns["options"]
   put xtaSystemParts(pSystem) into tParts
   put (the number of elements of pTools > 0) into tWithTools
   put empty into tMessages
   -- The first answer whose blocks go back as they came: the one after the
   -- newest that was made with something else before it
   put 1 into tKeepFrom
   if pProvider is "anthropic" then
      put xtaPrefixKey(tParts, pTools, pOptions["mode"]) into tKey
      put tKey into sPrefixKey
      repeat with tIndex = 1 to the number of elements of pTurns
         if pTurns[tIndex]["blocks"] is not empty and pTurns[tIndex]["blocksKey"] is not tKey then
            put tIndex + 1 into tKeepFrom
         end if
      end repeat
   end if
   if pProvider is "openai" and the number of elements of tParts > 0 then
      put "{" & xtaJsonPair("role", xtaJsonString("system")) & comma & \
            xtaJsonPair("content", xtaJsonString(xtaSystemText(tParts))) & "}" into tMessages
   end if
   repeat with tIndex = 1 to the number of elements of pTurns
      -- Results go with the calls of the answer before them (below)
      if pTurns[tIndex]["kind"] is "tools" then
         next repeat
      end if
      put (pProvider is "anthropic" and tIndex >= tKeepFrom and pTurns[tIndex]["blocks"] is not empty) into tAsCame
      if tWithTools and pTurns[tIndex]["role"] is "assistant" and the number of elements of pTurns[tIndex]["calls"] > 0 then
         put empty into tResults
         if pTurns[tIndex + 1]["kind"] is "tools" then
            put pTurns[tIndex + 1]["results"] into tResults
         end if
         if tMessages is not empty then
            put comma after tMessages
         end if
         put xtaCallMessages(pProvider, pTurns[tIndex], tResults, tIndex, tAsCame) after tMessages
         next repeat
      end if
      -- (nor is a turn of blank text sent: Anthropic refuses it)
      if word 1 to -1 of pTurns[tIndex]["text"] is empty then
         next repeat
      end if
      put pTurns[tIndex]["role"] into tRole
      if tRole is not "assistant" then
         put "user" into tRole
      end if
      if tMessages is not empty then
         put comma after tMessages
      end if
      -- (an answer with calls that are not sent goes as its text: its
      -- blocks have the calls, which Anthropic refuses without results)
      if tAsCame and tRole is "assistant" and the number of elements of pTurns[tIndex]["calls"] is 0 then
         put "{" & xtaJsonPair("role", xtaJsonString(tRole)) & comma & \
               xtaJsonPair("content", pTurns[tIndex]["blocks"]) & "}" after tMessages
         next repeat
      end if
      put "{" & xtaJsonPair("role", xtaJsonString(tRole)) & comma & \
            xtaJsonPair("content", xtaJsonString(pTurns[tIndex]["text"])) & "}" after tMessages
   end repeat

   put "{" & xtaJsonPair("model", xtaJsonString(word 1 to -1 of pModel)) into tBody
   if pProvider is "anthropic" then
      put xtaMaxTokens(pProvider, pMaxTokens) into tMax
      put comma & xtaJsonPair("max_tokens", tMax + 0) after tBody
      if the number of elements of tParts is 1 and tParts[1]["cache"] is not true then
         put comma & xtaJsonPair("system", xtaJsonString(tParts[1]["text"])) after tBody
      else if the number of elements of tParts > 0 then
         repeat with tIndex = 1 to the number of elements of tParts
            if tBlocks is not empty then
               put comma after tBlocks
            end if
            put "{" & xtaJsonPair("type", xtaJsonString("text")) & comma & \
                  xtaJsonPair("text", xtaJsonString(tParts[tIndex]["text"])) after tBlocks
            if tParts[tIndex]["cache"] is true then
               put comma & xtaJsonPair("cache_control", "{" & xtaJsonPair("type", xtaJsonString("ephemeral")) & "}") after tBlocks
            end if
            put "}" after tBlocks
         end repeat
         put comma & xtaJsonPair("system", "[" & tBlocks & "]") after tBody
      end if
      -- Never a budget for the thinking, nor thinking turned off, nor a
      -- temperature: Claude's current models refuse all three
      if pOptions["thinking"] is "summarized" then
         put comma & xtaJsonPair("thinking", "{" & xtaJsonPair("type", xtaJsonString("adaptive")) & comma & \
               xtaJsonPair("display", xtaJsonString("summarized")) & "}") after tBody
      end if
      if pOptions["cache"] is true then
         put comma & xtaJsonPair("cache_control", "{" & xtaJsonPair("type", xtaJsonString("ephemeral")) & "}") after tBody
      end if
      if pOptions["effort"] is among the items of kEffortLevels then
         put comma & xtaJsonPair("output_config", "{" & xtaJsonPair("effort", xtaJsonString(pOptions["effort"])) & "}") after tBody
      end if
   end if
   -- OpenAI needs no limit; one the user set goes as pTokensName
   if pProvider is "openai" and pMaxTokens is an integer and pMaxTokens > 0 then
      if pTokensName is empty then
         put "max_completion_tokens" into pTokensName
      end if
      put comma & xtaJsonPair(pTokensName, pMaxTokens + 0) after tBody
   end if
   if tWithTools then
      -- (for the models of OpenAI's that take tools only so)
      if pProvider is "openai" and pOptions["toolsReasoning"] is "none" then
         put comma & xtaJsonPair("reasoning_effort", xtaJsonString("none")) after tBody
      end if
      put comma & xtaJsonPair("tools", xtaToolsJson(pProvider, pTools)) after tBody
   end if
   put comma & xtaJsonPair("messages", "[" & tMessages & "]") & "}" after tBody
   return tBody
end xtaRequestBody

-- What a thinking block of Anthropic's is bound to, besides the messages
-- before it: what the model was told first (pParts, as xtaSystemParts
-- gives them) and the tools it was offered (pTools), as one short text
-- that differs when any of them does. pMode stands for whatever else the
-- caller's earlier messages depend on (the assistant: whether pictures
-- are sent). An answer's thinking goes back only in a request with the
-- key the answer was made with.
private function xtaPrefixKey pParts, pTools, pMode
   local tText, tIndex, tHex
   repeat with tIndex = 1 to the number of elements of pParts
      put pParts[tIndex]["text"] & numToChar(1) after tText
   end repeat
   put numToChar(2) after tText
   repeat with tIndex = 1 to the number of elements of pTools
      put pTools[tIndex]["name"] & numToChar(1) & pTools[tIndex]["description"] & numToChar(1) & \
            pTools[tIndex]["schema"] & numToChar(1) after tText
   end repeat
   get binaryDecode("H*", sha1Digest(textEncode(tText, "UTF-8")), tHex)
   return tHex & "/" & pMode
end xtaPrefixKey

-- What a request carries beyond the conversation, as xtaRequestBody takes
-- it (its pOptions), for the model and the server of pSettings
-- ("provider", "baseUrl" and "model"). Only what the model is known to
-- take is asked for, and only of the provider's own address: a server of
-- the user's own gets the request it always got, as it may refuse what
-- it does not know.
--    thinking   "summarized" for a model of Claude's that thinks before it
--               answers: it then says in a few words what it thought,
--               which the window shows (without it the thinking comes
--               back empty)
--    cache      true for Anthropic: the conversation so far is kept in
--               its cache, and read from it by the next request
--    effort     the effort the user chose (pSettings' "effort"), for a
--               model of Claude's that takes that much (xtaEffortLevels,
--               with pSettings' "modelInfo", what the provider's list
--               said of the model). This one the user asked for, so it
--               goes to a server of the user's own too.
--    toolsReasoning   "none" for a model of OpenAI's that takes tools only
--               when it is told not to reason first (xtaToolsUnreasoned):
--               sent with the tools, and never without them
function xtaRequestOptions pSettings
   local tOptions
   if pSettings["provider"] is "anthropic" and pSettings["baseUrl"] is empty then
      if xtaClaudeThinks(pSettings["model"]) then
         put "summarized" into tOptions["thinking"]
      end if
      put true into tOptions["cache"]
   end if
   if pSettings["provider"] is "anthropic" and pSettings["effort"] is among the items of kEffortLevels then
      if pSettings["effort"] is among the items of xtaEffortLevels(pSettings["model"], pSettings["modelInfo"]) then
         put pSettings["effort"] into tOptions["effort"]
      end if
   end if
   if pSettings["provider"] is "openai" and pSettings["baseUrl"] is empty and xtaToolsUnreasoned(pSettings["model"]) then
      put "none" into tOptions["toolsReasoning"]
   end if
   return tOptions
end xtaRequestOptions

-- True for a model of OpenAI's that takes tools over the API the
-- assistant speaks (Chat Completions) only with "reasoning_effort" as
-- "none": GPT-6 Sol and GPT-6 Luna, by OpenAI's guide of December 2026,
-- also by a name with a date after it. Its other models from GPT-6 take
-- tools only over another API (xtaToolsRefusedBy), and the older ones
-- take them as they are, some refusing a "reasoning_effort".
function xtaToolsUnreasoned pModel
   return matchText(toLower(word 1 to -1 of pModel), "^gpt-6-(sol|luna)(-[0-9]{4}-[0-9]{2}-[0-9]{2})?$")
end xtaToolsUnreasoned

-- True when an answer that is not one (pReply, as xtaAsk gives it) says
-- the server cannot take the tools sent with the request, so that it can
-- be asked again without them:
--    a server of the user's own (pBaseUrl is not empty) whose model has
--       none (Ollama) or that was started without them (vLLM, llama.cpp);
--    OpenAI's own address, whose models from GPT-6 Astra and GPT-6.1 Sol
--       on take tools only over another API than this one. Up to 0.2.9
--       such a model answered every question with that error. What it
--       says exactly is not known here, so any refusal that names tools,
--       functions or the "reasoning_effort" sent with them counts.
-- Never Anthropic's own address: its models all take tools, and an error
-- of its that names one is a mistake to show.
function xtaToolsRefusedBy pProvider, pBaseUrl, pReply
   if pBaseUrl is not empty then
      if pReply["status"] is not among the items of "400,404,422,500,501" then
         return false
      end if
      return pReply["error"] contains "tool"
   end if
   if pProvider is not "openai" or pReply["status"] is not among the items of "400,404" then
      return false
   end if
   return pReply["error"] contains "tool" or pReply["error"] contains "function" or pReply["error"] contains "reasoning_effort"
end xtaToolsRefusedBy

-- What the window says under an answer made without the tools because
-- the server refused them (xtaToolsRefusedBy): that they were left out,
-- for which model, in the server's own words why (pError, the error as
-- xtaAsk gave it), and what the model could not do for it. For OpenAI's
-- own address also which of its models do take them.
function xtaNoToolsNote pProvider, pBaseUrl, pModel, pError
   local tWho, tWhy, tNote
   if pBaseUrl is empty and pProvider is "openai" then
      put "OpenAI" into tWho
   else
      put "the server" into tWho
   end if
   -- The server's words are the lines after the first, which is ours
   put word 1 to -1 of line 2 to -1 of pError into tWhy
   if tWhy is empty then
      put word 1 to -1 of pError into tWhy
   end if
   replace return with space in tWhy
   replace tab with space in tWhy
   if the number of chars of tWhy > 200 then
      put char 1 to 200 of tWhy & "..." into tWhy
   end if
   put "Asked without the tools:" && tWho && "did not take them with" && pModel into tNote
   if tWhy is not empty then
      put " (it said:" && tWhy & ")" after tNote
   end if
   put ". The model could not look things up, check its code or read your stack." after tNote
   if pBaseUrl is empty and pProvider is "openai" and not xtaToolsUnreasoned(pModel) then
      -- (by the names OpenAI's guide gives them)
      put " GPT-6 Sol and GPT-6 Luna take the tools." after tNote
   end if
   return tNote
end xtaNoToolsNote

-- The efforts there are, from least to most, by items
function xtaEffortNames
   return kEffortLevels
end xtaEffortNames

-- The efforts the model pModel of Claude's takes, by items (empty: none,
-- and it is sent none): what the provider's list said of it (pInfo, as
-- xtaParseModels gives it) when it said, otherwise by the model's name.
-- Opus 4.6 and Sonnet 4.6 take all but "xhigh"; Opus 4.7 and 4.8 and
-- every model from 5 take them all; the others none.
function xtaEffortLevels pModel, pInfo
   local tFamily, tMajor, tMinor
   if pInfo["effortKnown"] is true then
      return pInfo["effort"]
   end if
   if not matchText(toLower(word 1 to -1 of pModel), "^claude-(opus|sonnet|haiku|fable|mythos)-([0-9]+)(-[0-9]$|-[0-9]-)?", tFamily, tMajor, tMinor) then
      return empty
   end if
   if tMajor >= 5 then
      return kEffortLevels
   end if
   replace "-" with empty in tMinor
   if tMajor is 4 and tFamily is "opus" and (tMinor is 7 or tMinor is 8) then
      return kEffortLevels
   end if
   if tMajor is 4 and tMinor is 6 and (tFamily is "opus" or tFamily is "sonnet") then
      return "low,medium,high,max"
   end if
   return empty
end xtaEffortLevels

-- True for a model of Claude's that thinks before it answers without
-- being asked to, by its name: Opus and Sonnet from 5, Haiku from 5.5,
-- Fable and Mythos. Asking an older one for a summary would turn its
-- thinking on, which the user did not ask for.
private function xtaClaudeThinks pModel
   local tFamily, tMajor
   if not matchText(toLower(word 1 to -1 of pModel), "^claude-(opus|sonnet|haiku|fable|mythos)-([0-9]+)", tFamily, tMajor) then
      return false
   end if
   return tMajor >= 5
end xtaClaudeThinks

-- The key (xtaPrefixKey) of the request xtaRequestBody made last for
-- Anthropic: what the thinking of its answer is bound to, to keep with
-- the answer as its "blocksKey"
function xtaLastPrefixKey
   return sPrefixKey
end xtaLastPrefixKey

-- The longest answer a request asks for, in tokens: pMaxTokens when the
-- user set it; otherwise kDefaultMaxTokens for Anthropic, which requires
-- one, and empty for OpenAI, whose model then decides
function xtaMaxTokens pProvider, pMaxTokens
   if pMaxTokens is an integer and pMaxTokens > 0 then
      return pMaxTokens
   end if
   if pProvider is "anthropic" then
      return kDefaultMaxTokens
   end if
   return empty
end xtaMaxTokens

-- The tools as the provider takes them
private function xtaToolsJson pProvider, pTools
   local tIndex, tJson, tName, tSchema, tDoc, tError
   repeat with tIndex = 1 to the number of elements of pTools
      put pTools[tIndex]["name"] into tName
      put pTools[tIndex]["schema"] into tSchema
      try
         put xtaJsonParse(tSchema) into tDoc
      catch tError
         put empty into tDoc
      end try
      if xtaJsonType(tDoc) is not "object" then
         throw "xTalk Assistant: the tool" && tName && "has no schema."
      end if
      if tJson is not empty then
         put comma after tJson
      end if
      if pProvider is "anthropic" then
         put "{" & xtaJsonPair("name", xtaJsonString(tName)) & comma & \
               xtaJsonPair("description", xtaJsonString(pTools[tIndex]["description"])) & comma & \
               xtaJsonPair("input_schema", tSchema) & "}" after tJson
      else
         put "{" & xtaJsonPair("type", xtaJsonString("function")) & comma & xtaJsonPair("function", "{" & \
               xtaJsonPair("name", xtaJsonString(tName)) & comma & \
               xtaJsonPair("description", xtaJsonString(pTools[tIndex]["description"])) & comma & \
               xtaJsonPair("parameters", tSchema) & "}") & "}" after tJson
      end if
   end repeat
   return "[" & tJson & "]"
end xtaToolsJson

-- The messages of an answer that asked for tools (pTurn, turn pTurnIndex of
-- the conversation) and of their results (pResults, as the turn after it
-- has them): for Anthropic, the answer's text and tool_use blocks, then a
-- user message of tool_result blocks; for OpenAI, the answer with its
-- tool_calls, then a "tool" message for each. A result with a picture
-- ("image", base64, and "imageType", its media type) takes it along: in
-- its tool_result for Anthropic, as a text and an image block; for
-- OpenAI, whose tool messages take text alone, in a user message of the
-- pictures after the tool messages. With pAsCame, Anthropic's answer goes
-- back as it came (the turn's "blocks", see xtaRequestBody), unless a
-- call of it had to be mended here: the results name the mended calls.
private function xtaCallMessages pProvider, pTurn, pResults, pTurnIndex, pAsCame
   local tCall, tId, tName, tInput, tDoc, tError, tText, tIsError, tCalls, tAnswers, tContent
   local tImage, tImageType, tPictures
   repeat with tCall = 1 to the number of elements of pTurn["calls"]
      put xtaCallId(pTurn["calls"][tCall]["id"], pTurnIndex, tCall) into tId
      -- Both APIs take only names of letters, digits, _ and -
      put pTurn["calls"][tCall]["name"] into tName
      if not matchText(tName, "^[A-Za-z0-9_-]{1,64}$") then
         put "unknown_tool" into tName
         put false into pAsCame
      end if
      put pTurn["calls"][tCall]["input"] into tInput
      try
         put xtaJsonParse(tInput) into tDoc
      catch tError
         put empty into tDoc
      end try
      if xtaJsonType(tDoc) is not "object" then
         put "{}" into tInput
         put false into pAsCame
      end if
      if tId is not pTurn["calls"][tCall]["id"] then
         put false into pAsCame
      end if
      put empty into tImage
      if pResults[tCall] is an array then
         put pResults[tCall]["text"] into tText
         put (pResults[tCall]["error"] is true) into tIsError
         if tText is empty then
            put "(nothing)" into tText
         end if
         put pResults[tCall]["image"] into tImage
         put pResults[tCall]["imageType"] into tImageType
         if tImageType is empty then
            put "image/png" into tImageType
         end if
      else
         put "Not run." into tText
         put true into tIsError
      end if
      if tCalls is not empty then
         put comma after tCalls
         put comma after tAnswers
      end if
      if pProvider is "anthropic" then
         put "{" & xtaJsonPair("type", xtaJsonString("tool_use")) & comma & xtaJsonPair("id", xtaJsonString(tId)) & comma & \
               xtaJsonPair("name", xtaJsonString(tName)) & comma & xtaJsonPair("input", tInput) & "}" after tCalls
         if tImage is empty then
            put "{" & xtaJsonPair("type", xtaJsonString("tool_result")) & comma & xtaJsonPair("tool_use_id", xtaJsonString(tId)) & comma & \
                  xtaJsonPair("content", xtaJsonString(tText)) after tAnswers
         else
            put "{" & xtaJsonPair("type", xtaJsonString("tool_result")) & comma & xtaJsonPair("tool_use_id", xtaJsonString(tId)) & comma & \
                  xtaJsonPair("content", "[{" & xtaJsonPair("type", xtaJsonString("text")) & comma & xtaJsonPair("text", xtaJsonString(tText)) & "}," & \
                  "{" & xtaJsonPair("type", xtaJsonString("image")) & comma & xtaJsonPair("source", "{" & \
                  xtaJsonPair("type", xtaJsonString("base64")) & comma & xtaJsonPair("media_type", xtaJsonString(tImageType)) & comma & \
                  xtaJsonPair("data", xtaJsonString(tImage)) & "}") & "}]") after tAnswers
         end if
         if tIsError then
            put comma & xtaJsonPair("is_error", "true") after tAnswers
         end if
         put "}" after tAnswers
      else
         put "{" & xtaJsonPair("id", xtaJsonString(tId)) & comma & xtaJsonPair("type", xtaJsonString("function")) & comma & \
               xtaJsonPair("function", "{" & xtaJsonPair("name", xtaJsonString(tName)) & comma & \
               xtaJsonPair("arguments", xtaJsonString(tInput)) & "}") & "}" after tCalls
         if tIsError then
            put "Error:" && tText into tText
         end if
         put "{" & xtaJsonPair("role", xtaJsonString("tool")) & comma & xtaJsonPair("tool_call_id", xtaJsonString(tId)) & comma & \
               xtaJsonPair("content", xtaJsonString(tText)) & "}" after tAnswers
         if tImage is not empty then
            put comma & "{" & xtaJsonPair("type", xtaJsonString("image_url")) & comma & xtaJsonPair("image_url", "{" & \
                  xtaJsonPair("url", xtaJsonString("data:" & tImageType & ";base64," & tImage)) & "}") & "}" after tPictures
         end if
      end if
   end repeat
   if pProvider is "anthropic" then
      if pAsCame is true and pTurn["blocks"] is not empty then
         return "{" & xtaJsonPair("role", xtaJsonString("assistant")) & comma & xtaJsonPair("content", pTurn["blocks"]) & "}," & \
               "{" & xtaJsonPair("role", xtaJsonString("user")) & comma & xtaJsonPair("content", "[" & tAnswers & "]") & "}"
      end if
      -- Anthropic refuses an empty text block, and a blank one
      if word 1 to -1 of pTurn["text"] is not empty then
         put "{" & xtaJsonPair("type", xtaJsonString("text")) & comma & xtaJsonPair("text", xtaJsonString(pTurn["text"])) & "}," into tContent
      end if
      return "{" & xtaJsonPair("role", xtaJsonString("assistant")) & comma & xtaJsonPair("content", "[" & tContent & tCalls & "]") & "}," & \
            "{" & xtaJsonPair("role", xtaJsonString("user")) & comma & xtaJsonPair("content", "[" & tAnswers & "]") & "}"
   end if
   if tPictures is not empty then
      put ",{" & xtaJsonPair("role", xtaJsonString("user")) & comma & xtaJsonPair("content", "[{" & \
            xtaJsonPair("type", xtaJsonString("text")) & comma & xtaJsonPair("text", xtaJsonString("The pictures the tools took, in order:")) & "}" & \
            tPictures & "]") & "}" into tPictures
   end if
   -- An empty string rather than null, which some servers with OpenAI's API
   -- refuse
   return "{" & xtaJsonPair("role", xtaJsonString("assistant")) & comma & xtaJsonPair("content", xtaJsonString(pTurn["text"])) & comma & \
         xtaJsonPair("tool_calls", "[" & tCalls & "]") & "}," & tAnswers & tPictures
end xtaCallMessages

-- The id of a call as it is sent: the model's own, or, when that is not one
-- both APIs take (a local server may give none), one made from where the
-- call is in the conversation, the same for the call and its result
private function xtaCallId pId, pTurnIndex, pCall
   if matchText(pId, "^[A-Za-z0-9_-]{1,64}$") then
      return pId
   end if
   return "call_" & pTurnIndex & "_" & pCall
end xtaCallId

-- The parts of a system prompt (see xtaRequestBody), numbered from 1,
-- without the empty ones.
private function xtaSystemParts pSystem
   local tParts, tIndex, tCount
   put 0 into tCount
   if pSystem is an array then
      repeat with tIndex = 1 to the number of elements of pSystem
         if pSystem[tIndex]["text"] is not empty then
            add 1 to tCount
            put pSystem[tIndex]["text"] into tParts[tCount]["text"]
            put (pSystem[tIndex]["cache"] is true) into tParts[tCount]["cache"]
         end if
      end repeat
   else if pSystem is not empty then
      put pSystem into tParts[1]["text"]
      put false into tParts[1]["cache"]
   end if
   return tParts
end xtaSystemParts

-- The parts of a system prompt as one text, an empty line between them
private function xtaSystemText pParts
   local tText, tIndex
   repeat with tIndex = 1 to the number of elements of pParts
      if tText is not empty then
         put return & return after tText
      end if
      put pParts[tIndex]["text"] after tText
   end repeat
   return tText
end xtaSystemText

-- What an answer says. pStatus is the HTTP status (200 for success), or
-- empty when no answer came; pBody is the answer's text. Returns an array:
--    ok            true when the model answered
--    text          what it said (all its text parts, in order)
--    stop          why it stopped (the provider's word, such as "end_turn",
--                  "stop", "max_tokens" or "length"; "refusal" when
--                  Anthropic's safety check stopped it)
--    category      for a refusal, the kind of request the check took it
--                  for, when Anthropic says
--    inputTokens, outputTokens   what the request cost, when the answer says
--    cachedTokens  how much of the input was read from the provider's cache
--    cacheWriteTokens   how much of it Anthropic wrote to its cache
--                  (inputTokens is the whole input, as OpenAI counts it:
--                  Anthropic's own input_tokens leaves out what it read
--                  from its cache and what it wrote to it, so both are
--                  added. Up to 0.2.9 they were not, and a question
--                  answered from the cache seemed to have cost a few
--                  tokens)
--    calls         the tools it asked for, keys 1 to N, each with "id",
--                  "name" and "input" (the JSON object of the arguments)
--    blocks        Anthropic's: the answer's content exactly as it came (a
--                  JSON array), to send back as it is (xtaRequestBody):
--                  its thinking blocks have to go back unchanged. Empty
--                  when it cannot go back so (an empty text block, which
--                  Anthropic gives but does not take)
--    thinking      Anthropic's: the summary of what the model thought,
--                  when the request asked for one, its parts a line each.
--                  On OpenAI's API: what a server of the user's own says
--                  the model thought, apart from its answer (its
--                  "reasoning_content" or "reasoning")
--    status        pStatus
--    error         why there is no answer, in words for the user
-- Servers on OpenAI's API differ in what they send, and up to 0.2.9 each
-- of these was an empty answer or none: the content as a list of parts
-- (xtaContentText); only thinking and no answer, which the window can
-- now show as that; the model's refusal in a "refusal" of its own beside
-- an empty content, which is what it said; and a byte-order mark before
-- the JSON (xtaWithoutMark).
function xtaParseReply pProvider, pStatus, pBody
   local tReply, tDoc, tError, tParts, tIndex, tPart, tText, tCalls, tCount, tInput
   local tThinking, tAsCame, tName
   put false into tReply["ok"]
   put pStatus into tReply["status"]
   put 0 into tCount
   put xtaWithoutMark(pBody) into pBody
   try
      put xtaJsonParse(pBody) into tDoc
   catch tError
      put empty into tDoc
   end try

   put xtaApiError(pProvider, pStatus, pBody, tDoc) into tError
   if tError is not empty then
      put tError into tReply["error"]
      return tReply
   end if

   switch pProvider
      case "anthropic"
         put xtaJsonMember(tDoc, "content") into tParts
         put (xtaJsonCount(tParts) > 0) into tAsCame
         repeat with tIndex = 1 to xtaJsonCount(tParts)
            put xtaJsonItem(tParts, tIndex) into tPart
            if xtaJsonText(xtaJsonMember(tPart, "type")) is "text" then
               put xtaJsonText(xtaJsonMember(tPart, "text")) after tText
               -- (Anthropic refuses a text block that is empty, or blank:
               -- nothing but spaces and line breaks)
               if word 1 to -1 of xtaJsonText(xtaJsonMember(tPart, "text")) is empty then
                  put false into tAsCame
               end if
            else if xtaJsonText(xtaJsonMember(tPart, "type")) is "tool_use" then
               add 1 to tCount
               put xtaJsonText(xtaJsonMember(tPart, "id")) into tCalls[tCount]["id"]
               put xtaJsonText(xtaJsonMember(tPart, "name")) into tCalls[tCount]["name"]
               put xtaCallInput(pBody, xtaJsonMember(tPart, "input")) into tCalls[tCount]["input"]
            else if xtaJsonText(xtaJsonMember(tPart, "type")) is "thinking" then
               -- Empty unless the request asked for a summary
               if xtaJsonText(xtaJsonMember(tPart, "thinking")) is not empty then
                  if tThinking is not empty then
                     put return after tThinking
                  end if
                  put xtaJsonText(xtaJsonMember(tPart, "thinking")) after tThinking
               end if
            end if
         end repeat
         put tThinking into tReply["thinking"]
         if tAsCame then
            put xtaJsonRaw(pBody, tParts) into tReply["blocks"]
         end if
         put xtaJsonText(xtaJsonMember(tDoc, "stop_reason")) into tReply["stop"]
         put xtaJsonText(xtaJsonGet(tDoc, "stop_details/category")) into tReply["category"]
         put xtaTokenCount(tDoc, "usage/input_tokens") into tReply["inputTokens"]
         put xtaTokenCount(tDoc, "usage/output_tokens") into tReply["outputTokens"]
         put xtaTokenCount(tDoc, "usage/cache_read_input_tokens") into tReply["cachedTokens"]
         put xtaTokenCount(tDoc, "usage/cache_creation_input_tokens") into tReply["cacheWriteTokens"]
         repeat for each item tName in "cachedTokens,cacheWriteTokens"
            if tReply[tName] is a number and tReply[tName] > 0 then
               add tReply[tName] to tReply["inputTokens"]
            end if
         end repeat
         if xtaJsonType(tParts) is not "array" then
            put "The answer had no content." into tReply["error"]
            return tReply
         end if
         break
      case "openai"
         put xtaJsonGet(tDoc, "choices/1/message/content") into tPart
         if xtaJsonType(xtaJsonGet(tDoc, "choices/1/message")) is not "object" then
            put "The answer had no message." into tReply["error"]
            return tReply
         end if
         put xtaWithoutThinking(xtaContentText(tPart)) into tText
         repeat for each item tName in "reasoning_content,reasoning"
            put xtaJsonGet(tDoc, "choices/1/message/" & tName) into tPart
            if xtaJsonType(tPart) is "string" and word 1 to -1 of xtaJsonText(tPart) is not empty then
               put xtaJsonText(tPart) into tReply["thinking"]
               exit repeat
            end if
         end repeat
         put xtaJsonGet(tDoc, "choices/1/message/refusal") into tPart
         if word 1 to -1 of tText is empty and xtaJsonType(tPart) is "string" then
            put xtaJsonText(tPart) into tText
         end if
         put xtaJsonGet(tDoc, "choices/1/message/tool_calls") into tParts
         repeat with tIndex = 1 to xtaJsonCount(tParts)
            put xtaJsonItem(tParts, tIndex) into tPart
            if xtaJsonText(xtaJsonGet(tPart, "function/name")) is empty then
               next repeat
            end if
            add 1 to tCount
            put xtaJsonText(xtaJsonMember(tPart, "id")) into tCalls[tCount]["id"]
            put xtaJsonText(xtaJsonGet(tPart, "function/name")) into tCalls[tCount]["name"]
            -- The arguments are a JSON text in a string; some servers send
            -- the object itself
            put xtaJsonGet(tPart, "function/arguments") into tInput
            if xtaJsonType(tInput) is "string" then
               put xtaJsonText(tInput) into tCalls[tCount]["input"]
            else
               put xtaCallInput(pBody, tInput) into tCalls[tCount]["input"]
            end if
         end repeat
         put xtaJsonText(xtaJsonGet(tDoc, "choices/1/finish_reason")) into tReply["stop"]
         put xtaTokenCount(tDoc, "usage/prompt_tokens") into tReply["inputTokens"]
         put xtaTokenCount(tDoc, "usage/completion_tokens") into tReply["outputTokens"]
         put xtaTokenCount(tDoc, "usage/prompt_tokens_details/cached_tokens") into tReply["cachedTokens"]
         break
      default
         put "Unknown provider" && quote & pProvider & quote & "." into tReply["error"]
         return tReply
   end switch

   put tText into tReply["text"]
   put tCalls into tReply["calls"]
   put true into tReply["ok"]
   return tReply
end xtaParseReply

-- A count of tokens in an answer (pDoc), at pPath: empty, which adds
-- nothing, when there is none or it is not a number. (A word there ended
-- the question with an error where the counts are added up, and the
-- answer was lost.)
private function xtaTokenCount pDoc, pPath
   local tCount
   put xtaJsonText(xtaJsonGet(pDoc, pPath)) into tCount
   if tCount is a number then
      return tCount
   end if
   return empty
end xtaTokenCount

-- The text of a message's content on OpenAI's API (pContent, a node of
-- the parsed answer): the string it usually is, or, from a server that
-- sends it in parts, the text of each part of text in order. A part of
-- another kind (the model's thinking, as Mistral sends it) is not the
-- answer.
private function xtaContentText pContent
   local tText, tIndex, tPart, tType
   if xtaJsonType(pContent) is not "array" then
      return xtaJsonText(pContent)
   end if
   repeat with tIndex = 1 to xtaJsonCount(pContent)
      put xtaJsonItem(pContent, tIndex) into tPart
      if xtaJsonType(tPart) is "string" then
         put xtaJsonText(tPart) after tText
         next repeat
      end if
      put xtaJsonText(xtaJsonMember(tPart, "type")) into tType
      if tType is empty or tType is "text" or tType is "output_text" then
         put xtaJsonText(xtaJsonMember(tPart, "text")) after tText
      end if
   end repeat
   return tText
end xtaContentText

-- pBody without the byte-order mark some servers put before their JSON
-- (as the character it is once the answer is read as UTF-8, or as its
-- three bytes): no JSON begins with one, and the parser takes none
private function xtaWithoutMark pBody
   if char 1 of pBody is numToCodepoint(65279) then
      delete char 1 of pBody
   else if char 1 to 3 of pBody is numToChar(239) & numToChar(187) & numToChar(191) then
      delete char 1 to 3 of pBody
   end if
   return pBody
end xtaWithoutMark

-- What Anthropic asks for a million tokens with the model pModel, in
-- dollars, by items: input, output, input read from its cache, and input
-- written to it (for five minutes, as the assistant asks). From its price
-- list of December 2026, for Claude's current models and the ones before
-- them; empty for a model whose price is not known here. Haiku 5.5 costs
-- five times as much in a request with more than 100000 tokens of input
-- (pInputTokens).
private function xtaPrices pModel, pInputTokens
   local tModel
   put toLower(word 1 to -1 of pModel) into tModel
   if matchText(tModel, "^claude-(fable|mythos)-5-2($|-)") then
      return "8,40,0.2,10"
   else if matchText(tModel, "^claude-(fable|mythos)-5-1($|-)") then
      return "10,50,0.25,12.5"
   else if matchText(tModel, "^claude-opus-5-[56]($|-)") then
      return "4,20,0.2,5"
   else if matchText(tModel, "^claude-sonnet-5-[56]($|-)") then
      return "2,10,0.1,2.5"
   else if matchText(tModel, "^claude-haiku-5-5($|-)") then
      if pInputTokens > 100000 then
         return "0.5,2.5,0.05,0.625"
      end if
      return "0.1,0.5,0.01,0.125"
   end if
   return empty
end xtaPrices

-- About what a request cost, in dollars, from what its answer says it
-- took (pReply, as xtaParseReply gives it), at Anthropic's prices for the
-- model: empty when the price is not known here (xtaPrices), or the
-- answer did not say what it took. An estimate: the provider's bill is
-- what counts.
function xtaReplyCost pProvider, pModel, pReply
   local tPrices, tPlain
   if pProvider is not "anthropic" then
      return empty
   end if
   if pReply["inputTokens"] is not a number and pReply["outputTokens"] is not a number then
      return empty
   end if
   put xtaPrices(pModel, pReply["inputTokens"]) into tPrices
   if tPrices is empty then
      return empty
   end if
   -- (the input counts what was read from the cache and written to it)
   put pReply["inputTokens"] - pReply["cachedTokens"] - pReply["cacheWriteTokens"] into tPlain
   if tPlain < 0 then
      put 0 into tPlain
   end if
   return (tPlain * item 1 of tPrices + pReply["outputTokens"] * item 2 of tPrices + \
         pReply["cachedTokens"] * item 3 of tPrices + pReply["cacheWriteTokens"] * item 4 of tPrices) / 1000000
end xtaReplyCost

-- pDollars as the window says an estimate of cost: "about $0.07", and
-- "under $0.01" for less than a cent; empty for none
function xtaCostText pDollars
   if pDollars is not a number or pDollars <= 0 then
      return empty
   end if
   if pDollars < 0.01 then
      return "under $0.01"
   end if
   return "about $" & format("%.2f", pDollars)
end xtaCostText

-- pText without the thinking a model put before its answer. Local models
-- that think (Qwen3, DeepSeek R1, Gemma's thinking ones) may write it in
-- the answer itself, between <think> and </think>, when the server does
-- not take it out (LM Studio can, into reasoning_content, which is not
-- read). The window would show it all, and the compile check would check
-- its drafts of code. Only thinking that opens the answer goes: a tag
-- anywhere else is the answer's own, and so is an answer with only the
-- closing tag (a server that put the opening one in the prompt), which
-- could be one that writes about the tag. Thinking that never closes (cut
-- off at the length limit) is all there is, so nothing is left. OpenAI's
-- own models never write the tags, so their answers are as they were.
function xtaWithoutThinking pText
   local tAt
   if not (word 1 of pText begins with "<think>") then
      return pText
   end if
   put offset("</think>", pText) into tAt
   if tAt is 0 then
      return empty
   end if
   put char tAt + the number of chars of "</think>" to -1 of pText into pText
   repeat while pText is not empty and char 1 of pText is in (return & numToChar(13) & space & tab)
      delete char 1 of pText
   end repeat
   return pText
end xtaWithoutThinking

-- The local servers the Settings offer: one per line, a name, a tab and
-- the base URL their server listens on
function xtaLocalServers
   return "LM Studio" & tab & kLMStudioBaseUrl & return & "Ollama" & tab & kOllamaBaseUrl & return & \
         "llama.cpp" & tab & kLlamaCppBaseUrl & return & "Jan" & tab & kJanBaseUrl & return & \
         "vLLM" & tab & kVllmBaseUrl & return & "KoboldCpp" & tab & kKoboldCppBaseUrl
end xtaLocalServers

-- The online services the Settings offer that speak OpenAI's API, each
-- with a key of its own: one per line, a name, a tab, the base URL, a tab
-- and the page where the user makes a key. Several have a free tier, and
-- several run open models (Llama, Qwen, DeepSeek, Mistral, Gemma).
function xtaOnlineServices
   return "OpenRouter" & tab & "https://openrouter.ai/api/v1" & tab & "https://openrouter.ai/keys" & return & \
         "Groq" & tab & "https://api.groq.com/openai/v1" & tab & "https://console.groq.com/keys" & return & \
         "Google Gemini" & tab & "https://generativelanguage.googleapis.com/v1beta/openai" & tab & "https://aistudio.google.com/apikey" & return & \
         "DeepSeek" & tab & "https://api.deepseek.com/v1" & tab & "https://platform.deepseek.com/api_keys" & return & \
         "Mistral" & tab & "https://api.mistral.ai/v1" & tab & "https://console.mistral.ai/api-keys" & return & \
         "Cerebras" & tab & "https://api.cerebras.ai/v1" & tab & "https://cloud.cerebras.ai" & return & \
         "Together AI" & tab & "https://api.together.xyz/v1" & tab & "https://api.together.ai/settings/api-keys" & return & \
         "Fireworks AI" & tab & "https://api.fireworks.ai/inference/v1" & tab & "https://fireworks.ai/account/api-keys" & return & \
         "Hugging Face" & tab & "https://router.huggingface.co/v1" & tab & "https://huggingface.co/settings/tokens" & return & \
         "xAI" & tab & "https://api.x.ai/v1" & tab & "https://console.x.ai"
end xtaOnlineServices

-- What to try when a server of the user's own (pBaseUrl, not empty) did
-- not answer, or answered with pError: empty when there is nothing to
-- add. Local models are loaded with a short context (LM Studio's is 4096
-- tokens unless the user changes it), and the guide alone is longer, so
-- the server refuses the request; and a server that was never started
-- refuses the connection. The words never say "tool": xtaToolsRefused
-- takes an error that does for a server without them.
function xtaLocalServerHint pBaseUrl, pStatus, pError
   if word 1 to -1 of pBaseUrl is empty then
      return empty
   end if
   if pError contains "context" or pError contains "n_ctx" or pError contains "tokens to keep" then
      return "The model's context is too short for the assistant's guide. Load it with a longer one (in LM Studio, Context Length, 16000 or more, or set Context length in the Settings: LM Studio 0.4 and later then load the model with it), or tick Short guide in the Settings."
   end if
   if pStatus is empty and pError contains "could not be reached" then
      if the platform is "HTML5" then
         return "Is the server running? LM Studio starts it on its Developer tab; in the web IDE, turn on its Enable CORS setting too."
      end if
      return "Is the server running? LM Studio starts it on its Developer tab (or lms server start); Ollama, when it is open."
   end if
   return empty
end xtaLocalServerHint

--------------------------------------------------------------------------------
-- The context a local model is loaded with
--
-- OpenAI's API has no way to say how long a context a request needs: the
-- server loads a model with a context of its own (LM Studio 4096 or 8192
-- unless the user changes it), and the assistant's guide alone is longer,
-- so the request is refused. LM Studio 0.4 and later have an API of their
-- own beside OpenAI's, at <server>/api/v1, which lists the models with the
-- context each is loaded with (GET /api/v1/models) and loads one with the
-- context it is given (POST /api/v1/models/load, context_length). When the
-- user sets a context length (xtaAsk's "contextLength"), a request to a
-- server of their own first makes sure the model is loaded with at least
-- that much (xtaEnsureContext): nothing is done when it is, and nothing is
-- asked when the setting is empty, so a request goes exactly as before.
-- Ollama, llama.cpp and the others take the context only when they start
-- (Ollama's OLLAMA_CONTEXT_LENGTH, llama.cpp's -c), and their servers have
-- no such list, so nothing changes for them.

-- The server of a base URL that speaks LM Studio's own API: the base URL
-- without its /v1, for a plain http:// one (a server on this computer or
-- the user's network); empty for any other, so an online service is never
-- asked
function xtaLocalServerRoot pBaseUrl
   put word 1 to -1 of pBaseUrl into pBaseUrl
   if not (pBaseUrl begins with "http://") then
      return empty
   end if
   repeat while pBaseUrl ends with "/"
      delete char -1 of pBaseUrl
   end repeat
   if not (pBaseUrl ends with "/v1") then
      return empty
   end if
   delete char -3 to -1 of pBaseUrl
   if the number of chars of pBaseUrl <= the number of chars of "http://" then
      return empty
   end if
   return pBaseUrl
end xtaLocalServerRoot

-- What to do so that pModel is loaded with a context of pWanted tokens,
-- from pBody, LM Studio's answer to GET /api/v1/models: an array with
-- "action", one of
--    "none"    it is loaded with at least that much (or pWanted is no
--              number of tokens)
--    "load"    it is not loaded: load it with "context" tokens
--    "reload"  it is loaded with less: unload the instances in "unload"
--              (one per line), then load it with "context" tokens
--    "instance" pModel is the name of a loaded copy (an instance) that
--              has less, and not the model's own name: leave it loaded
--    "unknown" the answer is not LM Studio's list, or the model is not in it
-- and "loaded", the most context it is loaded with now (empty when it is
-- not), and "key", the model's own name. "context" is pWanted, or the
-- model's own most when it takes less.
-- An entry is pModel's when its key, one of its variants or one of its
-- instances is pModel; its instances that are pModel, when it has any,
-- are the ones that count, since the request names that one.
-- LM Studio loads a model by the model's name (its key, or a variant's)
-- and names the copy it makes itself: "<key>", "<key>:2" for a second
-- one, or what the user called it in LM Studio. A request can name such
-- a copy, and so can the Settings. A copy that is not called as the
-- model is could not be had back under its name once unloaded (the load
-- takes no name for it), and the model the user was using would be gone,
-- with the request still naming it: such a copy is never unloaded.
function xtaContextPlan pBody, pModel, pWanted
   local tPlan, tDoc, tError, tModels, tIndex, tEntry, tFound, tInstances, tCount
   local tVariants, tItem, tId, tMine, tLoaded, tMost, tContext, tSmaller, tKey, tByName
   put "unknown" into tPlan["action"]
   if not (pWanted is an integer and pWanted > 0) then
      put "none" into tPlan["action"]
      return tPlan
   end if
   put word 1 to -1 of pModel into pModel
   if pModel is empty then
      return tPlan
   end if
   try
      put xtaJsonParse(pBody) into tDoc
   catch tError
      return tPlan
   end try
   put xtaJsonMember(tDoc, "models") into tModels
   if xtaJsonType(tModels) is not "array" then
      return tPlan
   end if
   repeat with tIndex = 1 to xtaJsonCount(tModels)
      put xtaJsonItem(tModels, tIndex) into tEntry
      put xtaJsonText(xtaJsonMember(tEntry, "key")) into tKey
      put tKey is pModel into tFound
      put xtaJsonMember(tEntry, "variants") into tVariants
      repeat with tItem = 1 to xtaJsonCount(tVariants)
         if xtaJsonText(xtaJsonItem(tVariants, tItem)) is pModel then
            put true into tFound
         end if
      end repeat
      -- (so far by the model's own name, or a variant's)
      put tFound into tByName
      put xtaJsonMember(tEntry, "loaded_instances") into tInstances
      put empty into tMine
      repeat with tItem = 1 to xtaJsonCount(tInstances)
         if xtaJsonText(xtaJsonGet(tInstances, tItem & "/id")) is pModel then
            put tItem & return after tMine
         end if
      end repeat
      if tMine is not empty then
         put true into tFound
      end if
      if tFound then
         exit repeat
      end if
   end repeat
   if not tFound then
      return tPlan
   end if
   -- The instances that count: pModel's own, else all of the entry's
   if tMine is empty then
      repeat with tItem = 1 to xtaJsonCount(tInstances)
         put tItem & return after tMine
      end repeat
   end if
   put pWanted into tContext
   put xtaJsonText(xtaJsonMember(tEntry, "max_context_length")) into tMost
   if tMost is an integer and tMost > 0 and tMost < tContext then
      put tMost into tContext
   end if
   put tContext into tPlan["context"]
   put tKey into tPlan["key"]
   put 0 into tCount
   repeat for each line tItem in tMine
      put xtaJsonText(xtaJsonGet(tInstances, tItem & "/config/context_length")) into tLoaded
      if not (tLoaded is an integer) then
         put 0 into tLoaded
      end if
      if tPlan["loaded"] is empty or tLoaded > tPlan["loaded"] then
         put tLoaded into tPlan["loaded"]
      end if
      if tLoaded < tContext then
         put xtaJsonText(xtaJsonGet(tInstances, tItem & "/id")) into tId
         if tId is not empty then
            put tId & return after tSmaller
         end if
      end if
      add 1 to tCount
   end repeat
   if tCount is 0 then
      put "load" into tPlan["action"]
   else if tPlan["loaded"] >= tContext then
      put "none" into tPlan["action"]
   else if not tByName then
      put "instance" into tPlan["action"]
   else
      put "reload" into tPlan["action"]
      delete char -1 of tSmaller
      put tSmaller into tPlan["unload"]
   end if
   return tPlan
end xtaContextPlan

-- Makes sure the model of pSettings ("provider", "baseUrl", "key",
-- "model" and "contextLength") is loaded with a context of at least
-- "contextLength" tokens, in a server that speaks LM Studio's own API
-- (above). Returns an array: "action", what xtaContextPlan said and was
-- done ("none" when nothing was asked: the setting is empty, the provider
-- Anthropic, or the base URL not a server of the user's own); "context",
-- the context it was loaded with; and "error", in words for the user, when
-- the model could not be loaded with it. A server that does not answer
-- the list as LM Studio does is left as it is, and so is a model chosen
-- by the name of a loaded copy that has less ("instance": its "error"
-- says which name to choose instead).
function xtaEnsureContext pSettings
   local tResult, tRoot, tHeaders, tAnswer, tPlan, tId, tError, tBody, tModel
   put "none" into tResult["action"]
   if pSettings["provider"] is not "openai" then
      return tResult
   end if
   if not (pSettings["contextLength"] is an integer and pSettings["contextLength"] > 0) then
      return tResult
   end if
   put xtaLocalServerRoot(pSettings["baseUrl"]) into tRoot
   put word 1 to -1 of pSettings["model"] into tModel
   if tRoot is empty or tModel is empty then
      return tResult
   end if
   try
      put xtaRequestHeaders("openai", pSettings["key"]) into tHeaders
   catch tError
      return tResult
   end try
   put xtaHttpGet(tRoot & "/api/v1/models", tHeaders, kContextAskSeconds) into tAnswer
   if tAnswer["status"] is not 200 then
      put "unknown" into tResult["action"]
      return tResult
   end if
   put xtaContextPlan(tAnswer["body"], tModel, pSettings["contextLength"]) into tPlan
   put tPlan["action"] into tResult["action"]
   put tPlan["context"] into tResult["context"]
   if tPlan["action"] is "instance" then
      put tModel && "is loaded with a context of" && tPlan["loaded"] && "tokens, and it was left as it is:" && \
            "that is the name of a loaded copy, and the server loads a model only by the model's own name." && \
            "Choose" && tPlan["key"] && "in the Settings, and it is loaded with a context of" && tPlan["context"] && "tokens." into tResult["error"]
      return tResult
   end if
   if tPlan["action"] is not "load" and tPlan["action"] is not "reload" then
      return tResult
   end if
   -- An instance with less goes first: two of one model would leave which
   -- one answers to its name to the server
   repeat for each line tId in tPlan["unload"]
      put xtaHttpPost(tRoot & "/api/v1/models/unload", tHeaders, \
            "{" & xtaJsonPair("instance_id", xtaJsonString(tId)) & "}", kContextLoadSeconds) into tAnswer
   end repeat
   put "{" & xtaJsonPair("model", xtaJsonString(tModel)) & comma & \
         xtaJsonPair("context_length", tPlan["context"] + 0) & "}" into tBody
   put xtaHttpPost(tRoot & "/api/v1/models/load", tHeaders, tBody, kContextLoadSeconds) into tAnswer
   put empty into tHeaders
   if tAnswer["status"] is 200 then
      return tResult
   end if
   if tAnswer["status"] is empty then
      put tAnswer["error"] into tError
   else
      put xtaApiError("openai", tAnswer["status"], tAnswer["body"], xtaContextDoc(tAnswer["body"])) into tError
   end if
   put "The server could not load" && tModel && "with a context of" && tPlan["context"] && "tokens:" && line 1 to -1 of tError into tResult["error"]
   return tResult
end xtaEnsureContext

private function xtaContextDoc pBody
   local tDoc, tError
   try
      put xtaJsonParse(pBody) into tDoc
   catch tError
      put empty into tDoc
   end try
   return tDoc
end xtaContextDoc

-- The arguments of a call as JSON text, from their parsed value in pBody:
-- an object exactly as it was sent, anything else as no arguments
private function xtaCallInput pBody, pNode
   if xtaJsonType(pNode) is "object" then
      return xtaJsonRaw(pBody, pNode)
   end if
   return "{}"
end xtaCallInput

-- Why an answer is not a success, in words for the user, or empty when it
-- is one. The providers put their reason in error/message.
private function xtaApiError pProvider, pStatus, pBody, pDoc
   local tMessage, tError
   if pStatus is empty then
      return "No answer came from the server."
   end if
   put xtaJsonText(xtaJsonGet(pDoc, "error/message")) into tMessage
   if tMessage is empty then
      -- Some OpenAI-compatible servers send the error as a plain string.
      put xtaJsonText(xtaJsonMember(pDoc, "error")) into tMessage
   end if
   if pStatus is 200 and tMessage is empty and xtaJsonType(pDoc) is "object" then
      return empty
   end if
   if pStatus is 200 and tMessage is empty then
      return "The answer was not JSON:" && xtaFirstLine(pBody)
   end if

   switch pStatus
      case 401
         put "The provider did not accept the API key." into tError
         break
      case 403
         put "The provider refused the request (403)." into tError
         break
      case 404
         put "The provider has no such address or model (404). Check the base URL and the model." into tError
         break
      case 429
         put "The provider says there were too many requests, or the account has run out of credit (429)." into tError
         break
      case 529
         put "The provider is overloaded (529). Try again in a moment." into tError
         break
      default
         if pStatus is 200 then
            put "The provider answered with an error." into tError
         else
            put "The provider answered with an error (" & pStatus & ")." into tError
         end if
         break
   end switch
   if tMessage is not empty then
      put return & tMessage after tError
   else if pBody is not empty then
      put return & xtaFirstLine(pBody) after tError
   end if
   return tError
end xtaApiError

private function xtaFirstLine pText
   local tLine
   put line 1 of pText into tLine
   if the number of chars of tLine > 200 then
      put char 1 to 200 of tLine & "..." into tLine
   end if
   return tLine
end xtaFirstLine

-- The model names in an answer to xtaModelsUrl: an array with "models",
-- one per line in the provider's order, and "default", the one to use when
-- the user has chosen none (xtaDefaultModel); or with "error" when there
-- are none. And "info", by name, what the list says of each model
-- (xtaModelInfo).
function xtaParseModels pProvider, pStatus, pBody
   local tDoc, tError, tData, tIndex, tIds, tId, tCreated, tResult
   put xtaWithoutMark(pBody) into pBody
   try
      put xtaJsonParse(pBody) into tDoc
   catch tError
      put empty into tDoc
   end try
   put xtaApiError(pProvider, pStatus, pBody, tDoc) into tError
   if tError is not empty then
      put tError into tResult["error"]
      return tResult
   end if
   put xtaJsonMember(tDoc, "data") into tData
   repeat with tIndex = 1 to xtaJsonCount(tData)
      put xtaJsonText(xtaJsonGet(tData, tIndex & "/id")) into tId
      if tId is empty or return is in tId then
         next repeat
      end if
      if tIds is not empty then
         put return after tIds
      end if
      put tId after tIds
      -- OpenAI's list gives when each model was made, in seconds
      put xtaJsonText(xtaJsonGet(tData, tIndex & "/created")) into tCreated[tId]
      put xtaModelInfo(xtaJsonItem(tData, tIndex)) into tResult["info"][tId]
   end repeat
   if tIds is empty then
      put "The provider listed no models." into tResult["error"]
      return tResult
   end if
   put tIds into tResult["models"]
   put xtaDefaultModel(pProvider, tIds, tCreated) into tResult["default"]
   return tResult
end xtaParseModels

-- What a provider's list says of one model (pEntry, its entry), as far
-- as it says: "created" (when it was made: Anthropic's date, OpenAI's
-- seconds), "name" (the name to show), "maxInput" (how many tokens a
-- request to it can hold) and "maxOutput" (the longest answer), and for
-- Anthropic's models what they take: "effortKnown" true when the list
-- says, with "effort", the efforts it takes by items; and "adaptive",
-- whether it thinks as much as a question needs.
private function xtaModelInfo pEntry
   local tInfo, tLevel, tEffort
   put xtaJsonText(xtaJsonMember(pEntry, "created_at")) into tInfo["created"]
   if tInfo["created"] is empty then
      put xtaJsonText(xtaJsonMember(pEntry, "created")) into tInfo["created"]
   end if
   put xtaJsonText(xtaJsonMember(pEntry, "display_name")) into tInfo["name"]
   put xtaJsonText(xtaJsonMember(pEntry, "max_input_tokens")) into tInfo["maxInput"]
   put xtaJsonText(xtaJsonMember(pEntry, "max_tokens")) into tInfo["maxOutput"]
   if xtaJsonType(xtaJsonGet(pEntry, "capabilities/effort")) is "object" then
      put true into tInfo["effortKnown"]
      repeat for each item tLevel in kEffortLevels
         if xtaJsonText(xtaJsonGet(pEntry, "capabilities/effort/" & tLevel & "/supported")) is "true" then
            put tLevel & comma after tEffort
         end if
      end repeat
      delete the last char of tEffort
      put tEffort into tInfo["effort"]
   end if
   if xtaJsonType(xtaJsonGet(pEntry, "capabilities/thinking")) is "object" then
      put (xtaJsonText(xtaJsonGet(pEntry, "capabilities/thinking/types/adaptive/supported")) is "true") into tInfo["adaptive"]
   end if
   return tInfo
end xtaModelInfo

-- The model to use when the user has chosen none, from the provider's list
-- (pIds, one per line in the provider's order; pCreated, when the provider
-- gives it, when each was made, by name). Families before names, which
-- change: Anthropic lists its newest models first, and the newest Sonnet
-- writes code well for less than Opus costs. OpenAI's list is in no order
-- and mixes in models that do not chat (embeddings, speech, images), so
-- the first of its suggested models it lists (xtaSuggestedModels), else
-- the newest whose name is just "gpt-" and a version (gpt-4o, gpt-5.1).
-- Otherwise, and for a local server, the first one listed that is not
-- for embeddings.
function xtaDefaultModel pProvider, pIds, pCreated
   local tId, tBest, tBestCreated
   switch pProvider
      case "anthropic"
         repeat for each line tId in pIds
            if tId contains "sonnet" then
               return tId
            end if
         end repeat
         break
      case "openai"
         repeat for each line tId in xtaSuggestedModels(pProvider)
            if tId is among the lines of pIds then
               return tId
            end if
         end repeat
         repeat for each line tId in pIds
            if not matchText(tId, "^gpt-[0-9]+(\.[0-9]+)?o?$") then
               next repeat
            end if
            if tBest is empty then
               put tId into tBest
               put pCreated[tId] into tBestCreated
            else if pCreated[tId] is a number and (tBestCreated is not a number or pCreated[tId] > tBestCreated) then
               put tId into tBest
               put pCreated[tId] into tBestCreated
            end if
         end repeat
         if tBest is not empty then
            return tBest
         end if
         break
   end switch
   -- A local server lists the models it has downloaded, which may include
   -- one that only makes embeddings (LM Studio comes with one) and cannot
   -- chat: the first that can
   repeat for each line tId in pIds
      if not (tId contains "embed") then
         return tId
      end if
   end repeat
   return line 1 of pIds
end xtaDefaultModel

-- The provider's current recommendations (December 2026), one per line, the
-- one to begin with first: Anthropic's Sonnet for its balance of speed,
-- cost and code, then Opus, Haiku and Fable; OpenAI's balanced model, then
-- its flagship and its smallest. The model menu offers them before the
-- provider's list has come; they are not checked against the account.
function xtaSuggestedModels pProvider
   switch pProvider
      case "anthropic"
         return "claude-sonnet-5-6" & return & "claude-opus-5-6" & return & \
               "claude-haiku-5-5" & return & "claude-fable-5-2"
      case "openai"
         return "gpt-6.1-sol" & return & "gpt-6-astra" & return & "gpt-6-luna"
   end switch
   return empty
end xtaSuggestedModels

-- The lines of the model menu: the suggested models the provider listed
-- (all of them before its list has come, when pIds is empty), then the
-- rest of its list in alphabetical order. For a local server (none of the
-- suggestions listed) that is its list, sorted.
-- Anthropic's list is ordered by what it says itself, so that the menu is
-- right when the suggestions here have grown old: Claude's models family
-- by family (Sonnet, Opus, Haiku, Fable, Mythos: the order of the
-- suggestions), the newest of a family first, by when the list says each
-- was made (pInfo, as xtaParseModels gives it) and else in the list's
-- order, which is newest first; then what else it lists, sorted.
function xtaModelMenu pProvider, pIds, pInfo
   local tMenu, tId, tRest, tRows, tRank, tRow
   if pIds is empty then
      return xtaSuggestedModels(pProvider)
   end if
   if pProvider is "anthropic" then
      repeat for each line tId in pIds
         put xtaClaudeFamily(tId) into tRank
         if tRank > 0 then
            put tRank & tab & pInfo[tId]["created"] & tab & tId & return after tRows
         end if
      end repeat
   end if
   if tRows is not empty then
      delete the last char of tRows
      set the itemDelimiter to tab
      -- (a sort keeps the order of lines that are equal to it)
      sort lines of tRows descending by item 2 of each
      sort lines of tRows ascending numeric by item 1 of each
      repeat for each line tRow in tRows
         if item 3 of tRow is not among the lines of tMenu then
            put item 3 of tRow & return after tMenu
         end if
      end repeat
      repeat for each line tId in pIds
         if tId is not empty and tId is not among the lines of tMenu and tId is not among the lines of tRest then
            put tId & return after tRest
         end if
      end repeat
      sort lines of tRest
      put tRest after tMenu
      delete the last char of tMenu
      return tMenu
   end if
   repeat for each line tId in xtaSuggestedModels(pProvider)
      if tId is among the lines of pIds then
         put tId & return after tMenu
      end if
   end repeat
   repeat for each line tId in pIds
      if tId is not empty and tId is not among the lines of tMenu then
         put tId & return after tRest
      end if
   end repeat
   sort lines of tRest
   put tRest after tMenu
   delete the last char of tMenu
   return tMenu
end xtaModelMenu

-- Which of Claude's families a model is of, by its name, as a number in
-- the order of the suggestions (Sonnet 1, Opus 2, Haiku 3, Fable 4, Mythos
-- 5); 0 for a model that is of none
private function xtaClaudeFamily pId
   local tFamily, tRank
   if not (pId contains "claude") then
      return 0
   end if
   put 0 into tRank
   repeat for each item tFamily in "sonnet,opus,haiku,fable,mythos"
      add 1 to tRank
      if pId contains tFamily then
         return tRank
      end if
   end repeat
   return 0
end xtaClaudeFamily

--------------------------------------------------------------------------------
-- HTTP
--
-- One request at a time, through libURL (the engine's "post" and "get"),
-- which waits for the answer while the IDE keeps handling events. The
-- httpHeaders and the socketTimeoutInterval are global, and the
-- httpHeaders carry the key. libURL copies them for a request as the
-- request begins, before it first waits, so they are put back at once, by
-- a message the engine delivers before any other (xtaHttpHold): no request
-- that another script starts while this one waits carries the key. They
-- used to stay set until the answer came, ten minutes or more, and a
-- "load url" of any stack in that time took the key to its own server.
-- (libURLSetCustomHTTPHeaders would carry it no better: it is one slot
-- for all of libURL, taken by whichever request is written next, after
-- the wait for the server's address, so another script's request could
-- take all of it; and it replaces the whole head of the request, the
-- step an HTTPS proxy needs too.) The socketTimeoutInterval is read by
-- the engine every time libURL reads from the server, so it stays set
-- until the answer has come. Returns an array: status (the HTTP status,
-- or empty when no answer came), body (the answer as text), headers (the
-- head of the answer, when libURL has it), error (why there was no answer)
-- and stopped (true when xtaHttpCancel ended the request).

-- While the httpHeaders hold a request's headers: what they held before,
-- and the pending message that puts it back (xtaHttpRestore)
local sHttpSaved, sHttpRestore
-- The address of the request that is waiting for its answer (empty when
-- none is), whether xtaHttpCancel ended it, and whether it ended any
-- request since xtaAsk began
local sHttpUrl, sHttpCancelled, sHttpStopAsked
-- The headers of the request that is waiting for its answer, and the
-- pending message that takes them out of libURL's record of the request
-- meanwhile (xtaHttpForgetWaiting)
local sHttpWaiting, sHttpForgetting

function xtaHttpPost pUrl, pHeaders, pBody, pTimeout
   return xtaHttp("post", pUrl, pHeaders, pBody, pTimeout)
end xtaHttpPost

function xtaHttpGet pUrl, pHeaders, pTimeout
   return xtaHttp("get", pUrl, pHeaders, empty, pTimeout)
end xtaHttpGet

-- pTimeout: how many seconds the request may go without data, or empty
-- for kRequestTimeoutMilliseconds. pSentOn is true for the one more
-- request a "get" makes when the server sent it on (xtaSentOnTo)
private function xtaHttp pMethod, pUrl, pHeaders, pBody, pTimeout, pSentOn
   local tOldTimeout, tData, tResult, tError, tAnswer, tOuterUrl, tOuterCancelled, tCancelled, tOuterWaiting, tThere
   put the socketTimeoutInterval into tOldTimeout
   -- (a request made while another waits is refused by libURL at once: the
   -- one that waits is still the one that xtaHttpCancel ends)
   put sHttpUrl into tOuterUrl
   put sHttpCancelled into tOuterCancelled
   put word 1 to -1 of pUrl into sHttpUrl
   put false into sHttpCancelled
   put sHttpWaiting into tOuterWaiting
   put pHeaders into sHttpWaiting
   if sHttpForgetting is empty then
      send "xtaHttpForgetWaiting" to me in 200 milliseconds
      put the result into sHttpForgetting
   end if
   xtaHttpHold pHeaders
   if pTimeout is an integer and pTimeout > 0 then
      set the socketTimeoutInterval to pTimeout * 1000
   else
      set the socketTimeoutInterval to kRequestTimeoutMilliseconds
   end if
   try
      if pMethod is "post" then
         post textEncode(pBody, "UTF-8") to url pUrl
      else
         get url pUrl
      end if
      put it into tData
      put the result into tResult
   catch tError
      put "error" && tError into tResult
   end try
   -- (for a request that ended before it ever waited)
   xtaHttpRestore
   set the socketTimeoutInterval to tOldTimeout
   xtaHttpForget pHeaders
   put tOuterWaiting into sHttpWaiting
   if sHttpWaiting is empty and sHttpForgetting is not empty then
      cancel sHttpForgetting
      put empty into sHttpForgetting
   end if
   put (sHttpCancelled is true) into tCancelled
   put tOuterUrl into sHttpUrl
   put tOuterCancelled into sHttpCancelled

   -- Sent on to another address of the same server: asked again there, as
   -- the first time, key and all. Once only: when that address sends the
   -- request on too, the key goes no further.
   if pMethod is "get" and pSentOn is not true and not tCancelled then
      put xtaSentOnTo(pUrl, tResult) into tThere
      if tThere is not empty then
         return xtaHttp(pMethod, tThere, pHeaders, empty, pTimeout, true)
      end if
   end if

   -- libURL leaves the result empty for a success; an HTTP error answer
   -- gives "error <status> <reason>" with the answer's body in "it".
   -- Anything else means no answer came.
   if tResult is empty then
      put 200 into tAnswer["status"]
   else if word 1 of tResult is "error" and word 2 of tResult is an integer \
         and the number of chars of word 2 of tResult is 3 then
      put word 2 of tResult into tAnswer["status"]
   else
      put empty into tAnswer["status"]
      if tCancelled then
         put true into tAnswer["stopped"]
         put "The request was stopped." into tAnswer["error"]
      else if tResult contains "timeout" then
         put "The server did not answer in time." into tAnswer["error"]
      else if tResult contains "Previous request not completed" then
         -- libURL waits for one answer at a time: another script's "get
         -- url" or "post", or a request of the assistant's own, is waiting
         put "The IDE is still waiting for the answer to another request to the web, and it can wait for only one at a time. Try again when that one is done." into tAnswer["error"]
      else if word 2 to 3 of tResult is "Redirect failed" then
         -- libURL follows a redirect with a request of its own, which goes
         -- with the user's headers and not with the key ("error Redirect
         -- failed <address> - <why>")
         put "The server sent the request on to another address," && word 4 of tResult & ", where it failed. The API key is not sent on to another address: if that address is right, change the base URL in the settings to match it." into tAnswer["error"]
      else
         put "The server could not be reached:" && line 1 of tResult into tAnswer["error"]
      end if
      return tAnswer
   end if
   try
      put textDecode(tData, "UTF-8") into tAnswer["body"]
   catch tError
      put tData into tAnswer["body"]
   end try
   put xtaHttpAnswerHead(tAnswer["status"]) into tAnswer["headers"]
   return tAnswer
end xtaHttp

-- Where the server sent the request for pUrl on to, when that is another
-- address of the same server (the same scheme, host and port), which is
-- to be asked with the key as pUrl was; empty when the request was not
-- sent on, and when it was to any other address: the key never goes there.
-- pResult is what libURL said. It follows the server with a request of its
-- own, which has no key, and gives the address when that fails ("error
-- Redirect failed <address> - <why>"); an answer without the key is as
-- good as any. A 308 it does not follow: the address is then in the head
-- of the answer. (Up to 0.2.9 libURL's own request had the key, for
-- whatever address the server named.)
private function xtaSentOnTo pUrl, pResult
   local tThere, tServer, tRoot
   if word 1 to 3 of pResult is "error Redirect failed" then
      put word 4 of pResult into tThere
   else if word 1 to 2 of pResult is "error 308" then
      put word 1 of xtaHeaderValue(xtaHttpAnswerHead(308), "Location") into tThere
   end if
   put xtaServerOf(pUrl) into tServer
   if tThere is empty or tServer is empty then
      return empty
   end if
   -- (a path alone is on the server that said it)
   if char 1 of tThere is "/" and char 2 of tThere is not "/" and matchText(pUrl, "^([^:/]+://[^/]+)", tRoot) then
      return tRoot & tThere
   end if
   if xtaServerOf(tThere) is tServer then
      return tThere
   end if
   return empty
end xtaSentOnTo

-- The scheme, the host and the port of a URL as one text to compare
-- ("https://api.example.com:443"); empty for one that is not written
-- plainly, as with a user's name in it, where another reader could see
-- another host
private function xtaServerOf pUrl
   local tScheme, tHost, tPort
   if not matchText(toLower(pUrl), "^(https?)://([a-z0-9._-]+)(:[0-9]+)?(/.*)?$", tScheme, tHost, tPort) then
      return empty
   end if
   if tPort is empty then
      if tScheme is "https" then
         put ":443" into tPort
      else
         put ":80" into tPort
      end if
   end if
   return tScheme & "://" & tHost & tPort
end xtaServerOf

-- The head of the answer that just came with pStatus, as libURL keeps it
-- (the status line, then the headers); empty where libURL keeps none, or
-- when what it keeps is the head of another answer
private function xtaHttpAnswerHead pStatus
   local tHead, tError
   try
      put libURLLastRHHeaders() into tHead
   catch tError
      return empty
   end try
   if word 2 of line 1 of tHead is not pStatus then
      return empty
   end if
   return tHead
end xtaHttpAnswerHead

-- Ends the request that is waiting for its answer, for Stop: libURL closes
-- its connection and the request returns at once, "stopped". True when
-- libURL was asked to; false when no request is waiting, or libURL has no
-- way to end one (Stop then takes effect when the answer has come, as
-- before). Asked while the connection is still being made, libURL does
-- nothing yet: it can be asked again. A request whose answer comes as a
-- stream is not libURL's, and is always ended at once.
function xtaHttpCancel
   local tError, tEnded
   put false into tEnded
   try
      put xtaStreamCancel() into tEnded
   catch tError
      -- (no such library: xtaAskStreamed)
   end try
   if tEnded is true then
      put true into sHttpStopAsked
      return true
   end if
   if sHttpUrl is empty then
      return false
   end if
   try
      ulCancelRequest sHttpUrl
   catch tError
      return false
   end try
   put true into sHttpCancelled
   put true into sHttpStopAsked
   return true
end xtaHttpCancel

-- Sets the httpHeaders to pHeaders for the request that begins next, and
-- queues the message that puts back what they held. The message is due a
-- day ago, so it is the first the engine delivers when libURL first waits,
-- ahead of anything another script has pending; by then libURL has copied
-- the headers for this request.
private command xtaHttpHold pHeaders
   local tError
   if sHttpRestore is empty then
      put the httpHeaders into sHttpSaved
   else
      -- (the last request's message has not run: what was saved then is
      -- still what to put back)
      cancel sHttpRestore
   end if
   set the httpHeaders to pHeaders
   try
      send "xtaHttpRestore" to me in -86400 seconds
      put the result into sHttpRestore
   catch tError
      -- (an engine that takes no time in the past)
      send "xtaHttpRestore" to me in 0 milliseconds
      put the result into sHttpRestore
   end try
end xtaHttpHold

-- Puts back what the httpHeaders held before a request: the message of
-- xtaHttpHold, and called when a request has ended. Once they are put
-- back, it does nothing: what another script set during the wait stays.
on xtaHttpRestore
   if sHttpRestore is empty then
      exit xtaHttpRestore
   end if
   cancel sHttpRestore
   put empty into sHttpRestore
   set the httpHeaders to sHttpSaved
   put empty into sHttpSaved
end xtaHttpRestore

-- libURL keeps the head of the last request it wrote, which any script can
-- read with libURLLastHTTPHeaders(). When that is still a request of
-- pHeaders, takes out of it every line of pHeaders but the ones known to
-- hold nothing of the user's (so a header added later is taken out too).
-- Where libURL has no such record, or no way to change it, nothing is done.
private command xtaHttpForget pHeaders
   local tSecret, tLine, tName, tLast, tKept, tFound, tError
   set the itemDelimiter to ":"
   repeat for each line tLine in pHeaders
      put word 1 to -1 of item 1 of tLine into tName
      if tName is empty or tName is among the items of "Content-Type:Accept:Connection:anthropic-version:anthropic-beta" then
         next repeat
      end if
      put true into tSecret[word 1 to -1 of tLine]
   end repeat
   if the number of elements of tSecret is 0 then
      exit xtaHttpForget
   end if
   try
      put libURLLastHTTPHeaders() into tLast
   catch tError
      exit xtaHttpForget
   end try
   put false into tFound
   repeat for each line tLine in tLast
      if tSecret[word 1 to -1 of tLine] is true then
         put true into tFound
      else
         put tLine & return after tKept
      end if
   end repeat
   if not tFound then
      exit xtaHttpForget
   end if
   delete the last char of tKept
   try
      ulExtSetLastHTTPHeaders tKept
   catch tError
   end try
   try
      -- (a libURL without that handler keeps the record in this property)
      if libURLLastHTTPHeaders() is not tKept then
         set the lastHTTPHeaders of stack "revLibURL" to tKept
      end if
   catch tError
   end try
end xtaHttpForget

-- libURL writes that record when it writes the request, and the answer
-- can be minutes away: all that time any script could read the key there.
-- While a request waits for its answer, this message looks five times a
-- second and takes out of the record what xtaHttpForget takes out when
-- the answer has come. (It goes on looking until then, so that a request
-- libURL had to write a second time is covered too.)
on xtaHttpForgetWaiting
   put empty into sHttpForgetting
   if sHttpWaiting is empty then
      exit xtaHttpForgetWaiting
   end if
   xtaHttpForget sHttpWaiting
   send "xtaHttpForgetWaiting" to me in 200 milliseconds
   put the result into sHttpForgetting
end xtaHttpForgetWaiting

-- How many seconds a request may go without data: pTimeout when the user
-- set it; otherwise kRequestTimeoutMilliseconds, or longer for a request
-- that gives its answer pMaxTokens of room, since a (non-streamed) answer
-- arrives whole when the model is done (kTokensAnHour), up to an hour. (A
-- streamed one may be as long without a word: some servers say nothing
-- while the model thinks.)
function xtaRequestWait pTimeout, pMaxTokens
   local tWait
   if pTimeout is an integer and pTimeout > 0 then
      return pTimeout
   end if
   put kRequestTimeoutMilliseconds div 1000 into tWait
   if pMaxTokens is an integer and pMaxTokens > 0 then
      put max(tWait, min(3600, (pMaxTokens * 3600 + kTokensAnHour - 1) div kTokensAnHour)) into tWait
   end if
   return tWait
end xtaRequestWait

-- One round trip: sends the conversation and returns what xtaParseReply
-- does. pSettings has "provider", "baseUrl", "key", "model", "maxTokens",
-- "timeout" (seconds) and "contextLength" (the last three may be empty);
-- pTools, when given, are the tools the model may ask for
-- (xtaRequestBody). With a context length, a server of the user's own
-- that speaks LM Studio's API first loads the model with at least that
-- much (xtaEnsureContext); without one, nothing is asked but the request.
-- With "stream" true, the answer is asked for as it is written, where that
-- can be done (xtaAskStreamed), and "tell" says who is told what there is
-- of it (as xtaStreamPost's pTell). An answer that ended before it was
-- whole then leaves what was written: beside the "error", "written" is its
-- text, "thinking" the summary of the thinking before it, and "lost" is
-- true when the connection ended first.
function xtaAsk pSettings, pSystem, pTurns, pTools
   local tProvider, tHeaders, tBody, tAnswer, tReply, tError, tTokensName, tContext, tUrl, tWait
   put pSettings["provider"] into tProvider
   put false into sHttpStopAsked
   put xtaEnsureContext(pSettings) into tContext
   if sHttpStopAsked is true then
      -- Stopped while the model was being loaded: nothing more is sent
      put false into tReply["ok"]
      put true into tReply["stopped"]
      put "The request was stopped." into tReply["error"]
      return tReply
   end if
   -- OpenAI's own API takes the limit as max_completion_tokens (its newer
   -- models refuse max_tokens); a server of the user's own, as max_tokens
   if tProvider is "openai" and pSettings["baseUrl"] is not empty then
      put "max_tokens" into tTokensName
   end if
   try
      put xtaRequestHeaders(tProvider, pSettings["key"]) into tHeaders
      put xtaRequestBody(tProvider, pSettings["model"], pSystem, pTurns, pSettings["maxTokens"], pTools, tTokensName) into tBody
   catch tError
      put false into tReply["ok"]
      put xtaPlainError(tError) into tReply["error"]
      return tReply
   end try
   put xtaRequestUrl(tProvider, pSettings["baseUrl"]) into tUrl
   put xtaRequestWait(pSettings["timeout"], xtaMaxTokens(tProvider, pSettings["maxTokens"])) into tWait
   put xtaAskStreamed(pSettings, tUrl, tHeaders, tBody, tWait) into tAnswer
   if tAnswer is empty then
      put xtaHttpPost(tUrl, tHeaders, tBody, tWait) into tAnswer
   end if
   put empty into tHeaders
   if tAnswer["status"] is empty then
      put false into tReply["ok"]
      put tAnswer["error"] into tReply["error"]
      if tAnswer["stopped"] is true then
         put true into tReply["stopped"]
         xtaKeepWritten tReply, tAnswer
         return tReply
      end if
   else
      put xtaParseReply(tProvider, tAnswer["status"], tAnswer["body"]) into tReply
      if tAnswer["changed"] is true then
         -- (not to the letter what the provider sent: it goes back as its
         -- text and calls)
         delete variable tReply["blocks"]
      end if
   end if
   if tReply["ok"] is not true then
      -- Whether asking again in a moment may help, and how long the
      -- provider says to wait (xtaRetryWait)
      put xtaRetryable(tAnswer["status"], tAnswer["headers"], tAnswer["body"]) into tReply["retry"]
      put xtaRetryAfter(tAnswer["headers"]) into tReply["retryAfter"]
      xtaKeepWritten tReply, tAnswer
      if tReply["retry"] is true and tReply["retryAfter"] is a number and tReply["retryAfter"] > kRetryLongestSeconds then
         put return & "The provider says to wait" && xtaRetrySeconds(tReply["retryAfter"]) && "seconds before the next request." after tReply["error"]
      end if
   end if
   if tReply["ok"] is not true and tProvider is "openai" then
      -- Why the model was not loaded with the context asked for says more
      -- than the general hint
      if tContext["error"] is not empty then
         put return & tContext["error"] after tReply["error"]
      else
         put xtaLocalServerHint(pSettings["baseUrl"], tAnswer["status"], tReply["error"]) into tError
         if tError is not empty then
            put return & tError after tReply["error"]
         end if
      end if
   end if
   return tReply
end xtaAsk

-- The answer to a request as xtaHttpPost gives it, asked for as a stream
-- (xtaStreamPost of xtalkassistant-stream.livecodescript, which says what
-- else comes with it). Empty when it is to be asked for as always: the
-- settings ask for no stream, there is no such library (the xTalk MCP
-- Bridge has this core without it), the server would not stream this
-- model, or the request needs what only libURL can do, and nothing of it
-- was sent. A server that refuses to stream, or to count the tokens of a
-- stream, is asked again without that, and is not asked for it again until
-- the assistant is turned off.
private function xtaAskStreamed pSettings, pUrl, pHeaders, pBody, pWait
   local tProvider, tModel, tRefused, tWhat, tAnswer, tError
   if pSettings["stream"] is not true then
      return empty
   end if
   put pSettings["provider"] into tProvider
   put word 1 to -1 of pSettings["model"] into tModel
   repeat forever
      try
         put xtaStreamRefused(pUrl, tModel) into tRefused
      catch tError
         return empty
      end try
      if tRefused is "stream" then
         return empty
      end if
      put xtaStreamPost(tProvider, pUrl, pHeaders, xtaStreamBody(tProvider, pBody, tRefused), pWait, pSettings["tell"]) into tAnswer
      if tAnswer["unsent"] is true then
         return empty
      end if
      put xtaStreamRefusedBy(tProvider, tAnswer, tRefused) into tWhat
      if tWhat is empty then
         return tAnswer
      end if
      xtaStreamRefuse pUrl, tModel, tWhat
   end repeat
end xtaAskStreamed

-- The JSON of a request (pBody, from xtaRequestBody) that asks for its
-- answer as a stream; on OpenAI's API with the count of its tokens, which
-- a stream has only when asked for it, unless pRefused is "usage"
private function xtaStreamBody pProvider, pBody, pRefused
   local tMore
   put xtaJsonPair("stream", "true") & comma into tMore
   if pProvider is "openai" and pRefused is not "usage" then
      put xtaJsonPair("stream_options", "{" & xtaJsonPair("include_usage", "true") & "}") & comma after tMore
   end if
   put tMore after char 1 of pBody
   return pBody
end xtaStreamBody

-- What the server would not take of a request for a stream, by its answer
-- pAnswer: "usage", to count its tokens; "stream", to stream at all; empty
-- when it does not say so. An error that only happens to have the word in
-- it comes again when the request is asked as always, and nothing is
-- charged for the one that was refused.
private function xtaStreamRefusedBy pProvider, pAnswer, pRefused
   local tSaid
   if pAnswer["written"] is not empty or pAnswer["status"] is not among the items of "400,403,404,405,415,422,500,501" then
      return empty
   end if
   put char 1 to 20000 of pAnswer["body"] into tSaid
   if pAnswer["status"] is 500 and not matchText(tSaid, "(?i)(not |un|n't )(support|implement|allow)|cannot|can't") then
      -- (an error of its own, which is tried again: xtaRetryable)
      return empty
   end if
   -- What it says over again of the request is not what it says of it
   put replaceText(tSaid, "\\?[\x22']stream\\?[\x22']\s*:\s*[Tt]rue", empty) into tSaid
   put replaceText(tSaid, "\\?[\x22']stream_options\\?[\x22']\s*:\s*\{[^}]*\}", empty) into tSaid
   if pProvider is "openai" and pRefused is not "usage" and (tSaid contains "stream_options" or tSaid contains "include_usage") then
      return "usage"
   end if
   if matchText(tSaid, "(?i)(^|[^a-z])stream(s|ed|ing)?([^a-z]|$)") then
      return "stream"
   end if
   return empty
end xtaStreamRefusedBy

-- What was written of an answer that ended before it was whole (pAnswer,
-- from xtaStreamPost) goes with xReply. Its request is not asked again by
-- itself, as the provider charges for what it wrote.
private command xtaKeepWritten @xReply, pAnswer
   if word 1 to -1 of pAnswer["written"] is empty then
      exit xtaKeepWritten
   end if
   put pAnswer["written"] into xReply["written"]
   put pAnswer["thinking"] into xReply["thinking"]
   put (pAnswer["lost"] is true) into xReply["lost"]
   put false into xReply["retry"]
end xtaKeepWritten

-- Whether a request that was answered with pStatus may be asked again in a
-- moment: when the provider had too many requests (429), had an error of
-- its own or was not ready (500, 502, 503, 504; a server of the user's own
-- answers 503 while its model loads) or was overloaded (529). Its
-- "x-should-retry" header decides when it sends one. A request it refused
-- (400, 401, 403, 404) is never asked again, nor is one refused because
-- the account is out of credit or over its spending limit, and neither is
-- one that got no answer.
private function xtaRetryable pStatus, pHeaders, pBody
   local tShould
   if pStatus is empty or pStatus is among the items of "400,401,403,404" then
      return false
   end if
   put xtaHeaderValue(pHeaders, "x-should-retry") into tShould
   if tShould is "true" or tShould is "false" then
      return tShould
   end if
   if pStatus is not among the items of "429,500,502,503,504,529" then
      return false
   end if
   -- (by the provider's names for it, "billing_not_active" and the like:
   -- the words of a plain "too many requests" may name the billing page)
   if pStatus is 429 and (pBody contains "insufficient_quota" or pBody contains "spend_limit" or pBody contains "billing_") then
      return false
   end if
   return true
end xtaRetryable

-- How many seconds the answer's headers say to wait before the next
-- request ("retry-after-ms", or "retry-after" when it is a number), or empty
private function xtaRetryAfter pHeaders
   local tValue
   put xtaHeaderValue(pHeaders, "retry-after-ms") into tValue
   if tValue is a number and tValue >= 0 then
      return tValue / 1000
   end if
   put xtaHeaderValue(pHeaders, "retry-after") into tValue
   if tValue is a number and tValue >= 0 then
      return tValue
   end if
   return empty
end xtaRetryAfter

-- pSeconds as whole seconds, rounded up
private function xtaRetrySeconds pSeconds
   if trunc(pSeconds) < pSeconds then
      return trunc(pSeconds) + 1
   end if
   return trunc(pSeconds)
end xtaRetrySeconds

-- The value of the header pName in the head of an answer, or empty
private function xtaHeaderValue pHeaders, pName
   local tLine
   repeat for each line tLine in pHeaders
      if tLine begins with (pName & ":") then
         replace numToChar(13) with empty in tLine
         return word 1 to -1 of (char (the number of chars of pName + 2) to -1 of tLine)
      end if
   end repeat
   return empty
end xtaHeaderValue

-- How many seconds to wait before a request that failed is asked again, or
-- empty when it is not to be. pReply is what xtaAsk returned (its "retry"
-- says whether asking again may help, its "retryAfter" how long the
-- provider says to wait), and pTries how often the request was asked again
-- already: after kRetryTimes it is not. Without word from the provider the
-- wait is 2, 4 and then 8 seconds.
function xtaRetryWait pReply, pTries
   if pReply["ok"] is true or pReply["retry"] is not true then
      return empty
   end if
   if pTries is not an integer or pTries < 0 then
      put 0 into pTries
   end if
   if pTries >= kRetryTimes then
      return empty
   end if
   if pReply["retryAfter"] is a number and pReply["retryAfter"] > 0 then
      if pReply["retryAfter"] > kRetryLongestSeconds then
         return empty
      end if
      return max(1, xtaRetrySeconds(pReply["retryAfter"]))
   end if
   return 2 ^ (pTries + 1)
end xtaRetryWait

-- The model names the provider offers, as xtaParseModels returns them; and
-- with "stopped" true, beside the "error", when xtaHttpCancel ended the
-- request, for Stop
function xtaListModels pSettings
   local tProvider, tHeaders, tAnswer, tResult, tError, tTimeout
   put pSettings["provider"] into tProvider
   put pSettings["timeout"] into tTimeout
   if not (tTimeout is an integer and tTimeout > 0) then
      put kListTimeoutSeconds into tTimeout
   end if
   try
      put xtaRequestHeaders(tProvider, pSettings["key"]) into tHeaders
   catch tError
      put xtaPlainError(tError) into tResult["error"]
      return tResult
   end try
   -- Anthropic's model list wants the version header too; neither list
   -- needs a body, so the Content-Type line does no harm.
   put xtaHttpGet(xtaModelsUrl(tProvider, pSettings["baseUrl"]), tHeaders, tTimeout) into tAnswer
   put empty into tHeaders
   if tAnswer["status"] is empty then
      put tAnswer["error"] into tResult["error"]
      if tAnswer["stopped"] is true then
         put true into tResult["stopped"]
         return tResult
      end if
   else
      put xtaParseModels(tProvider, tAnswer["status"], tAnswer["body"]) into tResult
   end if
   if tResult["error"] is not empty and tProvider is "openai" then
      put xtaLocalServerHint(pSettings["baseUrl"], tAnswer["status"], tResult["error"]) into tError
      if tError is not empty then
         put return & tError after tResult["error"]
      end if
   end if
   return tResult
end xtaListModels

-- A thrown error as the words after "xTalk Assistant: ", for the user.
function xtaPlainError pError
   local tText
   put line 1 of pError into tText
   if tText begins with "xTalk Assistant: " then
      delete char 1 to the number of chars of "xTalk Assistant: " of tText
   end if
   return tText
end xtaPlainError

--------------------------------------------------------------------------------
-- Replies

-- The fenced code blocks of a reply (``` lines), keys 1 to N, each with
-- "lang" (the word after the opening fence, possibly empty) and "code".
-- A block that is never closed runs to the end of the reply.
function xtaCodeBlocks pText
   local tBlocks, tCount, tInside, tLine, tCode, tLang
   put 0 into tCount
   put false into tInside
   repeat for each line tLine in pText
      if word 1 to -1 of tLine begins with "```" then
         if tInside then
            xtaAddBlock tBlocks, tCount, tLang, tCode
            put false into tInside
         else
            put true into tInside
            put word 1 to -1 of tLine into tLang
            delete char 1 to 3 of tLang
            put word 1 of tLang into tLang
            put empty into tCode
         end if
         next repeat
      end if
      if tInside then
         put tLine & return after tCode
      end if
   end repeat
   if tInside then
      xtaAddBlock tBlocks, tCount, tLang, tCode
   end if
   return tBlocks
end xtaCodeBlocks

-- Adds a block to xBlocks, without the return after its last line.
private command xtaAddBlock @xBlocks, @xCount, pLang, pCode
   if pCode is not empty then
      delete the last char of pCode
   end if
   add 1 to xCount
   put pLang into xBlocks[xCount]["lang"]
   put pCode into xBlocks[xCount]["code"]
end xtaAddBlock

-- True when a fenced block marked pLang holds xTalk: one marked as
-- LiveCode Script, or not marked at all. A block in another language
-- (LiveCode Builder, a shell command, JSON, the assistant's memory notes)
-- is never inserted into a script.
function xtaIsXTalkLang pLang
   put toLower(word 1 to -1 of pLang) into pLang
   if pLang is empty then
      return true
   end if
   return pLang is among the items of kXTalkLangs
end xtaIsXTalkLang

-- The xTalk blocks of pBlocks (as xtaCodeBlocks returns them), in their
-- order and numbered from 1, without empty ones.
function xtaXTalkBlocks pBlocks
   local tBlocks, tIndex, tCount
   put 0 into tCount
   repeat with tIndex = 1 to the number of elements of pBlocks
      if xtaIsXTalkLang(pBlocks[tIndex]["lang"]) and word 1 to -1 of pBlocks[tIndex]["code"] is not empty then
         add 1 to tCount
         put pBlocks[tIndex] into tBlocks[tCount]
      end if
   end repeat
   return tBlocks
end xtaXTalkBlocks

-- The two lines of a guide file around what holds only in OXT-Beyond. The
-- model is given what is between them in OXT-Beyond alone, and the two
-- lines themselves in no IDE (xtaGuideForHost).
constant kGuideBeyondFrom = "<!-- OXT-Beyond only: from here -->"
constant kGuideBeyondTo = "<!-- OXT-Beyond only: to here -->"

-- The guide the assistant is given first (xtalk-guide.md in the plugin's
-- folder), or empty when it cannot be read. It is plain ASCII text; the
-- line endings are made returns, whatever the file has. The plugin also
-- runs in other IDEs than OXT-Beyond, so the file does not say which one
-- it is in: what it says of OXT-Beyond alone is left out elsewhere, and
-- its last line here names the IDE (xtaGuideForHost).
function xtaReadGuide pPath
   local tData, tText
   if there is not a file pPath then
      return empty
   end if
   put url ("binfile:" & pPath) into tData
   if the result is not empty then
      return empty
   end if
   put textDecode(tData, "UTF-8") into tText
   replace crlf with return in tText
   replace numToChar(13) with return in tText
   return xtaGuideForHost(word 1 to -1 of tText)
end xtaReadGuide

-- A guide's text as the model is to read it in this IDE: the lines between
-- the two marker lines are kept in OXT-Beyond and left out in any other
-- IDE, the marker lines are left out everywhere, and one last line names
-- the IDE (xtaHostLine). A text with only one of the two lines, or with
-- them the wrong way round, keeps all its other lines.
function xtaGuideForHost pText
   local tFrom, tTo, tKeep, tSkipping, tLine, tOut
   put offset(kGuideBeyondFrom, pText) into tFrom
   put offset(kGuideBeyondTo, pText) into tTo
   put (xtaHostName() is "OXT-Beyond") or tFrom is 0 or tTo < tFrom into tKeep
   put false into tSkipping
   repeat for each line tLine in pText
      if word 1 to -1 of tLine is kGuideBeyondFrom then
         put not tKeep into tSkipping
         next repeat
      end if
      if word 1 to -1 of tLine is kGuideBeyondTo then
         put false into tSkipping
         next repeat
      end if
      if not tSkipping then
         put tLine & return after tOut
      end if
   end repeat
   put word 1 to -1 of tOut into tOut
   if tOut is empty then
      return empty
   end if
   return tOut & return & return & xtaHostLine()
end xtaGuideForHost

-- The sentence that tells the model which IDE this is, its engine's version
-- and the platform. It is the same for every request of a session (no time
-- and no date), so that a provider which keeps the text before a
-- conversation from one request to the next still can.
function xtaHostLine
   return "This IDE is " & xtaHostName() & ", with engine " & the version & ", on " & xtaPlatformName(the platform) & "."
end xtaHostLine

-- A platform as people call it, from what the platform gives
function xtaPlatformName pPlatform
   switch pPlatform
      case "MacOS"
         return "macOS"
      case "Win32"
         return "Windows"
      case "HTML5"
         return "the web (HTML5, in a browser)"
   end switch
   return pPlatform
end xtaPlatformName

-- The short guide: what the assistant is told before the conversation when
-- the guide cannot be read, or when the user asks for the short one (for a
-- small model on a server of their own, which may not hold the whole guide).
-- It names the language and the engine, and the habits that keep code
-- working on this engine and the xTalks it came from; the numbers in
-- brackets are those of xtalk-suite's docs/OXT-ENGINE-NOTES.md, where each
-- one is recorded. Where OXT-Beyond has changed what those notes saw, the
-- advice still holds and says so (3.2: README.md, 0.2.4-rc.7; a throw in a
-- catch block reached the caller on 0.2.5-rc.1). What the notes have since
-- corrected is told as they now have it: and and or stop early (2.5, and the
-- Dictionary's entries for them), so no line asks for a guard in an if of
-- its own; a repeat with a step is not ignored, it can run once more, past
-- its end (3.1; tests/lcs/xtalkassistant/guide.livecodescript runs both).
-- It does not say which IDE it is given in, since the plugin runs in more
-- than one: its last line does (xtaHostLine).
function xtaSystemPrompt
   local tPrompt
   put "You are the xTalk Assistant, inside an IDE of the family of LiveCode Community 9," && \
         "OpenXTalk and OXT-Beyond; the last line says which. Its users build" && \
         "programs from stacks, cards and controls (buttons, fields, graphics, images," && \
         "groups, widgets) and script them in xTalk Script, the English-like language" && \
         "of the HyperCard tradition that LiveCode calls LiveCode Script. Call it xTalk" && \
         "Script when you write to the user, as OXT-Beyond does." & return & return into tPrompt
   put "When you write code:" & return after tPrompt
   put "- Write xTalk Script for this engine, not HyperTalk, AppleScript or JavaScript." && \
         "Put each script in a fenced block marked livecodescript, holding whole handlers" && \
         "(on ... end, command ... end, function ... end), so the user can insert it into" && \
         "the Script Editor as it is." & return after tPrompt
   put "- Say which object each script belongs to (the button, the card, the stack)." & return after tPrompt
   put "- Declare every variable with local, and every script-level local or constant" && \
         "above the first handler that uses it: an undeclared name is not an error, it" && \
         "evaluates to its own name (1.2, 2.1). A constant's value is a number or a" && \
         "quoted text; one bare word there is that word, not its value (1.3)." & return after tPrompt
   put "- Use only straight ASCII quotes; curly quotes stop a script from compiling" && \
         "on OpenXTalk, even in a comment (1.4)." & return after tPrompt
   put "- repeat with i = 1 to 6 step 2 runs with i as 1, 3, 5 and then 7: end the range" && \
         "on a value the counter reaches, or use repeat while (3.1)." & return after tPrompt
   put "- Write a call to a command with no parameters without brackets: myCommand," && \
         "not myCommand() (3.3)." & return after tPrompt
   put "- To pass an error on from a catch block, keep it in a variable and throw after" && \
         "end try: OpenXTalk and LiveCode drop a throw made inside catch (3.2), though" && \
         "OXT-Beyond 0.2.4 and later pass it on." & return after tPrompt
   put "- Handlers reached by send, dispatch or a callback message must not be private (3.5)." & return after tPrompt
   put "- Array keys ignore case: tA[" & quote & "A" & quote & "] and tA[" & quote & "a" & quote & "] are one element (2.7)." & return after tPrompt
   put "- In a handler reached by send ... in, a socket or URL callback, name controls" && \
         "with their stack, or set the defaultStack first (5.3)." & return after tPrompt
   put "- If you are not sure a command, function or property exists in xTalk Script," && \
         "say so rather than inventing one." & return & return after tPrompt
   put "Keep explanations short and plain. When the user shares a script, refer to" && \
         "its handlers by name." & return & return after tPrompt
   put xtaHostLine() after tPrompt
   return tPrompt
end xtaSystemPrompt

--------------------------------------------------------------------------------
-- Checking code
--
-- Every xTalk block of an answer is compiled on this engine before the user
-- reads it, as the Script Editor checks a script (scriptCompile in
-- revseeditorbehavior.livecodescript): by setting the script of a scratch
-- button and reading the result, which is empty, or lines of
-- "code,line,column,hint" with the most telling first; the message of a code
-- is that line of the scriptParsingErrors (empty in a standalone, which
-- leaves them out). Nothing is run. Statements without a handler are
-- compiled inside one of their own. The engine says nothing of a line
-- outside any handler (it skips it) or of a handler defined twice, so those
-- are looked for here, and so are curly quotes (engine note 1.4). A block of
-- handlers is compiled a second time with the explicitVariables on, which
-- refuses a name that is not declared (engine note 2.1) or a literal that is
-- not quoted; the names given in pDeclared (those the user's script declares
-- at its top) count as declared.

-- The problems of one block of code, an array: "ok" (true when there are
-- none) and "issues" (one per line, "line N: what"); and for who compares
-- two scripts, "compiles", "statements" and "topLines" (xtaScanScript's).
-- pStack is the stack that the code is for, when it is known
-- (xtaCompileError).
function xtaCheckScript pCode, pDeclared, pStack
   local tResult, tScan, tScript, tOffset, tError, tIssues, tName, tNames, tPrefix, tLine
   replace crlf with return in pCode
   replace numToChar(13) with return in pCode
   -- A script-only stack's first line names the stack; it is not code. It
   -- is blanked rather than deleted, so the line numbers stay those of the
   -- block.
   if word 1 of line 1 of pCode is "script" and char 1 of word 2 of line 1 of pCode is quote then
      put empty into line 1 of pCode
   end if
   put xtaScanScript(pCode) into tScan
   put tScan["issues"] into tIssues
   put tScan["statements"] into tResult["statements"]
   put tScan["topLines"] into tResult["topLines"]
   -- One issue per line: the scan's come without a last return, and what
   -- follows is put after them
   if tIssues is not empty then
      put return after tIssues
   end if
   put 0 into tOffset
   put pCode into tScript
   if tScan["handlers"] is 0 and tScan["statements"] > 0 then
      put "on" && kCheckHandler & return & pCode & return & "end" && kCheckHandler into tScript
      put 1 into tOffset
   else if tScan["handlers"] > 0 then
      repeat for each item tLine in tScan["statementLines"]
         put "line" && tLine & ": this line is outside any handler, and the engine ignores it" & return after tIssues
      end repeat
   end if

   put xtaCompileError(tScript, false, pStack) into tError
   put (tError is empty) into tResult["compiles"]
   if tError is not empty then
      put xtaCompileIssue(tError, tOffset, false) & return after tIssues
   else if tScan["handlers"] > 0 then
      repeat for each line tName in pDeclared
         if tName is not empty and not (tName is among the lines of tScan["declared"]) then
            if tNames is not empty then
               put comma after tNames
            end if
            put tName after tNames
         end if
      end repeat
      if tNames is not empty then
         put "local" && tNames & return into tPrefix
      end if
      put xtaCompileError(tPrefix & tScript, true, pStack) into tError
      if tError is not empty then
         put xtaCompileIssue(tError, tOffset + the number of lines of tPrefix, true) & return after tIssues
      end if
   end if
   if tIssues is not empty then
      delete the last char of tIssues
   end if
   put tIssues into tResult["issues"]
   put (tIssues is empty) into tResult["ok"]
   return tResult
end xtaCheckScript

-- Why a whole script does not compile, in words ("line N: what"), or empty
-- when it does: compiled once, as the engine compiles a script that is set
-- with the explicitVariables off, and nothing else is looked for. It is for
-- a script somebody else wrote and the engine already takes (a script kept
-- in a file, which the MCP Bridge's set_script_from_file sets):
-- xtaCheckScript, which is for code a model has just written, would refuse
-- its names that are not declared and its lines outside a handler, which
-- old scripts have and the engine allows. Nothing is run. pStack is the
-- stack that it is for, when that is known (xtaCompileError).
function xtaCompileProblem pScript, pStack
   local tError
   replace crlf with return in pScript
   replace numToChar(13) with return in pScript
   put xtaCompileError(pScript, false, pStack) into tError
   if tError is empty then
      return empty
   end if
   return xtaCompileIssue(tError, 0, false)
end xtaCompileProblem

-- The first line of the result of compiling pScript (empty when it
-- compiles), with the explicitVariables as pExplicit. Both global settings
-- are put back, and the button is left with no script, as the Script
-- Editor leaves its own. In a stack whose hyperTalkCompatible is true (one
-- imported from HyperCard) a handler may have the name of a command (on
-- doMenu): for the script of such a stack, pStack, so may it here.
private function xtaCompileError pScript, pExplicit, pStack
   local tButton, tOldExplicit, tError, tThrown, tHyperTalk
   put xtaCheckButton() into tButton
   put false into tHyperTalk
   if pStack is not empty and xtaIsPlainId(pStack) then
      try
         put (the hyperTalkCompatible of pStack) is true into tHyperTalk
      catch tThrown
         put false into tHyperTalk
      end try
   end if
   try
      -- (an engine that has no such property keeps it as a custom one)
      set the hyperTalkCompatible of stack kCheckStack to tHyperTalk
   catch tThrown
   end try
   put empty into tThrown
   put the explicitVariables into tOldExplicit
   lock messages
   try
      set the explicitVariables to (pExplicit is true)
      set the script of tButton to pScript
      put the result into tError
   catch tThrown
      put "0,1,1" into tError
   end try
   set the script of tButton to empty
   set the explicitVariables to tOldExplicit
   unlock messages
   return line 1 of tError
end xtaCompileError

-- One line of a compile result, in words, with its line number counted in
-- the block (pOffset lines were put before it to compile it)
private function xtaCompileIssue pError, pOffset, pExplicit
   local tCode, tLine, tColumn, tHint, tMessage, tText
   put item 1 of pError into tCode
   put item 2 of pError into tLine
   put item 3 of pError into tColumn
   put item 4 to -1 of pError into tHint
   if tLine is an integer then
      subtract pOffset from tLine
      if tLine < 1 then
         put 1 into tLine
      end if
   else
      put 1 into tLine
   end if
   if tCode is an integer then
      if tCode > 0 then
         put line tCode of the scriptParsingErrors into tMessage
      end if
   end if
   if tMessage is empty then
      put "compile error" && tCode into tMessage
   else
      put " (error" && tCode & ")" after tMessage
   end if
   put "line" && tLine into tText
   if tColumn is an integer then
      if tColumn > 0 then
         put ", column" && tColumn after tText
      end if
   end if
   put ":" && tMessage after tText
   if tHint is not empty then
      put " near" && quote & tHint & quote after tText
   end if
   if pExplicit then
      put "; with every variable declared (explicitVariables), a name that is not declared, or a literal that is not quoted, is refused" after tText
   end if
   return tText
end xtaCompileIssue

-- The scratch button, made the first time it is needed, in a hidden stack
-- that is never opened. Messages are locked while it is made, so the IDE
-- does not take it for the user's (engine note 5.15).
private function xtaCheckButton
   local tOldDefault
   if there is a button "Check" of stack kCheckStack then
      return the long id of button "Check" of stack kCheckStack
   end if
   put the defaultStack into tOldDefault
   lock messages
   if there is a stack kCheckStack then
      delete stack kCheckStack
   end if
   create invisible stack kCheckStack
   set the _ideoverride of stack kCheckStack to true
   set the defaultStack to kCheckStack
   create button "Check"
   set the defaultStack to tOldDefault
   -- create opens the stack it makes, and an open stack, hidden or not,
   -- can become the topStack, which the IDE's menus and xtaWorkStack take
   -- for the stack the user is working on. Closed, it stays in memory,
   -- where a script can still be set and compiled.
   close stack kCheckStack
   unlock messages
   return the long id of button "Check" of stack kCheckStack
end xtaCheckButton

-- Deletes the scratch stack, when the assistant is turned off or unloaded
command xtaCheckCleanup
   if there is a stack kCheckStack then
      lock messages
      delete stack kCheckStack
      unlock messages
   end if
end xtaCheckCleanup

-- Checks the blocks of an answer (xTalk ones, as xtaXTalkBlocks returns
-- them). Returns an array:
--    ok        true when every block passed
--    blocks, failed   how many were checked, and how many failed
--    summary   one line for the user
--    report    for the model, when a block failed: what to correct
--    code      the blocks' code, to tell whether a correction changed any
function xtaCheckBlocks pBlocks, pDeclared
   local tResult, tIndex, tCount, tCheck, tFailed, tReport, tFirst, tLine
   put the number of elements of pBlocks into tCount
   put 0 into tFailed
   repeat with tIndex = 1 to tCount
      put pBlocks[tIndex]["code"] & return & "```" & return after tResult["code"]
      put xtaCheckScript(pBlocks[tIndex]["code"], pDeclared) into tCheck
      if tCheck["ok"] is not true then
         add 1 to tFailed
         put "In xTalk block" && tIndex & ":" & return after tReport
         repeat for each line tLine in tCheck["issues"]
            put "- " & tLine & return after tReport
         end repeat
         if tFirst is empty then
            put "block" && tIndex & "," && line 1 of tCheck["issues"] into tFirst
         end if
      end if
   end repeat
   put tCount into tResult["blocks"]
   put tFailed into tResult["failed"]
   put (tFailed is 0) into tResult["ok"]
   if tFailed is 0 then
      if tCount is 1 then
         put "Compile check: the code compiles." into tResult["summary"]
      else
         put "Compile check: all" && tCount && "blocks of code compile." into tResult["summary"]
      end if
      return tResult
   end if
   if tCount is 1 then
      put "Compile check: the code does not compile (" & tFirst & ")." into tResult["summary"]
      put "Compile check: your block of xTalk Script does not compile on " & xtaHostName() & "." into tLine
   else
      put "Compile check:" && tFailed && "of" && tCount && "blocks of code do not compile (" & tFirst & ")." into tResult["summary"]
      put "Compile check:" && tFailed && "of your" && tCount && "blocks of xTalk Script do not compile on " & xtaHostName() & "." into tLine
   end if
   put tLine & return & tReport & "Answer with every block again, corrected and whole." into tResult["report"]
   return tResult
end xtaCheckBlocks

-- How pCode is made, as the compile check reads it: an array with
-- "handlers" (how many handlers it defines) and "statements" (how many
-- lines outside any handler are not declarations). An object's script is
-- handlers; statements are what the Message Box runs.
function xtaScriptCounts pCode
   local tScan, tCounts
   replace crlf with return in pCode
   replace numToChar(13) with return in pCode
   put xtaScanScript(pCode) into tScan
   put tScan["handlers"] into tCounts["handlers"]
   put tScan["statements"] into tCounts["statements"]
   return tCounts
end xtaScriptCounts

-- The names a script declares with local, global and constant outside its
-- handlers, one per line
function xtaDeclaredNames pScript
   local tScan
   replace crlf with return in pScript
   replace numToChar(13) with return in pScript
   put xtaScanScript(pScript) into tScan
   return tScan["topDeclared"]
end xtaDeclaredNames

-- pCode with the lines of its multi-line texts (OXT-Beyond's three quotes,
-- as xtaScanScript reads them) made empty, so that what is written in them
-- is not read as code; the number of lines stays
function xtaWithoutTexts pCode
   local tQuotes, tLines, tCount, tLineNo, tEnd, tInComment, tCode
   put quote & quote & quote into tQuotes
   if not (pCode contains tQuotes) then
      return pCode
   end if
   put pCode into tLines
   split tLines by return
   put the number of elements of tLines into tCount
   put false into tInComment
   put 1 into tLineNo
   repeat while tLineNo <= tCount
      put 0 into tEnd
      if xtaOpensText(tLines[tLineNo], tInComment) then
         repeat with tEnd = tLineNo + 1 to tCount
            if matchText(tLines[tEnd], "^[ \t]*" & tQuotes) then
               exit repeat
            end if
         end repeat
         if tEnd > tCount then
            put 0 into tEnd
         end if
      end if
      get xtaCodePart(tLines[tLineNo], tInComment)
      if tEnd is 0 then
         add 1 to tLineNo
         next repeat
      end if
      repeat with tLineNo = tLineNo + 1 to tEnd - 1
         put empty into tLines[tLineNo]
      end repeat
      -- (the line that closes it may open another)
      put char offset(tQuotes, tLines[tEnd]) + 3 to -1 of tLines[tEnd] into tLines[tEnd]
      put tEnd into tLineNo
   end repeat
   -- (combine takes the lines in the order of their numbers as text)
   repeat with tLineNo = 1 to tCount
      put tLines[tLineNo] & return after tCode
   end repeat
   delete the last char of tCode
   return tCode
end xtaWithoutTexts

-- Reads a script line by line, comments and the text of strings left out.
-- Returns an array:
--    handlers        how many handlers it defines
--    statements      how many lines outside any handler are not declarations
--    statementLines  their line numbers, as items (the first three)
--    declared        every name declared anywhere, parameters too, one per line
--    topDeclared     the names declared outside any handler, one per line
--    topLines        the same, each with a tab and its line number (the
--                    engine takes it as declared from there on, not above)
--    issues          what is wrong that the engine does not say, one per line
-- OXT-Beyond: the lines of a multi-line text (three quotes at a line's end,
-- to a line that starts with three quotes) are text, not code; the code
-- after the closing quotes carries on the statement that opened it.
private function xtaScanScript pCode
   local tScan, tLineNo, tLine, tCode, tInComment, tHandler, tKind, tNameWord
   local tName, tKey, tSeen, tContinued, tDeclaring, tTopLevel
   local tTextLines, tTextLineCount, tInText, tOpensText, tQuotes, tCloserComment, tParameters
   put 0 into tScan["handlers"]
   put 0 into tScan["statements"]
   put false into tInComment
   put false into tContinued
   put empty into tDeclaring
   put 0 into tLineNo
   put quote & quote & quote into tQuotes
   put false into tInText
   put false into tOpensText
   if pCode contains tQuotes then
      put pCode into tTextLines
      split tTextLines by return
      put the number of elements of tTextLines into tTextLineCount
   end if
   repeat for each line tLine in pCode
      add 1 to tLineNo
      if tOpensText then
         put false into tOpensText
         put true into tInText
      end if
      if tInText then
         if not matchText(tLine, "^[ \t]*" & tQuotes) then
            next repeat
         end if
         -- the closer: what follows its quotes continues the statement
         put false into tInText
         put char offset(tQuotes, tLine) + 3 to -1 of tLine into tLine
         put false into tCloserComment
         put word 1 to -1 of xtaCodePart(tLine, tCloserComment) is not empty into tContinued
      end if
      -- (the code after a closer's quotes may open another text)
      if not tInText and tTextLineCount > 0 and xtaOpensText(tLine, tInComment) then
         repeat with tKey = tLineNo + 1 to tTextLineCount
            if matchText(tTextLines[tKey], "^[ \t]*" & tQuotes) then
               put true into tOpensText
               exit repeat
            end if
         end repeat
         put empty into tKey
      end if
      if xtaHasCurlyQuote(tLine) then
         put "line" && tLineNo & ": curly quotes; use straight quotes (" & quote & " and ')" & return after tScan["issues"]
      end if
      put word 1 to -1 of xtaCodePart(tLine, tInComment) into tCode
      if tCode is empty then
         next repeat
      end if
      -- The rest of a statement continued from the line before
      if tContinued then
         put the last char of tCode is "\" into tContinued
         if tDeclaring is "parameters" then
            xtaAddParameters tScan, tCode
         else if tDeclaring is not empty then
            xtaAddDeclaredNames tScan, tCode, (tDeclaring is "top"), tLineNo
         end if
         next repeat
      end if
      put the last char of tCode is "\" into tContinued
      put empty into tDeclaring
      put toLower(word 1 of tCode) into tKind
      put 2 into tNameWord
      if tKind is "private" then
         put toLower(word 2 of tCode) into tKind
         put 3 into tNameWord
      end if
      put (tHandler is empty) into tTopLevel

      if tTopLevel and tKind is among the items of "on,command,function,getprop,setprop,before,after" then
         -- (the name ends where a word of code does: getProp cItem[pKey],
         -- on one; beep; end one)
         put word tNameWord to -1 of tCode into tParameters
         if not matchText(tParameters, "^([^\s(\[;,\\]+)(.*)$", tName, tParameters) then
            put word tNameWord of tCode into tName
            put empty into tParameters
         end if
         put tName into tHandler
         add 1 to tScan["handlers"]
         -- "on" and "command" handlers answer the same calls
         if tKind is "on" then
            put "command" into tKind
         end if
         put tKind & ":" & toLower(tName) into tKey
         if tSeen[tKey] is an integer then
            put "line" && tLineNo & ": the" && tKind && "handler" && tName && \
                  "is defined twice (also at line" && tSeen[tKey] & "); keep one" & return after tScan["issues"]
         else
            put tLineNo into tSeen[tKey]
         end if
         -- Its parameters are declared
         xtaAddParameters tScan, tParameters
         put "parameters" into tDeclaring
         if tParameters contains ";" and xtaCodeEnds(tParameters, tHandler) then
            put empty into tHandler
         end if
         next repeat
      end if
      if tKind is among the items of "local,global,constant" then
         put word 2 to -1 of tCode into tCode
         xtaAddDeclaredNames tScan, tCode, tTopLevel, tLineNo
         if tTopLevel then
            put "top" into tDeclaring
         else
            put "handler" into tDeclaring
         end if
         next repeat
      end if
      if tTopLevel then
         add 1 to tScan["statements"]
         if tScan["statements"] <= 3 then
            if tScan["statementLines"] is not empty then
               put comma after tScan["statementLines"]
            end if
            put tLineNo after tScan["statementLines"]
         end if
      else if (tKind is "end" or tCode contains ";") and xtaCodeEnds(tCode, tHandler) then
         put empty into tHandler
      end if
   end repeat
   if tScan["issues"] is not empty then
      delete the last char of tScan["issues"]
   end if
   return tScan
end xtaScanScript

-- True when pCode, a line without its comments and the text of its strings,
-- ends the handler pName: "end" and its name, as a statement of it
private function xtaCodeEnds pCode, pName
   local tPart, tEnd
   set the itemDelimiter to ";"
   repeat for each item tPart in pCode
      if word 1 of tPart is "end" then
         put empty into tEnd
         get matchText(word 2 of tPart, "^([^(\[,\\]+)", tEnd)
         if tEnd is pName then
            return true
         end if
      end if
   end repeat
   return false
end xtaCodeEnds

-- Adds the names of a declaration (what follows local, global or
-- constant, the text of its strings left out) to xScan
private command xtaAddDeclaredNames @xScan, pText, pTopLevel, pLineNo
   local tPart, tName, tAt
   if the last char of pText is "\" then
      delete the last char of pText
   end if
   repeat for each item tPart in pText
      -- A value given to it ("local tCount = 0") is not part of the name
      put offset("=", tPart) into tAt
      if tAt > 0 then
         delete char tAt to -1 of tPart
      end if
      put word 1 of tPart into tName
      if tName is empty or not matchText(tName, "^[A-Za-z_][A-Za-z0-9_]*$") then
         next repeat
      end if
      put tName & return after xScan["declared"]
      if pTopLevel then
         put tName & return after xScan["topDeclared"]
         put tName & tab & pLineNo & return after xScan["topLines"]
      end if
   end repeat
end xtaAddDeclaredNames

-- Adds a handler's parameters (what follows its name) to xScan
private command xtaAddParameters @xScan, pText
   local tPart, tName
   if the last char of pText is "\" then
      delete the last char of pText
   end if
   if pText contains ";" then
      -- (what comes after them on the line)
      delete char offset(";", pText) to -1 of pText
   end if
   -- (getProp cItem[pKey]: the key is one)
   replace "[" with space in pText
   replace "]" with comma in pText
   repeat for each item tPart in pText
      put word 1 of tPart into tName
      if char 1 of tName is "@" then
         delete char 1 of tName
      end if
      if matchText(tName, "^[A-Za-z_][A-Za-z0-9_]*$") then
         put tName & return after xScan["declared"]
      end if
   end repeat
end xtaAddParameters

-- OXT-Beyond: whether pLine ends with three quotes, outside its strings and
-- comments, with nothing but spaces or tabs after them: then it opens a
-- multi-line text, if a line after it starts with three quotes.
-- pInComment says whether the line starts inside a /* comment */.
private function xtaOpensText pLine, pInComment
   local tChar, tNext, tInString, tIndex, tLength
   put false into tInString
   put the number of chars of pLine into tLength
   put 1 into tIndex
   repeat while tIndex <= tLength
      put char tIndex of pLine into tChar
      put char tIndex + 1 of pLine into tNext
      if pInComment then
         if tChar is "*" and tNext is "/" then
            put false into pInComment
            add 1 to tIndex
         end if
      else if tInString then
         if tChar is quote then
            put false into tInString
         end if
      else if tChar is quote then
         if char tIndex to tIndex + 2 of pLine is (quote & quote & quote) and \
               matchText(char tIndex + 3 to tLength of pLine, "^[ \t]*$") then
            return true
         end if
         put true into tInString
      else if tChar is "#" or (tChar is "-" and tNext is "-") or (tChar is "/" and tNext is "/") then
         return false
      else if tChar is "/" and tNext is "*" then
         put true into pInComment
         add 1 to tIndex
      end if
      add 1 to tIndex
   end repeat
   return false
end xtaOpensText

-- The code of one line: its comments left out, and the text of its strings
-- (their quotes kept), so that neither is read as code. xInComment carries
-- a /* comment */ over from one line to the next.
private function xtaCodePart pLine, @xInComment
   local tOut, tChar, tNext, tInString, tIndex, tLength
   put false into tInString
   put the number of chars of pLine into tLength
   put 1 into tIndex
   repeat while tIndex <= tLength
      put char tIndex of pLine into tChar
      put char tIndex + 1 of pLine into tNext
      if xInComment then
         if tChar is "*" and tNext is "/" then
            put false into xInComment
            put space after tOut
            add 1 to tIndex
         end if
      else if tInString then
         if tChar is quote then
            put false into tInString
            put quote after tOut
         end if
      else if tChar is quote then
         put true into tInString
         put quote after tOut
      else if tChar is "#" or (tChar is "-" and tNext is "-") or (tChar is "/" and tNext is "/") then
         exit repeat
      else if tChar is "/" and tNext is "*" then
         put true into xInComment
         add 1 to tIndex
      else
         put tChar after tOut
      end if
      add 1 to tIndex
   end repeat
   return tOut
end xtaCodePart

-- True when pText has a curly quote in it (U+2018, U+2019, U+201C, U+201D)
private function xtaHasCurlyQuote pText
   return numToCodepoint(8216) is in pText or numToCodepoint(8217) is in pText \
         or numToCodepoint(8220) is in pText or numToCodepoint(8221) is in pText
end xtaHasCurlyQuote

--------------------------------------------------------------------------------
-- What the model reads with its tools
--
-- The plugin carries out the tools the model asks for; these make what the
-- tools read into text for the model. Nothing here asks the user, runs code
-- or changes anything (the plugin asks before it reads the user's stack).

-- The names of pNames (one per line) nearest pWord, at most pMax of them,
-- the nearest first, one per line: those a few letters away (by edit
-- distance, at most a third of its length, and 2 for a short word), then
-- those that hold it or that it holds. For "did you mean" in a message:
-- a property misspelt, a Dictionary entry not found. Case is ignored.
function xtaNearest pWord, pNames, pMax
   local tWord, tName, tLower, tLimit, tScore, tScores, tLine, tResult, tCount, tSeen
   put toLower(word 1 to -1 of pWord) into tWord
   if tWord is empty or pMax is not an integer or pMax < 1 then
      return empty
   end if
   put max(2, the number of chars of tWord div 3) into tLimit
   repeat for each line tName in pNames
      put toLower(word 1 to -1 of tName) into tLower
      if tLower is empty then
         next repeat
      end if
      put xtaEditDistance(tWord, tLower, tLimit) into tScore
      if tScore > tLimit then
         if the number of chars of tWord < 3 or the number of chars of tLower < 3 then
            next repeat
         end if
         -- After every name a few letters away, the shorter first: those
         -- that hold the word, then those it holds
         if tLower contains tWord then
            put tLimit + 1 + the number of chars of tLower - the number of chars of tWord into tScore
         else if tWord contains tLower then
            put tLimit + 1000 + the number of chars of tWord - the number of chars of tLower into tScore
         else
            next repeat
         end if
      end if
      put tScore & tab & word 1 to -1 of tName & return after tScores
   end repeat
   set the itemDelimiter to tab
   sort lines of tScores numeric by item 1 of each
   put 0 into tCount
   repeat for each line tLine in tScores
      if tSeen[item 2 of tLine] is true then
         next repeat
      end if
      put true into tSeen[item 2 of tLine]
      put item 2 of tLine & return after tResult
      add 1 to tCount
      if tCount >= pMax then
         exit repeat
      end if
   end repeat
   delete the last char of tResult
   return tResult
end xtaNearest

-- The edit distance of pA and pB (letters inserted, deleted or changed),
-- or pLimit + 1 when it is more than pLimit
private function xtaEditDistance pA, pB, pLimit
   local tLenA, tLenB, tPrev, tRow, tI, tJ, tCost, tBest
   put the number of chars of pA into tLenA
   put the number of chars of pB into tLenB
   if abs(tLenA - tLenB) > pLimit then
      return pLimit + 1
   end if
   repeat with tJ = 0 to tLenB
      put tJ into tPrev[tJ]
   end repeat
   repeat with tI = 1 to tLenA
      put tI into tRow[0]
      put tI into tBest
      repeat with tJ = 1 to tLenB
         if char tI of pA is char tJ of pB then
            put 0 into tCost
         else
            put 1 into tCost
         end if
         put min(tPrev[tJ] + 1, tRow[tJ - 1] + 1, tPrev[tJ - 1] + tCost) into tRow[tJ]
         put min(tBest, tRow[tJ]) into tBest
      end repeat
      if tBest > pLimit then
         return pLimit + 1
      end if
      put tRow into tPrev
   end repeat
   return tPrev[tLenB]
end xtaEditDistance

-- The Dictionary's libraries. The IDE files the language itself under
-- "LiveCode Script" and the language extensions are written in under
-- "LiveCode Builder"; the model is told of them as xTalk Script and xTalk
-- Builder (xtaDictionaryLibraryName). Every other library has the name of
-- its extension ("JSON Library", "Data Grid").
constant kDictionaryMainLibrary = "LiveCode Script"
constant kDictionaryBuilderLibrary = "LiveCode Builder"
-- The most lines a search of the Dictionary gives, the most entries named
-- as nearest a term that has none, how much of a summary a line shows, and
-- the most libraries the answer for a term with no entry names
constant kDictionaryListLines = 25
constant kDictionaryNearLines = 8
constant kDictionarySummaryChars = 200
constant kDictionaryMaxLibraryNames = 100
-- The first version of OXT-Beyond's engine (LiveCode Community 9 ended at
-- 9.6): an entry introduced in it or later is new in OXT-Beyond
constant kDictionaryNewMajor = 9
constant kDictionaryNewMinor = 7
-- What it costs an entry in a search not to have one of the words: the
-- least for a word that one entry in twenty or more has ("file", "text"),
-- more for a word that fewer have, and the most for one that fewer than
-- one entry in a hundred has ("random", "email"), because such a word says
-- most of what is looked for. Each is more than any way of having the
-- word costs in a search (xtaDictionaryWordScore).
constant kDictionaryMissCommon = 62000
constant kDictionaryMissFewer = 80000
constant kDictionaryMissRare = 100000
-- The words that say nothing of what is looked for: of several words in a
-- search, these are not looked for
constant kDictionarySmallWords = "a,an,the,to,of,in,on,at,by,as,for,with,from,into,and,or,how,what,is,are,it,do,does,i,my,can,you"
-- The names of the comparison operators as the Dictionary files them
-- (xtaDictionarySigns has them as they are written in a script)
constant kDictionaryFiledSigns = "&lt;,&gt;,&lt;=,&gt;=,&lt;&gt;"
-- The Dictionary's index (xtaDictionaryIndex), kept until the Dictionary
-- changes
local sDictionaryIndex

-- The Dictionary's entries for pTerm, as the IDE's ideDocsFetchLCSData gives
-- them (keys 1 to N, each an array with "display name", "Type", "Summary",
-- "Syntax" 1 to N, "params" 1 to N with "name", "type" and "description",
-- "value" (what it returns, by name, with "description"), "Description",
-- "Example" 1 to N, "Synonyms" 1 to N, "References" (by kind, 1 to N),
-- "Introduced", "Platforms" 1 to N and "Changes"), as text for the model.
-- The Dictionary writes a word that is another entry <thus>; that is kept.
-- It writes < and > themselves as &lt; and &gt;: names, syntax and examples
-- have them as a script does (xtaDictionarySigns).
-- An entry of another library than xTalk Script itself (its "library", as
-- ideDocsFetchScriptData and ideDocsFetchLibraryEntries give it) names it
-- after its type: "JsonImport (handler, JSON Library)".
function xtaDictionaryText pTerm, pEntries
   local tCount, tText, tIndex, tLibrary, tBuilder
   put the number of elements of pEntries into tCount
   if tCount is 0 then
      return "The Dictionary has no entry for" && quote & pTerm & quote & \
            ". Look up a command, function, property or message by its name alone (topStack, not the topStack), or a word near it."
   end if
   if tCount is 1 then
      put "The Dictionary's entry for" && quote & pTerm & quote into tText
   else
      put "The Dictionary has" && tCount && "entries for" && quote & pTerm & quote into tText
   end if
   put " (a word in <angle brackets> in its text is the name of another entry):" & return after tText
   put false into tBuilder
   repeat with tIndex = 1 to tCount
      put xtaDictionaryEntryLibrary(pEntries[tIndex]) into tLibrary
      if pEntries[tIndex]["library"] is kDictionaryBuilderLibrary then
         put true into tBuilder
      end if
      if tIndex > kDictionaryMaxEntries or the number of chars of tText > kReadMaxChars then
         if tLibrary is empty then
            put return & "Also:" && xtaDictionarySigns(pEntries[tIndex]["display name"]) && "(" & pEntries[tIndex]["Type"] & ")" after tText
         else
            put return & "Also:" && xtaDictionarySigns(pEntries[tIndex]["display name"]) && "(" & xtaDictionaryKind(pEntries[tIndex]["Type"], tLibrary) & ")" after tText
         end if
      else
         put return & xtaDictionaryEntry(pEntries[tIndex]) after tText
      end if
   end repeat
   if tBuilder then
      put return & "xTalk Builder is the language extensions are written in, not xTalk Script: its entries are not for a stack's scripts." after tText
   end if
   return tText
end xtaDictionaryText

-- The library an entry is of, as the model is told it; empty for an entry
-- of xTalk Script itself, and for one that names no library, whose text
-- stays as it always was
private function xtaDictionaryEntryLibrary pEntry
   local tLibrary
   put pEntry["library"] into tLibrary
   if tLibrary is an array or tLibrary is empty or tLibrary is kDictionaryMainLibrary then
      return empty
   end if
   return xtaDictionaryLibraryName(tLibrary)
end xtaDictionaryEntryLibrary

-- What goes in brackets after an entry's name: its type and its library,
-- whichever it has
private function xtaDictionaryKind pType, pLibrary
   if pType is empty then
      return pLibrary
   end if
   if pLibrary is empty then
      return pType
   end if
   return pType & ", " & pLibrary
end xtaDictionaryKind

-- pText with the signs the Dictionary writes as HTML does, &lt; for < and
-- its like, as they are written in a script. It is for names, syntax and
-- examples. In an entry's text <p> is the name of another entry and
-- &lt;p&gt; a tag, so there they tell the two apart.
private function xtaDictionarySigns pText
   replace "&lt;" with "<" in pText
   replace "&gt;" with ">" in pText
   replace "&quot;" with quote in pText
   replace "&#44;" with comma in pText
   return pText
end xtaDictionarySigns

private function xtaDictionaryEntry pEntry
   local tText, tIndex, tKey, tKeys, tList, tName, tSeen, tDescription, tKind, tSign
   put xtaDictionarySigns(pEntry["display name"]) into tText
   put xtaDictionaryKind(pEntry["Type"], xtaDictionaryEntryLibrary(pEntry)) into tKind
   if tKind is not empty then
      put " (" & tKind & ")" after tText
   end if
   put return after tText
   if pEntry["Summary"] is not empty then
      put "Summary:" && pEntry["Summary"] & return after tText
   end if
   if the number of elements of pEntry["Syntax"] > 0 then
      put "Syntax:" & return after tText
      repeat with tIndex = 1 to the number of elements of pEntry["Syntax"]
         put xtaIndent(xtaDictionarySigns(pEntry["Syntax"][tIndex])) & return after tText
      end repeat
   end if
   if the number of elements of pEntry["params"] > 0 then
      put "Parameters:" & return after tText
      repeat with tIndex = 1 to the number of elements of pEntry["params"]
         put pEntry["params"][tIndex]["name"] into tName
         if pEntry["params"][tIndex]["type"] is not empty then
            put " (" & pEntry["params"][tIndex]["type"] & ")" after tName
         end if
         if pEntry["params"][tIndex]["description"] is not empty then
            put ":" && pEntry["params"][tIndex]["description"] after tName
         end if
         put xtaIndent(tName) & return after tText
      end repeat
   end if
   if pEntry["value"] is an array then
      put the keys of pEntry["value"] into tKeys
      sort lines of tKeys
      put "Returns:" & return after tText
      repeat for each line tKey in tKeys
         put xtaIndent(tKey & ":" && pEntry["value"][tKey]["description"]) & return after tText
      end repeat
   end if
   if pEntry["Description"] is not empty then
      put pEntry["Description"] into tDescription
      -- The name of an operator, in its angle brackets, as the sign alone:
      -- <&lt;> is easier to read as < than as <<>. In the entry of such an
      -- operator the rest of the signs are the operator too.
      repeat for each item tSign in kDictionaryFiledSigns
         replace "<" & tSign & ">" with xtaDictionarySigns(tSign) in tDescription
      end repeat
      if pEntry["display name"] is among the items of kDictionaryFiledSigns then
         put xtaDictionarySigns(tDescription) into tDescription
      end if
      if the number of chars of tDescription > kDictionaryMaxDescription then
         put char 1 to kDictionaryMaxDescription of tDescription & " ... (the rest is left out)" into tDescription
      end if
      put "Description:" & return & tDescription & return after tText
   end if
   repeat with tIndex = 1 to min(kDictionaryMaxExamples, the number of elements of pEntry["Example"])
      put "Example:" & return & xtaIndent(xtaDictionarySigns(pEntry["Example"][tIndex])) & return after tText
   end repeat
   if the number of elements of pEntry["Synonyms"] > 0 then
      put empty into tList
      repeat with tIndex = 1 to the number of elements of pEntry["Synonyms"]
         if tList is not empty then
            put ", " after tList
         end if
         put xtaDictionarySigns(pEntry["Synonyms"][tIndex]) after tList
      end repeat
      put "Synonyms:" && tList & return after tText
   end if
   if pEntry["References"] is an array then
      put the keys of pEntry["References"] into tKeys
      sort lines of tKeys
      put empty into tList
      repeat for each line tKey in tKeys
         repeat with tIndex = 1 to the number of elements of pEntry["References"][tKey]
            put tKey && xtaDictionarySigns(pEntry["References"][tKey][tIndex]) into tName
            if tSeen[tName] is true then
               next repeat
            end if
            put true into tSeen[tName]
            if tList is not empty then
               put ", " after tList
            end if
            put tName after tList
         end repeat
      end repeat
      if tList is not empty then
         put "See also:" && tList & return after tText
      end if
   end if
   if pEntry["Introduced"] is not empty then
      put "Introduced in" && pEntry["Introduced"] & "." & return after tText
   end if
   if pEntry["Changes"] is not empty then
      put "Changes:" && pEntry["Changes"] & return after tText
   end if
   return tText
end xtaDictionaryEntry

--------------------------------------------------------------------------------
-- The Dictionary, every library of it
--
-- The Dictionary tool of both plugins (the assistant's own and the MCP
-- bridge's lookup_dictionary) is xtaDictionaryLookup. It reads the IDE's
-- documentation library (the ideDocsFetch... functions of
-- revIDEDocumentationLibrary, which LiveCode 9.6.3's IDE has too), every
-- call inside try: where one is missing or fails, the lookup does what it
-- can with the rest, and at the least what it did before, when it read
-- xTalk Script's entries alone. Nothing here changes anything.
--
-- The index is one line for each entry of each library: its name, type,
-- library, synonyms, the version it was introduced in, its tags and its
-- summary, with tabs between them (xtaDictionaryIndexLine). The ranking
-- and the answers work on those lines, so they can be tried without an
-- IDE, on lines made up for the purpose.

-- What the Dictionary tool answers. pTerm: the name of an entry, to read
-- it whole. pSearch: words to find entries by, in their names and
-- summaries, for a short list of them. pType, pLibrary (a library's name or
-- part of it) and pNewOnly (true: only entries new in OXT-Beyond's engine)
-- narrow a search, and with no words they list what they leave. A term
-- wins over a search; with pLibrary it is read from that library, which is
-- how to read a library's entry of a name xTalk Script has too. Returns
-- "text" (for the model), "error" (true when it could not be done),
-- "found" (how many entries) and "summary" (one line for the assistant's
-- window).
function xtaDictionaryLookup pTerm, pSearch, pType, pLibrary, pNewOnly
   local tTerm, tSearch, tKind, tLibrary, tNewOnly, tAnswer
   put word 1 to -1 of pTerm into tTerm
   put xtaDictionarySigns(word 1 to -1 of pSearch) into tSearch
   put word 1 to -1 of pType into tKind
   put word 1 to -1 of pLibrary into tLibrary
   put (pNewOnly is true or pNewOnly is "yes" or pNewOnly is 1) into tNewOnly
   if tTerm is not empty then
      return xtaDictionaryTermAnswer(tTerm, tLibrary)
   end if
   if tSearch is not empty or tKind is not empty or tLibrary is not empty or tNewOnly then
      return xtaDictionarySearchAnswer(tSearch, tKind, tLibrary, tNewOnly)
   end if
   put "Give term, the name of an entry to read (topStack, not the topStack), or search, a word or two to find entries by." into tAnswer["text"]
   put true into tAnswer["error"]
   put 0 into tAnswer["found"]
   put "Looked up nothing in the Dictionary" into tAnswer["summary"]
   return tAnswer
end xtaDictionaryLookup

-- The entry named pTerm: xTalk Script's, as the lookup always gave it, or
-- when it has none, that of any other library. With pLibrary (a library's
-- name or part of it), the entry of that library: a widget's "enabled" is
-- read no other way, because xTalk Script has an entry of the name too.
-- When that library has none of the name, the answer is as without it,
-- and says so. After xTalk Script's entry one line says which libraries
-- have the name too.
private function xtaDictionaryTermAnswer pTerm, pLibrary
   local tTerm, tEntries, tError, tAnswer, tAlso
   put pTerm into tTerm
   put 0 into tAnswer["found"]
   if pLibrary is not empty then
      put xtaDictionaryEntriesNamed(tTerm, toLower(pLibrary), false) into tEntries
      if the number of elements of tEntries is 0 and word 1 of tTerm is "the" and the number of words of tTerm > 1 then
         put word 2 to -1 of tTerm into tTerm
         put xtaDictionaryEntriesNamed(tTerm, toLower(pLibrary), false) into tEntries
      end if
      if the number of elements of tEntries > 0 then
         put false into tAnswer["error"]
         put the number of elements of tEntries into tAnswer["found"]
         put xtaDictionaryText(tTerm, tEntries) into tAnswer["text"]
         put "Looked up" && quote & tTerm & quote && "in the Dictionary" into tAnswer["summary"]
         return tAnswer
      end if
      put pTerm into tTerm
   end if
   try
      put xtaDictionaryScriptEntries(tTerm) into tEntries
      -- "the topStack" is the entry "topStack"
      if the number of elements of tEntries is 0 and word 1 of tTerm is "the" and the number of words of tTerm > 1 then
         put word 2 to -1 of tTerm into tTerm
         put xtaDictionaryScriptEntries(tTerm) into tEntries
      end if
   catch tError
      put "The Dictionary cannot be read here." into tAnswer["text"]
      put true into tAnswer["error"]
      put "Could not look up" && quote & tTerm & quote && "(the Dictionary cannot be read)" into tAnswer["summary"]
      return tAnswer
   end try
   if the number of elements of tEntries is 0 then
      -- Not a word of xTalk Script: a handler of a library or a widget, perhaps
      put xtaDictionaryOtherEntries(pTerm, tTerm) into tEntries
   else
      put xtaDictionaryAlsoIn(tTerm) into tAlso
   end if
   put false into tAnswer["error"]
   put the number of elements of tEntries into tAnswer["found"]
   if tAnswer["found"] > 0 then
      put xtaDictionaryText(tTerm, tEntries) into tAnswer["text"]
      if tAlso is not empty then
         put return & tAlso after tAnswer["text"]
      end if
      put "Looked up" && quote & tTerm & quote && "in the Dictionary" into tAnswer["summary"]
   else if not xtaDictionaryCanBeRead() then
      -- (or "no entry" is said of a Dictionary that was not read)
      put "The Dictionary cannot be read here." into tAnswer["text"]
      put true into tAnswer["error"]
      put "Could not look up" && quote & tTerm & quote && "(the Dictionary cannot be read)" into tAnswer["summary"]
      return tAnswer
   else
      put xtaDictionaryNoEntry(tTerm) into tAnswer["text"]
      put "Looked up" && quote & tTerm & quote && "in the Dictionary: no entry" into tAnswer["summary"]
   end if
   if pLibrary is not empty then
      -- (or the model takes xTalk Script's entry for the library's)
      put return & "No library named like" && quote & pLibrary & quote && "has an entry named" && quote & tTerm & quote & \
            ", so this is the answer for" && quote & tTerm & quote && "alone." after tAnswer["text"]
   end if
   return tAnswer
end xtaDictionaryTermAnswer

-- xTalk Script's entries named pName, as the IDE gives them; throws where
-- the IDE cannot. It files < and > in a name as &lt; and &gt;, so the
-- entries of <, >, <=, >= and <> had "no entry" by their own names.
private function xtaDictionaryScriptEntries pName
   local tEntries
   put ideDocsFetchLCSData(pName) into tEntries
   if the number of elements of tEntries is 0 and (pName contains "<" or pName contains ">") then
      replace "<" with "&lt;" in pName
      replace ">" with "&gt;" in pName
      put ideDocsFetchLCSData(pName) into tEntries
   end if
   return tEntries
end xtaDictionaryScriptEntries

-- What is said after xTalk Script's entry of pName when a library has an
-- entry of the name too ("browser" is a word of the glossary, and the
-- Browser widget): which library, and how to read its entry. Empty when
-- none has, and where the IDE cannot tell. xTalk Builder is not named: it
-- shares many names, and no script can use it.
private function xtaDictionaryAlsoIn pName
   local tEntries, tKey, tLibrary, tLibraries, tError
   try
      put ideDocsFetchScriptData(pName) into tEntries
   catch tError
      return empty
   end try
   repeat with tKey = 1 to the number of elements of tEntries
      put tEntries[tKey]["library"] into tLibrary
      if tLibrary is an array or tLibrary is empty or tLibrary is kDictionaryMainLibrary or tLibrary is kDictionaryBuilderLibrary \
            or tLibrary is among the lines of tLibraries then
         next repeat
      end if
      put tLibrary & return after tLibraries
   end repeat
   if tLibraries is empty then
      return empty
   end if
   delete the last char of tLibraries
   sort lines of tLibraries
   if the number of lines of tLibraries is 1 then
      return "The library" && quote & tLibraries & quote && "has an entry named" && quote & pName & quote && \
            "too. To read it, give library" && quote & tLibraries & quote && "with the term."
   end if
   return "Other libraries have an entry named" && quote & pName & quote && "too:" && xtaDictionaryLibraryList(tLibraries) & \
         ". To read one, give its library with the term."
end xtaDictionaryAlsoIn

-- False when the Dictionary gives nothing at all: no entry to list, and
-- none for "put", which every Dictionary of the language has. The IDE's
-- library does not throw when its database is missing or does not open:
-- it answers every lookup with no entry, and a term was then said to have
-- none, as if the word were not in the language.
private function xtaDictionaryCanBeRead
   local tEntries, tError
   if xtaDictionaryIndex() is an array then
      return true
   end if
   try
      put ideDocsFetchLCSData("put") into tEntries
   catch tError
      put empty into tEntries
   end try
   return (the number of elements of tEntries > 0)
end xtaDictionaryCanBeRead

-- The entries named pAsked, or else pTerm (pAsked without its "the"), of
-- the libraries other than xTalk Script itself, keys 1 to N, each with its
-- "library"; empty when there is none. First those a script can call (the
-- data grid's, the installed extensions' and widgets'), which the IDE
-- gives by name; then those of any library left (xTalk Builder's), found
-- by the index.
private function xtaDictionaryOtherEntries pAsked, pTerm
   local tNames, tName, tFound, tError
   put pAsked into tNames
   if pTerm is not pAsked then
      put return & pTerm after tNames
   end if
   repeat for each line tName in tNames
      try
         put ideDocsFetchScriptData(tName) into tFound
      catch tError
         put empty into tFound
      end try
      if the number of elements of tFound > 0 then
         return tFound
      end if
   end repeat
   repeat for each line tName in tNames
      put xtaDictionaryEntriesNamed(tName, empty, true) into tFound
      if the number of elements of tFound > 0 then
         return tFound
      end if
   end repeat
   return empty
end xtaDictionaryOtherEntries

-- The entries named pName of the libraries the index has the name in,
-- keys 1 to N, each with its "library", xTalk Script's first; empty when
-- there is none. pLibrary (in lower case): only of the libraries whose
-- name holds it. pOthers true: not xTalk Script's own.
private function xtaDictionaryEntriesNamed pName, pLibrary, pOthers
   local tIndex, tLine, tLibraries, tLibrary, tEntries, tFound, tKey, tCount, tError
   -- (the index has a name as it is written in a script)
   put xtaDictionarySigns(pName) into pName
   put xtaDictionaryIndex() into tIndex
   if tIndex is not an array then
      return empty
   end if
   set the itemDelimiter to tab
   repeat for each line tLine in tIndex["lines"]
      if item 1 of tLine is not pName then
         next repeat
      end if
      if pOthers is true and item 3 of tLine is kDictionaryMainLibrary then
         next repeat
      end if
      if pLibrary is not empty and not xtaDictionaryLibraryIs(item 3 of tLine, pLibrary) then
         next repeat
      end if
      put true into tLibraries[item 3 of tLine]
   end repeat
   put 0 into tCount
   repeat for each line tLibrary in tIndex["libraries"]
      if tLibraries[tLibrary] is not true then
         next repeat
      end if
      try
         if tLibrary is kDictionaryMainLibrary then
            put xtaDictionaryScriptEntries(pName) into tEntries
         else
            put ideDocsFetchLibraryEntries(tLibrary) into tEntries
         end if
      catch tError
         put empty into tEntries
      end try
      repeat with tKey = 1 to the number of elements of tEntries
         if xtaDictionarySigns(tEntries[tKey]["display name"]) is pName then
            add 1 to tCount
            put tEntries[tKey] into tFound[tCount]
            put tLibrary into tFound[tCount]["library"]
         end if
      end repeat
   end repeat
   return tFound
end xtaDictionaryEntriesNamed

-- What the model is told when no library has an entry named pTerm. "No
-- entry" alone reads as "there is no such thing", so it says where it
-- looked and what the Dictionary does not hold, and names the nearest
-- entries.
private function xtaDictionaryNoEntry pTerm
   local tText, tIndex, tRanked, tLine, tCount
   put xtaDictionaryIndex() into tIndex
   put "The Dictionary has no entry for" && quote & pTerm & quote & ". That does not mean there is no such thing:" && \
         "a handler of a library that is not installed, or of the user's own stacks, is not in the Dictionary." into tText
   if tIndex is an array then
      put xtaDictionaryRank(tIndex["lines"], pTerm, empty, empty, false, true) into tRanked
      -- (a term of signs alone has no word to look for, and the ranking
      -- then gives every entry there is: none of them is near it)
      if tRanked["count"] > 0 and tRanked["words"] > 0 then
         put return & "The nearest entries:" after tText
         put 0 into tCount
         repeat for each line tLine in tRanked["lines"]
            add 1 to tCount
            if tCount > kDictionaryNearLines then
               exit repeat
            end if
            put return & xtaDictionaryListLine(tLine) after tText
         end repeat
      end if
   end if
   put return & "Look up an entry by its name alone (topStack, not the topStack), or give search with a word or two to find entries by what they do." after tText
   if tIndex is an array and tIndex["complete"] is true then
      put the number of lines of tIndex["libraries"] into tCount
      if tCount is 1 then
         put return & "It was looked for in the one library the Dictionary has here:" && xtaDictionaryLibraryList(tIndex["libraries"]) & "." after tText
      else
         put return & "It was looked for in the" && tCount && "libraries the Dictionary has here:" && xtaDictionaryLibraryList(tIndex["libraries"]) & "." after tText
      end if
   else
      put return & "It was looked for in xTalk Script alone: no other library of the Dictionary can be read in this IDE." after tText
   end if
   return tText
end xtaDictionaryNoEntry

-- A search of the Dictionary: a short list of the entries that have words
-- of pSearch, the best first, and how many more there are
private function xtaDictionarySearchAnswer pSearch, pType, pLibrary, pNewOnly
   local tAnswer, tIndex, tRanked, tNear, tText, tNarrow, tLine, tCount, tShown, tAsked
   put 0 into tAnswer["found"]
   put xtaDictionaryIndex() into tIndex
   if tIndex is not an array then
      put "The Dictionary cannot be read here." into tAnswer["text"]
      put true into tAnswer["error"]
      put "Could not search the Dictionary (it cannot be read)" into tAnswer["summary"]
      return tAnswer
   end if
   put false into tAnswer["error"]
   put xtaDictionaryNarrowed(pType, pLibrary, pNewOnly) into tNarrow
   put xtaDictionaryRank(tIndex["lines"], pSearch, pType, pLibrary, pNewOnly, false) into tRanked
   put tRanked["count"] into tCount
   put tCount into tAnswer["found"]
   if pSearch is empty then
      put "Listed entries of the Dictionary" & tNarrow into tAsked
   else
      put "Searched the Dictionary for" && quote & pSearch & quote into tAsked
   end if
   if tCount is 0 then
      if pSearch is empty then
         put "No entry of the Dictionary" && "is" && char 3 to -2 of tNarrow & "." into tText
      else
         put "No entry of the Dictionary has" && quote & pSearch & quote && "in its name or summary" & tNarrow & "." into tText
         -- A word spelt a letter or two away from an entry's name
         put xtaDictionaryRank(tIndex["lines"], pSearch, pType, pLibrary, pNewOnly, true) into tNear
         if tNear["count"] > 0 then
            put return & "The entries with the nearest names:" after tText
            put 0 into tShown
            repeat for each line tLine in tNear["lines"]
               add 1 to tShown
               if tShown > kDictionaryNearLines then
                  exit repeat
               end if
               put return & xtaDictionaryListLine(tLine) after tText
            end repeat
         end if
         put return & "Try one word, or another word for the same thing." after tText
      end if
      put tAsked & ": no entry" into tAnswer["summary"]
   else
      if pSearch is empty then
         put xtaDictionaryCount(tCount) && "of the Dictionary" & tNarrow & ", by name" into tText
      else if tRanked["matched"] < tRanked["words"] then
         put "No entry of the Dictionary has all of the words" && quote & pSearch & quote & tNarrow & "." && \
               xtaDictionaryCount(tCount) && "with" && tRanked["matched"] && "of them" into tText
         if tRanked["least"] < tRanked["matched"] then
            put " or fewer" after tText
         end if
         put ", best first" after tText
      else
         put xtaDictionaryCount(tCount) && "of the Dictionary for" && quote & pSearch & quote & tNarrow & ", best first" into tText
      end if
      if tCount > kDictionaryListLines then
         put ". The first" && kDictionaryListLines & ":" after tText
      else
         put ":" after tText
      end if
      put 0 into tShown
      repeat for each line tLine in tRanked["lines"]
         add 1 to tShown
         if tShown > kDictionaryListLines then
            exit repeat
         end if
         put return & xtaDictionaryListLine(tLine) after tText
      end repeat
      if tCount > kDictionaryListLines then
         -- (one more word no longer leaves fewer entries: an entry that
         -- lacks it stays in the list, further down)
         put return & "And" && tCount - kDictionaryListLines && "more. Give a type or a library to narrow it, or" after tText
         if tRanked["least"] < tRanked["matched"] and tRanked["matched"] is tRanked["words"] then
            put " put the words in quotes for only the entries that have them all." after tText
         else
            put " other words to bring other entries first." after tText
         end if
      end if
      put return & "Give an entry's name as term, with its library, to read it whole." after tText
      put tAsked & ":" && xtaDictionaryCount(tCount) into tAnswer["summary"]
   end if
   if pNewOnly then
      put return & "New in OXT-Beyond's engine: introduced in version" && kDictionaryNewMajor & "." & kDictionaryNewMinor && \
            "or later, so a script that uses one does not run on LiveCode Community 9. Libraries do not say when their entries came, so none of theirs is listed." after tText
   end if
   if tIndex["complete"] is not true then
      put return & "Only xTalk Script's entries can be read in this IDE, so no other library was searched." after tText
   end if
   put tText into tAnswer["text"]
   return tAnswer
end xtaDictionarySearchAnswer

-- "1 entry", "12 entries"
private function xtaDictionaryCount pCount
   if pCount is 1 then
      return "1 entry"
   end if
   return pCount && "entries"
end xtaDictionaryCount

-- How a search was narrowed, in brackets with a space before them, for its
-- answer; empty when it was not
private function xtaDictionaryNarrowed pType, pLibrary, pNewOnly
   local tText
   if pType is not empty then
      put "of type" && pType into tText
   end if
   if pLibrary is not empty then
      if tText is not empty then
         put ", " after tText
      end if
      put "of a library named like" && quote & pLibrary & quote after tText
   end if
   if pNewOnly then
      if tText is not empty then
         put ", " after tText
      end if
      put "new in OXT-Beyond's engine" after tText
   end if
   if tText is empty then
      return empty
   end if
   return " (" & tText & ")"
end xtaDictionaryNarrowed

-- The index of the Dictionary: "lines", one for each entry of each library
-- (xtaDictionaryIndexLine); "libraries", their names as the IDE files
-- them, one per line, xTalk Script's first; and "complete", true when
-- every library could be read, false when only xTalk Script's entries
-- could. Empty when the Dictionary cannot be read at all. It is made the
-- first time it is needed, which reads every entry (about a third of a
-- second for the 4,000 of OXT-Beyond's Dictionary), then kept, and made
-- again when the Dictionary has other libraries than it had (an extension
-- installed or removed), or when the file it is kept in has changed (one
-- brought up to date, with entries it did not have: xtaDictionaryStamp).
function xtaDictionaryIndex
   local tIndex, tNames, tOrdered, tName, tEntries, tPart, tLines, tLibraries, tError, tStamp
   try
      put ideDocsFetchLibraryNames() into tNames
   catch tError
      put empty into tNames
   end try
   -- (after the call above: an IDE's first look at its documentation may
   -- bring the file up to date)
   put xtaDictionaryStamp() into tStamp
   if sDictionaryIndex is an array and sDictionaryIndex["names"] is tNames and sDictionaryIndex["stamp"] is tStamp \
         and tStamp is not "changing" then
      return sDictionaryIndex
   end if
   -- xTalk Script first, and xTalk Builder, which no script can call, last
   if kDictionaryMainLibrary is among the lines of tNames then
      put kDictionaryMainLibrary & return into tOrdered
   end if
   repeat for each line tName in tNames
      if tName is not empty and tName is not kDictionaryMainLibrary and tName is not kDictionaryBuilderLibrary then
         put tName & return after tOrdered
      end if
   end repeat
   if kDictionaryBuilderLibrary is among the lines of tNames then
      put kDictionaryBuilderLibrary & return after tOrdered
   end if
   repeat for each line tName in tOrdered
      try
         put ideDocsFetchLibraryEntries(tName) into tEntries
      catch tError
         put empty into tEntries
      end try
      put xtaDictionaryLinesOf(tEntries, tName) into tPart
      if tPart is not empty then
         put tPart after tLines
         put tName & return after tLibraries
      end if
   end repeat
   put (tLines is not empty) into tIndex["complete"]
   if tLines is empty then
      -- An IDE whose documentation library has no list of the libraries:
      -- xTalk Script's entries, which are all the lookup read before
      try
         put ideDocsFetchLCSEntries() into tEntries
      catch tError
         put empty into tEntries
      end try
      put xtaDictionaryLinesOf(tEntries, kDictionaryMainLibrary) into tLines
      put kDictionaryMainLibrary & return into tLibraries
   end if
   if tLines is empty then
      return empty
   end if
   delete the last char of tLines
   delete the last char of tLibraries
   put tLines into tIndex["lines"]
   put tLibraries into tIndex["libraries"]
   put tNames into tIndex["names"]
   put tStamp into tIndex["stamp"]
   put tIndex into sDictionaryIndex
   return tIndex
end xtaDictionaryIndex

-- The size of the file the IDE keeps its documentation in, and when it was
-- last written, to tell when what the index was made from has changed.
-- "changing" when it was written less than two seconds ago: its time is
-- in whole seconds, so it may be written once more and look the same.
-- Empty where the IDE does not say where the file is.
private function xtaDictionaryStamp
   local tFolder, tFiles, tFile, tError
   try
      put revIDESpecialFolderPath("documentation cache") into tFolder
      if tFolder is empty then
         return empty
      end if
      put files(tFolder, "detailed") into tFiles
   catch tError
      return empty
   end try
   repeat for each line tFile in tFiles
      if item 1 of tFile is "api.sqlite" then
         if abs(the seconds - item 5 of tFile) < 2 then
            return "changing"
         end if
         return item 2 of tFile & comma & item 5 of tFile
      end if
   end repeat
   return empty
end xtaDictionaryStamp

-- Forgets the index, so that the next lookup that needs it reads the
-- Dictionary again
command xtaDictionaryForget
   put empty into sDictionaryIndex
end xtaDictionaryForget

-- The index lines of a library's entries (pEntries, as the IDE's
-- ideDocsFetchLibraryEntries gives them: keys 1 to N), each ending with a
-- return
private function xtaDictionaryLinesOf pEntries, pLibrary
   local tLines, tKey, tEntry, tLibrary
   if pEntries is not an array then
      return empty
   end if
   repeat with tKey = 1 to the number of elements of pEntries
      put pEntries[tKey] into tEntry
      if tEntry is not an array or tEntry["display name"] is empty then
         next repeat
      end if
      put tEntry["library"] into tLibrary
      if tLibrary is an array or tLibrary is empty then
         put pLibrary into tLibrary
      end if
      put xtaDictionaryIndexLine(xtaDictionarySigns(tEntry["display name"]), tEntry["Type"], tLibrary, tEntry["Summary"], \
            xtaDictionarySigns(xtaDictionaryCommaList(tEntry["Synonyms"])), xtaDictionaryCommaList(tEntry["Tags"]), tEntry["Introduced"]) & return after tLines
   end repeat
   return tLines
end xtaDictionaryLinesOf

-- An array with keys 1 to N as a list with commas; a text as it is
private function xtaDictionaryCommaList pValue
   local tList, tKey
   if pValue is not an array then
      return pValue
   end if
   repeat with tKey = 1 to the number of elements of pValue
      if pValue[tKey] is an array or pValue[tKey] is empty then
         next repeat
      end if
      if tList is not empty then
         put ", " after tList
      end if
      put pValue[tKey] after tList
   end repeat
   return tList
end xtaDictionaryCommaList

-- One line of the index: an entry's name, type, library, synonyms (with
-- commas between them), the version it was introduced in, its tags (with
-- commas) and its summary, with tabs between them
function xtaDictionaryIndexLine pName, pType, pLibrary, pSummary, pSynonyms, pTags, pIntroduced
   return xtaDictionaryField(pName) & tab & xtaDictionaryField(pType) & tab & xtaDictionaryField(pLibrary) & tab & \
         xtaDictionaryField(pSynonyms) & tab & xtaDictionaryField(pIntroduced) & tab & xtaDictionaryField(pTags) & tab & \
         xtaDictionaryField(pSummary)
end xtaDictionaryIndexLine

-- pText on one line with no tab in it, for the index
private function xtaDictionaryField pText
   if pText is an array then
      return empty
   end if
   replace tab with space in pText
   replace numToChar(13) with space in pText
   replace return with space in pText
   return word 1 to -1 of pText
end xtaDictionaryField

-- The lines of an index (pLines) that have words of pQuery, the best
-- first. Each word costs an entry the less the better it has the word: a
-- name that is it, then a synonym that is it, a name that begins with it,
-- a name or synonym that holds it, a summary or tag that holds it, and a
-- library whose name holds it; and with pNear true, for a term that has no
-- entry, a name spelt a letter away (two for a word of seven letters or
-- more), then a name the word holds. So a word in an entry's name counts
-- for more than one in its text. A word the entry does not have costs it
-- more than any of those, and the more the fewer entries have the word:
-- of "random number", few entries speak of random and many of a number,
-- so the entry "random" comes before the entry "number", and both stay in
-- the list. An entry with none of the words is not given. A name that is
-- all the words asked for comes first. With a quote in pQuery ("open
-- file" in quotes), only the entries that have all of the words are given,
-- or when none has, those with the most of them. pType, pLibrary and
-- pNewOnly leave only the entries of that type, of a library whose name
-- holds pLibrary, and new in OXT-Beyond's engine; with no word at all,
-- every entry they leave is given, by name. Returns "lines" (index lines),
-- "count" (how many), "words" (how many words were looked for), and
-- "matched" and "least" (the most and the fewest of them that an entry
-- given has).
function xtaDictionaryRank pLines, pQuery, pType, pLibrary, pNewOnly, pNear
   local tWords, tWordCount, tPhrase, tWanted, tWantedLibrary, tLine, tWord, tAny, tName
   local tMatched, tScore, tOne, tBest, tLeast, tList, tOut, tResult
   local tKept, tScores, tAt, tHave, tTotal, tMiss, tAsked, tEveryWord
   put xtaDictionaryWords(pQuery) into tWords
   put the number of lines of tWords into tWordCount
   put tWords into tPhrase
   replace return with space in tPhrase
   put (pQuery contains quote) into tEveryWord
   put pQuery into tAsked
   replace quote with space in tAsked
   put word 1 to -1 of tAsked into tAsked
   put toLower(word 1 to -1 of pType) into tWanted
   put toLower(word 1 to -1 of pLibrary) into tWantedLibrary
   put 0 into tBest
   put tWordCount into tLeast
   put 0 into tTotal
   set the itemDelimiter to tab
   -- First what each entry has of each word, and how many entries have it
   repeat for each line tLine in pLines
      put item 1 of tLine into tName
      if tName is empty then
         next repeat
      end if
      if tWanted is not empty and not xtaDictionaryTypeIs(item 2 of tLine, tWanted) then
         next repeat
      end if
      if tWantedLibrary is not empty and not xtaDictionaryLibraryIs(item 3 of tLine, tWantedLibrary) then
         next repeat
      end if
      if pNewOnly is true and not xtaDictionaryIsNew(item 5 of tLine) then
         next repeat
      end if
      add 1 to tTotal
      -- Most lines have none of the words: those are told apart at once
      if tWordCount > 0 and pNear is not true then
         put false into tAny
         repeat for each line tWord in tWords
            if tLine contains tWord then
               put true into tAny
               exit repeat
            end if
         end repeat
         if not tAny then
            next repeat
         end if
      end if
      put 0 into tMatched
      put empty into tScores
      if (tWordCount > 1 and (tName is tPhrase or (tName contains space and xtaDictionaryPhrase(tName) is tPhrase))) \
            or (tAsked contains space and tName is tAsked) then
         -- The name is the whole of what was asked for ("write to file"
         -- for "write to a file" too, and "spray can", of which only
         -- "spray" is looked for)
         put tWordCount into tMatched
         put "all" into tScores
         repeat with tAt = 1 to tWordCount
            add 1 to tHave[tAt]
         end repeat
      else
         put 0 into tAt
         repeat for each line tWord in tWords
            add 1 to tAt
            put xtaDictionaryWordScore(tWord, tName, item 4 of tLine, item 6 of tLine, item 7 of tLine, item 3 of tLine, pNear) into tOne
            if tOne > 0 then
               add 1 to tMatched
               add 1 to tHave[tAt]
            end if
            put tOne & space after tScores
         end repeat
         if tWordCount > 0 and tMatched is 0 then
            next repeat
         end if
      end if
      put 0 into tScore
      if tWordCount > 0 then
         -- After the words of the language and the handlers of libraries:
         -- the entries that explain a term, and xTalk Builder's
         if item 2 of tLine is "glossary" then
            add 3000 to tScore
         end if
         if item 3 of tLine is kDictionaryBuilderLibrary then
            add 6000 to tScore
         end if
      end if
      if tMatched > tBest then
         put tMatched into tBest
      end if
      if tMatched < tLeast then
         put tMatched into tLeast
      end if
      put tScore & tab & tScores & tab & tLine & return after tKept
   end repeat
   -- Then what it costs not to have each word
   repeat with tAt = 1 to tWordCount
      if tHave[tAt] * 100 < tTotal then
         put kDictionaryMissRare into tMiss[tAt]
      else if tHave[tAt] * 20 < tTotal then
         put kDictionaryMissFewer into tMiss[tAt]
      else
         put kDictionaryMissCommon into tMiss[tAt]
      end if
   end repeat
   repeat for each line tLine in tKept
      put item 1 of tLine into tScore
      put tWordCount into tMatched
      if item 2 of tLine is not "all" then
         put 0 into tAt
         repeat for each word tOne in item 2 of tLine
            add 1 to tAt
            if tOne is 0 then
               subtract 1 from tMatched
               add tMiss[tAt] to tScore
            else
               add tOne to tScore
            end if
         end repeat
      end if
      if tEveryWord and tMatched < tBest then
         next repeat
      end if
      put tScore & tab & item 3 to -1 of tLine & return after tList
   end repeat
   if tEveryWord then
      put tBest into tLeast
   end if
   if the last char of tList is return then
      delete the last char of tList
   end if
   -- By score, and by name where the scores are the same (a sort keeps the
   -- order of lines that are equal, so the lesser key is sorted first)
   sort lines of tList by item 2 of each
   sort lines of tList numeric by item 1 of each
   repeat for each line tLine in tList
      put item 2 to -1 of tLine & return after tOut
   end repeat
   if the last char of tOut is return then
      delete the last char of tOut
   end if
   put tOut into tResult["lines"]
   put the number of lines of tOut into tResult["count"]
   put tWordCount into tResult["words"]
   put tBest into tResult["matched"]
   put min(tLeast, tBest) into tResult["least"]
   return tResult
end xtaDictionaryRank

-- The words of a search, in lower case, one per line, each once, at most
-- eight. Of several words, those that say nothing of what is looked for
-- (kDictionarySmallWords: "a", "the", "to", "of", "how", "in" and their
-- like) are left out, unless nothing else is left. A short word that is
-- not one of them stays: "go" in "go to next card" is the entry wanted.
private function xtaDictionaryWords pQuery
   local tQuery, tWord, tWords, tSeen, tCount, tAll, tPass
   put toLower(pQuery) into tQuery
   replace comma with space in tQuery
   replace quote with space in tQuery
   put the number of words of tQuery into tAll
   repeat with tPass = 1 to 2
      put 0 into tCount
      repeat for each word tWord in tQuery
         if tPass is 1 and tAll > 1 and tWord is among the items of kDictionarySmallWords then
            next repeat
         end if
         if tSeen[tWord] is true then
            next repeat
         end if
         put true into tSeen[tWord]
         put tWord & return after tWords
         add 1 to tCount
         if tCount >= 8 then
            exit repeat
         end if
      end repeat
      if tWords is not empty then
         exit repeat
      end if
   end repeat
   delete the last char of tWords
   return tWords
end xtaDictionaryWords

-- The words of a name as a search keeps them, with spaces between: "write
-- to file" is "write file", which is what a search for "write to a file"
-- looks for
private function xtaDictionaryPhrase pName
   local tPhrase
   put xtaDictionaryWords(pName) into tPhrase
   replace return with space in tPhrase
   return tPhrase
end xtaDictionaryPhrase

-- How well an entry answers one word (in lower case): 0 when it does not,
-- else the lower the better, in steps of 10000 from one kind of match to
-- the next (see xtaDictionaryRank), plus, among names that begin with the
-- word or hold it, how much longer the name is
private function xtaDictionaryWordScore pWord, pName, pSynonyms, pTags, pSummary, pLibrary, pNear
   local tLength, tNameLength, tLimit, tDistance
   put the number of chars of pWord into tLength
   put the number of chars of pName into tNameLength
   if pName is pWord then
      return 10000
   end if
   if pSynonyms is not empty and xtaDictionaryListHas(pSynonyms, pWord) then
      return 20000
   end if
   if pName begins with pWord then
      return 30000 + min(999, tNameLength - tLength)
   end if
   -- A word of one or two letters is in too many names and summaries to
   -- find anything by
   if tLength < 3 then
      return 0
   end if
   if pName contains pWord then
      return 40000 + min(999, tNameLength - tLength)
   end if
   if pSynonyms contains pWord then
      return 40999
   end if
   if pTags contains pWord or pSummary contains pWord then
      return 50000
   end if
   -- (the name of an extension's library; every entry of xTalk Script and
   -- of xTalk Builder has those names)
   if pLibrary is not kDictionaryMainLibrary and pLibrary is not kDictionaryBuilderLibrary and pLibrary contains pWord then
      return 60000
   end if
   if pNear is true then
      -- Two letters changed places (lenght for length): the commonest slip
      if tNameLength is tLength and xtaDictionaryIsSwap(pWord, pName) then
         return 70000
      end if
      if tLength <= 6 then
         put 1 into tLimit
      else
         put 2 into tLimit
      end if
      if abs(tNameLength - tLength) <= tLimit then
         put xtaEditDistance(pWord, toLower(pName), tLimit) into tDistance
         if tDistance <= tLimit then
            return 70000 + tDistance * 100 + abs(tNameLength - tLength)
         end if
      end if
      if tNameLength >= 5 and pWord contains pName then
         return 80000 + min(999, tLength - tNameLength)
      end if
   end if
   return 0
end xtaDictionaryWordScore

-- True when pA is pB with two letters next to each other changed places
-- (both of the same length)
private function xtaDictionaryIsSwap pA, pB
   local tAt, tLength
   put the number of chars of pA into tLength
   repeat with tAt = 1 to tLength - 1
      if char tAt of pA is not char tAt of pB then
         return char tAt of pA is char tAt + 1 of pB and char tAt + 1 of pA is char tAt of pB \
               and char tAt + 2 to -1 of pA is char tAt + 2 to -1 of pB
      end if
   end repeat
   return false
end xtaDictionaryIsSwap

-- True when pWord is one of the names of pList (names with commas between)
private function xtaDictionaryListHas pList, pWord
   local tOne
   repeat for each item tOne in pList
      if word 1 to -1 of tOne is pWord then
         return true
      end if
   end repeat
   return false
end xtaDictionaryListHas

-- True when an entry of type pEntryType is of the type asked for (pType,
-- in lower case): the same word, its plural, or a part of it of four
-- letters or more ("control" for a control structure). A library's
-- handler is a command or a function to the script that calls it.
private function xtaDictionaryTypeIs pEntryType, pType
   if pEntryType is pType then
      return true
   end if
   if pType ends with "s" and pEntryType is char 1 to -2 of pType then
      return true
   end if
   if pEntryType is "handler" and pType is among the items of "command,commands,function,functions" then
      return true
   end if
   return the number of chars of pType >= 4 and pEntryType contains pType
end xtaDictionaryTypeIs

-- True when the library pEntryLibrary is one asked for by pLibrary (in
-- lower case): its name, as the IDE files it or as the model is told it,
-- holds it, with or without the spaces ("datagrid" for Data Grid)
private function xtaDictionaryLibraryIs pEntryLibrary, pLibrary
   local tName, tWanted
   put xtaDictionaryLibraryName(pEntryLibrary) into tName
   if pEntryLibrary contains pLibrary or tName contains pLibrary then
      return true
   end if
   put pLibrary into tWanted
   replace space with empty in tWanted
   replace space with empty in tName
   return tWanted is not empty and tName contains tWanted
end xtaDictionaryLibraryIs

-- What the model is told a library is called: xTalk Script and xTalk
-- Builder for the two the IDE files under LiveCode's names
private function xtaDictionaryLibraryName pLibrary
   if pLibrary is kDictionaryMainLibrary then
      return "xTalk Script"
   end if
   if pLibrary is kDictionaryBuilderLibrary then
      return "xTalk Builder"
   end if
   return pLibrary
end xtaDictionaryLibraryName

-- The names of the libraries (pLibraries, one per line) for a sentence:
-- with commas, and "and N more" after the first hundred
private function xtaDictionaryLibraryList pLibraries
   local tList, tName, tCount
   put 0 into tCount
   repeat for each line tName in pLibraries
      add 1 to tCount
      if tCount > kDictionaryMaxLibraryNames then
         put " and" && the number of lines of pLibraries - kDictionaryMaxLibraryNames && "more" after tList
         exit repeat
      end if
      if tList is not empty then
         put ", " after tList
      end if
      put xtaDictionaryLibraryName(tName) after tList
   end repeat
   return tList
end xtaDictionaryLibraryList

-- True when an entry introduced in pIntroduced ("9.7.1") is new in
-- OXT-Beyond's engine: in 9.7 or later. An entry that does not say when it
-- came (a library's) is not taken for new.
function xtaDictionaryIsNew pIntroduced
   local tVersion, tMajor, tMinor
   put word 1 of pIntroduced into tVersion
   set the itemDelimiter to "."
   put item 1 of tVersion into tMajor
   put item 2 of tVersion into tMinor
   if tMajor is not an integer then
      return false
   end if
   if tMinor is not an integer then
      put 0 into tMinor
   end if
   return tMajor > kDictionaryNewMajor or (tMajor is kDictionaryNewMajor and tMinor >= kDictionaryNewMinor)
end xtaDictionaryIsNew

-- A line of the index as the model reads it in a list:
-- "name (type, library): summary"
function xtaDictionaryListLine pLine
   local tText, tKind, tSummary
   set the itemDelimiter to tab
   put item 1 of pLine into tText
   put xtaDictionaryKind(item 2 of pLine, xtaDictionaryLibraryName(item 3 of pLine)) into tKind
   if tKind is not empty then
      put " (" & tKind & ")" after tText
   end if
   put xtaDictionaryPlain(item 7 of pLine) into tSummary
   if the number of chars of tSummary > kDictionarySummaryChars then
      put char 1 to kDictionarySummaryChars of tSummary & " ..." into tSummary
   end if
   if tSummary is not empty then
      put ":" && tSummary after tText
   end if
   return tText
end xtaDictionaryListLine

-- A summary without the marks the Dictionary puts round a word that is
-- another entry: <put> is put, <return|returns> is returns and
-- <URL(keyword)> is URL
private function xtaDictionaryPlain pText
   local tOut, tInner, tShown, tGuard
   put pText into tOut
   put 0 into tGuard
   set the itemDelimiter to "|"
   repeat while tGuard < 40 and matchText(tOut, "<([^<>\s][^<>]*)>", tInner)
      add 1 to tGuard
      put tInner into tShown
      if the number of items of tShown > 1 then
         put item -1 of tShown into tShown
      else if the last char of tShown is ")" and offset("(", tShown) > 1 then
         put char 1 to offset("(", tShown) - 1 of tShown into tShown
      end if
      replace "<" & tInner & ">" with tShown in tOut
   end repeat
   return tOut
end xtaDictionaryPlain

-- pText with every line indented by four spaces
private function xtaIndent pText
   replace return with return & "    " in pText
   return "    " & pText
end xtaIndent

-- An execution error as the engine reports it (pTrace: lines of
-- "code,line,column,hint", the most telling first, as the IDE's errorDialog
-- message has it), as text for the model. A line with code 353 names the
-- object whose script the lines before it were in. The message of a code
-- is that line of the scriptExecutionErrors (empty in a standalone); an
-- error a script threw itself is its own text.
function xtaErrorText pTrace
   local tLine, tCode, tLineNumber, tColumn, tHint, tMessage, tText
   replace crlf with return in pTrace
   repeat for each line tLine in pTrace
      if word 1 to -1 of tLine is empty then
         next repeat
      end if
      put item 1 of tLine into tCode
      if tCode is not an integer then
         put "- thrown by the script:" && tLine & return after tText
         next repeat
      end if
      put item 2 of tLine into tLineNumber
      put item 3 of tLine into tColumn
      put item 4 to -1 of tLine into tHint
      if tCode is kObjectNameError then
         put "- in the script of" && tHint & return after tText
         next repeat
      end if
      put empty into tMessage
      if tCode > 0 then
         put line tCode of the scriptExecutionErrors into tMessage
      end if
      if tMessage is empty then
         put "error" && tCode into tMessage
      else
         put " (error" && tCode & ")" after tMessage
      end if
      put "- " & tMessage after tText
      if tLineNumber is an integer then
         if tLineNumber > 0 then
            put ", line" && tLineNumber after tText
            if tColumn is an integer then
               if tColumn > 0 then
                  put ", column" && tColumn after tText
               end if
            end if
         end if
      end if
      if tHint is not empty then
         put ", near" && quote & tHint & quote after tText
      end if
      put return after tText
   end repeat
   if tText is not empty then
      delete the last char of tText
   end if
   return tText
end xtaErrorText

-- Where an execution error happened: an array with "object" (the object
-- the first line with code 353 names) and "line" (the first line number
-- given, in that object's script), either empty when the trace has none
function xtaErrorWhere pTrace
   local tLine, tWhere
   replace crlf with return in pTrace
   repeat for each line tLine in pTrace
      if item 1 of tLine is kObjectNameError then
         if tWhere["object"] is empty then
            put item 4 to -1 of tLine into tWhere["object"]
         end if
      else if tWhere["line"] is empty and item 2 of tLine is an integer then
         if item 2 of tLine > 0 then
            put item 2 of tLine into tWhere["line"]
         end if
      end if
   end repeat
   return tWhere
end xtaErrorWhere

-- The lines of pScript around line pLine, numbered, pLine marked with ">"
function xtaScriptExcerpt pScript, pLine
   local tFrom, tTo, tIndex, tText
   replace crlf with return in pScript
   if pLine is not an integer then
      return empty
   end if
   if pLine < 1 or pLine > the number of lines of pScript then
      return empty
   end if
   put max(1, pLine - kExcerptLines) into tFrom
   put min(the number of lines of pScript, pLine + kExcerptLines) into tTo
   repeat with tIndex = tFrom to tTo
      if tIndex is pLine then
         put ">" after tText
      else
         put space after tText
      end if
      put tIndex & ":" && line tIndex of pScript & return after tText
   end repeat
   delete the last char of tText
   return tText
end xtaScriptExcerpt

-- What the last error says of the script it was in, pName: its lines around
-- the error (pLine), marked. pThen is that script as it was when the error
-- came, pNow as it is now. When it has changed since, the line with that
-- number may be another one by now, which was once marked as the error's:
-- the lines are those of then, and the text says so. pThen is empty when it
-- could not be read. Empty when there is no such line.
function xtaErrorScriptText pName, pThen, pNow, pLine
   local tExcerpt
   set the caseSensitive to true
   if pThen is empty or pThen is pNow then
      put xtaScriptExcerpt(pNow, pLine) into tExcerpt
      if tExcerpt is empty then
         return empty
      end if
      return "The script of" && pName & ", around line" && pLine & ":" & return & tExcerpt
   end if
   put xtaScriptExcerpt(pThen, pLine) into tExcerpt
   if tExcerpt is empty then
      return empty
   end if
   return "The script of" && pName && "has changed since the error. Around line" && pLine && "it was this then (line numbers of then; read the script again for how it is now):" & return & tExcerpt
end xtaErrorScriptText

-- Names that do not read back
--
-- A tool keeps an object by its long id, and the engine reads that text
-- again each time it is used as a reference. It takes a name in it to end
-- at the first quotation mark and goes on reading: used so, the long id of
-- a substack whose name is
--    a" of stack the value of "f()
-- calls f, with messages locked too. A stack somebody else made can hold
-- such a name. So a long id is only used once xtaIsPlainId says that it
-- names what it looks like, and the substacks of a stack are gone through
-- by xtaSubstacks, which leaves such a one out. (Naming a stack by a
-- variable that holds its name, stack tName, reads nothing.)

-- The characters that xtaShownText shows as a mark: controls but tab and
-- return, the other ends of a line, and those that set the direction of
-- the text
constant kNotSeen = "1,2,3,4,5,6,7,8,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31,127,133,1564,8206,8207,8232,8233,8234,8235,8236,8237,8238,8294,8295,8296,8297"

-- True when pId, the long id of a stack or of an object in one, reads back
-- as that object: no stack's name in it, and no file's path, has a
-- quotation mark or a line break of its own
function xtaIsPlainId pId
   return matchText(pId, "^([A-Za-z ]+ id [0-9]+ of )*stack " & quote & "[^\r\n" & quote & "]*" & quote & \
         "( of stack " & quote & "[^\r\n" & quote & "]*" & quote & ")?\z")
end xtaIsPlainId

-- The substacks of the main stack pStack (a long id) that a tool can work
-- with: their long ids, one per line, in the stack's own order. Left out
-- are those whose long id does not read back, and those named with a
-- number, which the engine takes for the id of a stack.
function xtaSubstacks pStack
   local tLeft
   return xtaSubstacksRead(pStack, tLeft)
end xtaSubstacks

-- The names of the substacks that xtaSubstacks leaves out, one per line
-- (one with a line break in it takes several)
function xtaSubstacksLeftOut pStack
   local tLeft
   get xtaSubstacksRead(pStack, tLeft)
   return tLeft
end xtaSubstacksLeftOut

private function xtaSubstacksRead pStack, @rLeft
   local tName, tId, tList, tError
   put empty into rLeft
   if not xtaIsPlainId(pStack) then
      return empty
   end if
   repeat for each line tName in the substacks of pStack
      put empty into tId
      try
         if quote is not in tName and there is a stack tName of pStack then
            put the long id of stack tName of pStack into tId
         end if
      catch tError
         put empty into tId
      end try
      -- (compared as text: a stack found by a number has another name)
      if tId begins with ("stack" && quote & tName & quote && "of stack" && quote) and xtaIsPlainId(tId) then
         put tId & return after tList
      else if tName is not empty then
         put tName & return after rLeft
      end if
   end repeat
   delete the last char of tList
   delete the last char of rLeft
   return tList
end xtaSubstacksRead

-- What a tool's answer says of them, a sentence, or empty when there are
-- none. The model tells the user why a substack that they see is missing.
function xtaLeftOutText pStack
   local tName, tLeft, tCount, tText
   put xtaSubstacksLeftOut(pStack) into tLeft
   if tLeft is empty then
      return empty
   end if
   put 0 into tCount
   repeat for each line tName in tLeft
      add 1 to tCount
      if tCount > 5 then
         put "and more, " after tText
         exit repeat
      end if
      if the number of chars of tName > 60 then
         put char 1 to 57 of tName & "..." into tName
      end if
      put quote & tName & quote & ", " after tText
   end repeat
   delete char -2 to -1 of tText
   return "(Not reached by these tools:" && tText & ". A substack's name must not be a number, nor have a quotation mark or a line break in it. The user can rename it.)"
end xtaLeftOutText

-- The long id of the stack named pName (a line of the openStacks), or of
-- its main stack when its own does not read back; empty when neither does
function xtaReadableStack pName
   local tId, tMain, tError
   try
      put the long id of stack pName into tId
      if not xtaIsPlainId(tId) then
         put the mainStack of stack pName into tMain
         put the long id of stack tMain into tId
      end if
   catch tError
      put empty into tId
   end try
   if xtaIsPlainId(tId) then
      return tId
   end if
   return empty
end xtaReadableStack

-- pText as a question shows it to the user: a name, a path or code that
-- somebody else wrote cannot pass for the question's own words. Characters
-- that begin a new line or turn the order of the letters around without
-- being seen (a vertical tab, U+202E) are shown as one that is
-- (U+FFFD); returns and tabs stay.
function xtaShownText pText
   local tMark, tCode
   put numToCodepoint(65533) into tMark
   if tMark is empty then
      put "?" into tMark
   end if
   repeat for each item tCode in kNotSeen
      replace numToCodepoint(tCode) with tMark in pText
   end repeat
   return pText
end xtaShownText

-- The path pPath as a question shows it: on one line, and of a very long
-- one its beginning and its end, so that what the question says after it
-- is seen
function xtaShownPath pPath
   replace return with numToCodepoint(65533) in pPath
   if the number of chars of pPath > 400 then
      put char 1 to 200 of pPath & " [...] " & char -190 to -1 of pPath into pPath
   end if
   return xtaShownText(pPath)
end xtaShownPath

-- The long id of the behavior of pObject, or empty when it has none, or
-- one whose stack's name does not read back: a file keeps that name as
-- text
function xtaBehaviorOf pObject
   local tBehavior
   put the behavior of pObject into tBehavior
   if tBehavior is empty or not xtaIsPlainId(tBehavior) then
      return empty
   end if
   return the long id of tBehavior
end xtaBehaviorOf

-- An outline of the main stack pStack and its substacks, for the model:
-- each stack, its cards, and the controls on each (their type, name, id
-- and rect, a group's controls under it), with how many lines each script
-- has. A group on more than one card is listed under the first. The
-- outline stops at kReadMaxChars, and says so; and it names the substacks
-- it leaves out (xtaSubstacks).
function xtaStackOutline pStack
   local tText, tSub, tSeen, tCut, tLeft
   put the long id of pStack into pStack
   put xtaStackLines(pStack, tSeen) into tText
   repeat for each line tSub in xtaSubstacks(pStack)
      if the number of chars of tText > kReadMaxChars then
         exit repeat
      end if
      put empty into tSeen
      put xtaStackLines(tSub, tSeen) after tText
   end repeat
   if the number of chars of tText > kReadMaxChars then
      put char 1 to kReadMaxChars of tText into tText
      put the number of lines of tText into tCut
      delete line tCut of tText
      put "(The outline stops here, at its length limit. Ask for a card by its stack and id to see its controls.)" after tText
   else
      delete the last char of tText
   end if
   put xtaLeftOutText(pStack) into tLeft
   if tLeft is not empty then
      put return & tLeft after tText
   end if
   return tText
end xtaStackOutline

-- One stack of the outline, and its cards and controls; xSeen keeps which
-- controls are listed already
private function xtaStackLines pStack, @xSeen
   local tText, tIndex, tCard
   if the mainStack of pStack is the short name of pStack then
      put "Stack" into tText
   else
      put "Substack" into tText
   end if
   put space & xtaQuoted(the short name of pStack) after tText
   if the title of pStack is not empty and the title of pStack is not the short name of pStack then
      put ", titled" && xtaQuoted(the title of pStack) after tText
   end if
   put "," && the width of pStack && "x" && the height of pStack & "," && the number of cards of pStack && "cards" after tText
   put xtaScriptNote(pStack) & return after tText
   repeat with tIndex = 1 to the number of cards of pStack
      put the long id of card tIndex of pStack into tCard
      put "  " & xtaNamed(tCard) & xtaScriptNote(tCard) & return after tText
      put xtaControlLines(tCard, xSeen, "    ") after tText
   end repeat
   return tText
end xtaStackLines

-- The controls of the card pCard, one per line, each group's controls
-- under it; xSeen has, by id, the card each was listed on before
private function xtaControlLines pCard, @xSeen, pIndent
   local tText, tIndex, tControl, tId, tDepth
   repeat with tIndex = 1 to the number of controls of pCard
      put the long id of control tIndex of pCard into tControl
      put the id of tControl into tId
      put xtaCountOf(" of group id ", tControl) into tDepth
      if xSeen[tId] is not empty then
         -- A group on this card that was listed under another
         if tDepth is 0 then
            put pIndent & xtaNamed(tControl) & ": also on" && xSeen[tId] & ", with its controls" & return after tText
         end if
         next repeat
      end if
      put xtaRef(pCard) into xSeen[tId]
      repeat tDepth times
         put "  " after tText
      end repeat
      put pIndent & xtaControlLine(tControl) & return after tText
   end repeat
   return tText
end xtaControlLines

-- One control: its type, name, id and rect, what kind of widget, whether
-- it is hidden, its behavior, and how long its script is
private function xtaControlLine pControl
   local tText
   put xtaNamed(pControl) && "at" && the rect of pControl into tText
   if word 1 of the name of pControl is "widget" then
      put ", kind" && the kind of pControl after tText
   end if
   if not the visible of pControl then
      put ", hidden" after tText
   end if
   if the behavior of pControl is not empty then
      put ", behavior" && the behavior of pControl after tText
   end if
   return tText & xtaScriptNote(pControl)
end xtaControlLine

-- ", script: N lines" for an object with a script, else empty
private function xtaScriptNote pObject
   local tScript
   put the script of pObject into tScript
   if tScript is empty then
      return empty
   end if
   return ", script:" && the number of lines of tScript && "lines"
end xtaScriptNote

-- One object of the user's stack, for the model: what and where it is, its
-- properties that have a short value, the names of its custom properties,
-- the text of a field, the controls of a card or the cards of a stack, and
-- its script. With pLean (the MCP bridge's read_stack), only the
-- properties a new object of its type would not have, and the values of
-- its custom properties (a long or many-line one by its length).
function xtaObjectText pObject, pLean
   local tText, tType, tProps, tKeys, tKey, tValue, tList, tScript, tCard, tSeen, tIndex, tDefaults, tCustom
   put the long id of pObject into pObject
   put word 1 of the name of pObject into tType
   put xtaNamed(pObject) into tText
   if tType is "stack" then
      if the mainStack of pObject is not the short name of pObject then
         put ", a substack of" && xtaQuoted(the mainStack of pObject) after tText
      end if
   else
      if tType is not "card" then
         -- The card is in the control's long id, which the engine wrote
         put char offset(" card id ", pObject) + 1 to -1 of pObject into tCard
         put " on" && xtaRef(tCard) after tText
      end if
      put " of stack" && xtaQuoted(the short name of xtaStackOfLongId(pObject)) after tText
   end if
   put return after tText

   put the properties of pObject into tProps
   put the keys of tProps into tKeys
   sort lines of tKeys
   if pLean is true then
      put xtaTemplateProperties(tType) into tDefaults
   end if
   if tDefaults is an array then
      put "Properties (those with a short value that a new" && tType && "does not have):" & return after tText
   else
      put "Properties (those with a short value):" & return after tText
   end if
   repeat for each line tKey in tKeys
      put tProps[tKey] into tValue
      if tValue is an array or tValue is empty or the number of chars of tValue > kMaxPropertyChars then
         next repeat
      end if
      if matchText(tValue, "[[:cntrl:]]") then
         next repeat
      end if
      if tDefaults is an array and tKey is among the keys of tDefaults then
         -- Compared as text, never as numbers
         if ("v" & tDefaults[tKey]) is ("v" & tValue) then
            next repeat
         end if
      end if
      put "  " & tKey & ":" && tValue & return after tText
   end repeat
   put empty into tList
   if pLean is true then
      put the customProperties of pObject into tCustom
      repeat for each line tKey in the keys of tCustom
         put tCustom[tKey] into tValue
         if tValue is an array then
            put "(an array)" into tValue
         else if the number of chars of tValue > kMaxPropertyChars or matchText(tValue, "[[:cntrl:]]") then
            put "(" & the number of chars of tValue && "characters, in" && the number of lines of tValue && "lines)" into tValue
         end if
         put "  " & tKey & ":" && tValue & return after tList
      end repeat
      if tList is not empty then
         put "Custom properties:" & return & tList after tText
      end if
   else
      repeat for each line tKey in the customKeys of pObject
         if tList is not empty then
            put ", " after tList
         end if
         put tKey after tList
      end repeat
      if tList is not empty then
         put "Custom properties (names only):" && tList & return after tText
      end if
   end if
   put empty into tList
   repeat for each line tKey in the customPropertySets of pObject
      if tList is not empty then
         put ", " after tList
      end if
      put tKey after tList
   end repeat
   if tList is not empty then
      put "Custom property sets:" && tList & return after tText
   end if

   switch tType
      case "field"
         put "Text:" & return & xtaCut(the text of pObject, kReadMaxChars div 4) & return after tText
         break
      case "button"
         if the text of pObject is not empty then
            put "Menu items or text:" & return & xtaCut(the text of pObject, kReadMaxChars div 8) & return after tText
         end if
         break
      case "card"
         put "Controls:" & return & xtaControlLines(pObject, tSeen, "  ") after tText
         break
      case "stack"
         put "Cards:" & return after tText
         repeat with tIndex = 1 to the number of cards of pObject
            put "  " & xtaNamed(the long id of card tIndex of pObject) & return after tText
         end repeat
         break
   end switch

   put the script of pObject into tScript
   repeat while the last char of tScript is return
      delete the last char of tScript
   end repeat
   if tScript is empty then
      put "No script." after tText
   else
      put "Script (" & the number of lines of tScript && "lines):" & return & "```livecodescript" & return & \
            xtaCut(tScript, kReadMaxChars) & return & "```" after tText
   end if
   return tText
end xtaObjectText

-- The properties a new object of the type pType has (those of its
-- template), or empty for a type with no template (a widget)
private function xtaTemplateProperties pType
   switch pType
      case "stack"
         return the properties of the templateStack
      case "card"
         return the properties of the templateCard
      case "button"
         return the properties of the templateButton
      case "field"
         return the properties of the templateField
      case "graphic"
         return the properties of the templateGraphic
      case "image"
         return the properties of the templateImage
      case "scrollbar"
         return the properties of the templateScrollbar
      case "player"
         return the properties of the templatePlayer
      case "group"
         return the properties of the templateGroup
   end switch
   return empty
end xtaTemplateProperties

-- The stack an object is in (the stack itself for a stack), from its long
-- id, which ends with it
private function xtaStackOfLongId pObject
   local tAt
   if word 1 of pObject is "stack" then
      return pObject
   end if
   put offset(" of stack ", pObject) into tAt
   return char tAt + 4 to -1 of pObject
end xtaStackOfLongId

-- pText, cut to pMax characters at the end of a line, saying so
private function xtaCut pText, pMax
   local tLines
   if the number of chars of pText <= pMax then
      return pText
   end if
   put the number of lines of pText into tLines
   put xtaCutAtLine(pText, pMax) into pText
   return pText & return & "... (" & tLines - the number of lines of pText && "more lines left out)"
end xtaCut

-- The first pMax characters of pText at most, ending at the end of a line
-- (all of pText when it is no longer than that): what the model is given
-- of a text too long for it, so that no line reaches it cut in two. One
-- line longer than pMax is cut where it is.
function xtaCutAtLine pText, pMax
   if the number of chars of pText <= pMax then
      return pText
   end if
   put char 1 to pMax of pText into pText
   if the number of lines of pText > 1 then
      delete the last line of pText
   end if
   return pText
end xtaCutAtLine

-- What xtaObjectText gives the model of the script of pObject: an array
-- with "chars" and "lines", those of the whole script, "shownChars" and
-- "shownLines", those the model is given, and "cut", true when that is not
-- all of it. The plugin keeps this for each script the model read, so that
-- a script it saw only the first part of is not replaced whole unnoticed.
function xtaScriptShown pObject
   local tScript, tShown, tFacts
   put the script of pObject into tScript
   repeat while the last char of tScript is return
      delete the last char of tScript
   end repeat
   put xtaCutAtLine(tScript, kReadMaxChars) into tShown
   put the number of chars of tScript into tFacts["chars"]
   put the number of lines of tScript into tFacts["lines"]
   put the number of chars of tShown into tFacts["shownChars"]
   put the number of lines of tShown into tFacts["shownLines"]
   put (tFacts["shownChars"] < tFacts["chars"]) into tFacts["cut"]
   return tFacts
end xtaScriptShown

-- pText in double quotes
private function xtaQuoted pText
   return quote & pText & quote
end xtaQuoted

-- An object of the user's stack as a script would name it: its type and
-- name (button "OK"), or for one with no name its id (card id 1002)
private function xtaRef pObject
   local tName
   put the name of pObject into tName
   if char 1 of word 2 of tName is quote then
      return word 1 of tName && xtaQuoted(the short name of pObject)
   end if
   return tName
end xtaRef

-- As xtaRef, with the id after a name: button "OK" (id 1003), card id 1002
private function xtaNamed pObject
   local tRef
   put xtaRef(pObject) into tRef
   if word 2 of tRef is "id" then
      return tRef
   end if
   return tRef && "(id" && the id of pObject & ")"
end xtaNamed

-- How many times pNeedle is in pText
private function xtaCountOf pNeedle, pText
   local tCount, tAt, tFound
   put 0 into tCount
   put 0 into tAt
   repeat forever
      put offset(pNeedle, pText, tAt) into tFound
      if tFound is 0 then
         exit repeat
      end if
      add 1 to tCount
      add tFound to tAt
   end repeat
   return tCount
end xtaCountOf

--------------------------------------------------------------------------------
-- Memory
--
-- Notes the user keeps for the assistant: about themselves, for every
-- stack, and about one stack, kept by the path of its file so that nothing
-- is ever saved in a stack. They go with every question, after the guide.
-- A memory is an array: "you" (the notes about the user, one per line) and
-- "stacks" (by path, the notes about each stack, one per line). On disk it
-- is a text file the user can read and edit:
--    # a comment
--    [you]
--    - Builds for Windows and Linux only.
--    [stack /Users/ann/Inventory.livecode]
--    - The log is written to field "Log".
-- Lines of any other shape are ignored.

function xtaMemoryParse pText
   local tMemory, tLine, tScope, tPath
   replace crlf with return in pText
   replace numToChar(13) with return in pText
   put empty into tScope
   repeat for each line tLine in pText
      if tLine begins with "[" and the last char of word 1 to -1 of tLine is "]" then
         put word 1 to -1 of tLine into tLine
         if tLine is "[you]" then
            put "you" into tScope
         else if tLine begins with "[stack " then
            put "stack" into tScope
            put xtaTrim(char 8 to -2 of tLine) into tPath
            if tPath is empty then
               put empty into tScope
            end if
         else
            put empty into tScope
         end if
         next repeat
      end if
      if not (tLine begins with "- ") then
         next repeat
      end if
      put xtaTrim(char 3 to -1 of tLine) into tLine
      if tLine is empty then
         next repeat
      end if
      if tScope is "you" then
         put tLine & return after tMemory["you"]
      else if tScope is "stack" then
         put tLine & return after tMemory["stacks"][tPath]
      end if
   end repeat
   -- Without the return after the last note
   if the last char of tMemory["you"] is return then
      delete the last char of tMemory["you"]
   end if
   repeat for each key tPath in tMemory["stacks"]
      if the last char of tMemory["stacks"][tPath] is return then
         delete the last char of tMemory["stacks"][tPath]
      end if
   end repeat
   return tMemory
end xtaMemoryParse

function xtaMemoryFormat pMemory
   local tText, tPath, tPaths, tNote
   put "# The xTalk Assistant's memory (OXT-Beyond): notes that go with every" & return & \
         "# question. Edit them in the assistant's window, under More > Memory..." & return into tText
   if pMemory["you"] is not empty then
      put return & "[you]" & return after tText
      repeat for each line tNote in pMemory["you"]
         put "- " & tNote & return after tText
      end repeat
   end if
   put the keys of pMemory["stacks"] into tPaths
   sort lines of tPaths
   repeat for each line tPath in tPaths
      if pMemory["stacks"][tPath] is empty then
         next repeat
      end if
      put return & "[stack" && tPath & "]" & return after tText
      repeat for each line tNote in pMemory["stacks"][tPath]
         put "- " & tNote & return after tText
      end repeat
   end repeat
   return tText
end xtaMemoryFormat

-- The memory in the file pPath, or an empty one when there is no file
function xtaMemoryLoad pPath
   local tData, tEmpty
   if pPath is empty or there is not a file pPath then
      return tEmpty
   end if
   put url ("binfile:" & pPath) into tData
   if the result is not empty then
      return tEmpty
   end if
   return xtaMemoryParse(textDecode(tData, "UTF-8"))
end xtaMemoryLoad

-- Writes the memory to pPath (deletes the file when there are no notes).
-- The result is empty, or why it could not.
command xtaMemorySave pPath, pMemory
   local tPath, tAny
   put pMemory["you"] is not empty into tAny
   repeat for each key tPath in pMemory["stacks"]
      if pMemory["stacks"][tPath] is not empty then
         put true into tAny
      end if
   end repeat
   if not tAny then
      if there is a file pPath then
         delete file pPath
      end if
      return the result
   end if
   put textEncode(xtaMemoryFormat(pMemory), "UTF-8") into url ("binfile:" & pPath)
   return the result
end xtaMemorySave

-- The notes of a scope: "you", or "stack" with the stack file's path
function xtaMemoryNotes pMemory, pScope, pPath
   if pScope is "you" then
      return pMemory["you"]
   end if
   if pPath is empty then
      return empty
   end if
   return pMemory["stacks"][pPath]
end xtaMemoryNotes

-- Replaces the notes of a scope with pNotes (one per line; empty lines are
-- dropped). The result is empty, or why the notes were refused (and then
-- nothing changed).
command xtaMemorySetNotes @xMemory, pScope, pPath, pNotes
   local tNotes, tNote, tProblem
   replace crlf with return in pNotes
   replace numToChar(13) with return in pNotes
   repeat for each line tNote in pNotes
      replace tab with space in tNote
      put word 1 to -1 of tNote into tNote
      if tNote is empty then
         next repeat
      end if
      put xtaMemoryNoteProblem(tNote) into tProblem
      if tProblem is not empty then
         return tProblem & ":" & return & tNote
      end if
      put tNote & return after tNotes
   end repeat
   if tNotes is not empty then
      delete the last char of tNotes
   end if
   if the number of chars of tNotes > kMemoryMaxScope then
      return "The notes are too long: they go with every question, so they are kept under" && kMemoryMaxScope && "characters."
   end if
   if pScope is "you" then
      put tNotes into xMemory["you"]
   else if pPath is not empty then
      if tNotes is empty then
         delete variable xMemory["stacks"][pPath]
      else
         put tNotes into xMemory["stacks"][pPath]
      end if
   else
      return "There is no saved stack to keep notes about."
   end if
   return empty
end xtaMemorySetNotes

-- Adds one note to a scope, unless it is there already. The result is as
-- xtaMemorySetNotes gives it.
command xtaMemoryAdd @xMemory, pScope, pPath, pNote
   local tNotes
   put word 1 to -1 of pNote into pNote
   put xtaMemoryNotes(xMemory, pScope, pPath) into tNotes
   if pNote is among the lines of tNotes then
      return empty
   end if
   if tNotes is not empty then
      put return after tNotes
   end if
   put pNote after tNotes
   xtaMemorySetNotes xMemory, pScope, pPath, tNotes
   return the result
end xtaMemoryAdd

-- Why a note cannot be kept, or empty. A note goes to the provider with
-- every question, so one that looks like a key or a password is refused.
function xtaMemoryNoteProblem pNote
   if pNote contains return or pNote contains numToChar(10) then
      return "A note is one line"
   end if
   if the number of chars of pNote > kMemoryMaxNote then
      return "A note is at most" && kMemoryMaxNote && "characters"
   end if
   -- A provider's key (sk-...), an AWS key, a run of 32 or more letters and
   -- digits with both in it, or a password or key written out
   if matchText(pNote, "(?i)(sk-[A-Za-z0-9_-]{12,}|AKIA[0-9A-Z]{16}|(?=[A-Za-z0-9_-]*[0-9])(?=[A-Za-z0-9_-]*[A-Za-z])[A-Za-z0-9_-]{32,}|(password|passwd|api[ _-]?key|secret|token)\s*[:=]\s*\S)") then
      return "A note must not hold a key, password or other secret, and this one looks like it does"
   end if
   return empty
end xtaMemoryNoteProblem

-- The notes as the model is told them, after the guide: those about the
-- user, and those about the stack at pPath (named pName), or empty
function xtaMemoryPrompt pMemory, pPath, pName
   local tText, tNote, tNotes
   if pMemory["you"] is not empty then
      put return & return & "About the user:" after tText
      repeat for each line tNote in pMemory["you"]
         put return & "- " & tNote after tText
      end repeat
   end if
   put xtaMemoryNotes(pMemory, "stack", pPath) into tNotes
   if tNotes is not empty then
      put return & return & "About the stack" && quote & pName & quote && "they are working on:" after tText
      repeat for each line tNote in tNotes
         put return & "- " & tNote after tText
      end repeat
   end if
   if tText is empty then
      return empty
   end if
   return "## Notes to keep in mind" & return & return & \
         "The user keeps these notes for you." & tText
end xtaMemoryPrompt

-- The notes an answer proposes, in its blocks marked memory: keys 1 to N,
-- each with "scope" ("you" or "stack") and "note". A line without "you:"
-- or "stack:" before it is a note about the user.
function xtaMemoryProposals pText
   local tBlocks, tIndex, tLine, tProposals, tCount, tScope
   put 0 into tCount
   put xtaCodeBlocks(pText) into tBlocks
   repeat with tIndex = 1 to the number of elements of tBlocks
      if toLower(tBlocks[tIndex]["lang"]) is not "memory" then
         next repeat
      end if
      repeat for each line tLine in tBlocks[tIndex]["code"]
         put word 1 to -1 of tLine into tLine
         if tLine begins with "- " then
            put xtaTrim(char 3 to -1 of tLine) into tLine
         end if
         put "you" into tScope
         if tLine begins with "you:" then
            delete char 1 to 4 of tLine
         else if tLine begins with "stack:" then
            put "stack" into tScope
            delete char 1 to 6 of tLine
         end if
         put word 1 to -1 of tLine into tLine
         if tLine is empty then
            next repeat
         end if
         add 1 to tCount
         put tScope into tProposals[tCount]["scope"]
         put tLine into tProposals[tCount]["note"]
      end repeat
   end repeat
   return tProposals
end xtaMemoryProposals

-- pText without the spaces, tabs and returns at its start and end
private function xtaTrim pText
   return word 1 to -1 of pText
end xtaTrim

-- pText without its blocks marked memory (which the window shows as notes
-- to remember instead), and without the empty lines they leave at its end
function xtaWithoutMemoryBlocks pText
   local tOut, tLine, tInside, tSkipping
   put false into tInside
   put false into tSkipping
   repeat for each line tLine in pText
      if word 1 to -1 of tLine begins with "```" then
         if tInside then
            put false into tInside
            if tSkipping then
               put false into tSkipping
               next repeat
            end if
         else
            put true into tInside
            if toLower(word 1 of xtaTrim(char 4 to -1 of xtaTrim(tLine))) is "memory" then
               put true into tSkipping
               next repeat
            end if
         end if
      end if
      if not tSkipping then
         put tLine & return after tOut
      end if
   end repeat
   return word 1 to -1 of tOut
end xtaWithoutMemoryBlocks

-- The IDE's name, where the user or the model reads it: "OXT-Beyond", or,
-- in a package of the plugin installed in another xTalk's IDE, the name
-- its compatibility stack gives (tools/plugins/plugin-compat.livecodescript.in)
private function xtaHostName
   local tStack, tName
   repeat for each item tStack in "org.openxtalk.plugin.xtalkassistant-compat,org.openxtalk.plugin.mcpbridge-compat"
      if there is a stack tStack then
         dispatch function "xtpcHostName" to stack tStack
         put the result into tName
         if it is "handled" and tName is not empty then
            return tName
         end if
      end if
   end repeat
   return "OXT-Beyond"
end xtaHostName
