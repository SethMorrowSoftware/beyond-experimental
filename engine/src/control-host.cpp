/* Copyright (C) 2026 OXT-Beyond contributors.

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

#include "prefix.h"

#include "globdefs.h"
#include "filedefs.h"
#include "objdefs.h"
#include "parsedef.h"

#include "card.h"
#include "control-host.h"
#include "mccontrol.h"
#include "scrolbar.h"
#include "stack.h"
#include "templateobjects.h"
#include "tooltip.h"

////////////////////////////////////////////////////////////////////////////////

// The rest of the engine, as all controls know it (control-host.h)

namespace
{

class EngineControlHost : public MCControlHost
{
public:
	void PutBack(MCCard *p_card, MCControl *p_control, uint2 p_layer, uint4 p_group) override
	{
		p_control -> getstack() -> appendcontrol(p_control);
		p_card -> newcontrol(p_control, False);
		p_card -> restorecontrol(p_control, p_layer, p_group);
	}

	bool Relayer(MCCard *p_card, MCControl *p_control, uint2 p_layer) override
	{
		return p_card -> relayer(p_control, p_layer) == ES_NORMAL;
	}

	void HoldPointer(MCCard *p_card, MCControl *p_control) override
	{
		p_card -> holdmfocus(p_control);
	}

	void SetKeyFocus(MCStack *p_stack, MCControl *p_control) override
	{
		p_stack -> kfocusset(p_control);
	}

	MCScrollbar *CreateScrollbar(void) override
	{
		return new (nothrow) MCScrollbar(*MCTemplatesGetScrollbar());
	}

	void SetToolTip(MCStringRef p_text) override
	{
		MCTooltipSetText(p_text);
	}
};

} // namespace

void MCEngineConnectControls(void)
{
	static EngineControlHost s_controls;
	MCControlSetHost(&s_controls);
}

////////////////////////////////////////////////////////////////////////////////
