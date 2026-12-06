script "_deleteDefaultStack"
/*
Run by deletedefaultstack.livecodescript in an engine of its own, with -ui,
so that no stack window is open and there is no top stack. It deletes the
default stack and then uses the default stack; with the argument "go" it
opens the stack with go before deleting it. It writes the default stack
after the delete, whether there is such a stack, and the name of this
stack (the home stack: the one the engine started with) to a file in the
temporary folder; an engine that crashes writes nothing.
*/

on startup
   local tFile, tDefault, tGo
   put specialFolderPath("temporary") & "/oxt-delete-default-stack.txt" into tFile
   -- The commandArguments is an array, whose elements are the arguments:
   -- its lines (as this once looked for "go") are none
   put false into tGo
   repeat for each element tArgument in the commandArguments
      if tArgument is "go" then
         put true into tGo
      end if
   end repeat
   create invisible stack "OXTDeleteDefault"
   if tGo then
      go stack "OXTDeleteDefault"
   else
      set the defaultStack to "OXTDeleteDefault"
   end if
   delete stack "OXTDeleteDefault"
   put the defaultStack into tDefault
   put tDefault & return & (there is a stack tDefault) & return & \
         (the name of stack "_deleteDefaultStack") into url ("file:" & tFile)
   quit 0
end startup
