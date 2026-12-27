script "_low-memory"
/*
Run by long-append.livecodescript in an engine of its own that can have only
so much memory: it puts pieces after a text (a variable, then an array's
element) until there is none left, and writes what it was told and what it
has to the file named by OXT_LOW_MEMORY_LOG.
*/

local sLog

on startUp
   put $OXT_LOW_MEMORY_LOG into sLog
   _lowMemoryLog "ready"
   local tPiece, tText, tArray, tError, tPieces
   put "0123456789abcdef" into tPiece
   repeat 16 times
      put tPiece after tPiece
   end repeat
   try
      repeat with i = 1 to 100000
         put tPiece after tText
         put i into tPieces
      end repeat
   catch tError
   end try
   -- (written once the memory is there again)
   put the length of tText is tPieces * the length of tPiece and \
         char -16 to -1 of tText is "0123456789abcdef" into tText
   _lowMemoryLog "variable" && (tPieces > 100) && tText && item 1 of line 1 of tError
   put empty into tError
   try
      repeat with i = 1 to 100000
         put tPiece after tArray["k"]
         put i into tPieces
      end repeat
   catch tError
   end try
   put the length of tArray["k"] is tPieces * the length of tPiece and \
         char -16 to -1 of tArray["k"] is "0123456789abcdef" into tArray
   _lowMemoryLog "element" && (tPieces > 100) && tArray && item 1 of line 1 of tError
   quit 0
end startUp

private command _lowMemoryLog pLine
   open file sLog for append
   write pLine & return to file sLog
   close file sLog
end _lowMemoryLog
