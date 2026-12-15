script "RemoteCheckShopPeek"
-- An application script of tools/ci/remote_check.py's own (check_shop):
-- it reads what the shop sample keeps, through a page of the check's
-- own, so that the check can see what no client of the shop is shown.
-- Not part of the kit.
-- beyond-remote: server-only

function orders
   return remoteStoreAll("shop.orders")
end orders

function sales
   return remoteStoreAll("shop.paid")
end sales

-- holds the lock the shop's handlers take to change an order, as a
-- request that is changing one does, for pSeconds
function holdOrders pSeconds
   remoteStoreLock "shop.orders"
   remoteStorePut "shopcheck.held", "now", true
   wait pSeconds seconds
   remoteStoreDelete "shopcheck.held", "now"
   remoteStoreUnlock "shop.orders"
   return true
end holdOrders

-- whether holdOrders holds it at this moment
function ordersHeld
   return remoteStoreGet("shopcheck.held", "now") is true
end ordersHeld
