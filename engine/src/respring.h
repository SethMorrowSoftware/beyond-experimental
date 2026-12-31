/* Copyright (C) 2024-2026 OpenXTalk Contributors.

This file is part of LiveCode / OpenXTalk.

LiveCode is free software; you can redistribute it and/or modify it under
the terms of the GNU General Public License v3 as published by the Free
Software Foundation. */

/* Modified from LiveCode Community. This copy, OpenXTalk-Beyond's
   (https://github.com/SethMorrowSoftware/OpenXTalk-Beyond), has changes by
   Seth Morrow (2026) and Tom Perry (2026); its Git history and CHANGELOG.md
   say what changed. */

#ifndef __RESPRING_H__
#define __RESPRING_H__

class OXTInternalRespring : public OXTStatement
{
public:
    OXTInternalRespring(void);
    virtual ~OXTInternalRespring(void);

    virtual Parse_stat parse(OXTScriptPoint& sp);
    virtual void exec_ctxt(OXTExecContext &ctxt);
};

// Check whether a respring has been requested (flag set by exec_ctxt)
extern Boolean OXTRespringIsPending(void);

// Perform the actual respring (teardown + reload). Call only after the
// handler chain has fully unwound. Returns True on success.
extern Boolean OXTRespringDoRespring(void);

#endif
