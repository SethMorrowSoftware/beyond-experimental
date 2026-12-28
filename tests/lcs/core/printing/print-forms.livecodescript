script "CorePrintingPrintForms"
/*
Copyright (C) 2026 OXT-Beyond contributors.

This file is part of OXT-Beyond.

OXT-Beyond is free software; you can redistribute it and/or modify it under
the terms of the GNU General Public License v3 as published by the Free
Software Foundation.

OXT-Beyond is distributed in the hope that it will be useful, but WITHOUT
ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or
FITNESS FOR A PARTICULAR PURPOSE.  See the GNU General Public License
for more details.

You should have received a copy of the GNU General Public License
along with OXT-Beyond.  If not see <http://www.gnu.org/licenses/>.  */


/*
What each form of the print command prints, and where the settings of the layout put
it: the margins, the gutters between the cards, the scale, and whether the cards fill
rows or columns. A PDF says it, as each card here is drawn as a rectangle of its own
colour.
*/

local sFile

on TestSetup
   TestSkipIfNot "external", "revpdfprinter"
   put TestMakeFolder() & "/printed.pdf" into sFile
   reset printing
   set the printPaperSize to 612,792

   create invisible stack "PrintForms"
   set the defaultStack to "PrintForms"
   -- (On a phone the cards are as large as the screen, but for a stack that is scaled to it)
   if the platform is among the items of "android,iphone" then
      set the fullscreenMode of stack "PrintForms" to "exactFit"
   end if
   set the rect of stack "PrintForms" to 100,100,300,200
   repeat with tCard = 1 to 4
      if tCard > 1 then create card
      set the backgroundColor of this card to tCard * 51 & ",0,0"
   end repeat
   go card 1 of stack "PrintForms"
end TestSetup

on TestTeardown
   reset printing
   if there is a stack "PrintForms" then delete stack "PrintForms"
   set the itemDelimiter to slash
   if sFile is not empty then TestRemoveFolder item 1 to -2 of sFile
end TestTeardown

/*
What pLine prints: for each card its number and its place on the page, "2: 72,72,200,100"
for left, top, width and height. There is a line for each page.
*/
private function __Printed pLine, pPageHeight
   local tData, tAt, tFound, tLength, tDrawing, tPages, tPage, tCard, tTop, tHeight
   set the defaultStack to "PrintForms"
   if there is a file sFile then delete file sFile
   open printing to pdf sFile
   do pLine
   close printing
   put URL ("binfile:" & sFile) into tData
   if pPageHeight is empty then put 792 into pPageHeight

   put 0 into tAt
   repeat
      put byteOffset("/Filter /FlateDecode", tData, tAt) into tFound
      if tFound is 0 then exit repeat
      add tFound to tAt
      put byteOffset(">>" & lf & "stream" & lf, tData, tAt) into tFound
      if tFound is 0 then exit repeat
      add tFound + 9 to tAt
      put byteOffset(lf & "endstream", tData, tAt) into tLength
      if tLength is 0 then exit repeat
      -- (a gzip file has another header, and its length at the end)
      put decompress(binaryEncode("H*", "1f8b0800000000000003") & \
            byte tAt + 3 to tAt + tLength - 5 of tData & binaryEncode("ii", 0, 100000)) into tDrawing
      add tLength to tAt

      put empty into tPage
      repeat for each line tLine in tDrawing
         if tLine contains " rg" then put round(word 1 of tLine * 5) into tCard
         if tLine ends with " re f" then
            put word -5 of tLine into tTop
            put word -3 of tLine into tHeight
            -- (cairo before 1.18 counts from the bottom of the page)
            if tHeight < 0 then
               put pPageHeight - tTop into tTop
               put - tHeight into tHeight
            end if
            if tPage is not empty then put space after tPage
            put tCard & ":" & word -6 of tLine & comma & tTop & \
                  comma & word -4 of tLine & comma & tHeight after tPage
         end if
      end repeat
      put tPage & return after tPages
   end repeat
   delete the last char of tPages
   return tPages
end __Printed

on TestWhichCards
   TestAssertIs "a card", __Printed("print this card"), "1:72,72,200,100"
   TestAssertIs "another card", __Printed("print card 3"), "3:72,72,200,100"
   TestAssertIs "all cards", __Printed("print all cards"), \
         "1:72,72,200,100 2:308,72,200,100 3:72,208,200,100 4:308,208,200,100"
   TestAssertIs "a stack", __Printed("print this stack"), __Printed("print all cards")
   TestAssertIs "all cards of a stack", \
         __Printed("print all cards of stack" && quote & "PrintForms" & quote), __Printed("print all cards")
   go card 2 of stack "PrintForms"
   TestAssertIs "a number of cards, from the current one", __Printed("print 2 cards"), \
         "2:72,72,200,100 3:308,72,200,100"
   TestAssertIs "the card is still the same", the number of this card of stack "PrintForms", 2
end TestWhichCards

on TestMarkedCards
   mark card 2 of stack "PrintForms"
   mark card 4 of stack "PrintForms"
   TestAssertIs "marked cards", __Printed("print marked cards"), "2:72,72,200,100 4:308,72,200,100"
   TestAssertIs "marked cards of a stack", \
         __Printed("print marked cards of stack" && quote & "PrintForms" & quote), \
         "2:72,72,200,100 4:308,72,200,100"
end TestMarkedCards

on TestPartsOfCards
   TestAssertIs "of a card", __Printed("print card 2 from 20,30 to 120,80"), "2:72,72,100,50"
   TestAssertIs "of all cards", __Printed("print all cards from 0,0 to 50,60"), \
         "1:72,72,50,60 2:158,72,50,60 3:244,72,50,60 4:330,72,50,60"
   TestAssertIs "of a stack", __Printed("print this stack from 0,0 to 50,60"), \
         __Printed("print all cards from 0,0 to 50,60")
   TestAssertIs "of a number of cards", __Printed("print 2 cards from 0,0 to 50,60"), \
         "1:72,72,50,60 2:158,72,50,60"
end TestPartsOfCards

on TestIntoARect
   TestAssertIs "a card", __Printed("print card 1 into 100,200,300,300"), "1:100,200,200,100"
   TestAssertIs "a part of a card", \
         __Printed("print card 1 from 0,0 to 100,50 into 100,200,300,300"), "1:100,200,200,100"
end TestIntoARect

on TestWhereCardsArePut
   TestAssertIs "the printMargins", the printMargins, "72,72,72,72"
   set the printMargins to 100,120,30,40
   TestAssertIs "other margins", __Printed("print 3 cards"), \
         "1:100,120,200,100 2:336,120,200,100 3:100,256,200,100"
   reset printing

   TestAssertIs "the printGutters", the printGutters, "36,36"
   set the printGutters to 10,20
   TestAssertIs "the printGutters are set", the printGutters, "10,20"
   TestAssertIs "other gutters, down and across", __Printed("print 3 cards"), \
         "1:72,72,200,100 2:292,72,200,100 3:72,182,200,100"
   reset printing
   TestAssertIs "the printGutters are reset", the printGutters, "36,36"

   TestAssertIs "the printRowsFirst", the printRowsFirst, true
   set the printRowsFirst to false
   TestAssertIs "the printRowsFirst is set", the printRowsFirst, false
   TestAssertIs "cards fill the columns", __Printed("print 3 cards"), \
         "1:72,72,200,100 2:72,208,200,100 3:72,344,200,100"
   reset printing
   TestAssertIs "the printRowsFirst is reset", the printRowsFirst, true
end TestWhereCardsArePut

on TestHowLargeCardsAre
   TestAssertIs "the printScale", the printScale, 1
   set the printScale to 0.5
   TestAssertIs "the printScale is set", the printScale, 0.5
   TestAssertIs "half as large", __Printed("print 4 cards"), \
         "1:72,72,100,50 2:208,72,100,50 3:344,72,100,50 4:72,158,100,50"
   set the printScale to 2
   TestAssertIs "twice as large", __Printed("print 3 cards"), \
         "1:72,72,400,200 2:72,308,400,200" & return & "3:72,72,400,200"
   reset printing
   TestAssertIs "the printScale is reset", the printScale, 1
end TestHowLargeCardsAre

on TestPagesOfAnotherSize
   set the printPaperSize to 300,300
   TestAssertIs "one card on a page", __Printed("print 3 cards", 300), \
         "1:72,72,200,100" & return & "2:72,72,200,100" & return & "3:72,72,200,100"
   set the printMargins to 10,10,10,10
   TestAssertIs "two cards on a page", __Printed("print 3 cards", 300), \
         "1:10,10,200,100 2:10,146,200,100" & return & "3:10,10,200,100"
end TestPagesOfAnotherSize

on TestPagesOnTheirSide
   TestAssertIs "the printRotated", the printRotated, false
   set the printRotated to true
   TestAssertIs "the printRotated is set", the printRotated, true
   TestAssertIs "the printPaperOrientation with it", the printPaperOrientation, "landscape"
   TestAssertIs "a page on its side", __Printed("print 3 cards", 612), \
         "1:72,72,200,100 2:308,72,200,100 3:72,208,200,100"
   set the printRotated to false
   TestAssertIs "the printRotated is false again", the printRotated, false
   TestAssertIs "the printPaperOrientation too", the printPaperOrientation, "portrait"
end TestPagesOnTheirSide

on TestBordersOfCards
   TestAssertIs "the printCardBorders", the printCardBorders, false
   set the printCardBorders to true
   TestAssertIs "the printCardBorders is set", the printCardBorders, true
   TestAssertIs "the card is where it was", __Printed("print card 1"), "1:72,72,200,100"
   reset printing
   TestAssertIs "the printCardBorders is reset", the printCardBorders, false
end TestBordersOfCards

on TestOtherSettings
   TestAssertIs "the printPaperScale", the printPaperScale, 1
   set the printPaperScale to 2
   TestAssertIs "the printPaperScale is set", the printPaperScale, 2
   set the printPaperScale to 1

   local tColors
   put the printColors into tColors
   set the printColors to false
   TestAssertIs "the printColors", the printColors, false
   set the printColors to true
   TestAssertIs "the printColors is set", the printColors, true
   set the printColors to tColors

   -- (what a printer can do is another list on each computer)
   get the printerFeatures
   TestAssert "the printerFeatures", true
end TestOtherSettings

on TestBookmarkGivenAsUtf16
   local tData
   set the defaultStack to "PrintForms"
   open printing to pdf sFile
   print this card
   print bookmark "Plain" with level 1 at 10,10
   print unicode bookmark textEncode("From UTF-16", "UTF-16") with level 2 at 10,20 initially closed
   close printing
   put URL ("binfile:" & sFile) into tData
   TestAssert "the first", tData contains "/Title (Plain)"
   TestAssert "the one given as UTF-16", tData contains "/Title (From UTF-16)"
end TestBookmarkGivenAsUtf16
