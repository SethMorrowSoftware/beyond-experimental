script "DatePastTheEnd"
/*
Copyright (C) 2026 OXT-Beyond contributors.

This file is part of OXT-Beyond.

OXT-Beyond is free software; you can redistribute it and/or modify it under
the terms of the GNU General Public License v3 as published by the Free
Software Foundation.

OXT-Beyond is distributed in the hope that it will be useful, but WITHOUT ANY
WARRANTY; without even the implied warranty of MERCHANTABILITY or
FITNESS FOR A PARTICULAR PURPOSE.  See the GNU General Public License
for more details.

You should have received a copy of the GNU General Public License
along with OXT-Beyond.  If not see <http://www.gnu.org/licenses/>.  */

-- Texts that end where the date parser looks for more: a year left out,
-- a sign, a separator or half a time at the end. Reading them, the parser
-- used to look one or two characters past the end of the text (memcheck
-- and the address sanitizer report it; the Linux build runs these tests
-- under memcheck). What each text is, a date or not, and the date it is,
-- are those of OXT-Beyond 0.2.9.

private function partsOf pText
   convert pText to dateItems
   if the result is not empty then
      return the result
   end if
   -- the year is this year's when the text has none: month to second
   return item 2 to 6 of pText
end partsOf

on TestTextsThatEndEarlyAreDatesAsBefore
   TestAssert "a month and a day", "1/2" is a date
   TestAssert "a month and a day are that day", partsOf("1/2") is "1,2,0,0,0"
   TestAssert "a month, a day and a space", "1/2 " is a date
   TestAssert "a month, a day and a space are that day", partsOf("1/2 ") is "1,2,0,0,0"
   TestAssert "a month, a day and a separator", "1/2/" is a date
   TestAssert "a month, a day and a separator are that day", partsOf("1/2/") is "1,2,0,0,0"
   TestAssert "a sign where the year would be", "1/2/+" is a date
   TestAssert "a sign where the year would be: that day", partsOf("1/2/+") is "1,2,0,0,0"
   TestAssert "a month's name and a day", "Jan 5" is a date
   TestAssert "a month's name and a day are that day", partsOf("Jan 5") is "1,5,0,0,0"
   TestAssert "a number alone is seconds", "5" is a date
   -- (back to seconds, not its parts: those are local time, and differ
   -- with the time zone the tests run in)
   local tSeconds
   put "5" into tSeconds
   convert tSeconds to dateItems
   convert tSeconds to seconds
   TestAssert "a number alone is that many seconds", tSeconds is 5
end TestTextsThatEndEarlyAreDatesAsBefore

on TestTextsThatEndEarlyAreNotDatesAsBefore
   local tText
   repeat for each item tText in "12/,-,+,1/-,3:,3:4 ,Mon,1/2/03 4:,1/2 4:05 P"
      TestAssert quote & tText & quote && "is not a date", tText is not a date
      TestAssert quote & tText & quote && "is not converted", partsOf(tText) is "invalid date"
   end repeat
end TestTextsThatEndEarlyAreNotDatesAsBefore
