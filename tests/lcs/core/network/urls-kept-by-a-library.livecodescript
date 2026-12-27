script "CoreNetworkUrlsKeptByALibrary"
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
URLs that are loaded ahead of time. The engine asks the scripts to do it
(loadURL, unloadURL, getCachedURLs, getURLStatus), which is how libURL does
its part. And the addresses of this computer, and the proxy for a URL.
Nothing here goes to the network.
*/

local sAsked, sLoaded

on TestSetup
   put empty into sAsked
   put empty into sLoaded
end TestSetup

on loadURL pUrl, pMessage
   put "loadURL" && pUrl && pMessage & return after sAsked
   if pUrl contains "/throws/" then
      throw "cannot load"
   end if
   put "cached" into sLoaded[pUrl]
   return "loading" && the short name of the target
end loadURL

on unloadURL pUrl
   put "unloadURL" && pUrl & return after sAsked
   if pUrl contains "/throws/" then
      throw "cannot unload"
   end if
   delete variable sLoaded[pUrl]
   return empty
end unloadURL

on getCachedURLs
   local tUrls
   put the keys of sLoaded into tUrls
   sort lines of tUrls
   return tUrls
end getCachedURLs

on getURLStatus pUrl
   put "getURLStatus" && pUrl & return after sAsked
   return sLoaded[pUrl]
end getURLStatus

on TestLoadIsAskedOfTheScripts
   local tResult
   load url "http://answer/one"
   put the result into tResult
   TestAssertIs "asked without a message", sAsked, "loadURL http://answer/one " & return
   TestAssertIs "what the library says is the result", tResult, "loading" && the short name of me

   put empty into sAsked
   load url "http://answer/two" with message "urlHasLoaded"
   TestAssertIs "asked with a message", sAsked, "loadURL http://answer/two urlHasLoaded" & return
end TestLoadIsAskedOfTheScripts

on TestWhatIsLoaded
   TestAssertIs "nothing at first", the cachedUrls, empty
   load url "http://answer/one"
   load url "http://answer/two" with message "urlHasLoaded"
   TestAssertIs "both", the cachedUrls, "http://answer/one" & return & "http://answer/two"
   TestAssertIs "asked as a function", cachedUrls(), "http://answer/one" & return & "http://answer/two"

   put empty into sAsked
   TestAssertIs "the status", the urlStatus of "http://answer/one", "cached"
   TestAssertIs "the library is asked for it", sAsked, "getURLStatus http://answer/one" & return
   TestAssertIs "asked as a function", urlStatus("http://answer/one"), "cached"
   TestAssertIs "of one that is not there", urlStatus("http://answer/three"), empty

   put empty into sAsked
   unload url "http://answer/one"
   TestAssertIs "unload is asked of the library", sAsked, "unloadURL http://answer/one" & return
   TestAssertIs "one is left", the cachedUrls, "http://answer/two"
   TestAssertIs "the other has no status", urlStatus("http://answer/one"), empty
end TestWhatIsLoaded

on TestWhatALibraryThrows
   local tError
   try
      load url "http://answer/throws/one"
   catch tError
   end try
   TestAssert "load", tError contains "cannot load"
   put empty into tError
   try
      unload url "http://answer/throws/one"
   catch tError
   end try
   TestAssert "unload", tError contains "cannot unload"
end TestWhatALibraryThrows

on TestAddressesOfThisComputer
   TestSkipIfNot "desktop"
   local tAllOfThem
   put true into tAllOfThem
   repeat for each line tAddress in the networkInterfaces
      if not matchText(tAddress, "^[0-9]+\.[0-9]+\.[0-9]+\.[0-9]+$") then
         put false into tAllOfThem
      end if
   end repeat
   TestAssert "each is an address", tAllOfThem
   if the platform is "Linux" then
      TestAssert "the one that is always there", \
            "127.0.0.1" is among the lines of the networkInterfaces
   end if
end TestAddressesOfThisComputer

on TestProxyForAUrl
   -- (Linux has nothing that runs a proxy script, so there is no proxy)
   TestSkipIfNot "platform", "linux"
   TestAssertIs "without a script", HTTPProxyForURL("http://example.invalid/", "example.invalid"), empty
   TestAssertIs "with a script of its own", \
         HTTPProxyForURL("http://example.invalid/", "example.invalid", \
         "function FindProxyForURL(url, host) { return 'PROXY one:80'; }"), empty
end TestProxyForAUrl

on TestPortForSecureConnections
   TestSkipIfNot "sockets"
   local tPort
   accept secure connections on port 0 with message "somebodyCame"
   put it into tPort
   TestAssert "a port that is free", tPort is an integer and tPort > 0
   TestAssert "it is open", tPort is among the lines of the openSockets
   close socket tPort
   TestAssert "it is closed", tPort is not among the lines of the openSockets
end TestPortForSecureConnections
