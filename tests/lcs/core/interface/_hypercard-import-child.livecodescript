script "_hyperCardImportChild"
/*
Run by TestHyperCardImportPictureTooBigForMemory (hypercard-import.livecodescript)
in an engine of its own, with -ui. With the argument "size" it writes the
engine's address space (VmSize, in KiB) as it starts and quits; with the
path of a HyperCard stack it imports the stack, messages locked, and
writes the hcImportStat and then "imported".
*/

on startup
   local tArguments, tArgument, tOut
   -- (the commandArguments is an array: its last element is the argument)
   put the commandArguments into tArguments
   put tArguments[the number of elements of tArguments] into tArgument
   if tArgument is "size" then
      write word 2 of shell("grep VmSize /proc/" & the processID & "/status") & return to stdout
      quit 0
   end if
   lock messages
   try
      import stack from file tArgument
   catch tError
      put "error" && line 1 of tError & return after tOut
   end try
   put the hcImportStat & return & "imported" & return after tOut
   write tOut to stdout
   quit 0
end startup
