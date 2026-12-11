-- __MCStringNativize heap over-read (libfoundation foundation-string.cpp).
-- Text whose characters compose to native ("e" + combining acute) makes the
-- NFC copy native, but the loop reads its bytes as 16-bit chars past the end.
-- base64Encode / digests / binary writes leak heap bytes; result varies per run.
on run
   put "Caf" & "e" & numToCodepoint(0x301) & " au lait" into t
   repeat 10 times
      put base64Encode(textEncode(t,"UTF-8")) is base64Encode(textEncode(t,"UTF-8")) -- stable control
   end repeat
   -- The bug path: byte/binary conversion of the composed text.
   put base64Encode(t) & numToCodepoint(10) after tOut   -- implementation nativizes
   put tOut
end run
