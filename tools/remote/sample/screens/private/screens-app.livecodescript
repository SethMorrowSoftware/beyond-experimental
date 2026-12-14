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
-- the shop tour's (screenWelcome and the screens after it)
constant kRush = 1.15
-- (the picture of the showcase: an enamel pin, 112 by 112, PNG in base64)
constant kPinPicture = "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"
constant kAdaPassword = "pbkdf2-sha256$600000$84c3b3e9e04e697fcea250baf3ead8c4$2ec868a367c764367c9a826d07993915cf67ab73bf072fe0ea8f0ae5191c5f72"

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
   -- the way from this form to the rest of the shop (and back: the
   -- welcome screen has a button for this form)
   put "button" into tScreen["controls"][8]["type"]
   put "shop" into tScreen["controls"][8]["name"]
   put "The whole shop" into tScreen["controls"][8]["text"]
   put "screenWelcome" into tScreen["controls"][8]["call"]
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

----------------------------------------------------------------------
-- The shop tour: a catalogue, an order, its review and its confirmation,
-- and a sign-in that gives member prices. Start the player with
-- screenWelcome to see it. Which screen comes next, what it holds, every
-- price and every rule is decided here; the player is told nothing of it.

function screenWelcome
   return saWelcome(empty)
end screenWelcome

function screenCatalogue
   local tScreen, tLine
   put 1 into tScreen["screens"]
   put "Catalogue" into tScreen["title"]
   saControl tScreen, "heading", "top", "Choose something to make"
   saControl tScreen, "label", "intro", "Every item is made to order, in the quantity you ask for. Prices are worked out on the server when you ask for them."
   saControl tScreen, "list", "product", empty, "Products"
   repeat for each line tLine in saProducts()
      set the itemDelimiter to "|"
      saChoice tScreen, item 1 of tLine & ":" && item 3 of tLine
   end repeat
   saButton tScreen, "choose", "Choose", "screenOrder", "product"
   saButton tScreen, "back", "Back", "screenWelcome", "none"
   return tScreen
end screenCatalogue

-- pValues["product"]: a line of the catalogue, or a product's name.
function screenOrder pValues
   local tProduct
   if pValues is an array then put saProductNamed(pValues["product"]) into tProduct
   if tProduct is empty then return saSay("Choose a product first.")
   return saOrder(tProduct, 250, "plain", false, empty)
end screenOrder

-- The Update price button of the order screen.
function screenPrice pValues
   local tAnswer, tWhy, tQuote
   put saOrderProblem(pValues) into tWhy
   put 1 into tAnswer["screens"]
   if tWhy is not empty then
      put empty into tAnswer["set"]["price"]
      put tWhy into tAnswer["message"]
      return tAnswer
   end if
   put saQuote(pValues["product"], pValues["quantity"], pValues["finish"], pValues["rush"] is true) into tQuote
   put saPriceLine(pValues["quantity"], tQuote) into tAnswer["set"]["price"]
   return tAnswer
end screenPrice

function screenReview pValues
   local tScreen, tWhy, tQuote, tOrder
   put saOrderProblem(pValues) into tWhy
   if tWhy is not empty then return saSay(tWhy)
   put saQuote(pValues["product"], pValues["quantity"], pValues["finish"], pValues["rush"] is true) into tQuote
   put pValues["quantity"] && "x" && pValues["product"] & "," && pValues["finish"] && "finish" into tOrder
   if pValues["rush"] is true then put ", rush" after tOrder
   put 1 into tScreen["screens"]
   put "Review your order" into tScreen["title"]
   saControl tScreen, "heading", "top", "Review your order"
   saControl tScreen, "list", "order", empty, "Your order", tOrder
   saChoice tScreen, tOrder
   saControl tScreen, "label", "summary", saSummary(pValues["quantity"], tQuote)
   saControl tScreen, "area", "note", empty, "A note for us (optional)"
   saButton tScreen, "place", "Place order", "screenPlace", "order,note"
   saButton tScreen, "change", "Change", "screenChange", "order"
   return tScreen
end screenReview

-- Back from the review to the order, as it was.
function screenChange pValues
   local tOrder
   if pValues is an array then put saOrderFrom(pValues["order"]) into tOrder
   if tOrder is not an array then return saWelcome("That order could not be read. Start again from the catalogue.")
   return saOrder(tOrder["product"], tOrder["quantity"], tOrder["finish"], tOrder["rush"], empty)
end screenChange

function screenPlace pValues
   local tScreen, tOrder, tQuote, tText, tNote
   if pValues is an array then
      put saOrderFrom(pValues["order"]) into tOrder
      put pValues["note"] into tNote
   end if
   if tOrder is not an array then return saWelcome("That order could not be read. Start again from the catalogue.")
   -- the price is worked out again: what came back is a stranger's
   put saQuote(tOrder["product"], tOrder["quantity"], tOrder["finish"], tOrder["rush"]) into tQuote
   put 1 into tScreen["screens"]
   put "Order placed" into tScreen["title"]
   saControl tScreen, "heading", "top", "Thank you. Your order is placed."
   put "Order" && saOrderNumber() & ":" && tOrder["quantity"] && "x" && tOrder["product"] & "," && tOrder["finish"] && "finish" into tText
   if tOrder["rush"] then put ", rush" after tText
   put ", for" && tQuote["total"] & "." after tText
   if tQuote["member"] is not empty then put return & "Member price for" && remoteUser() & "." after tText
   if tNote is not an array and tNote is not empty then
      put return & "Your note (" & the number of chars of tNote && "characters) is with the order." after tText
   end if
   put return & return & "This is a sample: nothing is made and nothing is kept." after tText
   saControl tScreen, "label", "done", tText
   saButton tScreen, "again", "Order something else", "screenCatalogue", "none"
   return tScreen
end screenPlace

function screenSignInForm
   local tScreen
   put 1 into tScreen["screens"]
   put "Sign in" into tScreen["title"]
   saControl tScreen, "heading", "top", "Sign in for member prices"
   saControl tScreen, "label", "intro", "The sample's member is ada, password lovelace-1843. The password is checked on the server, and the server remembers who signed in."
   saControl tScreen, "field", "name", empty, "Name"
   saControl tScreen, "password", "password", empty, "Password"
   saButton tScreen, "signIn", "Sign in", "screenSignIn", "name,password"
   saButton tScreen, "back", "Back", "screenWelcome", "name"
   return tScreen
end screenSignInForm

function screenSignIn pValues
   local tName, tPassword, tMatches
   if pValues is an array then
      put pValues["name"] into tName
      put pValues["password"] into tPassword
   end if
   if tName is an array then put empty into tName
   if tPassword is an array then put empty into tPassword
   -- the password is checked whatever the name, so that the time the
   -- answer takes does not say which names there are
   put remotePasswordMatches(tPassword, kAdaPassword) into tMatches
   if tName is not "ada" or not tMatches then
      return saSay("That name and password do not match.")
   end if
   remoteSignIn "ada"
   return saWelcome("Signed in as ada. Member prices apply to every order.")
end screenSignIn

function screenSignOut
   remoteSignOut
   return saWelcome("Signed out.")
end screenSignOut

-- Only for a signed-in member: remote.lc exposes it so, and the server
-- refuses it to anyone else before this handler runs.
function screenAccount
   local tScreen, tQuantity, tQuote
   put 1 into tScreen["screens"]
   put "Your account" into tScreen["title"]
   saControl tScreen, "heading", "top", "Your account"
   saControl tScreen, "label", "who", "Signed in as" && remoteUser() & ". Gold member: 10% off every order."
   saControl tScreen, "list", "ladder", empty, "Your prices for enamel pins, plain finish"
   repeat for each item tQuantity in "1,50,100,250,500,1000,5000"
      put saQuote("Enamel pin", tQuantity, "plain", false) into tQuote
      saChoice tScreen, tQuantity && saPieces(tQuantity) & ":" && tQuote["each"] && "each," && tQuote["total"] && "in all"
   end repeat
   saButton tScreen, "browse", "Browse the catalogue", "screenCatalogue", "ladder"
   saButton tScreen, "signOut", "Sign out", "screenSignOut", "ladder"
   saButton tScreen, "back", "Back", "screenWelcome", "ladder"
   return tScreen
end screenAccount

----------------------------------------------------------------------
-- What is new in the player: the shop's order as a table, radio buttons,
-- a picture, hints, and errors beside the controls. Start the player with
-- screenShowcase, or press its button on the welcome screen (an older
-- player refuses these screens whole: it says so and stays where it is).

function screenShowcase
   return saShowcase(empty, empty, 250, "gold", false, empty)
end screenShowcase

-- Show prices: what was chosen is checked here, and what is wrong goes
-- back as errors beside the controls, the rest of the screen kept.
function screenShowcasePrice pValues
   local tAnswer, tProduct, tQuote, tScreen, tQuantity, tLine, tRow
   put 1 into tAnswer["screens"]
   if pValues is not an array then return saSay("Fill the form in first.")
   if pValues["product"] is an integer and pValues["product"] >= 1 and pValues["product"] <= the number of lines of saProducts() then
      set the itemDelimiter to "|"
      put item 1 of line pValues["product"] of saProducts() into tProduct
      set the itemDelimiter to comma
   end if
   if tProduct is empty then put "Choose a product in the table." into tAnswer["errors"]["product"]
   if pValues["quantity"] is not an integer or pValues["quantity"] < 1 or pValues["quantity"] > 100000 then
      put "Enter a whole number from 1 to 100000." into tAnswer["errors"]["quantity"]
   end if
   if pValues["finish"] is not among the items of "plain,satin,gold" then put "Choose a finish." into tAnswer["errors"]["finish"]
   if tAnswer["errors"] is an array then
      put "Please check the order." into tAnswer["message"]
      return tAnswer
   end if

   put saQuote(tProduct, pValues["quantity"], pValues["finish"], pValues["rush"] is true) into tQuote
   put 1 into tScreen["screens"]
   put "Prices:" && tProduct into tScreen["title"]
   saControl tScreen, "heading", "top", tProduct & "," && pValues["finish"] && "finish"
   saPicture tScreen, tProduct
   saControl tScreen, "label", "summary", saSummary(pValues["quantity"], tQuote)
   saControl tScreen, "table", "ladder", empty, "The same, by quantity"
   saColumns tScreen, "Quantity,Each,Total"
   repeat for each item tQuantity in "50,100,250,500,1000,5000"
      put saQuote(tProduct, tQuantity, pValues["finish"], pValues["rush"] is true) into tLine
      saRow tScreen, tQuantity, tLine["each"], tLine["total"]
      add 1 to tRow
      if tQuantity <= pValues["quantity"] then put tRow into tScreen["controls"][the number of elements of tScreen["controls"]]["value"]
   end repeat
   saControl tScreen, "label", "note", "Prices are worked out on the server; this window only shows them."
   saButton tScreen, "change", "Change the order", "screenShowcase", "none"
   saButton tScreen, "shop", "Back to the shop", "screenWelcome", "none"
   if remoteUser() is not empty then put "Member prices for" && remoteUser() & "." into tScreen["message"]
   saCellsAsText tScreen
   return tScreen
end screenShowcasePrice

private function saShowcase pMessage, pProduct, pQuantity, pFinish, pRush, pErrors
   local tScreen, tLine, tRow
   put 1 into tScreen["screens"]
   put "Design an order" into tScreen["title"]
   saControl tScreen, "heading", "top", "Design an order"
   saPicture tScreen, "Enamel pin"
   saControl tScreen, "label", "intro", "This screen uses the player's newer controls: a table, radio buttons, a picture, and hints and errors under the fields. All of it is data the server sent."
   saControl tScreen, "table", "product", empty, "Product"
   saColumns tScreen, "Product,From,What it is"
   repeat for each line tLine in saProducts()
      set the itemDelimiter to "|"
      saRow tScreen, item 1 of tLine, format("%.2f", item 2 of tLine), item 3 of tLine
      add 1 to tRow
      if item 1 of tLine is pProduct then put tRow into tScreen["controls"][the number of elements of tScreen["controls"]]["value"]
   end repeat
   saHint tScreen, "Choose a row."
   saControl tScreen, "field", "quantity", empty, "Quantity", pQuantity
   saHint tScreen, "From 1 to 100000. 200 or more costs less each, 1000 or more less again."
   saControl tScreen, "radio", "finish", empty, "Finish", pFinish
   saChoice tScreen, "plain"
   saChoice tScreen, "satin"
   saChoice tScreen, "gold"
   saControl tScreen, "checkbox", "rush", "Rush: made in three days", empty, pRush
   saButton tScreen, "price", "Show prices", "screenShowcasePrice", "product,quantity,finish,rush"
   saButton tScreen, "shop", "Back to the shop", "screenWelcome", "none"
   if pMessage is not empty then put pMessage into tScreen["message"]
   saCellsAsText tScreen
   return tScreen
end saShowcase

-- A table's cells go as JSON texts, as they were written: a price of
-- "2.90" would otherwise be guessed a number, and shown as 2.9.
private command saCellsAsText pScreen
   local tShape, tIndex, tRow, tCell
   put jsonGuessShape(pScreen) into tShape
   repeat with tIndex = 1 to the number of elements of pScreen["controls"]
      if pScreen["controls"][tIndex]["type"] is not "table" then next repeat
      repeat with tRow = 1 to the number of elements of pScreen["controls"][tIndex]["rows"]
         repeat with tCell = 1 to the number of elements of pScreen["controls"][tIndex]["rows"][tRow]
            jsonSetKind tShape, "controls" & return & tIndex & return & "rows" & return & tRow & return & tCell, "string"
         end repeat
      end repeat
   end repeat
   remoteResultShape tShape
end saCellsAsText

-- The sample's picture of a product (one for all of them: an enamel pin,
-- as PNG in base64).
private command saPicture @rScreen, pProduct
   saControl rScreen, "image", "picture", "A" && toLower(pProduct)
   put kPinPicture into rScreen["controls"][the number of elements of rScreen["controls"]]["data"]
end saPicture

-- The headings of the last control (a table), from a list of items.
private command saColumns @rScreen, pColumns
   local tIndex, tItem, tCount
   put the number of elements of rScreen["controls"] into tIndex
   repeat for each item tItem in pColumns
      add 1 to tCount
      put tItem into rScreen["controls"][tIndex]["columns"][tCount]
   end repeat
end saColumns

-- One more row of the last control (a table).
private command saRow @rScreen, pA, pB, pC
   local tIndex, tRow
   put the number of elements of rScreen["controls"] into tIndex
   put the number of elements of rScreen["controls"][tIndex]["rows"] + 1 into tRow
   put pA into rScreen["controls"][tIndex]["rows"][tRow][1]
   put pB into rScreen["controls"][tIndex]["rows"][tRow][2]
   put pC into rScreen["controls"][tIndex]["rows"][tRow][3]
end saRow

-- A line of help under the last control.
private command saHint @rScreen, pHint
   put pHint into rScreen["controls"][the number of elements of rScreen["controls"]]["hint"]
end saHint

private function saWelcome pMessage
   local tScreen, tUser
   put remoteUser() into tUser
   put 1 into tScreen["screens"]
   put "Print shop" into tScreen["title"]
   saControl tScreen, "heading", "top", "Welcome to the print shop"
   saControl tScreen, "label", "intro", "Every screen in this window comes from the server: the products, the prices, the rules and what happens next. The player on your computer is open source (GPL) and draws what it is sent; the shop's own script is private and never leaves the server."
   if tUser is empty then
      saControl tScreen, "label", "who", "Not signed in. Members get 10% off."
      saButton tScreen, "browse", "Browse the catalogue", "screenCatalogue", "none"
      saButton tScreen, "signIn", "Sign in", "screenSignInForm", "none"
   else
      saControl tScreen, "label", "who", "Signed in as" && tUser & ". Member prices apply."
      saButton tScreen, "browse", "Browse the catalogue", "screenCatalogue", "none"
      saButton tScreen, "account", "Your account", "screenAccount", "none"
      saButton tScreen, "signOut", "Sign out", "screenSignOut", "none"
   end if
   saButton tScreen, "quick", "The quick quote form", "screenStart", "none"
   -- the way to the newer controls, and so back to them from "Back to
   -- the shop". A player from before them says it will not show that
   -- screen, and stays on this one.
   saButton tScreen, "showcase", "Design an order (newer controls)", "screenShowcase", "none"
   if pMessage is not empty then put pMessage into tScreen["message"]
   return tScreen
end saWelcome

private function saOrder pProduct, pQuantity, pFinish, pRush, pMessage
   local tScreen, tLine
   put 1 into tScreen["screens"]
   put "Order" && pProduct into tScreen["title"]
   saControl tScreen, "heading", "top", pProduct
   saControl tScreen, "list", "product", empty, "Product", pProduct
   repeat for each line tLine in saProducts()
      set the itemDelimiter to "|"
      saChoice tScreen, item 1 of tLine
   end repeat
   saControl tScreen, "field", "quantity", empty, "Quantity (1 to 100000)", pQuantity
   saControl tScreen, "list", "finish", empty, "Finish", pFinish
   saChoice tScreen, "plain"
   saChoice tScreen, "satin"
   saChoice tScreen, "gold"
   saControl tScreen, "checkbox", "rush", "Rush: made in three days", empty, pRush
   saControl tScreen, "label", "price", empty
   saButton tScreen, "review", "Review order", "screenReview", "product,quantity,finish,rush"
   saButton tScreen, "update", "Update price", "screenPrice", "product,quantity,finish,rush"
   saButton tScreen, "back", "Back to the catalogue", "screenCatalogue", "product"
   if pMessage is not empty then put pMessage into tScreen["message"]
   return tScreen
end saOrder

-- A screen of nothing but a message: the screen shown stays.
private function saSay pMessage
   local tAnswer
   put 1 into tAnswer["screens"]
   put pMessage into tAnswer["message"]
   return tAnswer
end saSay

-- One more control at the end of the screen's list.
private command saControl @rScreen, pType, pName, pText, pLabel, pValue
   local tIndex
   put the number of elements of rScreen["controls"] + 1 into tIndex
   put pType into rScreen["controls"][tIndex]["type"]
   put pName into rScreen["controls"][tIndex]["name"]
   if pText is not empty then put pText into rScreen["controls"][tIndex]["text"]
   if pLabel is not empty then put pLabel into rScreen["controls"][tIndex]["label"]
   if pValue is not empty then put pValue into rScreen["controls"][tIndex]["value"]
end saControl

-- One more choice for the last control (a list).
private command saChoice @rScreen, pChoice
   local tIndex
   put the number of elements of rScreen["controls"] into tIndex
   put pChoice into rScreen["controls"][tIndex]["choices"][the number of elements of rScreen["controls"][tIndex]["choices"] + 1]
end saChoice

-- A button that calls pCall with the values of the controls pSend names.
-- With none of them on the screen it has no "send": the player sends
-- every input control there is, on these screens none.
private command saButton @rScreen, pName, pText, pCall, pSend
   local tIndex, tItem, tCount
   saControl rScreen, "button", pName, pText
   put the number of elements of rScreen["controls"] into tIndex
   put pCall into rScreen["controls"][tIndex]["call"]
   repeat for each item tItem in pSend
      if saHasInput(rScreen, tItem) then
         add 1 to tCount
         put tItem into rScreen["controls"][tIndex]["send"][tCount]
      end if
   end repeat
   if tCount is empty then delete variable rScreen["controls"][tIndex]["send"]
end saButton

private function saHasInput pScreen, pName
   local tIndex
   repeat with tIndex = 1 to the number of elements of pScreen["controls"]
      if pScreen["controls"][tIndex]["name"] is pName then
         return pScreen["controls"][tIndex]["type"] is among the items of "field,area,password,checkbox,list,radio,table"
      end if
   end repeat
   return false
end saHasInput

-- The products: name|unit price|what it is
private function saProducts
   return "Enamel pin|" & kUnit & "|hard enamel, 25 mm across" & return \
         & "Woven badge|1.40|woven polyester, 50 mm across" & return \
         & "Vinyl sticker|0.38|weatherproof, 75 mm across" & return \
         & "Embroidered patch|2.60|iron-on, 60 mm across"
end saProducts

-- A product's name from a catalogue line or a name, or empty.
private function saProductNamed pText
   local tLine
   if pText is an array then return empty
   set the itemDelimiter to ":"
   put item 1 of pText into pText
   set the itemDelimiter to "|"
   repeat for each line tLine in saProducts()
      if item 1 of tLine is pText then return item 1 of tLine
   end repeat
   return empty
end saProductNamed

private function saOrderProblem pValues
   if pValues is not an array then return "Fill the form in first."
   if saProductNamed(pValues["product"]) is empty then return "Choose a product."
   if pValues["quantity"] is not an integer or pValues["quantity"] < 1 or pValues["quantity"] > 100000 then
      return "The quantity must be a whole number from 1 to 100000."
   end if
   if pValues["finish"] is not among the items of "plain,satin,gold" then
      return "Choose a finish."
   end if
   return empty
end saOrderProblem

-- An order's line, as the review screen shows it, read again (or empty):
-- it came back from the player and is checked like anything else.
private function saOrderFrom pLine
   local tQuantity, tProduct, tFinish, tRush, tOrder
   if pLine is an array then return empty
   if not matchText(pLine, "^([0-9]{1,6}) x ([A-Za-z ]{1,40}), (plain|satin|gold) finish(, rush)?$", tQuantity, tProduct, tFinish, tRush) then
      return empty
   end if
   put tQuantity into tOrder["quantity"]
   put tProduct into tOrder["product"]
   put tFinish into tOrder["finish"]
   put tRush is not empty into tOrder["rush"]
   if saOrderProblem(tOrder) is not empty then return empty
   return tOrder
end saOrderFrom

-- The price of an order, and what it is made of; a member's 10% when
-- someone is signed in.
private function saQuote pProduct, pQuantity, pFinish, pRush
   local tLine, tEach, tSubtotal, tQuote
   set the itemDelimiter to "|"
   repeat for each line tLine in saProducts()
      if item 1 of tLine is pProduct then put item 2 of tLine into tEach
   end repeat
   if pFinish is "gold" then add kGoldExtra to tEach
   if pFinish is "satin" then add kSatinExtra to tEach
   if pQuantity >= 1000 then
      multiply tEach by 0.82
   else if pQuantity >= 200 then
      multiply tEach by 0.93
   end if
   put pQuantity * tEach + kSetup into tSubtotal
   put format("%.2f", tSubtotal) into tQuote["subtotal"]
   if pRush is true then
      put format("%.2f", tSubtotal * (kRush - 1)) into tQuote["rush"]
      multiply tSubtotal by kRush
   end if
   if remoteUser() is not empty then
      put format("%.2f", tSubtotal * (1 - kLoyal)) into tQuote["member"]
      multiply tSubtotal by kLoyal
   end if
   put format("%.2f", tSubtotal) into tQuote["total"]
   put format("%.2f", tSubtotal / pQuantity) into tQuote["each"]
   return tQuote
end saQuote

private function saPieces pQuantity
   if pQuantity is 1 then return "piece"
   return "pieces"
end saPieces

private function saPriceLine pQuantity, pQuote
   local tLine
   put pQuantity && saPieces(pQuantity) & ":" && pQuote["each"] && "each," && pQuote["total"] && "in all" into tLine
   if pQuote["member"] is not empty then put " (member price)" after tLine
   return tLine
end saPriceLine

private function saSummary pQuantity, pQuote
   local tText
   put pQuantity && saPieces(pQuantity) & ", setup included:" && pQuote["subtotal"] into tText
   if pQuote["rush"] is not empty then put return & "Rush: +" & pQuote["rush"] after tText
   if pQuote["member"] is not empty then put return & "Member discount: -" & pQuote["member"] after tText
   put return & "Total:" && pQuote["total"] && "(" & pQuote["each"] && "each)" after tText
   return tText
end saSummary

private function saOrderNumber
   return "PS-" & format("%06d", random(999999))
end saOrderNumber
