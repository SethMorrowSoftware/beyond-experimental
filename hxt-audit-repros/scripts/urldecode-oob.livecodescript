-- urlDecode trailing-% out-of-bounds read (exec-filters.cpp MCFiltersUrlDecode).
-- A "%" with no following hex digits reads one byte past the native buffer.
-- Nondeterministic result; under ASan this is a heap-buffer-overflow READ.
on run
   repeat 20 times
      put urlDecode("5%") & numToCodepoint(10) after tOut
   end repeat
   -- Fixed engines always give "5"; a buggy engine varies (stray byte/tab).
   put tOut
end run
