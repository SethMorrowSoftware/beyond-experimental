script "ShopApp"
-- Beyond Remote's fifth sample: a shop that is paid through a payment
-- provider, the half that stays on the server.
--
-- How a payment goes:
--
--   1. The page sends what the customer picked (startOrder). The prices
--      are the server's: nothing a client says about money is believed.
--      The order is kept, and the provider is asked for a checkout, a
--      page of its own where the customer pays. No card number comes
--      near this server.
--   2. The customer pays there, or does not.
--   3. The provider tells this server, with a request it signs: the
--      webhook. Its page is payment-hook.lc, which runs paymentEvent
--      below. That request, and nothing a browser says, is what marks
--      an order paid: a browser can be closed before it comes back, and
--      can be made to say anything.
--   4. The customer comes back to the shop's page, which asks how the
--      order stands (orderStatus).
--
-- It is written for Stripe's Checkout (https://docs.stripe.com/checkout)
-- as its documentation describes it in December 2026: the call that
-- makes a Checkout Session, the events checkout.session.completed,
-- .async_payment_succeeded, .async_payment_failed and .expired, and the
-- Stripe-Signature header. It has been run against the stand-in that
-- comes with the kit ("remote_kit.py provider", which answers as that
-- documentation says) and NOT against Stripe itself: try it in Stripe's
-- test mode before you trust it with money.
--
-- What it needs, none of it in this script:
--
--   two secrets, written with "remote_kit.py secret":
--      payments-key    the provider's key for this server (sk_test_...)
--      payments-hook   the signing secret of the webhook (whsec_...)
--
--   a file "shop-settings.txt" beside this script, a line for each
--   thing, the name, a colon and the value:
--      site: https://shop.example       where a browser finds the shop's
--                                       page; the provider sends the
--                                       customer back there
--      provider: https://api.stripe.com   left out: Stripe
--      currency: eur                    left out: eur
--
--   the curl extension in the deployment ("remote_kit.py deploy --with"
--   the folder org.openxtalk.library.curl): the provider is asked with
--   remoteFetch.
--
-- Four things here are worth copying:
--
--   The amount is worked out here, from the server's own prices, and
--   checked again when the provider says "paid": an order is marked
--   paid only for the sum and the currency it was made for.
--
--   Paid is one step and handing over the goods another. An order is
--   first written down as paid, then fulfilled, then written down as
--   fulfilled; a request that dies between the two leaves an order
--   that the next look at it finishes. Fulfilling must therefore be
--   safe to do twice (here it writes one record under the order's id).
--
--   Whatever changes an order holds the orders' lock, reads the order,
--   decides and writes: the provider may send two events at once, and
--   the customer's page asks at the same moment.
--
--   A call that starts an order is a call that must not happen twice
--   (remoteOnce in the page, and the web client's callOnce): a second
--   press of the button, or a request sent again, is answered with the
--   order of the first.
--
-- Not here, to keep it short: refunds (the event charge.refunded),
-- stock that runs out, users (an order is found by its id alone, which
-- nobody can guess), taxes and postage, and a letter to the customer
-- (remoteMail in shFulfil is where it would go).
--
-- The next line marks this script as one that stays on the server: the
-- IDE's Standalone Builder refuses to build a standalone that holds it.

-- beyond-remote: server-only

constant kOrders = "shop.orders"
constant kPaid = "shop.paid"
constant kMostLines = 10
constant kMostPieces = 20
-- how long the provider's page takes a payment for an order (Stripe:
-- from half an hour to a day), and how often the provider is asked how
-- one order stands when the customer's page keeps asking
constant kCheckoutSeconds = 3600
constant kAskSeconds = 3

----------------------------------------------------------------------
-- What clients call

-- catalogue: what is for sale. Returns the currency, the things (each
-- an id, a name and the price of one in the currency's smallest unit)
-- and the most of one thing an order takes.
function catalogue
   local tSet, tItems, tId, tList, tIndex, tAnswer
   put shSettings() into tSet
   put shItems() into tItems
   put 0 into tIndex
   repeat for each item tId in shItemIds()
      add 1 to tIndex
      put tId into tList[tIndex]["id"]
      put tItems[tId]["name"] into tList[tIndex]["name"]
      put tItems[tId]["cents"] into tList[tIndex]["cents"]
   end repeat
   put tSet["currency"] into tAnswer["currency"]
   put tList into tAnswer["items"]
   put kMostPieces into tAnswer["most"]
   return tAnswer
end catalogue

-- startOrder: pBasket is a list, each entry an "item" (an id of the
-- catalogue) and a "quantity". Keeps the order, asks the provider for
-- a checkout and returns the order's id ("order") and the address of
-- the provider's page to send the customer to ("pay").
function startOrder pBasket
   local tSet, tItems, tCount, tIndex, tLine, tId, tPieces, tOrder, tTotal, tSeen, tHex, tAnswer, tSaid, tResult
   put shSettings() into tSet
   if tSet["site"] is empty or not remoteHasSecret("payments-key") then
      remoteLog "shop: startOrder: not set up. shop-settings.txt needs a line " & quote & "site: https://..." & quote \
            & ", and the secret payments-key the provider's key (remote_kit.py secret)"
      remoteFail "not_set_up", "This shop cannot take payments yet."
   end if
   put shItems() into tItems
   put the number of elements of pBasket into tCount
   if tCount < 1 or tCount > kMostLines then
      remoteFail "bad_basket", "An order has from 1 to" && kMostLines && "different things."
   end if
   put 0 into tTotal
   repeat with tIndex = 1 to tCount
      put pBasket[tIndex] into tLine
      if tLine is not an array or tLine["item"] is an array or tLine["quantity"] is an array then
         remoteFail "bad_basket", "An order is a list of things, each with how many."
      end if
      put shItemId(tLine["item"]) into tId
      if tId is empty then
         remoteFail "no_such_item", "The shop does not have one of the things in this order."
      end if
      put tLine["quantity"] into tPieces
      if tPieces is not an integer or tPieces < 1 or tPieces > kMostPieces then
         remoteFail "bad_quantity", "Of one thing an order takes from 1 to" && kMostPieces & "."
      end if
      if tSeen[tId] is true then
         remoteFail "bad_basket", "A thing is in an order once, with how many."
      end if
      put true into tSeen[tId]
      put tId into tOrder["lines"][tIndex]["item"]
      put tItems[tId]["name"] into tOrder["lines"][tIndex]["name"]
      put tPieces + 0 into tOrder["lines"][tIndex]["quantity"]
      put tItems[tId]["cents"] into tOrder["lines"][tIndex]["cents"]
      add tPieces * tItems[tId]["cents"] to tTotal
   end repeat

   -- the order's id is its key: whoever has it may ask how it stands
   get binaryDecode("H*", randomBytes(16), tHex)
   put tHex into tOrder["id"]
   put the seconds into tOrder["created"]
   put tTotal into tOrder["total"]
   put tSet["currency"] into tOrder["currency"]
   put "new" into tOrder["status"]
   remoteStorePut kOrders, tOrder["id"], tOrder

   put shAskForCheckout(tSet, tOrder) into tAnswer
   if tAnswer["ok"] is not true or tAnswer["json"]["id"] is empty or tAnswer["json"]["id"] is an array \
         or tAnswer["json"]["url"] is an array or not (tAnswer["json"]["url"] begins with "http") then
      put shProviderSaid(tAnswer) into tSaid
      remoteLog "shop: startOrder: the provider made no checkout for order" && tOrder["id"] & ":" && tSaid
      shChange tOrder["id"], "failed", empty, empty
      remoteFail "payments_down", "The payment could not be started, and nothing was charged. Please try again in a moment."
   end if
   shChange tOrder["id"], "waiting", tAnswer["json"]["id"], empty
   put tOrder["id"] into tResult["order"]
   put tAnswer["json"]["url"] into tResult["pay"]
   return tResult
end startOrder

-- orderStatus: how the order pOrder stands. Returns its "status" (new,
-- waiting, processing, paid, failed or expired), its lines, its total
-- and its currency. While a payment is awaited the provider is asked
-- too, so that a customer who comes back before the webhook has
-- arrived is not kept waiting for it.
function orderStatus pOrder
   local tOrder, tSet, tOptions, tAnswer, tResult
   put remoteStoreGet(kOrders, pOrder) into tOrder
   if tOrder is not an array then
      remoteFail "no_such_order", "There is no such order."
   end if
   if tOrder["status"] is among the items of "waiting,processing" and tOrder["session"] is not empty \
         and the seconds - tOrder["asked"] >= kAskSeconds and remoteHasSecret("payments-key") then
      put shSettings() into tSet
      shChange pOrder, empty, empty, "asked"
      put "Bearer" && remoteSecret("payments-key") into tOptions["headers"]["Authorization"]
      put 8 into tOptions["timeout"]
      put remoteFetch(tSet["provider"] & "/v1/checkout/sessions/" & urlEncode(tOrder["session"]), tOptions) into tAnswer
      if tAnswer["ok"] is true and tAnswer["json"] is an array then
         shSettle tAnswer["json"], empty
      end if
      put remoteStoreGet(kOrders, pOrder) into tOrder
   else if tOrder["status"] is "paid" and tOrder["fulfilled"] is not true then
      -- (paid, and the request that was to hand it over died: now)
      shFinish pOrder
      put remoteStoreGet(kOrders, pOrder) into tOrder
   end if
   put tOrder["id"] into tResult["order"]
   put tOrder["status"] into tResult["status"]
   put tOrder["lines"] into tResult["lines"]
   put tOrder["total"] into tResult["total"]
   put tOrder["currency"] into tResult["currency"]
   return tResult
end orderStatus

----------------------------------------------------------------------
-- What the provider calls: the webhook
--
-- The library has checked the signature and the time before this runs,
-- and runs it once for a delivery, however often the provider sends
-- it. An error here answers 500, and the provider sends the event
-- again later; ending without one answers "handled".
on paymentEvent pEvent
   local tEvent
   put pEvent["json"] into tEvent
   if tEvent is not an array or tEvent["type"] is an array then exit paymentEvent
   switch tEvent["type"]
      case "checkout.session.completed"
      case "checkout.session.async_payment_succeeded"
      case "checkout.session.async_payment_failed"
      case "checkout.session.expired"
         if tEvent["data"]["object"] is an array then
            shSettle tEvent["data"]["object"], tEvent["type"]
         end if
         break
      default
         -- (an event this shop has no use for: taken, and nothing done.
         -- Tell the provider to send only the four above.)
   end switch
end paymentEvent

----------------------------------------------------------------------
-- The shop's own

-- What is for sale. A real shop reads this from its database.
private function shItems
   local tItems
   put "Mug" into tItems["mug"]["name"]
   put 900 into tItems["mug"]["cents"]
   put "Notebook" into tItems["notebook"]["name"]
   put 650 into tItems["notebook"]["cents"]
   put "Poster" into tItems["poster"]["name"]
   put 1500 into tItems["poster"]["cents"]
   return tItems
end shItems

private function shItemIds
   return "mug,notebook,poster"
end shItemIds

-- The catalogue's own spelling of the id pText, or empty when there is
-- no such thing.
private function shItemId pText
   local tId
   repeat for each item tId in shItemIds()
      if tId is pText then return tId
   end repeat
   return empty
end shItemId

-- "shop-settings.txt" beside this script. What it says is the
-- deployer's; nothing of a request is read here.
private function shSettings
   local tFile, tSet, tLine, tName
   put "https://api.stripe.com" into tSet["provider"]
   put "eur" into tSet["currency"]
   put the filename of me into tFile
   set the itemDelimiter to "/"
   put "shop-settings.txt" into the last item of tFile
   if there is no file tFile then return tSet
   set the itemDelimiter to ":"
   repeat for each line tLine in textDecode(url ("binfile:" & tFile), "UTF-8")
      put word 1 to -1 of tLine into tLine
      if tLine is empty or char 1 of tLine is "#" then next repeat
      put the toLower of word 1 to -1 of item 1 of tLine into tName
      if tName is not among the items of "site:provider:currency" then
         throw "shop: shop-settings.txt has a line that is none of site, provider, currency"
      end if
      put word 1 to -1 of item 2 to -1 of tLine into tSet[tName]
   end repeat
   repeat for each item tName in "site:provider"
      repeat while tSet[tName] ends with "/"
         delete the last char of tSet[tName]
      end repeat
      if tSet[tName] is not empty and not matchText(tSet[tName], "^https?://[A-Za-z0-9.-]+(:[0-9]+)?(/[A-Za-z0-9._~/-]*)?\z") then
         throw "shop: shop-settings.txt: the" && tName && "is an address, as https://shop.example"
      end if
   end repeat
   put the toLower of tSet["currency"] into tSet["currency"]
   if not matchText(tSet["currency"], "^[a-z]{3}\z") then
      throw "shop: shop-settings.txt: the currency is three letters, as eur"
   end if
   return tSet
end shSettings

-- The one host the handlers ask, for the page's fetchHosts option: the
-- provider of the settings. (Not exposed: a client cannot call it.)
-- Settings that are wrong name no host here and are not an error here:
-- the page calls this before remoteServe, where an error would leave
-- the caller with no answer at all. The handler that reads them next
-- throws, and that is answered (500, "internal") and logged.
function shopProviderHost
   local tSet, tHost, tError
   try
      put shSettings() into tSet
   catch tError
      return empty
   end try
   if matchText(tSet["provider"], "^(https?://[^/]+)", tHost) then return tHost
   return empty
end shopProviderHost

-- Asks the provider for a checkout of the order: Stripe's "Create a
-- Checkout Session". The fields are a web form's, the key goes in a
-- header, and the Idempotency-Key makes a request that is sent twice
-- one checkout at the provider's too. Returns remoteFetch's answer.
private function shAskForCheckout pSet, pOrder
   local tForm, tIndex, tStem, tOptions, tBack
   put "payment" into tForm["mode"]
   put pOrder["id"] into tForm["client_reference_id"]
   put pOrder["id"] into tForm["metadata[order]"]
   put pSet["site"] & "/?order=" & pOrder["id"] into tBack
   put tBack into tForm["success_url"]
   put tBack & "&back=1" into tForm["cancel_url"]
   put the seconds + kCheckoutSeconds into tForm["expires_at"]
   repeat with tIndex = 1 to the number of elements of pOrder["lines"]
      put "line_items[" & tIndex - 1 & "]" into tStem
      put pOrder["lines"][tIndex]["quantity"] into tForm[tStem & "[quantity]"]
      put pOrder["currency"] into tForm[tStem & "[price_data][currency]"]
      put pOrder["lines"][tIndex]["cents"] into tForm[tStem & "[price_data][unit_amount]"]
      put pOrder["lines"][tIndex]["name"] into tForm[tStem & "[price_data][product_data][name]"]
   end repeat
   put tForm into tOptions["form"]
   put "Bearer" && remoteSecret("payments-key") into tOptions["headers"]["Authorization"]
   -- (the key the client sent with its call, when it sent one: the
   -- same again for the same press of the button)
   if remoteCallKey() is not empty then
      put remoteCallKey() into tOptions["headers"]["Idempotency-Key"]
   else
      put "order-" & pOrder["id"] into tOptions["headers"]["Idempotency-Key"]
   end if
   put 20 into tOptions["timeout"]
   return remoteFetch(pSet["provider"] & "/v1/checkout/sessions", tOptions)
end shAskForCheckout

-- What the provider said when it did not do what was asked, for the
-- log: its status and its own sentence, and never the key.
private function shProviderSaid pAnswer
   local tSaid
   put "status" && pAnswer["status"] into tSaid
   if pAnswer["error"] is not empty and pAnswer["error"] is not an array then put " (" & pAnswer["error"] & ")" after tSaid
   if pAnswer["json"]["error"]["message"] is not empty and pAnswer["json"]["error"]["message"] is not an array then
      put ": " & char 1 to 300 of pAnswer["json"]["error"]["message"] after tSaid
   end if
   return tSaid
end shProviderSaid

-- What the provider says of a checkout, pSession (its Checkout Session
-- object, from an event or asked for), is taken into the order it was
-- made for. pType is the event's type, or empty when it was asked for.
-- Safe to run twice and at once: the order is read and written under
-- the orders' lock, and an order that is paid stays paid.
private command shSettle pSession, pType
   local tId, tOrder, tStatus
   put pSession["client_reference_id"] into tId
   if tId is an array or tId is empty then
      remoteLog "shop: a checkout with no order's id:" && shText(pSession["id"])
      exit shSettle
   end if
   remoteStoreLock kOrders
   put remoteStoreGet(kOrders, tId) into tOrder
   if tOrder is not an array then
      remoteStoreUnlock kOrders
      remoteLog "shop: a checkout for an order this shop does not have:" && shText(tId)
      exit shSettle
   end if
   if tOrder["session"] is not empty and shText(pSession["id"]) is not tOrder["session"] then
      remoteStoreUnlock kOrders
      remoteLog "shop: order" && tId && "was made with another checkout than" && shText(pSession["id"])
      exit shSettle
   end if
   put tOrder["status"] into tStatus
   if tStatus is not "paid" then
      if pType is "checkout.session.async_payment_failed" then
         put "failed" into tStatus
      else if pType is "checkout.session.expired" or pSession["status"] is "expired" then
         put "expired" into tStatus
      else if pSession["status"] is "complete" then
         if pSession["payment_status"] is "unpaid" then
            -- (a way of paying that takes days: the provider says
            -- later whether the money came)
            put "processing" into tStatus
         else if pSession["amount_total"] is not tOrder["total"] or the toLower of shText(pSession["currency"]) is not tOrder["currency"] then
            -- (never for another sum than the order's)
            remoteStoreUnlock kOrders
            remoteLog "shop: order" && tId && "is for" && tOrder["total"] && tOrder["currency"] \
                  && "and the provider says paid for" && shText(pSession["amount_total"]) && shText(pSession["currency"]) & ": not marked paid"
            exit shSettle
         else
            put "paid" into tStatus
            put the seconds into tOrder["paid"]
            put shText(pSession["payment_intent"]) into tOrder["payment"]
         end if
      end if
      if tStatus is not tOrder["status"] then
         put tStatus into tOrder["status"]
         if tOrder["session"] is empty then put shText(pSession["id"]) into tOrder["session"]
         remoteStorePut kOrders, tId, tOrder
      end if
   end if
   remoteStoreUnlock kOrders
   if tStatus is "paid" and tOrder["fulfilled"] is not true then
      shFinish tId
   end if
end shSettle

-- Hands over what the paid order pId is for, and writes down that it
-- was. Under the lock, so that two requests do not both begin.
private command shFinish pId
   local tOrder
   remoteStoreLock kOrders
   put remoteStoreGet(kOrders, pId) into tOrder
   if tOrder is an array and tOrder["status"] is "paid" and tOrder["fulfilled"] is not true then
      shFulfil tOrder
      put true into tOrder["fulfilled"]
      remoteStorePut kOrders, pId, tOrder
   end if
   remoteStoreUnlock kOrders
end shFinish

-- What the shop does for a paid order: the one place to change. It may
-- run again for the same order when a request died in the middle, so
-- whatever it does must be safe to do twice. Here: a record of the
-- sale, under the order's id.
private command shFulfil pOrder
   local tSale
   put pOrder["paid"] into tSale["paid"]
   put pOrder["total"] into tSale["total"]
   put pOrder["currency"] into tSale["currency"]
   put pOrder["lines"] into tSale["lines"]
   remoteStorePut kPaid, pOrder["id"], tSale
end shFulfil

-- Writes a new status, the provider's checkout or the time the
-- provider was last asked into the order pId, under the lock. A paid
-- order's status is left.
private command shChange pId, pStatus, pSession, pStamp
   local tOrder
   remoteStoreLock kOrders
   put remoteStoreGet(kOrders, pId) into tOrder
   if tOrder is an array then
      if pStatus is not empty and tOrder["status"] is among the items of "new,waiting" then put pStatus into tOrder["status"]
      if pSession is not empty and tOrder["session"] is empty then put pSession into tOrder["session"]
      if pStamp is not empty then put the seconds into tOrder[pStamp]
      remoteStorePut kOrders, pId, tOrder
   end if
   remoteStoreUnlock kOrders
end shChange

-- A value of the provider's as a short line of text for a record or
-- the log, whatever it sent in its place.
private function shText pValue
   if pValue is an array then return "(a list)"
   return char 1 to 200 of line 1 of pValue
end shText
