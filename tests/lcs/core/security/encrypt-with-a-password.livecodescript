script "CoreSecurityEncryptWithAPassword"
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
"encrypt" and "decrypt" with a password, with and without a salt, and with
a key. The encrypted texts are those the openssl program gives:

  printf abc | openssl enc -aes-256-cbc -k secret -S 3132333435363738
    -md md5 -base64
*/

on TestEncryptWithPasswordAndSalt
   local tResult, tGiven
   encrypt "abc" using "aes-256-cbc" with password "secret" and salt "12345678"
   put the result into tResult
   put it into tGiven
   TestAssertIs "no error", tResult, empty
   -- (the salt goes before it)
   TestAssertIs "the salt", byte 1 to 16 of tGiven, "Salted__12345678"
   TestAssertIs "aes-256-cbc", base64Encode(byte 17 to -1 of tGiven), "FYKcPC8n7d2SGUgi8F+ELQ=="

   encrypt "abc" using "aes-256-cbc" with password "secret" and salt "12345678" at 256 bit
   TestAssertIs "with the length of its key", base64Encode(byte 17 to -1 of it), "FYKcPC8n7d2SGUgi8F+ELQ=="

   decrypt tGiven using "aes-256-cbc" with password "secret"
   TestAssertIs "read again", it, "abc"
end TestEncryptWithPasswordAndSalt

on TestEncryptWithPasswordAlone
   local tOne, tOther
   encrypt "abc" using "aes-256-cbc" with password "secret"
   put it into tOne
   encrypt "abc" using "aes-256-cbc" with password "secret"
   put it into tOther
   TestAssertIs "it has a salt", byte 1 to 8 of tOne, "Salted__"
   TestAssertIs "how long it is", the number of bytes of tOne, 32
   TestAssert "another salt each time", tOne is not tOther
   decrypt tOne using "aes-256-cbc" with password "secret"
   TestAssertIs "read again", it, "abc"
   decrypt tOther using "aes-256-cbc" with password "secret"
   TestAssertIs "the other read again", it, "abc"
end TestEncryptWithPasswordAlone

on TestEncryptWithKey
   local tGiven
   encrypt "abc" using "aes-256-cbc" with key "0123456789abcdef0123456789abcdef" and iv "0123456789abcdef"
   put it into tGiven
   TestAssertIs "aes-256-cbc", base64Encode(tGiven), "8i/78fXGKXul18RKAZ88kw=="
   decrypt tGiven using "aes-256-cbc" with key "0123456789abcdef0123456789abcdef" and iv "0123456789abcdef"
   TestAssertIs "read again", it, "abc"
end TestEncryptWithKey

on TestDecryptWhatIsNotRight
   local tGiven, tResult
   encrypt "a longer text than one block" using "aes-256-cbc" with password "secret" and salt "12345678"
   put it into tGiven
   put "as it was" into it
   decrypt byte 1 to -2 of tGiven using "aes-256-cbc" with password "secret"
   put the result into tResult
   TestAssert "a text that was cut", tResult is not empty
   TestAssertIs "nothing is given", it, "as it was"
   encrypt "abc" using "no-such-cipher" with password "secret"
   put the result into tResult
   TestAssert "a cipher there is not", tResult is not empty
end TestDecryptWhatIsNotRight
