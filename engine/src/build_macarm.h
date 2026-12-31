/* Copyright (C) 2024-2026 OpenXTalk Contributors.

This file is part of LiveCode / OpenXTalk.

LiveCode is free software; you can redistribute it and/or modify it under
the terms of the GNU General Public License v3 as published by the Free
Software Foundation. */

#ifndef __BUILD_MACARM_H__
#define __BUILD_MACARM_H__

// OXTStatement, OXTExpression, OXTScriptPoint, OXTExecContext etc. are
// already available via prefix.h -> globdefs.h and the other standard
// engine headers included before this file.

class OXTInternalBuildMacARM : public OXTStatement
{
public:
    OXTInternalBuildMacARM(void);
    virtual ~OXTInternalBuildMacARM(void);

    virtual Parse_stat parse(OXTScriptPoint& sp);
    virtual void exec_ctxt(OXTExecContext &ctxt);

private:
    OXTExpression *m_folder_name;
};

#endif
