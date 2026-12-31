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
   Seth Morrow (2026); its Git history and CHANGELOG.md say what changed. */

////////////////////////////////////////////////////////////////////////////////
//
//  Public Header File:
//    customprinter.h
//
//  Description:
//    This file contains the definiton of the custom printer interface and
//    related definitions.
//
//  Changes:
//    2009-11-25 MW Created.
//
////////////////////////////////////////////////////////////////////////////////

#ifndef __OXT_CUSTOM_PRINTER__
#define __OXT_CUSTOM_PRINTER__

////////////////////////////////////////////////////////////////////////////////

// The strings of a document, and those that MakeAnchor, MakeLink and
// MakeBookmark take, are UTF-8.
struct OXTCustomPrinterDocument
{
    OXTCustomPrinterDocument()
    : title(nullptr), filename(nullptr),
        option_count(0),
        option_keys(nullptr), option_values(nullptr)
    {}

	const char *title;
	const char *filename;

	uint32_t option_count;
	char * const *option_keys;
	char * const *option_values;
};

struct OXTCustomPrinterPage
{
	double width;
	double height;
	double scale;
};

////////////////////////////////////////////////////////////////////////////////

struct OXTCustomPrinterPoint
{
	double x;
	double y;
};

struct OXTCustomPrinterRectangle
{
	double left;
	double top;
	double right;
	double bottom;
};

// A standard affine transformation:
//   x' = scale_x * x + skew_x * y + translate_x;
//   y' = skew_y * x + scale_y * y + translate_y;
//
struct OXTCustomPrinterTransform
{
	double scale_x, skew_x;
	double skew_y, scale_y;
	double translate_x, translate_y;
};

////////////////////////////////////////////////////////////////////////////////

struct OXTCustomPrinterColor
{
	double red;
	double green;
	double blue;
};

////////////////////////////////////////////////////////////////////////////////

enum OXTCustomPrinterImageType
{
	// Null image type
	kOXTCustomPrinterImageNone,

	// Raw 32-bit RGB image data, no mask
	kOXTCustomPrinterImageRawXRGB,

	// Raw 32-bit RGB image data, sharp mask
	kOXTCustomPrinterImageRawMRGB,

	// Raw 32-bit RGB image data, soft mask, by which the colours are multiplied
	kOXTCustomPrinterImageRawARGB,

	// GIF image data
	kOXTCustomPrinterImageGIF,

	// JPEG image data
	kOXTCustomPrinterImageJPEG,

	// PNG image data
	kOXTCustomPrinterImagePNG
};

#ifdef __LITTLE_ENDIAN__
#define kOXTCustomPrinterImagePixelFormat kOXTGPixelFormatBGRA
#else
#define kOXTCustomPrinterImagePixelFormat kOXTGPixelFormatARGB
#endif

struct OXTCustomPrinterImage
{
	OXTCustomPrinterImageType type;
	uint32_t id;
	uint32_t width;
	uint32_t height;
	void *data;
	uint32_t data_size;
};

////////////////////////////////////////////////////////////////////////////////

struct OXTCustomPrinterPattern
{
	OXTCustomPrinterImage image;
	OXTCustomPrinterTransform transform;
};

////////////////////////////////////////////////////////////////////////////////

enum OXTCustomPrinterGradientType
{
	kOXTCustomPrinterGradientNone,
	kOXTCustomPrinterGradientLinear,
	kOXTCustomPrinterGradientRadial,
	kOXTCustomPrinterGradientConical,
	kOXTCustomPrinterGradientDiamond,
	kOXTCustomPrinterGradientSpiral,
	kOXTCustomPrinterGradientXY,
	kOXTCustomPrinterGradientSqrtXY
};

struct OXTCustomPrinterGradientStop
{
	OXTCustomPrinterColor color;
	double alpha;
	double offset;
};

struct OXTCustomPrinterGradient
{
	OXTCustomPrinterGradientType type;
	bool mirror;
	bool wrap;
	uint32_t repeat;
	uint32_t stop_count;
	OXTCustomPrinterGradientStop *stops;
	OXTCustomPrinterTransform transform;
};

////////////////////////////////////////////////////////////////////////////////

enum OXTCustomPrinterPaintType
{
	kOXTCustomPrinterPaintNone,
	kOXTCustomPrinterPaintSolid,
	kOXTCustomPrinterPaintPattern,
	kOXTCustomPrinterPaintGradient
};

struct OXTCustomPrinterPaint
{
	OXTCustomPrinterPaintType type;
	union
	{
		OXTCustomPrinterColor solid;
		OXTCustomPrinterPattern pattern;
		OXTCustomPrinterGradient gradient;
	};
};

////////////////////////////////////////////////////////////////////////////////

enum OXTCustomPrinterCapStyle
{
	kOXTCustomPrinterCapButt,
	kOXTCustomPrinterCapRound,
	kOXTCustomPrinterCapSquare
};

enum OXTCustomPrinterJoinStyle
{
	kOXTCustomPrinterJoinBevel,
	kOXTCustomPrinterJoinRound,
	kOXTCustomPrinterJoinMiter
};

struct OXTCustomPrinterStroke
{
	double thickness;
	OXTCustomPrinterCapStyle cap_style;
	OXTCustomPrinterJoinStyle join_style;
	uint32_t dash_count;
	double dash_offset;
	double *dashes;
	double miter_limit;
	double aspect;
};

////////////////////////////////////////////////////////////////////////////////

enum OXTCustomPrinterBlendMode
{
	kOXTCustomPrinterBlendSrc,
	kOXTCustomPrinterBlendDst,
	kOXTCustomPrinterBlendSrcOver,
	kOXTCustomPrinterBlendDstOver,
	kOXTCustomPrinterBlendSrcIn,
	kOXTCustomPrinterBlendDstIn,
	kOXTCustomPrinterBlendSrcOut,
	kOXTCustomPrinterBlendDstOut,
	kOXTCustomPrinterBlendSrcAtop,
	kOXTCustomPrinterBlendDstAtop,
	kOXTCustomPrinterBlendXor,
	kOXTCustomPrinterBlendPlus,
	kOXTCustomPrinterBlendMultiply,
	kOXTCustomPrinterBlendScreen,
	kOXTCustomPrinterBlendOverlay,
	kOXTCustomPrinterBlendDarken,
	kOXTCustomPrinterBlendLighten,
	kOXTCustomPrinterBlendDodge,
	kOXTCustomPrinterBlendBurn,
	kOXTCustomPrinterBlendHardLight,
	kOXTCustomPrinterBlendSoftLight,
	kOXTCustomPrinterBlendDifference,
	kOXTCustomPrinterBlendExclusion
};

struct OXTCustomPrinterGroup
{
	OXTCustomPrinterBlendMode blend_mode;
	double opacity;
	OXTCustomPrinterRectangle region;
};

////////////////////////////////////////////////////////////////////////////////

enum OXTCustomPrinterFillRule
{
	kOXTCustomPrinterFillNonZero,
	kOXTCustomPrinterFillEvenOdd
};

enum OXTCustomPrinterPathCommand
{
	kOXTCustomPrinterPathEnd,
	kOXTCustomPrinterPathClose,
	kOXTCustomPrinterPathMoveTo,
	kOXTCustomPrinterPathLineTo,
	kOXTCustomPrinterPathCubicTo,
	kOXTCustomPrinterPathQuadraticTo
};

struct OXTCustomPrinterPath
{
	OXTCustomPrinterPathCommand *commands;
	OXTCustomPrinterPoint *coords;
};

////////////////////////////////////////////////////////////////////////////////

struct OXTCustomPrinterFont
{
	double size;
	void *handle;
};

struct OXTCustomPrinterGlyph
{
	uint32_t id;
	double x;
	double y;
};

////////////////////////////////////////////////////////////////////////////////

enum OXTCustomPrinterLinkType
{
	kOXTCustomPrinterLinkUnspecified,
	kOXTCustomPrinterLinkAnchor,
	kOXTCustomPrinterLinkURI,
};

////////////////////////////////////////////////////////////////////////////////

// The OXTCustomPrintingDevice interface encapsulats an alternative output method for
// printing in Rev. If any methods return 'false' the print job is assumed
// to be in an inconsistent state and cancelled. When this occurs the implementation
// of the printing device should clean up after itself - removing any partially
// created output (if possible).
//
class OXTCustomPrintingDevice
{
public:
	// Destroy the instance of the custom printer.
	virtual void Destroy(void) = 0;

	// Should return 'true' if the printer can natively draw using the given
	// paint. It is assumed that any printer can at least paint primitives with
	// a solid (non-alpha) color.
	// Note that only the paint.type, paint.gradient.type, paint.image.type and
	// paint.pattern.image.type fields will be set on entry to this call.
	virtual bool CanRenderPaint(const OXTCustomPrinterPaint& paint) = 0;

	// Should return 'true' if the printer can natively draw the given image.
	// It is assumed that any printer can at least paint sharp-masked raw images.
	// Note that only the image.type field will be set on entry to this call.
	virtual bool CanRenderImage(const OXTCustomPrinterImage& image) = 0;

	// Should return 'true' if the printer can natively draw a grouped
	// collection of objects with the given options. It is assumed that any
	// printer can at least paint a group with the SrcOver blend mode and
	// full opacity.
	// Note that only the group.blend and group.opacity will be set on entry
	// to this call.
	virtual bool CanRenderGroup(const OXTCustomPrinterGroup& group) = 0;

	// Return the error string describing the reason for 'false' being returned
	// from one of the action methods. 'nil' should be returned if no error
	// has occurred.
	virtual const char *GetError(void) = 0;

	// Start a new document with the given details as present in the
	// passed structure.
	virtual bool BeginDocument(const OXTCustomPrinterDocument& document) = 0;

	// Cancel the current document - this should have the same effect as if
	// an error occurred, but obviously no error should be set.
	virtual void AbortDocument(void) = 0;

	// Mark the end of a document.
	virtual bool EndDocument(void) = 0;

	// Start a new page with the given configuration.
	virtual bool BeginPage(const OXTCustomPrinterPage& page) = 0;

	// End the current page.
	virtual bool EndPage(void) = 0;
	
	// Start a group with the given options. Note that this will only
	// ever be called for a group where CanRenderGroup() returns true.
	virtual bool BeginGroup(const OXTCustomPrinterGroup& group) = 0;

	// End the current group.
	virtual bool EndGroup(void) = 0;

	// Fill the given path using the specified fill rule and paint. The
	// path should be transformed using the given matrix and then clipped
	// to the given rectangle. Note that paint is specified in path space,
	// before the transform is applied.
	virtual bool FillPath(const OXTCustomPrinterPath& path, OXTCustomPrinterFillRule rule, const OXTCustomPrinterPaint& paint, const OXTCustomPrinterTransform& transform, const OXTCustomPrinterRectangle& clip) = 0;

	// Stroke the given path using the specified stroke settings and paint.
	// The path should be stroked, then transformed and finally clipped. Note
	// that paint is specified in path space, before the transform is applied.
	virtual bool StrokePath(const OXTCustomPrinterPath& path, const OXTCustomPrinterStroke& stroke, const OXTCustomPrinterPaint& paint, const OXTCustomPrinterTransform& transform, const OXTCustomPrinterRectangle& clip) = 0;

	// Draw the given image with the specified transformation matrix and
	// clipped to the given rectangle.
	virtual bool DrawImage(const OXTCustomPrinterImage& image, const OXTCustomPrinterTransform& transform, const OXTCustomPrinterRectangle& clip) = 0;

	// Draw text using the given system font face. The 'text' is the UTF-8
	// characters to which the given glyphs correspond. The 'font' is a
	// specific font face that exists on the current system, and in which
	// all the glyphs exist. The given glyphs should be transformed and then
	// clipped. Note that the paint is specified in text space, before
	// transformation. Additionally, note that there is not a 1-1
	// correspondence between glyph and character - the sequence of glyphs
	// should be considered to map to the text 'in one piece'. The clusters
	// array maps each byte of the text to the index of the first glyph in
	// its cluster.
	virtual bool DrawText(const OXTCustomPrinterGlyph *glyphs, uint32_t glyph_count, const char *text_bytes, uint32_t text_byte_count, const uint32_t *clusters, const OXTCustomPrinterFont& font, const OXTCustomPrinterPaint& paint, const OXTCustomPrinterTransform& transform, const OXTCustomPrinterRectangle& clip) = 0;

	// Make an anchor with the given name at the specified position - the name must
	// not have the form of a URI.
	virtual bool MakeAnchor(const OXTCustomPrinterPoint& position, const char *name) = 0;

	// Make a link covering the given area. The link is interpreted as either the name
	// of an anchor, or a URI if it is of that form.
	virtual bool MakeLink(const OXTCustomPrinterRectangle& area, const char *link, OXTCustomPrinterLinkType type) = 0;

	// Make a bookmark with the given title, nested at the given depth.
	// If the device does not support bookmarks, this should be a no-op.
	virtual bool MakeBookmark(const OXTCustomPrinterPoint& position, const char *title, uint32_t depth, bool closed) = 0;
};

////////////////////////////////////////////////////////////////////////////////

#endif
