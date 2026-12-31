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
   Tom Perry (2026); its Git history and CHANGELOG.md say what changed. */

#include "prefix.h"

#include "globdefs.h"
#include "parsedef.h"
#include "filedefs.h"

#include "cmds.h"
#include "visual.h"
#include "keywords.h"
#include "funcs.h"
#include "operator.h"
#include "property.h"
#include "thereis.h"
#include "newobj.h"
#include "answer.h"
#include "ask.h"
#include "internal.h"

#include "language-host.h"
#include "mode.h"

////////////////////////////////////////////////////////////////////////////////

namespace
{

// All that a script can say (newobj.h)
class EngineSyntax : public OXTSyntaxFactory
{
public:
	OXTStatement *NewStatement(int2 which) override;
	OXTExpression *NewFunction(int2 which) override;
	OXTExpression *NewOperator(int2 which) override;
	OXTExpression *NewChunk(void) override;
	OXTExpression *NewProperty(void) override;
};

} // namespace

OXTSyntaxFactory *OXTEngineGetSyntax(void)
{
	static EngineSyntax s_syntax;
	return &s_syntax;
}

////////////////////////////////////////////////////////////////////////////////

OXTStatement *EngineSyntax::NewStatement(int2 which)
{
	switch (which)
	{
    case S_INTERNAL:
        return new OXTInternal;
	case S_ACCEPT:
		return new OXTAccept;
	case S_ADD:
		return new OXTAdd;
	case S_ANSWER:
		return new OXTAnswer;
	case S_ASK:
		return new OXTAsk;
	// MW-2013-11-14: [[ AssertCmd ]] Constructor for assert command.
	case S_ASSERT:
		return new OXTAssertCmd;
	case S_BEEP:
		return new OXTBeep;
	case S_BREAK:
		return new OXTBreak;
	case S_BREAKPOINT:
		return new OXTBreakPoint;
	case S_CALL:
		return new OXTCall;
	case S_CANCEL:
		return new OXTCancel;
	case S_CHOOSE:
		return new OXTChoose;
	case S_CLICK:
		return new OXTClickCmd;
	case S_CLONE:
		return new OXTClone;
	case S_CLOSE:
		return new OXTClose;
	case S_COMBINE:
		return new OXTCombine;
	case S_COMPACT:
		return new OXTCompact;
	case S_CONSTANT:
		return new OXTLocalConstant;
	case S_CONVERT:
		return new OXTConvert;
	case S_COPY:
		return new OXTCopyCmd;
	case S_CREATE:
		return new OXTCreate;
	case S_CROP:
		return new OXTCrop;
	case S_CUT:
		return new OXTCutCmd;
	case S_DEBUGDO:
		return new OXTDebugDo;
	case S_DECRYPT:
		return new OXTCipherDecrypt;
	case S_DEFINE:
		return new OXTDefine;
	case S_DELETE:
		return new OXTDelete;
    case S_DIFFERENCE:
        return new OXTSetOp(OXTSetOp::kOpDifference);
	case S_DISABLE:
		return new OXTDisable;
	// MW-2008-11-05: [[ Dispatch Command ]] Create a dispatch statement object
	case S_DISPATCH:
		return new OXTDispatchCmd;
	case S_DIVIDE:
		return new OXTDivide;
	case S_DO:
		return new OXTRegularDo;
	case S_DOMENU:
		return new OXTDoMenu;
	case S_DRAG:
		return new OXTDrag;
	case S_DRAWER:
		return new OXTDrawer;
	case S_ECHO:
		return new OXTEcho;
	case S_EDIT:
		return new OXTEdit;
	case S_ENABLE:
		return new OXTEnable;
	case S_ENCRYPT:
		return new OXTCipherEncrypt;
	case S_EXPORT:
		return new OXTExport;
	case S_EXIT:
		return new OXTExit;
	case S_FILTER:
		return new OXTFilter;
	case S_FIND:
		return new OXTFind;
	case S_FLIP:
		return new OXTFlip;
	case S_FOCUS:
		return new OXTFocus;
	case S_GET:
		return new OXTGet;
	case S_GLOBAL:
		return new OXTGlobal;
	case S_GO:
		return new OXTGo;
	case S_GRAB:
		return new OXTGrab;
	case S_GROUP:
		return new OXTMakeGroup;
	case S_HIDE:
		return new OXTHide;
	case S_HILITE:
		return new OXTHilite;
	case S_IF:
		return new OXTIf;
	case S_INCLUDE:
		return new OXTInclude(false);
	case S_IMPORT:
		return new OXTImport;
	case S_INSERT:
		return new OXTInsert;
	case S_INTERSECT:
		return new OXTSetOp(OXTSetOp::kOpIntersect);
	case S_KILL:
		return new OXTKill;
	case S_LAUNCH:
		return new OXTLaunch;
	case S_LIBRARY:
		return new OXTLibrary;
	case S_LOAD:
		return new OXTLoad;
	case S_LOCAL:
		return new OXTLocalVariable;
	case S_LOCK:
		return new OXTLock;
    case S_LOG:
#if defined(_MACOSX) /* OXT-TOM: macOS */
        return new OXTLogCmd;
    case S_MAC_SET_ICON:
        return new OXTMacSetIconCmd;
#else /* OXT-TOM: Windows */
        return new OXTLogCmd;
#endif /* OXT-TOM */
    case S_MARK:
		return new OXTMarkCommand;
	case S_MODAL:
		return new OXTModal;
	case S_MODELESS:
		return new OXTModeless;
	case S_MOVE:
		return new OXTMove;
	case S_MULTIPLY:
		return new OXTMultiply;
	case S_NEXT:
		return new OXTNext;
	case S_OPEN:
		return new OXTOpen;
	case S_OPTION:
		return new OXTOption;
	case S_PALETTE:
		return new OXTPalette;
	case S_PASS:
		return new OXTPass;
	case S_PASTE:
		return new OXTPasteCmd;
	case S_PLACE:
		return new OXTPlace;
	case S_PLAY:
		return new OXTPlay;
	case S_POP:
		return new OXTPop;
	case S_POPUP:
		return new OXTPopup;
	case S_POST:
		return new OXTPost;
	case S_PREPARE:
		return new OXTPrepare;
	case S_PRINT:
		return new OXTPrint;
	case S_PULLDOWN:
		return new OXTPulldown;
	case S_PUSH:
		return new OXTPush;
	case S_PUT:
		return new OXTPut;
	case S_QUIT:
		return new OXTQuit;
	case S_READ:
		return new OXTRead;
	case S_RECORD:
		return new OXTRecord;
	case S_REDO:
		return new OXTRedo;
	case S_RELAYER:
		return new OXTRelayer;
	case S_REMOVE:
		return new OXTRemove;
	case S_RENAME:
		return new OXTRename;
	case S_REPEAT:
		return new OXTRepeat;
	case S_REPLACE:
		return new OXTReplace;
	case S_REPLY:
		return new OXTReply;
	case S_REQUEST:
		return new OXTRequest;
	case S_REQUIRE:
		return new OXTInclude(true);
	case S_RESET:
		return new OXTReset;
    case S_RESOLVE:
        return new OXTResolveImage;
    case S_RETURN:
		return new OXTReturn;
	case S_REVERT:
		return new OXTRevert;
	case S_ROTATE:
		return new OXTRotate;
	case S_SAVE:
		return new OXTSave;
	case S_SCRIPT_ERROR:
		return new OXTScriptError;
	// MM-2014-02-12: [[ SecureSocket ]] Create secure statement object
	case S_SECURE:
		return new OXTSecure;
	case S_SEEK:
		return new OXTSeek;
	case S_SELECT:
		return new OXTSelect;
	case S_SEND:
		return new OXTSend;
	case S_SET:
		return new OXTSet;
	case S_SHEET:
		return new OXTSheet;
	case S_SHOW:
		return new OXTShow;
	case S_SORT:
		return new OXTSort;
	case S_SPLIT:
		return new OXTSplit;
	case S_START:
		return new OXTStart;
	case S_STOP:
		return new OXTStop;
	case S_SUBTRACT:
		return new OXTSubtract;
	case S_SWITCH:
		return new OXTSwitch;
    case S_SYMMETRIC:
        return new OXTSetOp(OXTSetOp::kOpSymmetricDifference);
	case S_THROW:
		return new OXTThrowKeyword;
	case S_TOP_LEVEL:
		return new OXTTopLevel;
	case S_TRY:
		return new OXTTry;
	case S_TYPE:
		return new OXTType;
	case S_UNDEFINE:
		return new OXTUndefine;
	case S_UNDO:
		return new OXTUndoCmd;
	case S_UNGROUP:
		return new OXTUngroup;
	case S_UNHILITE:
		return new OXTUnhilite;
	case S_UNION:
		return new OXTSetOp(OXTSetOp::kOpUnion);
	case S_UNLOAD:
		return new OXTUnload;
	case S_UNLOCK:
		return new OXTUnlock;
	case S_UNMARK:
		return new OXTUnmark;
	case S_VISUAL:
		return new OXTVisualEffect;
	case S_WAIT:
		return new OXTWait;
	case S_WRITE:
		return new OXTWrite;
	default:
		break;
	}

	OXTStatement *t_new_statement;
	t_new_statement = OXTModeNewCommand(which);
	if (t_new_statement != NULL)
		return t_new_statement;

	return new OXTStatement;
}

OXTExpression *EngineSyntax::NewFunction(int2 which)
{
	switch (which)
	{
	case F_ABS:
		return new OXTAbsFunction;
	case F_ACOS:
		return new OXTAcos;
	case F_ALIAS_REFERENCE:
		return new OXTAliasReference;
	case F_ALTERNATE_LANGUAGES:
		return new OXTAlternateLanguages;
	case F_ANNUITY:
		return new OXTAnnuity;
	// JS-2013-06-19: [[ StatsFunctions ]] Constructor for 'arithmeticMean' (was average)
	case F_ARI_MEAN:
		return new OXTArithmeticMean;
	case F_ARRAY_DECODE:
		return new OXTArrayDecode;
	case F_ARRAY_ENCODE:
		return new OXTArrayEncode;
	case F_ASIN:
		return new OXTAsin;
	case F_ATAN2:
		return new OXTAtan2;
	case F_ATAN:
		return new OXTAtan;
	// JS-2013-06-19: [[ StatsFunctions ]] Constructor for 'averageDeviation'
	case F_AVG_DEV:
		return new OXTAvgDev;
	case F_BACK_SCRIPTS:
		return new OXTBackScripts;
	case F_BASE64_DECODE:
		return new OXTBase64Decode;
	case F_BASE64_ENCODE:
		return new OXTBase64Encode;
	case F_BASE_CONVERT:
		return new OXTBaseConvert;
    // AL-2014-10-17: [[ BiDi ]] Returns the result of applying the bi-directional algorithm to text
    case F_BIDI_DIRECTION:
        return new OXTBidiDirection;
	case F_BINARY_ENCODE:
		return new OXTBinaryEncode;
	case F_BINARY_DECODE:
		return new OXTBinaryDecode;
	case F_BUILD_NUMBER:
		return new OXTBuildNumber;
    case F_BYTE_OFFSET:
        return new OXTByteOffset;
	case F_CACHED_URLS:
		return new OXTCachedUrls;
	case F_CAPS_LOCK_KEY:
		return new OXTCapsLockKey;
	case F_CHAR_TO_NUM:
		return new OXTCharToNum;
	case F_BYTE_TO_NUM:
		return new OXTByteToNum;
	case F_CIPHER_NAMES:
		return new OXTCipherNames;
	case F_CLICK_CHAR:
		return new OXTClickChar;
	case F_CLICK_CHAR_CHUNK:
		return new OXTClickCharChunk;
	case F_CLICK_CHUNK:
		return new OXTClickChunk;
	case F_CLICK_FIELD:
		return new OXTClickField;
	case F_CLICK_H:
		return new OXTClickH;
	case F_CLICK_LINE:
		return new OXTClickLine;
	case F_CLICK_LOC:
		return new OXTClickLoc;
	case F_CLICK_STACK:
		return new OXTClickStack;
	case F_CLICK_TEXT:
		return new OXTClickText;
	case F_CLICK_V:
		return new OXTClickV;
	case F_CLIPBOARD:
		return new OXTClipboardFunc;
    case F_CODEPOINT_OFFSET:
        return new OXTCodepointOffset;
    case F_CODEUNIT_OFFSET:
        return new OXTCodeunitOffset;
	case F_COLOR_NAMES:
		return new OXTColorNames;
    case F_COMMAND_ARGUMENTS:
        return new OXTCommandArguments;
	case F_COMMAND_KEY:
		return new OXTCommandKey;
    case F_COMMAND_NAME:
        return new OXTCommandName;
	case F_COMMAND_NAMES:
		return new OXTCommandNames;
	case F_COMPOUND:
		return new OXTCompound;
	case F_COMPRESS:
		return new OXTCompress;
	case F_CONSTANT_NAMES:
		return new OXTConstantNames;
	case F_CONTROL_KEY:
		return new OXTControlKey;
	case F_COPY_RESOURCE:
		return new OXTCopyResource;
	case F_COS:
		return new OXTCos;
	case F_DATE:
		return new OXTDate;
	case F_DATE_FORMAT:
		return new OXTDateFormat;
	case F_DECOMPRESS:
		return new OXTDecompress;
	case F_DELETE_REGISTRY:
		return new OXTDeleteRegistry;
	case F_DELETE_RESOURCE:
		return new OXTDeleteResource;
	case F_DIRECTORIES:
		return new OXTFileItems(false);
	case F_DISK_SPACE:
		return new OXTDiskSpace;
	case F_DNS_SERVERS:
		return new OXTDNSServers;
	case F_DRAG_DESTINATION:
		return new OXTDragDestination;
	case F_DRAG_SOURCE:
		return new OXTDragSource;
	case F_DRIVER_NAMES:
		return new OXTDriverNames;
	case F_DRIVES:
		return new OXTDrives;
	case F_DROP_CHUNK:
		return new OXTDropChunk;
	case F_ENCRYPT:
		return new OXTEncrypt;
	case F_ENVIRONMENT:
		return new OXTEnvironment;
    case F_EVENT_CAPSLOCK_KEY:
        return new OXTEventCapsLockKey;
    case F_EVENT_COMMAND_KEY:
        return new OXTEventCommandKey;
    case F_EVENT_CONTROL_KEY:
        return new OXTEventControlKey;
    case F_EVENT_OPTION_KEY:
        return new OXTEventOptionKey;
    case F_EVENT_SHIFT_KEY:
        return new OXTEventShiftKey;
	case F_EXISTS:
		return new OXTExists;
	case F_EXP:
		return new OXTExp;
	case F_EXP1:
		return new OXTExp1;
	case F_EXP10:
		return new OXTExp10;
	case F_EXP2:
		return new OXTExp2;
	case F_EXTENTS:
		return new OXTExtents;
	case F_FILES:
		return new OXTFileItems(true);
	case F_FLUSH_EVENTS:
		return new OXTFlushEvents;
	case F_FOCUSED_OBJECT:
		return new OXTFocusedObject;
	case F_FONT_NAMES:
		return new OXTFontNames;
	case F_FONT_LANGUAGE:
		return new OXTFontLanguage;
	case F_FONT_SIZES:
		return new OXTFontSizes;
	case F_FONT_STYLES:
		return new OXTFontStyles;
	case F_FORMAT:
		return new OXTFormat;
	case F_FOUND_CHUNK:
		return new OXTFoundChunk;
	case F_FOUND_FIELD:
		return new OXTFoundField;
	case F_FOUND_LINE:
		return new OXTFoundLine;
	case F_FOUND_LOC:
		return new OXTFoundLoc;
	case F_FOUND_TEXT:
		return new OXTFoundText;
	case F_FRONT_SCRIPTS:
		return new OXTFrontScripts;
	case F_FUNCTION_NAMES:
		return new OXTFunctionNames;
	case F_GET_RESOURCE:
		return new OXTGetResource;
	case F_GET_RESOURCES:
		return new OXTGetResources;
	// JS-2013-06-19: [[ StatsFunctions ]] Constructor for 'geometricMean'
	case F_GEO_MEAN:
		return new OXTGeometricMean;
	case F_GLOBAL_LOC:
		return new OXTGlobalLoc;
	case F_GLOBALS:
		return new OXTGlobals;
	// JS-2013-06-19: [[ StatsFunctions ]] Constructor for 'harmonicMean'
	case F_HAR_MEAN:
		return new OXTHarmonicMean;
	case F_HAS_MEMORY:
		return new OXTHasMemory;
	case F_HEAP_SPACE:
		return new OXTHeapSpace;
	case F_HTTP_PROXY_FOR_URL:
		return new OXTHTTPProxyForURL;
	case F_INTERRUPT:
		return new OXTInterrupt;
	case F_HA:
		return new OXTHostAddress;
	case F_HATON:
		return new OXTHostAtoN;
	case F_HN:
		return new OXTHostName;
	case F_HNTOA:
		return new OXTHostNtoA;
	case F_INTERSECT:
		return new OXTIntersect;
	case F_IS_NUMBER:
		return new OXTIsNumber;
	case F_ISO_TO_MAC:
		return new OXTIsoToMac;
	case F_ITEM_OFFSET:
		return new OXTItemOffset;
	case F_KEYS:
		return new OXTKeys;
	case F_KEYS_DOWN:
		return new OXTKeysDown;
	case F_LENGTH:
		return new OXTLength;
	case F_LICENSED:
		return new OXTLicensed;
	case F_LINE_OFFSET:
		return new OXTLineOffset;
	case F_LIST_REGISTRY:
		return new OXTListRegistry;
	case F_LN1:
		return new OXTLn1;
	case F_LN:
		return new OXTLn;
	case F_LOCAL_LOC:
		return new OXTLocalLoc;
	case F_LOCALS:
		return new OXTLocals;
	case F_LONG_FILE_PATH:
		return new OXTLongFilePath;
	case F_LOG10:
		return new OXTLog10;
	case F_LOG2:
		return new OXTLog2;
	case F_MACHINE:
#if defined(_MACOSX) /* OXT-TOM: macOS */
		return new OXTMachine;
	case F_MAC_SET_ICON:
		return new OXTMacSetIcon;
#else /* OXT-TOM: Windows */
		return new OXTMachine;
#endif /* OXT-TOM */
	case F_MAC_TO_ISO:
		return new OXTMacToIso;
	case F_MAIN_STACKS:
		return new OXTMainStacks;
	case F_MATCH_CHUNK:
		return new OXTMatchChunk;
	case F_MATCH_TEXT:
		return new OXTMatchText;
	case F_MATRIX_MULTIPLY:
		return new OXTMatrixMultiply;
	case F_MAX:
		return new OXTMaxFunction;
	case F_MCI_SEND_STRING:
		return new OXTMCISendString;
	case F_MD5_DIGEST:
		return new OXTMD5Digest;
	case F_ME:
		return new OXTMe;
	case F_MEDIAN:
		return new OXTMedian;
	case F_MENUS:
		return new OXTMenus;
	case F_MENU_OBJECT:
		return new OXTMenuObject;
	case F_MERGE:
		return new OXTMerge;
    case F_MESSAGE_DIGEST:
        return new OXTMessageDigestFunc;
	case F_MICROSECS:
		return new OXTMicrosecs;
	case F_MILLISECS:
		return new OXTMillisecs;
	case F_MIN:
		return new OXTMinFunction;
	case F_MONTH_NAMES:
		return new OXTMonthNames;
	case F_MOUSE:
		return new OXTMouse;
	case F_MOUSE_CHAR:
		return new OXTMouseChar;
	case F_MOUSE_CHAR_CHUNK:
		return new OXTMouseCharChunk;
	case F_MOUSE_CHUNK:
		return new OXTMouseChunk;
	case F_MOUSE_CLICK:
		return new OXTMouseClick;
	case F_MOUSE_COLOR:
		return new OXTMouseColor;
	case F_MOUSE_CONTROL:
		return new OXTMouseControl;
	case F_MOUSE_H:
		return new OXTMouseH;
	case F_MOUSE_LINE:
		return new OXTMouseLine;
	case F_MOUSE_LOC:
		return new OXTMouseLoc;
	case F_MOUSE_STACK:
		return new OXTMouseStack;
	case F_MOUSE_TEXT:
		return new OXTMouseText;
	case F_MOUSE_V:
		return new OXTMouseV;
	case F_MOVIE:
		return new OXTMovie;
	case F_MOVING_CONTROLS:
		return new OXTMovingControls;
    case F_NATIVE_CHAR_TO_NUM:
        return new OXTNativeCharToNum;
	case F_NUM_TO_CHAR:
		return new OXTNumToChar;
    case F_NUM_TO_NATIVE_CHAR:
        return new OXTNumToNativeChar;
    case F_NUM_TO_UNICODE_CHAR:
        return new OXTNumToUnicodeChar;
	case F_NUM_TO_BYTE:
		return new OXTNumToByte;
	case F_OFFSET:
		return new OXTOffset;
	case F_OPEN_FILES:
		return new OXTOpenFiles;
	case F_OPEN_PROCESSES:
		return new OXTOpenProcesses;
	case F_OPEN_PROCESS_IDS:
		return new OXTOpenProcessIds;
	case F_OPEN_SOCKETS:
		return new OXTOpenSockets;
	case F_OPEN_STACKS:
		return new OXTOpenStacks;
	case F_OPTION_KEY:
		return new OXTOptionKey;
	// MW-2008-11-05: [[ Owner Reference ]] Create a new OXTOwner function object for syntax of
	//   the form 'the owner of ...'. 
	case F_OWNER:
		return new OXTOwner;
	case F_PA:
		return new OXTPeerAddress;
    case F_PARAGRAPH_OFFSET:
        return new OXTParagraphOffset;
	case F_PARAM:
		return new OXTParam;
	case F_PARAMS:
		return new OXTParams;
	case F_PARAM_COUNT:
		return new OXTParamCount;
	case F_PENDING_MESSAGES:
		return new OXTPendingMessages;
	case F_PLATFORM:
		return new OXTPlatform;
	// JS-2013-06-19: [[ StatsFunctions ]] Constructor for 'populationStdDev'
	case F_POP_STD_DEV:
			return new OXTPopulationStdDev;
	// JS-2013-06-19: [[ StatsFunctions ]] Constructor for 'populationVariance'
	case F_POP_VARIANCE:
		return new OXTPopulationVariance;
	case F_PROCESSOR:
		return new OXTProcessor;
	case F_PROCESS_ID:
		return new OXTPid;
	case F_PROPERTY_NAMES:
		return new OXTPropertyNames;
	case F_QT_EFFECTS:
		return new OXTQTEffects;
	case F_QT_VERSION:
		return new OXTQTVersion;
	case F_QUERY_REGISTRY:
		return new OXTQueryRegistry;
	case F_RANDOM:
		return new OXTRandom;
	case F_RECORD_COMPRESSION_TYPES:
		return new OXTRecordCompressionTypes;
    case F_RECORD_FORMATS:
        return new OXTRecordFormats;
	case F_RECORD_LOUDNESS:
		return new OXTRecordLoudness;
	case F_REPLACE_TEXT:
		return new OXTReplaceText;
	case F_RESULT:
		return new OXTTheResult;
	case F_ROUND:
		return new OXTRound;
	case F_SCREEN_COLORS:
		return new OXTScreenColors;
	case F_SCREEN_DEPTH:
		return new OXTScreenDepth;
	case F_SCREEN_LOC:
		return new OXTScreenLoc;
	case F_SCREEN_NAME:
		return new OXTScreenName;
	case F_SCREEN_RECT:
	case F_SCREEN_RECTS:
		return new OXTScreenRect(which == F_SCREEN_RECTS);
	case F_SCREEN_TYPE:
		return new OXTScreenType;
	case F_SCREEN_VENDOR:
		return new OXTScreenVendor;
	case F_SCRIPT_LIMITS:
		return new OXTScriptLimits;
	case F_SECONDS:
		return new OXTSeconds;
	case F_SELECTED_BUTTON:
		return new OXTSelectedButton;
	case F_SELECTED_CHUNK:
		return new OXTSelectedChunk;
	case F_SELECTED_FIELD:
		return new OXTSelectedField;
	case F_SELECTED_IMAGE:
		return new OXTSelectedImage;
	case F_SELECTED_LINE:
		return new OXTSelectedLine;
	case F_SELECTED_LOC:
		return new OXTSelectedLoc;
	case F_SELECTED_OBJECT:
		return new OXTSelectedObject;
	case F_SELECTED_TEXT:
		return new OXTSelectedText;
    case F_SENTENCE_OFFSET:
        return new OXTSentenceOffset;
	case F_SET_REGISTRY:
		return new OXTSetRegistry;
	case F_SET_RESOURCE:
		return new OXTSetResource;
	case F_SHA1_DIGEST:
		return new OXTSHA1Digest;
	case F_SHELL:
		return new OXTShell;
	case F_SHIFT_KEY:
		return new OXTShiftKey;
	case F_SHORT_FILE_PATH:
		return new OXTShortFilePath;
	case F_SIN:
		return new OXTSin;
	// JS-2013-06-19: [[ StatsFunctions ]] Constructor for 'sampleStdDev' (was stdDev)
	case F_SMP_STD_DEV:
		return new OXTSampleStdDev;
	// JS-2013-06-19: [[ StatsFunctions ]] Constructor for 'sampleVariance'
	case F_SMP_VARIANCE:
		return new OXTSampleVariance;
	case F_SOUND:
		return new OXTSound;
	case F_SPECIAL_FOLDER_PATH:
		return new OXTSpecialFolderPath;
	case F_SQRT:
		return new OXTSqrt;
	case F_STACKS:
		return new OXTStacks;
	case F_STACK_SPACE:
		return new OXTStackSpace;
	case F_STAT_ROUND:
		return new OXTStatRound;
	case F_SUM:
		return new OXTSum;
	case F_SYS_ERROR:
		return new OXTSysError;
	case F_SYSTEM_VERSION:
		return new OXTSystemVersion;
	case F_TAN:
		return new OXTTan;
	case F_TARGET:
		return new OXTTarget;
	case F_TEMP_NAME:
		return new OXTTempName;
    case F_TEXT_DECODE:
        return new OXTTextDecode;
    case F_TEXT_ENCODE:
        return new OXTTextEncode;
	case F_TEXT_HEIGHT_SUM:
		return new OXTTextHeightSum;
	case F_TICKS:
		return new OXTTicks;
	case F_TIME:
		return new OXTTheTime;
    case F_TOKEN_OFFSET:
        return new OXTTokenOffset;
    case F_TOP_STACK:
		return new OXTTopStack;
	case F_TO_LOWER:
		return new OXTToLower;
	case F_TO_UPPER:
		return new OXTToUpper;
	case F_TRANSPOSE:
		return new OXTTranspose;
    case F_TRUEWORD_OFFSET:
        return new OXTTrueWordOffset;
	case F_TRUNC:
		return new OXTTrunc;
    case F_UNICODE_CHAR_TO_NUM:
        return new OXTUnicodeCharToNum;
	// MDW-2014-08-23 : [[ feature_floor ]]
	case F_FLOOR:
		return new OXTFloor;
	// MDW-2014-08-23 : [[ feature_floor ]]
	case F_CEIL:
		return new OXTCeil;
	case F_VALUE:
		return new OXTValue;
	case F_VARIABLES:
		return new OXTVariables;
    case F_VECTOR_DOT_PRODUCT:
        return new OXTVectorDotProduct;
	case F_VERSION:
		return new OXTVersion;
	case F_WAIT_DEPTH:
		return new OXTWaitDepth;
	case F_WEEK_DAY_NAMES:
		return new OXTWeekDayNames;
	case F_WITHIN:
		return new OXTWithin;
	case F_WORD_OFFSET:
		return new OXTWordOffset;
	case F_UNI_DECODE:
		return new OXTUniDecode;
	case F_UNI_ENCODE:
		return new OXTUniEncode;
	case F_URL_DECODE:
		return new OXTUrlDecode;
	case F_URL_ENCODE:
		return new OXTUrlEncode;
	case F_URL_STATUS:
		return new OXTUrlStatus;
	case F_RANDOM_BYTES:
		return new OXTRandomBytes;
	case F_CONTROL_AT_LOC:
		return new OXTControlAtLoc(false);
	case F_CONTROL_AT_SCREEN_LOC:
		return new OXTControlAtLoc(true);
	// MW-2013-05-08: [[ Uuid ]] Constructor for uuid function.
	case F_UUID:
		return new OXTUuidFunc;
    // MERG-2013-08-14: [[ MeasureText ]] Measure text relative to the effective font on an object
    case F_MEASURE_TEXT:
        return new OXTMeasureText(false);
    case F_MEASURE_UNICODE_TEXT:
        return new OXTMeasureText(true);
    case F_NORMALIZE_TEXT:
        return new OXTNormalizeText;
    case F_CODEPOINT_PROPERTY:
        return new OXTCodepointProperty;
    default:
		break;
	}

	OXTExpression *t_new_function;
	t_new_function = OXTModeNewFunction(which);

    // SN-2014-11-25: [[ Bug 14088 ]] A NULL pointer is returned if no function exists.
    //  (that avoids to get a OXTFunction which does not implement eval_ctxt).
	return t_new_function;
}

OXTExpression *EngineSyntax::NewOperator(int2 which)
{
	switch (which)
	{
	case O_AND:
		return new OXTAnd;
	case O_AND_BITS:
		return new OXTAndBits;
	case O_CONCAT:
		return new OXTConcat;
	case O_CONCAT_SPACE:
		return new OXTConcatSpace;
	case O_CONTAINS:
		return new OXTContains;
	case O_DIV:
		return new OXTDiv;
	case O_EQ:
		return new OXTEqual;
	case O_GE:
		return new OXTGreaterThanEqual;
	case O_GROUPING:
		return new OXTGrouping;
	case O_GT:
		return new OXTGreaterThan;
	case O_IS:
		return new OXTIs;
	case O_LE:
		return new OXTLessThanEqual;
	case O_LT:
		return new OXTLessThan;
	case O_MINUS:
		return new OXTMinus;
	case O_MOD:
		return new OXTMod;
	case O_WRAP:
		return new OXTWrap;
	case O_NE:
		return new OXTNotEqual;
	case O_NOT:
		return new OXTNot;
	case O_NOT_BITS:
		return new OXTNotBits;
	case O_OR:
		return new OXTOr;
	case O_OR_BITS:
		return new OXTOrBits;
	case O_OVER:
		return new OXTOver;
	case O_PLUS:
		return new OXTPlus;
	case O_POW:
		return new OXTPow;
	case O_THERE:
		return new OXTThere;
	case O_TIMES:
		return new OXTTimes;
	case O_XOR_BITS:
		return new OXTXorBits;
	case O_BEGINS_WITH:
		return new OXTBeginsWith;
	case O_ENDS_WITH:
		return new OXTEndsWith;
	default:
		return new OXTExpression;
	}
}

OXTExpression *EngineSyntax::NewChunk(void)
{
	return new (nothrow) OXTChunk(False);
}

OXTExpression *EngineSyntax::NewProperty(void)
{
	return new (nothrow) OXTProperty;
}
