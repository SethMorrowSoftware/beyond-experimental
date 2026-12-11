script "StackFuzzLoader"
on startup
   local tArgs, tPath, tOut, tStack, tCards, tCard, tField
   put the commandArguments into tArgs
   put tArgs[the number of elements of tArgs] into tPath
   lock messages
   try
      put the short name of stack tPath into tStack
      put "stack" && tStack & return after tOut
      put the number of cards of stack tStack into tCards
      repeat with tCard = 1 to tCards
         put the number of controls of card tCard of stack tStack & comma after tOut
      end repeat
      repeat with tCard = 1 to min(tCards, 10)
         repeat with tField = 1 to the number of fields of card tCard of stack tStack
            get the htmlText of field tField of card tCard of stack tStack
         end repeat
      end repeat
      put return & "read" after tOut
   catch tError
      put "error" && line 1 of tError after tOut
   end try
   write "result" && tOut & return to stdout
   quit 0
end startup
