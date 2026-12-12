script "ScreensHostileApp"
-- Beyond Remote's check: a server that sends the screen player what it
-- must refuse (tools/ci/remote-check/player-test.livecodescript asks for
-- each by name), and two screens it must show as they are written.

-- a picture of 4 by 2 dots, as PNG in base64
constant kPicture = "iVBORw0KGgoAAAANSUhEUgAAAAQAAAACCAIAAADwyuo0AAAAEElEQVR4nGPQz38LRwzIHACaogxZ17skDAAAAABJRU5ErkJggg=="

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
      case "radio-none"
         put "radio" into tScreen["controls"][1]["type"]
         delete variable tScreen["controls"][1]["text"]
         break
      case "radio-many"
         put "radio" into tScreen["controls"][1]["type"]
         delete variable tScreen["controls"][1]["text"]
         repeat with tIndex = 1 to 21
            put "c" & tIndex into tScreen["controls"][1]["choices"][tIndex]
         end repeat
         break
      case "table-no-columns"
         put "table" into tScreen["controls"][1]["type"]
         delete variable tScreen["controls"][1]["text"]
         break
      case "table-many-columns"
         put "table" into tScreen["controls"][1]["type"]
         delete variable tScreen["controls"][1]["text"]
         repeat with tIndex = 1 to 13
            put "c" & tIndex into tScreen["controls"][1]["columns"][tIndex]
         end repeat
         break
      case "table-tab"
         put "table" into tScreen["controls"][1]["type"]
         delete variable tScreen["controls"][1]["text"]
         put "a" into tScreen["controls"][1]["columns"][1]
         put "b" into tScreen["controls"][1]["columns"][2]
         put "x" & tab & "y" into tScreen["controls"][1]["rows"][1][1]
         break
      case "table-wide-row"
         put "table" into tScreen["controls"][1]["type"]
         delete variable tScreen["controls"][1]["text"]
         put "a" into tScreen["controls"][1]["columns"][1]
         put "1" into tScreen["controls"][1]["rows"][1][1]
         put "2" into tScreen["controls"][1]["rows"][1][2]
         break
      case "table-row-text"
         put "table" into tScreen["controls"][1]["type"]
         delete variable tScreen["controls"][1]["text"]
         put "a" into tScreen["controls"][1]["columns"][1]
         put "1" into tScreen["controls"][1]["rows"][1]
         break
      case "columns-on-field"
         put "field" into tScreen["controls"][1]["type"]
         delete variable tScreen["controls"][1]["text"]
         put "a" into tScreen["controls"][1]["columns"][1]
         break
      case "image-not-picture"
         put "image" into tScreen["controls"][1]["type"]
         delete variable tScreen["controls"][1]["text"]
         put base64Encode("on openCard" & return & "quit" & return & "end openCard") into tScreen["controls"][1]["data"]
         break
      case "image-not-base64"
         put "image" into tScreen["controls"][1]["type"]
         delete variable tScreen["controls"][1]["text"]
         put "<svg onload=alert(1)>" into tScreen["controls"][1]["data"]
         break
      case "image-none"
         put "image" into tScreen["controls"][1]["type"]
         delete variable tScreen["controls"][1]["text"]
         break
      case "image-big"
         put "image" into tScreen["controls"][1]["type"]
         delete variable tScreen["controls"][1]["text"]
         put kPicture into tScreen["controls"][1]["data"]
         repeat 8193 times
            put "AAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAA" after tScreen["controls"][1]["data"]
         end repeat
         break
      case "data-on-label"
         put kPicture into tScreen["controls"][1]["data"]
         break
      case "hint-on-button"
         put "Press it" into tScreen["controls"][2]["hint"]
         break
      case "error-lines"
         put "field" into tScreen["controls"][1]["type"]
         delete variable tScreen["controls"][1]["text"]
         put "bad" & return & "worse" into tScreen["controls"][1]["error"]
         break
      case "errors-on-label"
         delete variable tScreen["controls"]
         put "wrong" into tScreen["errors"]["one"]
         break
      case "errors-unknown"
         delete variable tScreen["controls"]
         put "wrong" into tScreen["errors"]["nobody"]
         break
      case "errors-text"
         delete variable tScreen["controls"]
         put "one" into tScreen["errors"]
         break
      case "set-image"
         put "image" into tScreen["controls"][3]["type"]
         put "pic" into tScreen["controls"][3]["name"]
         put kPicture into tScreen["controls"][3]["data"]
         put "x" into tScreen["set"]["pic"]
         break
      case "kinds"
         -- not refused: every newer kind, with a hint and an error
         put "field" into tScreen["controls"][3]["type"]
         put "typed" into tScreen["controls"][3]["name"]
         put "Quantity" into tScreen["controls"][3]["label"]
         put "12" into tScreen["controls"][3]["value"]
         put "From 1 to 10000." into tScreen["controls"][3]["hint"]
         put "radio" into tScreen["controls"][4]["type"]
         put "finish" into tScreen["controls"][4]["name"]
         put "Finish" into tScreen["controls"][4]["label"]
         put "plain" into tScreen["controls"][4]["choices"][1]
         put "gold" into tScreen["controls"][4]["choices"][2]
         put "&Go/Q|quit" into tScreen["controls"][4]["choices"][3]
         put "gold" into tScreen["controls"][4]["value"]
         put "table" into tScreen["controls"][5]["type"]
         put "prices" into tScreen["controls"][5]["name"]
         put "Qty" into tScreen["controls"][5]["columns"][1]
         put "Each" into tScreen["controls"][5]["columns"][2]
         put "Total" into tScreen["controls"][5]["columns"][3]
         put 10 into tScreen["controls"][5]["rows"][1][1]
         put "12.50" into tScreen["controls"][5]["rows"][1][2]
         put "125.00" into tScreen["controls"][5]["rows"][1][3]
         put 100 into tScreen["controls"][5]["rows"][2][1]
         put "<b>9.50</b>" into tScreen["controls"][5]["rows"][2][2]
         put 2 into tScreen["controls"][5]["value"]
         put "Pick a row." into tScreen["controls"][5]["error"]
         put "image" into tScreen["controls"][6]["type"]
         put "pic" into tScreen["controls"][6]["name"]
         put kPicture into tScreen["controls"][6]["data"]
         put "Four blue dots" into tScreen["controls"][6]["text"]
         -- (the button last, so a press sends every value)
         put tScreen["controls"][2] into tScreen["controls"][7]
         put "label" into tScreen["controls"][2]["type"]
         put "two" into tScreen["controls"][2]["name"]
         put "two" into tScreen["controls"][2]["text"]
         delete variable tScreen["controls"][2]["call"]
         break
      case "errors"
         -- not refused: an error beside the field and none beside the table
         delete variable tScreen["controls"]
         put "Enter a number from 1 to 10000." into tScreen["errors"]["typed"]
         put "Check the quantity." into tScreen["message"]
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
