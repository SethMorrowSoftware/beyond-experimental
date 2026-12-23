script "CoreEnginePendingMessages"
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

/*
"send ... in", the pendingMessages, wait and move, by the machine's own
clock on each platform. engine/test/test_pending_messages.cpp has the exact
times, with a clock of its own; a test machine can be slow, so nothing here
says that something came soon enough, only that it did not come too soon and
in what order it came.
*/

local sEvents, sTimes

on TestSetup
	put empty into sEvents
	put empty into sTimes
end TestSetup

on noteEvent pTag
	put pTag & comma after sEvents
	put the long seconds into sTimes[pTag]
end noteEvent

on noteChain pNumber
	noteEvent "chain" & pNumber
	if pNumber < 3 then
		send "noteChain" && (pNumber + 1) to me in 20 milliseconds
	end if
end noteChain

on noteAround
	noteEvent "in"
	send "noteEvent inner" to me in 20 milliseconds
	wait until "inner" is in sEvents with messages
	noteEvent "out"
end noteAround

on TestSendInOrder
	local tStart
	put the long seconds into tStart
	send "noteEvent third" to me in 90 milliseconds
	send "noteEvent first" to me in 30 milliseconds
	send "noteEvent second" to me in 60 milliseconds
	send "noteEvent secondToo" to me in 60 milliseconds
	send "noteEvent atOnce" to me in 0 milliseconds
	TestAssert "a message sent in no time waits for the handler to wait", \
		sEvents is empty

	wait until "third" is in sEvents with messages
	TestAssert "messages come in the order of their time, then as sent", \
		sEvents is "atOnce,first,second,secondToo,third,"
	TestAssert "a message does not come before its time", \
		sTimes["first"] - tStart >= 0.029 and sTimes["third"] - tStart >= 0.089
end TestSendInOrder

-- When a message is due, from the pendingMessages; empty if it is not there.
private function dueTime pId
	local tLine
	repeat for each line tLine in the pendingMessages
		if item 1 of tLine is pId then return item 2 of tLine
	end repeat
	return empty
end dueTime

on TestSendInUnits
	local tStart, tId, tDue
	put the long seconds into tStart
	send "noteEvent never" to me in 100 seconds
	put the result into tId
	put dueTime(tId) into tDue
	TestAssert "seconds", tDue - tStart >= 99.99 and tDue - tStart < 160
	cancel tId

	put the long seconds into tStart
	send "noteEvent never" to me in 6000 ticks
	put the result into tId
	put dueTime(tId) into tDue
	TestAssert "ticks", tDue - tStart >= 99.99 and tDue - tStart < 160
	cancel tId
end TestSendInUnits

on TestSendInChain
	send "noteChain 1" to me in 20 milliseconds
	wait until "chain3" is in sEvents with messages
	TestAssert "a message that sends the next", \
		sEvents is "chain1,chain2,chain3,"
	TestAssert "each takes its time", \
		sTimes["chain3"] - sTimes["chain1"] >= 0.039
end TestSendInChain

on TestSendInWhileWaiting
	send "noteAround" to me in 10 milliseconds
	wait until "out" is in sEvents with messages
	TestAssert "messages come in a wait in a message", \
		sEvents is "in,inner,out,"
end TestSendInWhileWaiting

on TestCancel
	local tId
	send "noteEvent cancelled" to me in 20 milliseconds
	put the result into tId
	send "noteEvent kept" to me in 40 milliseconds
	TestAssert "the pendingMessages has it", dueTime(tId) is not empty
	cancel tId
	TestAssert "and not once cancelled", dueTime(tId) is empty
	wait until "kept" is in sEvents with messages
	TestAssert "a cancelled message does not come", sEvents is "kept,"
end TestCancel

on TestWaitTime
	local tStart
	send "noteEvent due" to me in 10 milliseconds

	put the long seconds into tStart
	wait 50 milliseconds
	TestAssert "wait takes its time", the long seconds - tStart >= 0.049
	TestAssert "wait without messages handles none", sEvents is empty

	put the long seconds into tStart
	wait 0.05 seconds
	TestAssert "and with part of a second", \
		the long seconds - tStart >= 0.049

	put the long seconds into tStart
	wait 3 ticks
	TestAssert "and in ticks", the long seconds - tStart >= 0.049

	wait 0 milliseconds with messages
	TestAssert "a late message comes in the next wait with messages", \
		sEvents is "due,"

	put the long seconds into tStart
	wait 50 milliseconds with messages
	TestAssert "wait with messages takes its time", \
		the long seconds - tStart >= 0.049
end TestWaitTime

on TestWaitForMessages
	send "noteEvent first" to me in 20 milliseconds
	send "noteEvent second" to me in 100 seconds
	local tId
	put the result into tId
	repeat until sEvents is not empty
		wait for messages
	end repeat
	TestAssert "wait for messages ends with a message", sEvents is "first,"
	cancel tId
end TestWaitForMessages

on TestMove
	local tStart
	create invisible stack "PendingMessagesMove"
	set the defaultStack to "PendingMessagesMove"
	create button "mover"

	put the long seconds into tStart
	move button "mover" from 50,50 to 250,50 in 100 milliseconds
	TestAssert "move takes its time", the long seconds - tStart >= 0.099
	TestAssert "and ends at its place", the loc of button "mover" is "250,50"

	move button "mover" to 50,150 in 100 milliseconds without waiting
	TestAssert "a move without waiting goes on", \
		the movingControls is not empty
	wait until the movingControls is empty with messages
	TestAssert "until it is at its place", \
		the loc of button "mover" is "50,150"

	local tLoc
	move button "mover" to 250,150 in 100 seconds without waiting
	wait 50 milliseconds with messages
	stop moving button "mover"
	put the loc of button "mover" into tLoc
	wait 50 milliseconds with messages
	TestAssert "a move that is stopped stays where it was", \
		the loc of button "mover" is tLoc and item 1 of tLoc < 200
	delete stack "PendingMessagesMove"
end TestMove
