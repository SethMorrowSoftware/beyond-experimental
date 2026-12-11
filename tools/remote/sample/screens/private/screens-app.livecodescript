script "ScreensApp"
-- Beyond Remote's second sample: an application whose users are given
-- nothing of its own. Its front end is the screen player
-- (beyond-remote-player.livecodescript), the same open stack for every
-- application; this script, which stays on the server, says what each
-- screen holds and what happens when a button is pressed.
--
-- What it returns is data: kinds of control, names, texts. It never sends
-- script, and the player would run none.
--
-- The next line marks this script as one that stays on the server.

-- beyond-remote: server-only

constant kUnit = 1.85
constant kGoldExtra = 0.62
constant kSatinExtra = 0.21
constant kLoyal = 0.9
constant kSetup = 42.5

-- The first screen: an order form.
function screenStart
   return saForm(250, "plain", false, empty)
end screenStart

-- The Quote button: the form's values come as one array.
function screenQuote pValues
   local tAnswer, tWhy, tTotal
   put saProblem(pValues) into tWhy
   put 1 into tAnswer["screens"]
   if tWhy is not empty then
      put empty into tAnswer["set"]["total"]
      put tWhy into tAnswer["message"]
      return tAnswer
   end if
   put saTotal(pValues["quantity"], pValues["finish"], pValues["loyal"]) into tTotal
   put "Total:" && tTotal into tAnswer["set"]["total"]
   put "Quoted for" && pValues["quantity"] && "pieces." into tAnswer["message"]
   return tAnswer
end screenQuote

-- The Details button: another screen, with the way back.
function screenDetails pValues
   local tScreen, tWhy, tTotal
   put saProblem(pValues) into tWhy
   if tWhy is not empty then
      put 1 into tScreen["screens"]
      put tWhy into tScreen["message"]
      return tScreen
   end if
   put saTotal(pValues["quantity"], pValues["finish"], pValues["loyal"]) into tTotal
   put 1 into tScreen["screens"]
   put "Order details" into tScreen["title"]
   put "heading" into tScreen["controls"][1]["type"]
   put "top" into tScreen["controls"][1]["name"]
   put "Your order" into tScreen["controls"][1]["text"]
   put "list" into tScreen["controls"][2]["type"]
   put "lines" into tScreen["controls"][2]["name"]
   put pValues["quantity"] && "pieces" into tScreen["controls"][2]["choices"][1]
   put "Finish:" && pValues["finish"] into tScreen["controls"][2]["choices"][2]
   put "Total:" && tTotal into tScreen["controls"][2]["choices"][3]
   put "area" into tScreen["controls"][3]["type"]
   put "note" into tScreen["controls"][3]["name"]
   put "A note for us" into tScreen["controls"][3]["label"]
   put "button" into tScreen["controls"][4]["type"]
   put "back" into tScreen["controls"][4]["name"]
   put "Back" into tScreen["controls"][4]["text"]
   put "screenBack" into tScreen["controls"][4]["call"]
   -- Back sends nothing of this screen
   put "note" into tScreen["controls"][4]["send"][1]
   return tScreen
end screenDetails

function screenBack pValues
   local tNote
   if pValues is an array then put pValues["note"] into tNote
   if tNote is empty then
      return saForm(250, "plain", false, empty)
   end if
   return saForm(250, "plain", false, "Thank you for the note (" & the number of chars of tNote && "characters).")
end screenBack

private function saForm pQuantity, pFinish, pLoyal, pMessage
   local tScreen
   put 1 into tScreen["screens"]
   put "Order" into tScreen["title"]
   put "heading" into tScreen["controls"][1]["type"]
   put "top" into tScreen["controls"][1]["name"]
   put "What would you like?" into tScreen["controls"][1]["text"]
   put "field" into tScreen["controls"][2]["type"]
   put "quantity" into tScreen["controls"][2]["name"]
   put "Quantity" into tScreen["controls"][2]["label"]
   put pQuantity into tScreen["controls"][2]["value"]
   put "list" into tScreen["controls"][3]["type"]
   put "finish" into tScreen["controls"][3]["name"]
   put "Finish" into tScreen["controls"][3]["label"]
   put "plain" into tScreen["controls"][3]["choices"][1]
   put "satin" into tScreen["controls"][3]["choices"][2]
   put "gold" into tScreen["controls"][3]["choices"][3]
   put pFinish into tScreen["controls"][3]["value"]
   put "checkbox" into tScreen["controls"][4]["type"]
   put "loyal" into tScreen["controls"][4]["name"]
   put "I have ordered before" into tScreen["controls"][4]["text"]
   put pLoyal into tScreen["controls"][4]["value"]
   put "label" into tScreen["controls"][5]["type"]
   put "total" into tScreen["controls"][5]["name"]
   put empty into tScreen["controls"][5]["text"]
   put "button" into tScreen["controls"][6]["type"]
   put "quote" into tScreen["controls"][6]["name"]
   put "Quote" into tScreen["controls"][6]["text"]
   put "screenQuote" into tScreen["controls"][6]["call"]
   put "button" into tScreen["controls"][7]["type"]
   put "details" into tScreen["controls"][7]["name"]
   put "Details" into tScreen["controls"][7]["text"]
   put "screenDetails" into tScreen["controls"][7]["call"]
   if pMessage is not empty then put pMessage into tScreen["message"]
   return tScreen
end saForm

-- Every value is a stranger's: empty when the three are usable, or what
-- to tell the user.
private function saProblem pValues
   if pValues is not an array then return "Fill the form in first."
   if pValues["quantity"] is not an integer or pValues["quantity"] < 1 or pValues["quantity"] > 100000 then
      return "The quantity must be a whole number from 1 to 100000."
   end if
   if pValues["finish"] is not among the items of "plain,satin,gold" then
      return "Choose a finish."
   end if
   return empty
end saProblem

private function saTotal pQuantity, pFinish, pLoyal
   local tEach, tTotal
   put kUnit into tEach
   if pFinish is "gold" then add kGoldExtra to tEach
   if pFinish is "satin" then add kSatinExtra to tEach
   if pQuantity >= 1000 then
      multiply tEach by 0.82
   else if pQuantity >= 200 then
      multiply tEach by 0.93
   end if
   put pQuantity * tEach + kSetup into tTotal
   if pLoyal is true then multiply tTotal by kLoyal
   return format("%.2f", tTotal)
end saTotal
