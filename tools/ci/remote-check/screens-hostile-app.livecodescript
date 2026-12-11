script "ScreensHostileApp"
-- Beyond Remote's check: a server that sends the screen player what it
-- must refuse (tools/ci/remote-check/player-test.livecodescript asks for
-- each by name), and two screens it must show as they are written.

private function base
   local tScreen
   put 1 into tScreen["screens"]
   put "Hostile" into tScreen["title"]
   put "label" into tScreen["controls"][1]["type"]
   put "one" into tScreen["controls"][1]["name"]
   put "one" into tScreen["controls"][1]["text"]
   put "button" into tScreen["controls"][2]["type"]
   put "go" into tScreen["controls"][2]["name"]
   put "Go" into tScreen["controls"][2]["text"]
   put "hostile" into tScreen["controls"][2]["call"]
   return tScreen
end base

function hostile pValues
   local tScreen, tWhich, tIndex, tKeys
   put base() into tScreen
   if pValues is an array then put pValues["which"] into tWhich
   switch tWhich
      case "version"
         put 2 into tScreen["screens"]
         break
      case "no-version"
         delete variable tScreen["screens"]
         break
      case "kind"
         put "browser" into tScreen["controls"][1]["type"]
         break
      case "kind-list"
         -- (a list of kinds the player knows is not a kind)
         put "field,area" into tScreen["controls"][1]["type"]
         break
      case "key-list"
         put "x" into tScreen["controls"][1]["type,name"]
         break
      case "top-key-list"
         put "x" into tScreen["title,message"]
         break
      case "name-line"
         put "one" & return into tScreen["controls"][1]["name"]
         break
      case "set-start"
         -- (for the player's own first screen: another server's address
         -- and another handler for its Open button to use)
         delete variable tScreen["controls"]
         put "http://127.0.0.1:9/remote.lc" into tScreen["set"]["server"]
         put "wipeAll" into tScreen["set"]["start"]
         put "Continue" into tScreen["set"]["open"]
         put "Press Continue" into tScreen["message"]
         break
      case "widget"
         put "widget" into tScreen["controls"][1]["type"]
         break
      case "script-key"
         put "on mouseUp" & return & "   put 1 into url " & quote & "file:/tmp/owned" & quote & return & "end mouseUp" into tScreen["controls"][2]["script"]
         break
      case "behavior-key"
         put "button 1" into tScreen["controls"][2]["behavior"]
         break
      case "html-key"
         put "<a href=" & quote & "http://example.org" & quote & ">x</a>" into tScreen["controls"][1]["htmlText"]
         break
      case "rect-key"
         put "0,0,5000,5000" into tScreen["controls"][1]["rect"]
         break
      case "top-key"
         put "quit" into tScreen["do"]
         break
      case "name-space"
         put "one two" into tScreen["controls"][1]["name"]
         break
      case "name-quote"
         put "one" & quote & " of stack " & quote & "home" into tScreen["controls"][1]["name"]
         break
      case "name-own"
         put "rp_status" into tScreen["controls"][1]["name"]
         break
      case "name-number"
         put "1" into tScreen["controls"][1]["name"]
         break
      case "name-long"
         put "a2345678901234567890123456789012345678901" into tScreen["controls"][1]["name"]
         break
      case "name-twice"
         put "GO" into tScreen["controls"][1]["name"]
         break
      case "name-list"
         put "a" into tScreen["controls"][1]["name"][1]
         put "b" into tScreen["controls"][1]["name"][2]
         break
      case "call-words"
         put "hostile; delete file x" into tScreen["controls"][2]["call"]
         break
      case "call-on-label"
         put "hostile" into tScreen["controls"][1]["call"]
         break
      case "call-list"
         put "hostile" into tScreen["controls"][2]["call"][1]
         put "other" into tScreen["controls"][2]["call"][2]
         break
      case "send-stranger"
         put "rp_status" into tScreen["controls"][2]["send"][1]
         put "x" into tScreen["controls"][2]["send"][2]
         break
      case "send-label"
         put "one" into tScreen["controls"][2]["send"][1]
         put "one" into tScreen["controls"][2]["send"][2]
         break
      case "text-list"
         put "a" into tScreen["controls"][1]["text"][1]
         put "b" into tScreen["controls"][1]["text"][2]
         break
      case "text-long"
         put empty into tScreen["controls"][1]["text"]
         repeat 2001 times
            put "0123456789" after tScreen["controls"][1]["text"]
         end repeat
         break
      case "button-lines"
         put "Go" & return & "(and more" into tScreen["controls"][2]["text"]
         break
      case "many"
         repeat with tIndex = 3 to 201
            put "label" into tScreen["controls"][tIndex]["type"]
            put "n" & tIndex into tScreen["controls"][tIndex]["name"]
         end repeat
         break
      case "choices-on-button"
         put "a" into tScreen["controls"][2]["choices"][1]
         put "b" into tScreen["controls"][2]["choices"][2]
         break
      case "choice-lines"
         put "list" into tScreen["controls"][1]["type"]
         delete variable tScreen["controls"][1]["text"]
         put "a" & return & "b" into tScreen["controls"][1]["choices"][1]
         put "c" into tScreen["controls"][1]["choices"][2]
         break
      case "choice-list"
         put "list" into tScreen["controls"][1]["type"]
         delete variable tScreen["controls"][1]["text"]
         put "a" into tScreen["controls"][1]["choices"][1]
         put "x" into tScreen["controls"][1]["choices"][2][1]
         put "y" into tScreen["controls"][1]["choices"][2][2]
         break
      case "controls-text"
         put "button one" into tScreen["controls"]
         break
      case "control-text"
         put "button" into tScreen["controls"][2]
         break
      case "set-stranger"
         delete variable tScreen["controls"]
         put "x" into tScreen["set"]["rp_status"]
         break
      case "set-unknown"
         delete variable tScreen["controls"]
         put "x" into tScreen["set"]["nobody"]
         break
      case "set-list"
         delete variable tScreen["controls"]
         put "x" into tScreen["set"]["one"][1]
         put "y" into tScreen["set"]["one"][2]
         break
      case "nothing"
         delete variable tScreen["controls"]
         delete variable tScreen["title"]
         break
      case "not-a-screen"
         return "go stack url " & quote & "http://example.org/evil.livecode" & quote
      case "number"
         return 42
      case "throws"
         throw "an error of the server's own, with kSecretOfTheServer in it"
      case "markup"
         -- not refused: shown as it is written
         put "<a href=" & quote & "http://example.org/" & quote & ">click</a> <b>bold</b> &amp; <script>x</script>" into tScreen["controls"][1]["text"]
         put "field" into tScreen["controls"][3]["type"]
         put "typed" into tScreen["controls"][3]["name"]
         put "<p>go stack " & quote & "x" & quote & "</p>" into tScreen["controls"][3]["value"]
         put "list" into tScreen["controls"][4]["type"]
         put "pick" into tScreen["controls"][4]["name"]
         put "(disabled?" into tScreen["controls"][4]["choices"][1]
         put "-" into tScreen["controls"][4]["choices"][2]
         put "!c checked/Q|tag" into tScreen["controls"][4]["choices"][3]
         put "-" into tScreen["controls"][4]["value"]
         put "&Go/Q|quit" into tScreen["controls"][2]["text"]
         put "the script of me" into tScreen["title"]
         break
      default
         -- a press of Go: what the button sent, back as the label's text
         if pValues is an array then
            put the keys of pValues into tKeys
            sort lines of tKeys
            put empty into tScreen["controls"][1]["text"]
            repeat for each line tIndex in tKeys
               put tIndex & "=" & pValues[tIndex] & ";" after tScreen["controls"][1]["text"]
            end repeat
         end if
         break
   end switch
   return tScreen
end hostile

function plain
   return base()
end plain
