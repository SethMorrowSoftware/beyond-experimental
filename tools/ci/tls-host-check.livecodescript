script "OXTTLSHostCheck"
/*
Copyright (C) 2026 OXT-Beyond contributors.

This file is part of OXT-Beyond.

OXT-Beyond is free software; you can redistribute it and/or modify it under
the terms of the GNU General Public License v3 as published by the Free
Software Foundation.

OXT-Beyond is distributed in the hope that it will be useful, but WITHOUT ANY
WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS
FOR A PARTICULAR PURPOSE.  See the GNU General Public License for more
details.

You should have received a copy of the GNU General Public License
along with OXT-Beyond.  If not see <http://www.gnu.org/licenses/>.  */

-- Run by tools/ci/tls_host_check.py, which starts this standalone engine
-- headless (-ui) next to a TLS server of its own on this machine, named in
-- $OXT_TLSHOST_HOST ("127.0.0.1:<port>"). The server's certificate names
-- 127.0.0.1 only, and $OXT_TLSHOST_CA is that certificate, which this
-- script trusts. The server sends GREETING as soon as its handshake ends.
-- Each way of starting the conversation runs twice, on a connection opened
-- plain and then secured with verification for 127.0.0.1 (RIGHT: it must
-- read the greeting) and for localhost (WRONG: another host, so it must
-- read nothing and get a socketError):
--
--   EMPTY-THEN-READ  write empty with message, then a read with message
--                    (how a client of a server-first protocol starts)
--   READ-THEN-WRITE  a read with message, then a line written (blocking)
--   READ-THEN-WRITEM a read with message, then a line written with message
--   WRITEM-THEN-READ a line written with message, then a read with message
--
-- Up to 0.2.8-dp.3 the WRONG case of the first two read the greeting, and
-- of the third by timing:
-- the host-name check failed inside a read the script had asked for, its
-- error was taken for "nothing to read yet", and the next read went
-- through. The fourth was refused before the fix too.
--
-- Each case logs one line to $OXT_TLSHOST_LOG:
--
--   <RIGHT|WRONG>-<way> READ <line read> ERROR <socketError> WRITE <result>
--
-- A refusal may come as the socketError or as the result of a blocking
-- write the handshake ended in; the Python script takes either.
--
-- Then the names: each line of $OXT_TLSHOST_NAMES has a case, the port of a
-- server with a certificate of its own, and the host to ask for (empty for the
-- address that is connected to). $OXT_TLSHOST_NAMES_CA has what the script
-- trusts for these. The log lines are the same, for NAMES-<case>.
--
-- and the Python script decides what passes.

local sLog, sHost, sRead, sError, sDone

on startup
   try
      set the socketTimeoutInterval to 4000
      put $OXT_TLSHOST_LOG into sLog
      put $OXT_TLSHOST_HOST into sHost
      set the sslCertificates to $OXT_TLSHOST_CA
      repeat for each item tWay in "EMPTY-THEN-READ,READ-THEN-WRITE,READ-THEN-WRITEM,WRITEM-THEN-READ"
         hcCase "RIGHT-" & tWay, "127.0.0.1", tWay
         hcCase "WRONG-" & tWay, "localhost", tWay
      end repeat
      set the sslCertificates to $OXT_TLSHOST_NAMES_CA
      repeat for each line tCase in $OXT_TLSHOST_NAMES
         hcName item 1 of tCase, item 2 of tCase, item 3 of tCase
      end repeat
   catch tError
      hcLog "ERROR" && line 1 of tError
   end try
   hcLog "QUIT"
   quit 0
end startup

command hcCase pName, pHostName, pWay
   local tDeadline, tWrite, tSocket
   put empty into sRead
   put empty into sError
   put false into sDone
   put empty into tWrite
   put sHost into tSocket
   open socket to tSocket
   put the milliseconds + 4000 into tDeadline
   wait until tSocket is among the lines of the openSockets or sDone \
         or the milliseconds > tDeadline with messages
   secure socket tSocket with verification for host pHostName
   switch pWay
      case "EMPTY-THEN-READ"
         write empty to socket tSocket with message "hcWritten"
         read from socket tSocket until crlf with message "hcGot"
         break
      case "READ-THEN-WRITE"
         read from socket tSocket until crlf with message "hcGot"
         write "HELLO" & crlf to socket tSocket
         put the result into tWrite
         break
      case "READ-THEN-WRITEM"
         read from socket tSocket until crlf with message "hcGot"
         write "HELLO" & crlf to socket tSocket with message "hcWritten"
         break
      case "WRITEM-THEN-READ"
         write "HELLO" & crlf to socket tSocket with message "hcWritten"
         read from socket tSocket until crlf with message "hcGot"
         break
   end switch
   put the milliseconds + 5000 into tDeadline
   wait until sDone or the milliseconds > tDeadline with messages
   hcLog pName && "READ" && sRead && "ERROR" && sError && "WRITE" && tWrite
   if tSocket is among the lines of the openSockets then close socket tSocket
   -- Let the engine run what the close leaves behind before the next open
   wait 200 milliseconds with messages
end hcCase

command hcName pName, pPort, pHostName
   local tDeadline, tSocket
   put empty into sRead
   put empty into sError
   put false into sDone
   put "127.0.0.1:" & pPort & "|" & pName into tSocket
   if pHostName is empty then
      open secure socket to tSocket with message "hcOpened" with verification
   else
      open secure socket to tSocket with message "hcOpened" with verification for host pHostName
   end if
   -- The handshake waits for something to be written
   write empty to socket tSocket with message "hcWritten"
   read from socket tSocket until crlf with message "hcGot"
   put the milliseconds + 5000 into tDeadline
   wait until sDone or the milliseconds > tDeadline with messages
   hcLog "NAMES-" & pName && "READ" && sRead && "ERROR" && sError && "WRITE"
   if tSocket is among the lines of the openSockets then close socket tSocket
   wait 200 milliseconds with messages -- as in hcCase
end hcName

on hcOpened pSocket
end hcOpened

on hcGot pSocket, pData
   replace crlf with empty in pData
   put pData into sRead
   put true into sDone
end hcGot

on hcWritten pSocket
end hcWritten

on socketError pSocket, pError
   put line 1 of pError into sError
   put true into sDone
end socketError

on socketClosed pSocket
   put true into sDone
end socketClosed

on socketTimeout pSocket
   put true into sDone
end socketTimeout

command hcLog pLine
   put pLine & return after url ("file:" & sLog)
end hcLog
