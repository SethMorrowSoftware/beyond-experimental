/* Copyright (C) 2003-2015 LiveCode Ltd.

This file is part of LiveCode.

LiveCode is free software; you can redistribute it and/or modify it under
the terms of the GNU General Public License v3 as published by the Free
Software Foundation.

LiveCode is distributed in the hope that it will be useful, but WITHOUT ANY
WARRANTY; without even the implied warranty of MERCHANTABILITY or
FITNESS FOR A PARTICULAR PURPOSE.  See the GNU General Public License
for more details.

You should have received a copy of the GNU General Public License
along with LiveCode.  If not see <http://www.gnu.org/licenses/>.  */

/* Modified from LiveCode Community. This copy, OpenXTalk-Beyond's
   (https://github.com/SethMorrowSoftware/OpenXTalk-Beyond), has changes by
   Seth Morrow (2026), Tom Perry (2026), Mark Wieder (2026),
   Emily-Elizabeth Howard (2026) and Stam Kapetanakis (2026); its Git
   history and CHANGELOG.md say what changed. */

#ifndef __OXT_EXEC_STORE_PROPERTY__
#define __OXT_EXEC_STORE_PROPERTY__

// The same tables for a purchase in the store of a phone.

#include "exec-property.h"

////////////////////////////////////////////////////////////////////////////////

enum OXTPurchaseState
{
	kOXTPurchaseStateInitialized,
	kOXTPurchaseStateSendingRequest,
	kOXTPurchaseStatePaymentReceived,
	kOXTPurchaseStateComplete,
	kOXTPurchaseStateRestored,
	kOXTPurchaseStateCancelled,
    //Amazon
    kOXTPurchaseStateInvalidSKU,
    kOXTPurchaseStateAlreadyEntitled,
	kOXTPurchaseStateRefunded,
	kOXTPurchaseStateError,
    kOXTPurchaseStateUnverified,
	
	kOXTPurchaseStateUnknown,
};

typedef struct _mcpurchase_t
{
    OXTStringRef         prod_id;
	uint32_t			id;
	OXTPurchaseState		state;
	uint32_t			ref_count;
	
	void *				platform_data;
	
	struct _mcpurchase_t *	next;
} OXTPurchase;

template<typename A, void Method(OXTExecContext&, OXTPurchase *, A)> inline void OXTPurchasePropertyThunk(OXTExecContext& ctxt, OXTPurchase *purchase, A arg)
{
    Method(ctxt, purchase, arg);
}

#define OXTPurchasePropertyThunkImp(mth,typ) (void(*)(OXTExecContext&, OXTPurchase *,typ))OXTPurchasePropertyThunk<typ,mth>

#define OXTPurchasePropertyThunkGetInt32(mth) OXTPurchasePropertyThunkImp(mth, integer_t&)
#define OXTPurchasePropertyThunkGetUInt32(mth) OXTPurchasePropertyThunkImp(mth, uinteger_t&)
#define OXTPurchasePropertyThunkGetString(mth) OXTPurchasePropertyThunkImp(mth, OXTStringRef&)
#define OXTPurchasePropertyThunkGetBinaryString(mth) OXTPurchasePropertyThunkImp(mth, OXTDataRef&)

#define OXTPurchasePropertyThunkSetInt32(mth) OXTPurchasePropertyThunkImp(mth, integer_t)
#define OXTPurchasePropertyThunkSetUInt32(mth) OXTPurchasePropertyThunkImp(mth, uinteger_t)
#define OXTPurchasePropertyThunkSetString(mth) OXTPurchasePropertyThunkImp(mth, OXTStringRef)
#define OXTPurchasePropertyThunkSetBinaryString(mth) OXTPurchasePropertyThunkImp(mth, OXTDataRef)

#define DEFINE_RW_STORE_PROPERTY(prop, type, module, tag) \
{ prop, false, kOXTPropertyType##type, nil, (void *)OXTPurchasePropertyThunkGet##type(OXT##module##Get##tag), (void *)OXTPurchasePropertyThunkSet##type(OXT##module##Set##tag), false, false, kOXTPropertyInfoChunkTypeNone },

#define DEFINE_RO_STORE_PROPERTY(prop, type, module, tag) \
{ prop, false, kOXTPropertyType##type, nil, (void *)OXTPurchasePropertyThunkGet##type(OXT##module##Get##tag), nil, false, false, kOXTPropertyInfoChunkTypeNone },

////////////////////////////////////////////////////////////////////////////////

#endif // __OXT_EXEC_STORE_PROPERTY__
