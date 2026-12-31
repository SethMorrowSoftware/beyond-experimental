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

#ifndef _MODULE_CANVAS_H_
#define _MODULE_CANVAS_H_

#include "foundation.h"
#include "graphics.h"
#include "font.h"

////////////////////////////////////////////////////////////////////////////////

// TODO - move to OXTImageRep wrapper library
#include "imagebitmap.h"
#include "image.h"
#include "image_rep.h"

/*struct OXTGImageFrame
{
	OXTGImageRef image;
	
	OXTGFloat x_scale;
	OXTGFloat y_scale;
};

// An OXTImageBitmap is a non-premultiplied ARGB image, as decoded from the storage format
struct OXTImageBitmap
{
	uint32_t width;
	uint32_t height;
	uint32_t stride;
	uint32_t *data;
	
	bool has_transparency;
	bool has_alpha;
};*/

class OXTImageRep;

OXTImageRep *OXTImageRepRetain(OXTImageRep *p_image_rep);
void OXTImageRepRelease(OXTImageRep *p_image_rep);
bool OXTImageRepCreateWithPath(OXTStringRef p_path, OXTImageRep *&r_image_rep);
bool OXTImageRepCreateWithData(OXTDataRef p_data, OXTImageRep *&r_image_rep);
bool OXTImageRepCreateWithPixels(OXTDataRef p_pixels, uint32_t p_width, uint32_t p_height, OXTGPixelFormat p_format, bool p_premultiplied, OXTImageRep *&r_image_rep);
bool OXTImageRepGetGeometry(OXTImageRep *p_image_rep, uint32_t &r_width, uint32_t &r_height);
bool OXTImageRepGetMetadata(OXTImageRep *p_image_rep, OXTArrayRef &r_metadata);
bool OXTImageRepGetDensity(OXTImageRep *p_image_rep, double &r_density);
bool OXTImageRepGetFrameDuration(OXTImageRep *p_image_rep, uint32_t p_frame, uint32_t &r_duration);
bool OXTImageRepGetMetadata(OXTImageRep *p_image_rep, OXTArrayRef &r_metadata);

bool OXTImageRepLock(OXTImageRep *p_image_rep, uint32_t p_index, OXTGFloat p_density, OXTGImageFrame &r_frame);
void OXTImageRepUnlock(OXTImageRep *p_image_rep, uint32_t p_index, OXTGImageFrame &p_frame);

bool OXTImageRepLockRaster(OXTImageRep *p_image_rep, uint32_t p_index, OXTGFloat p_density, OXTImageBitmap *&r_raster);
void OXTImageRepUnlockRaster(OXTImageRep *p_image_rep, uint32_t p_index, OXTImageBitmap *p_raster);

void OXTImageRepRender(OXTImageRep *p_image_rep, OXTGContextRef p_gcontext, uint32_t p_index, OXTGRectangle p_src_rect, OXTGRectangle p_dst_rect, OXTGImageFilter p_filter, OXTGPaintRef p_current_color);

//////////

bool OXTImageRepGetTransformed(OXTImageRep *p_image_rep, const OXTGAffineTransform &p_transform, const OXTGSize *p_output_size, OXTGImageFilter p_resize_quality, OXTImageRep *&r_transformed);

////////////////////////////////////////////////////////////////////////////////

// TODO - move to foundation library ?
template <class T>
struct OXTCArray
{
	T *data;
	uint32_t length;
};

////////////////////////////////////////////////////////////////////////////////

// Module initialization
bool OXTCanvasModuleInitialize();
void OXTCanvasModuleFinalize();

void OXTCanvasPush(OXTGContextRef gcontext, uintptr_t& r_cookie);
void OXTCanvasPop(uintptr_t p_cookie);

////////////////////////////////////////////////////////////////////////////////
// Type Definitions

extern "C"
{

typedef OXTGFloat OXTCanvasFloat;

typedef struct __OXTCanvasRectangle *OXTCanvasRectangleRef;
typedef struct __OXTCanvasPoint *OXTCanvasPointRef;
typedef struct __OXTCanvasColor *OXTCanvasColorRef;
typedef struct __OXTCanvasTransform *OXTCanvasTransformRef;
typedef struct __OXTCanvasImage *OXTCanvasImageRef;
typedef struct __OXTCanvasPaint *OXTCanvasPaintRef;
typedef struct __OXTCanvasSolidPaint *OXTCanvasSolidPaintRef;
typedef struct __OXTCanvasPattern *OXTCanvasPatternRef;
typedef struct __OXTCanvasGradient *OXTCanvasGradientRef;
typedef struct __OXTCanvasGradientStop *OXTCanvasGradientStopRef;
typedef struct __OXTCanvasPath *OXTCanvasPathRef;
typedef struct __OXTCanvasEffect *OXTCanvasEffectRef;
typedef struct __OXTCanvasFont *OXTCanvasFontRef;
typedef struct __OXTCanvas *OXTCanvasRef;

extern OXT_DLLEXPORT OXTTypeInfoRef kOXTCanvasRectangleTypeInfo;
extern OXT_DLLEXPORT OXTTypeInfoRef kOXTCanvasPointTypeInfo;
extern OXT_DLLEXPORT OXTTypeInfoRef kOXTCanvasColorTypeInfo;
extern OXT_DLLEXPORT OXTTypeInfoRef kOXTCanvasTransformTypeInfo;
extern OXT_DLLEXPORT OXTTypeInfoRef kOXTCanvasImageTypeInfo;
extern OXT_DLLEXPORT OXTTypeInfoRef kOXTCanvasPaintTypeInfo;
extern OXT_DLLEXPORT OXTTypeInfoRef kOXTCanvasSolidPaintTypeInfo;
extern OXT_DLLEXPORT OXTTypeInfoRef kOXTCanvasPatternTypeInfo;
extern OXT_DLLEXPORT OXTTypeInfoRef kOXTCanvasGradientTypeInfo;
extern OXT_DLLEXPORT OXTTypeInfoRef kOXTCanvasGradientStopTypeInfo;
extern OXT_DLLEXPORT OXTTypeInfoRef kOXTCanvasPathTypeInfo;
extern OXT_DLLEXPORT OXTTypeInfoRef kOXTCanvasEffectTypeInfo;
extern OXT_DLLEXPORT OXTTypeInfoRef kOXTCanvasFontTypeInfo;
extern OXT_DLLEXPORT OXTTypeInfoRef kOXTCanvasTypeInfo;

// Constant refs
extern OXTCanvasTransformRef kOXTCanvasIdentityTransform;
extern OXTCanvasColorRef kOXTCanvasColorBlack;
//extern OXTCanvasFontRef kOXTCanvasFont12PtHelvetica;
extern OXTCanvasPathRef kOXTCanvasEmptyPath;
	
////////////////////////////////////////////////////////////////////////////////
// Canvas Errors

extern OXT_DLLEXPORT OXTTypeInfoRef kOXTCanvasRectangleListFormatErrorTypeInfo;
extern OXT_DLLEXPORT OXTTypeInfoRef kOXTCanvasPointListFormatErrorTypeInfo;
extern OXT_DLLEXPORT OXTTypeInfoRef kOXTCanvasColorListFormatErrorTypeInfo;
extern OXT_DLLEXPORT OXTTypeInfoRef kOXTCanvasScaleListFormatErrorTypeInfo;
extern OXT_DLLEXPORT OXTTypeInfoRef kOXTCanvasTranslationListFormatErrorTypeInfo;
extern OXT_DLLEXPORT OXTTypeInfoRef kOXTCanvasSkewListFormatErrorTypeInfo;
extern OXT_DLLEXPORT OXTTypeInfoRef kOXTCanvasRadiiListFormatErrorTypeInfo;
extern OXT_DLLEXPORT OXTTypeInfoRef kOXTCanvasImageSizeListFormatErrorTypeInfo;

extern OXT_DLLEXPORT OXTTypeInfoRef kOXTCanvasTransformMatrixListFormatErrorTypeInfo;
extern OXT_DLLEXPORT OXTTypeInfoRef kOXTCanvasTransformDecomposeErrorTypeInfo;

extern OXT_DLLEXPORT OXTTypeInfoRef kOXTCanvasImageRepReferencedErrorTypeInfo;
extern OXT_DLLEXPORT OXTTypeInfoRef kOXTCanvasImageRepDataErrorTypeInfo;
extern OXT_DLLEXPORT OXTTypeInfoRef kOXTCanvasImageRepPixelsErrorTypeInfo;
extern OXT_DLLEXPORT OXTTypeInfoRef kOXTCanvasImageRepGetGeometryErrorTypeInfo;
extern OXT_DLLEXPORT OXTTypeInfoRef kOXTCanvasImageRepGetMetadataErrorTypeInfo;
extern OXT_DLLEXPORT OXTTypeInfoRef kOXTCanvasImageRepGetDensityErrorTypeInfo;
extern OXT_DLLEXPORT OXTTypeInfoRef kOXTCanvasImageRepLockErrorTypeInfo;
	
extern OXT_DLLEXPORT OXTTypeInfoRef kOXTCanvasGradientStopRangeErrorTypeInfo;
extern OXT_DLLEXPORT OXTTypeInfoRef kOXTCanvasGradientStopOrderErrorTypeInfo;
extern OXT_DLLEXPORT OXTTypeInfoRef kOXTCanvasGradientTypeErrorTypeInfo;

extern OXT_DLLEXPORT OXTTypeInfoRef kOXTCanvasEffectInvalidPropertyErrorTypeInfo;
extern OXT_DLLEXPORT OXTTypeInfoRef kOXTCanvasEffectPropertyNotAvailableErrorTypeInfo;
extern OXT_DLLEXPORT OXTTypeInfoRef kOXTCanvasEffectPropertyInvalidValueErrorTypeInfo;

extern OXT_DLLEXPORT OXTTypeInfoRef kOXTCanvasPathPointListFormatErrorTypeInfo;
extern OXT_DLLEXPORT OXTTypeInfoRef kOXTCanvasSVGPathParseErrorTypeInfo;

}

////////////////////////////////////////////////////////////////////////////////

bool OXTCanvasRectangleCreateWithOXTGRectangle(const OXTGRectangle &p_rect, OXTCanvasRectangleRef &r_rectangle);
void OXTCanvasRectangleGetOXTGRectangle(OXTCanvasRectangleRef p_rectangle, OXTGRectangle &r_rect);

bool OXTCanvasPointCreateWithOXTGPoint(const OXTGPoint &p_point, OXTCanvasPointRef &r_point);
void OXTCanvasPointGetOXTGPoint(OXTCanvasPointRef p_point, OXTGPoint &r_point);

bool OXTCanvasColorCreateWithRGBA(OXTCanvasFloat red, OXTCanvasFloat green, OXTCanvasFloat blue, OXTCanvasFloat alpha, OXTCanvasColorRef &r_color);

bool OXTCanvasTransformCreateWithOXTGAffineTransform(const OXTGAffineTransform &p_transform, OXTCanvasTransformRef &r_transform);

bool OXTCanvasImageCreateWithImageRep(OXTImageRep *p_rep, OXTCanvasImageRef &r_image);
OXTImageRep *OXTCanvasImageGetImageRep(OXTCanvasImageRef p_image);

bool OXTCanvasSolidPaintCreateWithColor(OXTCanvasColorRef p_color, OXTCanvasSolidPaintRef &r_paint);
bool OXTCanvasPatternCreateWithImage(OXTCanvasImageRef p_image, OXTCanvasTransformRef p_transform, OXTCanvasPatternRef &r_pattern);
bool OXTCanvasGradientStopCreate(OXTCanvasFloat p_offset, OXTCanvasColorRef p_color, OXTCanvasGradientStopRef &r_stop);
bool OXTCanvasGradientCreateWithRamp(integer_t p_type, OXTProperListRef p_ramp, OXTCanvasGradientRef &r_gradient);

bool OXTCanvasPathCreateWithOXTGPath(OXTGPathRef p_path, OXTCanvasPathRef &r_path);
OXTGPathRef OXTCanvasPathGetOXTGPath(OXTCanvasPathRef p_path);

bool OXTCanvasEffectCreateWithPropertyArray(integer_t p_type, OXTArrayRef p_properties, OXTCanvasEffectRef &r_effect);

bool OXTCanvasFontCreateWithOXTFont(OXTFontRef p_font, OXTCanvasFontRef &r_font);
OXTFontRef OXTCanvasFontGetOXTFont(OXTCanvasFontRef p_font);
bool OXTCanvasFontGetDefault(OXTFontRef &r_font);

extern "C" OXT_DLLEXPORT bool OXTCanvasCreate(OXTGContextRef p_context, OXTCanvasRef &r_canvas);

////////////////////////////////////////////////////////////////////////////////

// Rectangle

// Constructors
extern "C" OXT_DLLEXPORT void OXTCanvasRectangleMakeWithLTRB(OXTCanvasFloat p_left, OXTCanvasFloat p_top, OXTCanvasFloat p_right, OXTCanvasFloat p_bottom, OXTCanvasRectangleRef &r_rect);
extern "C" OXT_DLLEXPORT void OXTCanvasRectangleMakeWithList(OXTProperListRef p_list, OXTCanvasRectangleRef &r_point);

// Properties
extern "C" OXT_DLLEXPORT void OXTCanvasRectangleGetLeft(OXTCanvasRectangleRef p_rect, OXTCanvasFloat &r_left);
extern "C" OXT_DLLEXPORT void OXTCanvasRectangleSetLeft(OXTCanvasFloat p_left, OXTCanvasRectangleRef &x_rect);
extern "C" OXT_DLLEXPORT void OXTCanvasRectangleGetTop(OXTCanvasRectangleRef p_rect, OXTCanvasFloat &r_top);
extern "C" OXT_DLLEXPORT void OXTCanvasRectangleSetTop(OXTCanvasFloat p_top, OXTCanvasRectangleRef &x_rect);
extern "C" OXT_DLLEXPORT void OXTCanvasRectangleGetRight(OXTCanvasRectangleRef p_rect, OXTCanvasFloat &r_right);
extern "C" OXT_DLLEXPORT void OXTCanvasRectangleSetRight(OXTCanvasFloat p_right, OXTCanvasRectangleRef &x_rect);
extern "C" OXT_DLLEXPORT void OXTCanvasRectangleGetBottom(OXTCanvasRectangleRef p_rect, OXTCanvasFloat &r_bottom);
extern "C" OXT_DLLEXPORT void OXTCanvasRectangleSetBottom(OXTCanvasFloat p_bottom, OXTCanvasRectangleRef &x_rect);
extern "C" OXT_DLLEXPORT void OXTCanvasRectangleGetWidth(OXTCanvasRectangleRef p_rect, OXTCanvasFloat &r_width);
extern "C" OXT_DLLEXPORT void OXTCanvasRectangleSetWidth(OXTCanvasFloat p_width, OXTCanvasRectangleRef &x_rect);
extern "C" OXT_DLLEXPORT void OXTCanvasRectangleGetHeight(OXTCanvasRectangleRef p_rect, OXTCanvasFloat &r_height);
extern "C" OXT_DLLEXPORT void OXTCanvasRectangleSetHeight(OXTCanvasFloat p_height, OXTCanvasRectangleRef &x_rect);

//////////

// Point

// Constructors
extern "C" OXT_DLLEXPORT void OXTCanvasPointMake(OXTCanvasFloat p_x, OXTCanvasFloat p_y, OXTCanvasPointRef &r_point);
extern "C" OXT_DLLEXPORT void OXTCanvasPointMakeWithList(OXTProperListRef p_list, OXTCanvasPointRef &r_list);

// Properties
extern "C" OXT_DLLEXPORT void OXTCanvasPointGetX(OXTCanvasPointRef p_point, OXTCanvasFloat &r_x);
extern "C" OXT_DLLEXPORT void OXTCanvasPointSetX(OXTCanvasFloat p_x, OXTCanvasPointRef &x_point);
extern "C" OXT_DLLEXPORT void OXTCanvasPointGetY(OXTCanvasPointRef p_point, OXTCanvasFloat &r_y);
extern "C" OXT_DLLEXPORT void OXTCanvasPointSetY(OXTCanvasFloat p_y, OXTCanvasPointRef &x_point);

//////////

// Color

// Constructors
extern "C" OXT_DLLEXPORT void OXTCanvasColorMakeRGBA(OXTCanvasFloat p_red, OXTCanvasFloat p_green, OXTCanvasFloat p_blue, OXTCanvasFloat p_alpha, OXTCanvasColorRef &r_color);
extern "C" OXT_DLLEXPORT void OXTCanvasColorMakeWithList(OXTProperListRef p_list, OXTCanvasColorRef &r_color);

// Properties
extern "C" OXT_DLLEXPORT void OXTCanvasColorGetRed(OXTCanvasColorRef p_color, OXTCanvasFloat &r_red);
extern "C" OXT_DLLEXPORT void OXTCanvasColorSetRed(OXTCanvasFloat p_red, OXTCanvasColorRef &x_color);
extern "C" OXT_DLLEXPORT void OXTCanvasColorGetGreen(OXTCanvasColorRef p_color, OXTCanvasFloat &r_green);
extern "C" OXT_DLLEXPORT void OXTCanvasColorSetGreen(OXTCanvasFloat p_green, OXTCanvasColorRef &x_color);
extern "C" OXT_DLLEXPORT void OXTCanvasColorGetBlue(OXTCanvasColorRef p_color, OXTCanvasFloat &r_blue);
extern "C" OXT_DLLEXPORT void OXTCanvasColorSetBlue(OXTCanvasFloat p_blue, OXTCanvasColorRef &x_color);
extern "C" OXT_DLLEXPORT void OXTCanvasColorGetAlpha(OXTCanvasColorRef p_color, OXTCanvasFloat &r_alpha);
extern "C" OXT_DLLEXPORT void OXTCanvasColorSetAlpha(OXTCanvasFloat p_alpha, OXTCanvasColorRef &x_color);

//////////

// Transform

// Constructors
extern "C" OXT_DLLEXPORT void OXTCanvasTransformMakeIdentity(OXTCanvasTransformRef &r_transform);
extern "C" OXT_DLLEXPORT void OXTCanvasTransformMakeScale(OXTCanvasFloat p_xscale, OXTCanvasFloat p_yscale, OXTCanvasTransformRef &r_transform);
extern "C" OXT_DLLEXPORT void OXTCanvasTransformMakeScaleWithList(OXTProperListRef p_list, OXTCanvasTransformRef &r_transform);
extern "C" OXT_DLLEXPORT void OXTCanvasTransformMakeRotation(OXTCanvasFloat p_angle, OXTCanvasTransformRef &r_transform);
extern "C" OXT_DLLEXPORT void OXTCanvasTransformMakeTranslation(OXTCanvasFloat p_x, OXTCanvasFloat p_y, OXTCanvasTransformRef &r_transform);
extern "C" OXT_DLLEXPORT void OXTCanvasTransformMakeTranslationWithList(OXTProperListRef p_list, OXTCanvasTransformRef &r_transform);
extern "C" OXT_DLLEXPORT void OXTCanvasTransformMakeSkew(OXTCanvasFloat p_x, OXTCanvasFloat p_y, OXTCanvasTransformRef &r_transform);
extern "C" OXT_DLLEXPORT void OXTCanvasTransformMakeSkewWithList(OXTProperListRef p_list, OXTCanvasTransformRef &r_transform);
extern "C" OXT_DLLEXPORT void OXTCanvasTransformMakeWithMatrixAsList(OXTProperListRef p_matrix, OXTCanvasTransformRef &r_transform);
extern "C" OXT_DLLEXPORT void OXTCanvasTransformMakeWithMatrixValues(OXTCanvasFloat p_a, OXTCanvasFloat p_b, OXTCanvasFloat p_c, OXTCanvasFloat p_d, OXTCanvasFloat p_tx, OXTCanvasFloat p_ty, OXTCanvasTransformRef &r_transform);

// Properties
extern "C" OXT_DLLEXPORT void OXTCanvasTransformGetMatrixAsList(OXTCanvasTransformRef p_transform, OXTProperListRef &r_matrix);
extern "C" OXT_DLLEXPORT void OXTCanvasTransformSetMatrixAsList(OXTProperListRef p_matrix, OXTCanvasTransformRef &x_transform);
extern "C" OXT_DLLEXPORT void OXTCanvasTransformGetInverse(OXTCanvasTransformRef p_transform, OXTCanvasTransformRef &r_transform);
// T = Tscale * Trotate * Tskew * Ttranslate
extern "C" OXT_DLLEXPORT void OXTCanvasTransformGetScaleAsList(OXTCanvasTransformRef p_transform, OXTProperListRef &r_scale);
extern "C" OXT_DLLEXPORT void OXTCanvasTransformSetScaleAsList(OXTProperListRef p_scale, OXTCanvasTransformRef &x_transform);
extern "C" OXT_DLLEXPORT void OXTCanvasTransformGetRotation(OXTCanvasTransformRef p_transform, OXTCanvasFloat &r_rotation);
extern "C" OXT_DLLEXPORT void OXTCanvasTransformSetRotation(OXTCanvasFloat p_rotation, OXTCanvasTransformRef &x_transform);
extern "C" OXT_DLLEXPORT void OXTCanvasTransformGetSkewAsList(OXTCanvasTransformRef p_transform, OXTProperListRef &r_skew);
extern "C" OXT_DLLEXPORT void OXTCanvasTransformSetSkewAsList(OXTProperListRef p_skew, OXTCanvasTransformRef &x_transform);
extern "C" OXT_DLLEXPORT void OXTCanvasTransformGetTranslationAsList(OXTCanvasTransformRef p_transform, OXTProperListRef &r_translation);
extern "C" OXT_DLLEXPORT void OXTCanvasTransformSetTranslationAsList(OXTProperListRef p_translation, OXTCanvasTransformRef &x_transform);

// Operations
extern "C" OXT_DLLEXPORT void OXTCanvasTransformConcat(OXTCanvasTransformRef &x_transform_a, OXTCanvasTransformRef p_transform_b);
extern "C" OXT_DLLEXPORT void OXTCanvasTransformScale(OXTCanvasTransformRef &x_transform, OXTCanvasFloat p_x_scale, OXTCanvasFloat p_y_scale);
extern "C" OXT_DLLEXPORT void OXTCanvasTransformScaleWithList(OXTCanvasTransformRef &x_transform, OXTProperListRef p_list);
extern "C" OXT_DLLEXPORT void OXTCanvasTransformRotate(OXTCanvasTransformRef &x_transform, OXTCanvasFloat p_rotation);
extern "C" OXT_DLLEXPORT void OXTCanvasTransformTranslate(OXTCanvasTransformRef &x_transform, OXTCanvasFloat p_dx, OXTCanvasFloat p_dy);
extern "C" OXT_DLLEXPORT void OXTCanvasTransformTranslateWithList(OXTCanvasTransformRef &x_transform, OXTProperListRef p_list);
extern "C" OXT_DLLEXPORT void OXTCanvasTransformSkew(OXTCanvasTransformRef &x_transform, OXTCanvasFloat p_x_skew, OXTCanvasFloat p_y_skew);
extern "C" OXT_DLLEXPORT void OXTCanvasTransformSkewWithList(OXTCanvasTransformRef &x_transform, OXTProperListRef p_list);
extern "C" OXT_DLLEXPORT void OXTCanvasTransformMultiply(OXTCanvasTransformRef p_left, OXTCanvasTransformRef p_right, OXTCanvasTransformRef &r_transform);

//////////

// Image

// Constructors
extern "C" OXT_DLLEXPORT void OXTCanvasImageMakeWithPath(OXTStringRef p_path, OXTCanvasImageRef &x_image);
extern "C" OXT_DLLEXPORT void OXTCanvasImageMakeWithData(OXTDataRef p_data, OXTCanvasImageRef &x_image);
extern "C" OXT_DLLEXPORT void OXTCanvasImageMakeWithPixels(integer_t p_width, integer_t p_height, OXTDataRef p_pixels, OXTCanvasImageRef &x_image);
extern "C" OXT_DLLEXPORT void OXTCanvasImageMakeWithPixelsInFormat(integer_t p_width, integer_t p_height, OXTDataRef p_pixels, OXTGPixelFormat p_format, OXTCanvasImageRef &x_image);
extern "C" OXT_DLLEXPORT void OXTCanvasImageMakeWithPixelsWithSizeAsList(OXTProperListRef p_size, OXTDataRef p_pixels, OXTCanvasImageRef &x_image);
extern "C" OXT_DLLEXPORT void OXTCanvasImageMakeWithResourceFile(OXTStringRef p_resource, OXTCanvasImageRef &r_image);

// Properties
extern "C" OXT_DLLEXPORT void OXTCanvasImageGetWidth(OXTCanvasImageRef p_image, uint32_t &r_width);
extern "C" OXT_DLLEXPORT void OXTCanvasImageGetHeight(OXTCanvasImageRef p_image, uint32_t &r_height);
extern "C" OXT_DLLEXPORT void OXTCanvasImageGetMetadata(OXTCanvasImageRef p_image, OXTArrayRef &r_metadata);
extern "C" OXT_DLLEXPORT void OXTCanvasImageGetDensity(OXTCanvasImageRef p_image, double &r_density);
extern "C" OXT_DLLEXPORT void OXTCanvasImageGetPixels(OXTCanvasImageRef p_image, OXTDataRef &r_pixels);

// TODO - Implement image operations
//void OXTCanvasImageTransform(OXTCanvasImage &x_image, const OXTCanvasTransform &p_transform);
//void OXTCanvasImageScale(OXTCanvasImage &x_image, OXTCanvasFloat p_x_scale, OXTCanvasFloat p_y_scale);
//void OXTCanvasImageRotate(OXTCanvasImage &x_image, OXTCanvasFloat p_angle);
//void OXTCanvasImageCrop(OXTCanvasImage &x_image, const OXTCanvasRectangle &p_rect);

//////////

// Solid Paint

// Constructors
extern "C" OXT_DLLEXPORT void OXTCanvasSolidPaintMakeWithColor(OXTCanvasColorRef p_color, OXTCanvasSolidPaintRef &r_paint);

// Properties
extern "C" OXT_DLLEXPORT void OXTCanvasSolidPaintGetColor(OXTCanvasSolidPaintRef p_paint, OXTCanvasColorRef &r_color);
extern "C" OXT_DLLEXPORT void OXTCanvasSolidPaintSetColor(OXTCanvasColorRef p_color, OXTCanvasSolidPaintRef &x_paint);

//////////

// Pattern

// Constructors
extern "C" OXT_DLLEXPORT void OXTCanvasPatternMakeWithImage(OXTCanvasImageRef p_image, OXTCanvasPatternRef &r_pattern);
extern "C" OXT_DLLEXPORT void OXTCanvasPatternMakeWithTransformedImage(OXTCanvasImageRef p_image, OXTCanvasTransformRef p_transform, OXTCanvasPatternRef &r_pattern);
extern "C" OXT_DLLEXPORT void OXTCanvasPatternMakeWithScaledImage(OXTCanvasImageRef p_image, OXTCanvasFloat p_xscale, OXTCanvasFloat p_yscale, OXTCanvasPatternRef &r_pattern);
extern "C" OXT_DLLEXPORT void OXTCanvasPatternMakeWithImageScaledWithList(OXTCanvasImageRef p_image, OXTProperListRef p_list, OXTCanvasPatternRef &r_pattern);
extern "C" OXT_DLLEXPORT void OXTCanvasPatternMakeWithRotatedImage(OXTCanvasImageRef p_image, OXTCanvasFloat p_angle, OXTCanvasPatternRef &r_pattern);
extern "C" OXT_DLLEXPORT void OXTCanvasPatternMakeWithTranslatedImage(OXTCanvasImageRef p_image, OXTCanvasFloat p_x, OXTCanvasFloat p_y, OXTCanvasPatternRef &r_pattern);
extern "C" OXT_DLLEXPORT void OXTCanvasPatternMakeWithImageTranslatedWithList(OXTCanvasImageRef p_image, OXTProperListRef p_list, OXTCanvasPatternRef &r_pattern);

// Properties
extern "C" OXT_DLLEXPORT void OXTCanvasPatternGetImage(OXTCanvasPatternRef p_pattern, OXTCanvasImageRef &r_image);
extern "C" OXT_DLLEXPORT void OXTCanvasPatternSetImage(OXTCanvasImageRef p_image, OXTCanvasPatternRef &x_pattern);
extern "C" OXT_DLLEXPORT void OXTCanvasPatternGetTransform(OXTCanvasPatternRef p_pattern, OXTCanvasTransformRef &r_transform);
extern "C" OXT_DLLEXPORT void OXTCanvasPatternSetTransform(OXTCanvasTransformRef p_transform, OXTCanvasPatternRef &x_pattern);

// Operations
extern "C" OXT_DLLEXPORT void OXTCanvasPatternTransform(OXTCanvasPatternRef &x_pattern, OXTCanvasTransformRef p_transform);
extern "C" OXT_DLLEXPORT void OXTCanvasPatternScale(OXTCanvasPatternRef &x_pattern, OXTCanvasFloat p_xscale, OXTCanvasFloat p_yscale);
extern "C" OXT_DLLEXPORT void OXTCanvasPatternScaleWithList(OXTCanvasPatternRef &x_pattern, OXTProperListRef p_scale);
extern "C" OXT_DLLEXPORT void OXTCanvasPatternRotate(OXTCanvasPatternRef &x_pattern, OXTCanvasFloat p_angle);
extern "C" OXT_DLLEXPORT void OXTCanvasPatternTranslate(OXTCanvasPatternRef &x_pattern, OXTCanvasFloat p_x, OXTCanvasFloat p_y);
extern "C" OXT_DLLEXPORT void OXTCanvasPatternTranslateWithList(OXTCanvasPatternRef &x_pattern, OXTProperListRef p_translation);
// TODO - add skew?"

//////////

// Gradient Stop

// Constructors
extern "C" OXT_DLLEXPORT void OXTCanvasGradientStopMake(OXTCanvasFloat p_offset, OXTCanvasColorRef p_color, OXTCanvasGradientStopRef &r_stop);

// Properties
extern "C" OXT_DLLEXPORT void OXTCanvasGradientStopGetOffset(OXTCanvasGradientStopRef p_stop, OXTCanvasFloat &r_offset);
extern "C" OXT_DLLEXPORT void OXTCanvasGradientStopSetOffset(OXTCanvasFloat p_offset, OXTCanvasGradientStopRef &x_stop);
extern "C" OXT_DLLEXPORT void OXTCanvasGradientStopGetColor(OXTCanvasGradientStopRef p_stop, OXTCanvasColorRef &r_color);
extern "C" OXT_DLLEXPORT void OXTCanvasGradientStopSetColor(OXTCanvasColorRef p_color, OXTCanvasGradientStopRef &x_stop);

// Gradient

extern "C" OXT_DLLEXPORT void OXTCanvasGradientEvaluateType(integer_t p_type, integer_t& r_type);

// Constructors
extern "C" OXT_DLLEXPORT void OXTCanvasGradientMakeWithRamp(integer_t p_type, OXTProperListRef p_ramp, OXTCanvasGradientRef &r_gradient);

// Properties
extern "C" OXT_DLLEXPORT void OXTCanvasGradientGetRamp(OXTCanvasGradientRef p_gradient, OXTProperListRef &r_ramp);
extern "C" OXT_DLLEXPORT void OXTCanvasGradientSetRamp(OXTProperListRef p_ramp, OXTCanvasGradientRef &x_gradient);
extern "C" OXT_DLLEXPORT void OXTCanvasGradientGetTypeAsString(OXTCanvasGradientRef p_gradient, OXTStringRef &r_string);
extern "C" OXT_DLLEXPORT void OXTCanvasGradientSetTypeAsString(OXTStringRef p_string, OXTCanvasGradientRef &x_gradient);
extern "C" OXT_DLLEXPORT void OXTCanvasGradientGetRepeat(OXTCanvasGradientRef p_gradient, integer_t &r_repeat);
extern "C" OXT_DLLEXPORT void OXTCanvasGradientSetRepeat(integer_t p_repeat, OXTCanvasGradientRef &x_gradient);
extern "C" OXT_DLLEXPORT void OXTCanvasGradientGetWrap(OXTCanvasGradientRef p_gradient, bool &r_wrap);
extern "C" OXT_DLLEXPORT void OXTCanvasGradientSetWrap(bool p_wrap, OXTCanvasGradientRef &x_gradient);
extern "C" OXT_DLLEXPORT void OXTCanvasGradientGetMirror(OXTCanvasGradientRef p_gradient, bool &r_mirror);
extern "C" OXT_DLLEXPORT void OXTCanvasGradientSetMirror(bool p_mirror, OXTCanvasGradientRef &x_gradient);
extern "C" OXT_DLLEXPORT void OXTCanvasGradientGetFrom(OXTCanvasGradientRef p_gradient, OXTCanvasPointRef &r_from);
extern "C" OXT_DLLEXPORT void OXTCanvasGradientSetFrom(OXTCanvasPointRef p_from, OXTCanvasGradientRef &x_gradient);
extern "C" OXT_DLLEXPORT void OXTCanvasGradientGetTo(OXTCanvasGradientRef p_gradient, OXTCanvasPointRef &r_to);
extern "C" OXT_DLLEXPORT void OXTCanvasGradientSetTo(OXTCanvasPointRef p_to, OXTCanvasGradientRef &x_gradient);
extern "C" OXT_DLLEXPORT void OXTCanvasGradientGetVia(OXTCanvasGradientRef p_gradient, OXTCanvasPointRef &r_via);
extern "C" OXT_DLLEXPORT void OXTCanvasGradientSetVia(OXTCanvasPointRef p_via, OXTCanvasGradientRef &x_gradient);
extern "C" OXT_DLLEXPORT void OXTCanvasGradientGetTransform(OXTCanvasGradientRef p_gradient, OXTCanvasTransformRef &r_transform);
extern "C" OXT_DLLEXPORT void OXTCanvasGradientSetTransform(OXTCanvasTransformRef p_transform, OXTCanvasGradientRef &x_gradient);

// Operators
extern "C" OXT_DLLEXPORT void OXTCanvasGradientAddStop(OXTCanvasGradientStopRef p_stop, OXTCanvasGradientRef &x_gradient);
extern "C" OXT_DLLEXPORT void OXTCanvasGradientTransform(OXTCanvasGradientRef &x_gradient, OXTCanvasTransformRef p_transform);
extern "C" OXT_DLLEXPORT void OXTCanvasGradientScale(OXTCanvasGradientRef &x_gradient, OXTCanvasFloat p_xscale, OXTCanvasFloat p_yscale);
extern "C" OXT_DLLEXPORT void OXTCanvasGradientScaleWithList(OXTCanvasGradientRef &x_gradient, OXTProperListRef p_scale);
extern "C" OXT_DLLEXPORT void OXTCanvasGradientRotate(OXTCanvasGradientRef &x_gradient, OXTCanvasFloat p_angle);
extern "C" OXT_DLLEXPORT void OXTCanvasGradientTranslate(OXTCanvasGradientRef &x_gradient, OXTCanvasFloat p_x, OXTCanvasFloat p_y);
extern "C" OXT_DLLEXPORT void OXTCanvasGradientTranslateWithList(OXTCanvasGradientRef &x_gradient, OXTProperListRef p_translation);

//////////

// Path

// Constructors
extern "C" OXT_DLLEXPORT void OXTCanvasPathMakeEmpty(OXTCanvasPathRef &r_path);
extern "C" OXT_DLLEXPORT void OXTCanvasPathMakeWithInstructionsAsString(OXTStringRef p_instructions, OXTCanvasPathRef &r_path);
extern "C" OXT_DLLEXPORT void OXTCanvasPathMakeWithRectangle(OXTCanvasRectangleRef p_rect, OXTCanvasPathRef &r_path);
extern "C" OXT_DLLEXPORT void OXTCanvasPathMakeWithRoundedRectangle(OXTCanvasRectangleRef p_rect, OXTCanvasFloat p_radius, OXTCanvasPathRef &r_path);
extern "C" OXT_DLLEXPORT void OXTCanvasPathMakeWithRoundedRectangleWithRadii(OXTCanvasRectangleRef p_rect, OXTCanvasFloat p_x_radius, OXTCanvasFloat p_y_radius, OXTCanvasPathRef &r_path);
extern "C" OXT_DLLEXPORT void OXTCanvasPathMakeWithRoundedRectangleWithRadiiAsList(OXTCanvasRectangleRef p_rect, OXTProperListRef p_radii, OXTCanvasPathRef &r_path);
extern "C" OXT_DLLEXPORT void OXTCanvasPathMakeWithRectangle(OXTCanvasRectangleRef p_rect, OXTCanvasPathRef &r_path);
extern "C" OXT_DLLEXPORT void OXTCanvasPathMakeWithEllipse(OXTCanvasPointRef p_center, OXTCanvasFloat p_radius_x, OXTCanvasFloat p_radius_y, OXTCanvasPathRef &r_path);
extern "C" OXT_DLLEXPORT void OXTCanvasPathMakeWithEllipseWithRadiiAsList(OXTCanvasPointRef p_center, OXTProperListRef p_radii, OXTCanvasPathRef &r_path);
extern "C" OXT_DLLEXPORT void OXTCanvasPathMakeWithCircle(OXTCanvasPointRef p_center, OXTCanvasFloat p_radius, OXTCanvasPathRef &r_path);
extern "C" OXT_DLLEXPORT void OXTCanvasPathMakeWithLine(OXTCanvasPointRef p_start, OXTCanvasPointRef p_end, OXTCanvasPathRef &r_path);
extern "C" OXT_DLLEXPORT void OXTCanvasPathMakeWithPoints(bool p_close, OXTProperListRef p_points, OXTCanvasPathRef &r_path);
extern "C" OXT_DLLEXPORT void OXTCanvasPathMakeWithArcWithRadius(OXTCanvasPointRef p_center, OXTCanvasFloat p_radius, OXTCanvasFloat p_start_angle, OXTCanvasFloat p_end_angle, OXTCanvasPathRef &r_path);
extern "C" OXT_DLLEXPORT void OXTCanvasPathMakeWithArcWithRadiiAsList(OXTCanvasPointRef p_center, OXTProperListRef p_radii, OXTCanvasFloat p_start_angle, OXTCanvasFloat p_end_angle, OXTCanvasPathRef &r_path);
extern "C" OXT_DLLEXPORT void OXTCanvasPathMakeWithSectorWithRadius(OXTCanvasPointRef p_center, OXTCanvasFloat p_radius, OXTCanvasFloat p_start_angle, OXTCanvasFloat p_end_angle, OXTCanvasPathRef &r_path);
extern "C" OXT_DLLEXPORT void OXTCanvasPathMakeWithSectorWithRadiiAsList(OXTCanvasPointRef p_center, OXTProperListRef p_radii, OXTCanvasFloat p_start_angle, OXTCanvasFloat p_end_angle, OXTCanvasPathRef &r_path);
extern "C" OXT_DLLEXPORT void OXTCanvasPathMakeWithSegmentWithRadius(OXTCanvasPointRef p_center, OXTCanvasFloat p_radius, OXTCanvasFloat p_start_angle, OXTCanvasFloat p_end_angle, OXTCanvasPathRef &r_path);
extern "C" OXT_DLLEXPORT void OXTCanvasPathMakeWithSegmentWithRadiiAsList(OXTCanvasPointRef p_center, OXTProperListRef p_radii, OXTCanvasFloat p_start_angle, OXTCanvasFloat p_end_angle, OXTCanvasPathRef &r_path);

// Properties
extern "C" OXT_DLLEXPORT void OXTCanvasPathGetSubpaths(integer_t p_start, integer_t p_end, OXTCanvasPathRef p_path, OXTCanvasPathRef &r_subpaths);
extern "C" OXT_DLLEXPORT void OXTCanvasPathGetSubpath(integer_t p_index, OXTCanvasPathRef p_path, OXTCanvasPathRef &r_subpaths);
extern "C" OXT_DLLEXPORT void OXTCanvasPathGetBoundingBox(OXTCanvasPathRef p_path, OXTCanvasRectangleRef &r_bounds);
extern "C" OXT_DLLEXPORT void OXTCanvasPathGetInstructionsAsString(OXTCanvasPathRef p_path, OXTStringRef &r_instruction_string);

// Operations
extern "C" OXT_DLLEXPORT void OXTCanvasPathTransform(OXTCanvasPathRef &x_path, OXTCanvasTransformRef p_transform);
extern "C" OXT_DLLEXPORT void OXTCanvasPathScale(OXTCanvasPathRef &x_path, OXTCanvasFloat p_xscale, OXTCanvasFloat p_yscale);
extern "C" OXT_DLLEXPORT void OXTCanvasPathScaleWithList(OXTCanvasPathRef &x_path, OXTProperListRef p_scale);
extern "C" OXT_DLLEXPORT void OXTCanvasPathRotate(OXTCanvasPathRef &x_path, OXTCanvasFloat p_angle);
extern "C" OXT_DLLEXPORT void OXTCanvasPathTranslate(OXTCanvasPathRef &x_path, OXTCanvasFloat p_x, OXTCanvasFloat p_y);
extern "C" OXT_DLLEXPORT void OXTCanvasPathTranslateWithList(OXTCanvasPathRef &x_path, OXTProperListRef p_translation);
extern "C" OXT_DLLEXPORT void OXTCanvasPathAddPath(OXTCanvasPathRef p_source, OXTCanvasPathRef &x_dest);
extern "C" OXT_DLLEXPORT void OXTCanvasPathMoveTo(OXTCanvasPointRef p_point, OXTCanvasPathRef &x_path);
extern "C" OXT_DLLEXPORT void OXTCanvasPathLineTo(OXTCanvasPointRef p_point, OXTCanvasPathRef &x_path);
extern "C" OXT_DLLEXPORT void OXTCanvasPathCurveThroughPoint(OXTCanvasPointRef p_through, OXTCanvasPointRef p_to, OXTCanvasPathRef &x_path);
extern "C" OXT_DLLEXPORT void OXTCanvasPathCurveThroughPoints(OXTCanvasPointRef p_through_a, OXTCanvasPointRef p_through_b, OXTCanvasPointRef p_to, OXTCanvasPathRef &x_path);
extern "C" OXT_DLLEXPORT void OXTCanvasPathClosePath(OXTCanvasPathRef &x_path);

extern "C" OXT_DLLEXPORT void OXTCanvasPathArcTo(OXTCanvasPointRef p_tangent, OXTCanvasPointRef p_to, OXTCanvasFloat p_radius, OXTCanvasPathRef &x_path);
extern "C" OXT_DLLEXPORT void OXTCanvasPathEllipticArcToWithFlagsWithRadiiAsList(OXTCanvasPointRef p_to, OXTProperListRef p_radii, OXTCanvasFloat p_rotation, bool p_largest, bool p_clockwise, OXTCanvasPathRef &x_path);
extern "C" OXT_DLLEXPORT void OXTCanvasPathEllipticArcToWithRadiiAsList(OXTCanvasPointRef p_to, OXTProperListRef p_radii, OXTCanvasFloat p_rotation, OXTCanvasPathRef &x_path);

//////////

// Effect

extern "C" OXT_DLLEXPORT void OXTCanvasEffectEvaluateType(integer_t p_type, integer_t &r_type);

// Constructors
extern "C" OXT_DLLEXPORT void OXTCanvasEffectMake(integer_t p_type, OXTCanvasEffectRef &r_effect);
extern "C" OXT_DLLEXPORT void OXTCanvasEffectMakeWithPropertyArray(integer_t p_type, OXTArrayRef p_properties, OXTCanvasEffectRef &r_effect);

// Properties
extern "C" OXT_DLLEXPORT void OXTCanvasEffectGetTypeAsString(OXTCanvasEffectRef p_effect, OXTStringRef &r_type);
extern "C" OXT_DLLEXPORT void OXTCanvasEffectGetColor(OXTCanvasEffectRef p_effect, OXTCanvasColorRef &r_color);
extern "C" OXT_DLLEXPORT void OXTCanvasEffectSetColor(OXTCanvasColorRef p_color, OXTCanvasEffectRef &x_effect);
extern "C" OXT_DLLEXPORT void OXTCanvasEffectGetBlendModeAsString(OXTCanvasEffectRef p_effect, OXTStringRef &r_blend_mode);
extern "C" OXT_DLLEXPORT void OXTCanvasEffectSetBlendModeAsString(OXTStringRef p_blend_mode, OXTCanvasEffectRef &x_effect);
extern "C" OXT_DLLEXPORT void OXTCanvasEffectGetOpacity(OXTCanvasEffectRef p_effect, OXTCanvasFloat &r_opacity);
extern "C" OXT_DLLEXPORT void OXTCanvasEffectSetOpacity(OXTCanvasFloat p_opacity, OXTCanvasEffectRef &x_effect);
extern "C" OXT_DLLEXPORT void OXTCanvasEffectGetSize(OXTCanvasEffectRef p_effect, OXTCanvasFloat &r_size);
extern "C" OXT_DLLEXPORT void OXTCanvasEffectSetSize(OXTCanvasFloat p_size, OXTCanvasEffectRef &x_effect);
extern "C" OXT_DLLEXPORT void OXTCanvasEffectGetSpread(OXTCanvasEffectRef p_effect, OXTCanvasFloat &r_spread);
extern "C" OXT_DLLEXPORT void OXTCanvasEffectSetSpread(OXTCanvasFloat p_spread, OXTCanvasEffectRef &x_effect);
extern "C" OXT_DLLEXPORT void OXTCanvasEffectGetDistance(OXTCanvasEffectRef p_effect, OXTCanvasFloat &r_distance);
extern "C" OXT_DLLEXPORT void OXTCanvasEffectSetDistance(OXTCanvasFloat p_distance, OXTCanvasEffectRef &x_effect);
extern "C" OXT_DLLEXPORT void OXTCanvasEffectGetAngle(OXTCanvasEffectRef p_effect, OXTCanvasFloat &r_angle);
extern "C" OXT_DLLEXPORT void OXTCanvasEffectSetAngle(OXTCanvasFloat p_angle, OXTCanvasEffectRef &x_effect);
extern "C" OXT_DLLEXPORT void OXTCanvasEffectGetKnockOut(OXTCanvasEffectRef p_effect, bool &r_knockout);
extern "C" OXT_DLLEXPORT void OXTCanvasEffectSetKnockOut(bool p_knockout, OXTCanvasEffectRef &x_effect);
extern "C" OXT_DLLEXPORT void OXTCanvasEffectGetSourceAsString(OXTCanvasEffectRef p_effect, OXTStringRef &r_source);
extern "C" OXT_DLLEXPORT void OXTCanvasEffectSetSourceAsString(OXTStringRef p_source, OXTCanvasEffectRef &x_effect);

//////////

// Font

// Constructors
extern "C" OXT_DLLEXPORT void OXTCanvasFontMake(OXTStringRef p_name, OXTCanvasFontRef &r_font);
extern "C" OXT_DLLEXPORT void OXTCanvasFontMakeWithStyle(OXTStringRef p_name, bool p_bold, bool p_italic, OXTCanvasFontRef &r_font);
extern "C" OXT_DLLEXPORT void OXTCanvasFontMakeWithSize(OXTStringRef p_name, bool p_bold, bool p_italic, integer_t p_size, OXTCanvasFontRef &r_font);

// Properties
extern "C" OXT_DLLEXPORT void OXTCanvasFontGetName(OXTCanvasFontRef p_font, OXTStringRef &r_name);
extern "C" OXT_DLLEXPORT void OXTCanvasFontSetName(OXTStringRef p_name, OXTCanvasFontRef &x_font);
extern "C" OXT_DLLEXPORT void OXTCanvasFontGetBold(OXTCanvasFontRef p_font, bool &r_bold);
extern "C" OXT_DLLEXPORT void OXTCanvasFontSetBold(bool p_bold, OXTCanvasFontRef &x_font);
extern "C" OXT_DLLEXPORT void OXTCanvasFontGetItalic(OXTCanvasFontRef p_font, bool &r_italic);
extern "C" OXT_DLLEXPORT void OXTCanvasFontSetItalic(bool p_italic, OXTCanvasFontRef &x_font);
extern "C" OXT_DLLEXPORT void OXTCanvasFontGetSize(OXTCanvasFontRef p_font, uinteger_t &r_size);
extern "C" OXT_DLLEXPORT void OXTCanvasFontSetSize(uinteger_t p_size, OXTCanvasFontRef &x_font);
extern "C" OXT_DLLEXPORT void OXTCanvasFontGetHandle(OXTCanvasFontRef p_font, void*& r_handle);

// Operations
extern "C" OXT_DLLEXPORT void OXTCanvasFontMeasureTextTypographicBounds(OXTStringRef p_text, OXTCanvasFontRef p_font, OXTCanvasRectangleRef& r_rect);
extern "C" OXT_DLLEXPORT void OXTCanvasFontMeasureTextTypographicBoundsOnCanvas(OXTStringRef p_text, OXTCanvasRef p_canvas, OXTCanvasRectangleRef& r_rect);
extern "C" OXT_DLLEXPORT void OXTCanvasFontMeasureTextImageBounds(OXTStringRef p_text, OXTCanvasFontRef p_font, OXTCanvasRectangleRef& r_rect);
extern "C" OXT_DLLEXPORT void OXTCanvasFontMeasureTextImageBoundsOnCanvas(OXTStringRef p_text, OXTCanvasRef p_canvas, OXTCanvasRectangleRef& r_rect);

//////////

// Canvas

extern "C" OXT_DLLEXPORT void OXTCanvasAlignmentEvaluate(integer_t p_h_align, integer_t p_v_align, integer_t &r_align);

// Properties
extern "C" OXT_DLLEXPORT void OXTCanvasGetPaint(OXTCanvasRef p_canvas, OXTCanvasPaintRef &r_paint);
extern "C" OXT_DLLEXPORT void OXTCanvasSetPaint(OXTCanvasPaintRef p_paint, OXTCanvasRef p_canvas);
extern "C" OXT_DLLEXPORT void OXTCanvasGetFillRuleAsString(OXTCanvasRef p_canvas, OXTStringRef &r_string);
extern "C" OXT_DLLEXPORT void OXTCanvasSetFillRuleAsString(OXTStringRef p_string, OXTCanvasRef p_canvas);
extern "C" OXT_DLLEXPORT void OXTCanvasGetAntialias(OXTCanvasRef p_canvas, bool &r_antialias);
extern "C" OXT_DLLEXPORT void OXTCanvasSetAntialias(bool p_antialias, OXTCanvasRef p_canvas);
extern "C" OXT_DLLEXPORT void OXTCanvasGetOpacity(OXTCanvasRef p_canvas, OXTCanvasFloat &r_opacity);
extern "C" OXT_DLLEXPORT void OXTCanvasSetOpacity(OXTCanvasFloat p_opacity, OXTCanvasRef p_canvas);
extern "C" OXT_DLLEXPORT void OXTCanvasGetBlendModeAsString(OXTCanvasRef p_canvas, OXTStringRef &r_blend_mode);
extern "C" OXT_DLLEXPORT void OXTCanvasSetBlendModeAsString(OXTStringRef p_blend_mode, OXTCanvasRef p_canvas);
extern "C" OXT_DLLEXPORT void OXTCanvasGetStippled(OXTCanvasRef p_canvas, bool &r_stippled);
extern "C" OXT_DLLEXPORT void OXTCanvasSetStippled(bool p_stippled, OXTCanvasRef p_canvas);
extern "C" OXT_DLLEXPORT void OXTCanvasGetImageResizeQualityAsString(OXTCanvasRef p_canvas, OXTStringRef &r_quality);
extern "C" OXT_DLLEXPORT void OXTCanvasSetImageResizeQualityAsString(OXTStringRef p_quality, OXTCanvasRef p_canvas);
extern "C" OXT_DLLEXPORT void OXTCanvasGetStrokeWidth(OXTCanvasRef p_canvas, OXTGFloat& r_stroke_width);
extern "C" OXT_DLLEXPORT void OXTCanvasSetStrokeWidth(OXTGFloat p_stroke_width, OXTCanvasRef p_canvas);
extern "C" OXT_DLLEXPORT void OXTCanvasGetFont(OXTCanvasRef p_canvas, OXTCanvasFontRef &r_font);
extern "C" OXT_DLLEXPORT void OXTCanvasSetFont(OXTCanvasFontRef p_font, OXTCanvasRef p_canvas);
extern "C" OXT_DLLEXPORT void OXTCanvasGetStrokeWidth(OXTCanvasRef p_canvas, OXTGFloat& r_stroke_width);
extern "C" OXT_DLLEXPORT void OXTCanvasSetStrokeWidth(OXTGFloat p_stroke_width, OXTCanvasRef p_canvas);
extern "C" OXT_DLLEXPORT void OXTCanvasGetFont(OXTCanvasRef p_canvas, OXTCanvasFontRef &r_font);
extern "C" OXT_DLLEXPORT void OXTCanvasSetFont(OXTCanvasFontRef p_font, OXTCanvasRef p_canvas);
extern "C" OXT_DLLEXPORT void OXTCanvasGetJoinStyleAsString(OXTCanvasRef p_canvas, OXTStringRef &r_join_style);
extern "C" OXT_DLLEXPORT void OXTCanvasSetJoinStyleAsString(OXTStringRef p_join_style, OXTCanvasRef p_canvas);
extern "C" OXT_DLLEXPORT void OXTCanvasGetCapStyleAsString(OXTCanvasRef p_canvas, OXTStringRef &r_cap_style);
extern "C" OXT_DLLEXPORT void OXTCanvasSetCapStyleAsString(OXTStringRef p_cap_style, OXTCanvasRef p_canvas);
extern "C" OXT_DLLEXPORT void OXTCanvasGetMiterLimit(OXTCanvasRef p_canvas, OXTCanvasFloat &r_limit);
extern "C" OXT_DLLEXPORT void OXTCanvasSetMiterLimit(OXTCanvasFloat p_limit, OXTCanvasRef p_canvas);
extern "C" OXT_DLLEXPORT void OXTCanvasGetDashes(OXTCanvasRef p_canvas, OXTProperListRef &r_dashes);
extern "C" OXT_DLLEXPORT void OXTCanvasSetDashes(OXTProperListRef p_dashes, OXTCanvasRef p_canvas);
extern "C" OXT_DLLEXPORT void OXTCanvasGetDashPhase(OXTCanvasRef p_canvas, OXTCanvasFloat &r_phase);
extern "C" OXT_DLLEXPORT void OXTCanvasSetDashPhase(OXTCanvasFloat p_phase, OXTCanvasRef p_canvas);
extern "C" OXT_DLLEXPORT void OXTCanvasGetClipBounds(OXTCanvasRef p_canvas, OXTCanvasRectangleRef &r_bounds);

// Operations
extern "C" OXT_DLLEXPORT void OXTCanvasTransform(OXTCanvasRef p_canvas, OXTCanvasTransformRef p_transform);
extern "C" OXT_DLLEXPORT void OXTCanvasScale(OXTCanvasRef p_canvas, OXTCanvasFloat p_scale_x, OXTCanvasFloat p_scale_y);
extern "C" OXT_DLLEXPORT void OXTCanvasScaleWithList(OXTCanvasRef p_canvas, OXTProperListRef p_scale);
extern "C" OXT_DLLEXPORT void OXTCanvasRotate(OXTCanvasRef p_canvas, OXTCanvasFloat p_angle);
extern "C" OXT_DLLEXPORT void OXTCanvasTranslate(OXTCanvasRef p_canvas, OXTCanvasFloat p_x, OXTCanvasFloat p_y);
extern "C" OXT_DLLEXPORT void OXTCanvasTranslateWithList(OXTCanvasRef p_canvas, OXTProperListRef p_translation);
extern "C" OXT_DLLEXPORT void OXTCanvasSaveState(OXTCanvasRef p_canvas);
extern "C" OXT_DLLEXPORT void OXTCanvasRestoreState(OXTCanvasRef p_canvas);
extern "C" OXT_DLLEXPORT void OXTCanvasBeginLayer(OXTCanvasRef p_canvas);
extern "C" OXT_DLLEXPORT void OXTCanvasBeginLayerWithEffect(OXTCanvasEffectRef p_effect, OXTCanvasRef p_canvas);
extern "C" OXT_DLLEXPORT void OXTCanvasBeginEffectOnlyLayerWithEffect(OXTCanvasEffectRef p_effect, OXTCanvasRef p_canvas);
extern "C" OXT_DLLEXPORT void OXTCanvasEndLayer(OXTCanvasRef p_canvas);
extern "C" OXT_DLLEXPORT void OXTCanvasFill(OXTCanvasRef p_canvas);
extern "C" OXT_DLLEXPORT void OXTCanvasFillPath(OXTCanvasPathRef p_path, OXTCanvasRef p_canvas);
extern "C" OXT_DLLEXPORT void OXTCanvasStroke(OXTCanvasRef p_canvas);
extern "C" OXT_DLLEXPORT void OXTCanvasStrokePath(OXTCanvasPathRef p_path, OXTCanvasRef p_canvas);
extern "C" OXT_DLLEXPORT void OXTCanvasClipToRect(OXTCanvasRectangleRef p_rect, OXTCanvasRef p_canvas);
extern "C" OXT_DLLEXPORT void OXTCanvasClipToPath(OXTCanvasPathRef p_path, OXTCanvasRef p_canvas);
extern "C" OXT_DLLEXPORT void OXTCanvasAddPath(OXTCanvasPathRef p_path, OXTCanvasRef p_canvas);
extern "C" OXT_DLLEXPORT void OXTCanvasDrawImage(OXTCanvasImageRef p_image, OXTCanvasRectangleRef p_dst_rect, OXTCanvasRef p_canvas);
extern "C" OXT_DLLEXPORT void OXTCanvasDrawRectOfImage(OXTCanvasRectangleRef p_src_rect, OXTCanvasImageRef p_image, OXTCanvasRectangleRef p_dst_rect, OXTCanvasRef p_canvas);
extern "C" OXT_DLLEXPORT void OXTCanvasMoveTo(OXTCanvasPointRef p_point, OXTCanvasRef p_canvas);
extern "C" OXT_DLLEXPORT void OXTCanvasLineTo(OXTCanvasPointRef p_point, OXTCanvasRef p_canvas);
extern "C" OXT_DLLEXPORT void OXTCanvasCurveThroughPoint(OXTCanvasPointRef p_through, OXTCanvasPointRef p_to, OXTCanvasRef p_canvas);
extern "C" OXT_DLLEXPORT void OXTCanvasCurveThroughPoints(OXTCanvasPointRef p_through_a, OXTCanvasPointRef p_through_b, OXTCanvasPointRef p_to, OXTCanvasRef p_canvas);
extern "C" OXT_DLLEXPORT void OXTCanvasClosePath(OXTCanvasRef p_canvas);
extern "C" OXT_DLLEXPORT void OXTCanvasFillTextAligned(OXTStringRef p_text, integer_t p_align, OXTCanvasRectangleRef p_rect, OXTCanvasRef p_canvas);
extern "C" OXT_DLLEXPORT void OXTCanvasFillText(OXTStringRef p_text, OXTCanvasPointRef p_point, OXTCanvasRef p_canvas);
extern "C" OXT_DLLEXPORT OXTCanvasRectangleRef OXTCanvasMeasureText(OXTStringRef p_text, OXTCanvasRef p_canvas);

////////////////////////////////////////////////////////////////////////////////

#endif//_MODULE_CANVAS_H_
