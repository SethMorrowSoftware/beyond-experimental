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

// What a card draws, for a printer that the engine drives itself: which marks its
// device can do, and those as its paths, pictures and groups. The text is in
// customprinter-text.cpp.

#include "prefix.h"

#include "globdefs.h"
#include "filedefs.h"
#include "objdefs.h"
#include "parsedef.h"

#include "customprinter-context.h"

#include "exec.h"
#include "path.h"
#include "pathprivate.h"
#include "gradient.h"
#include "imagelist.h"
#include "graphics_util.h"

////////////////////////////////////////////////////////////////////////////////

static bool MCCustomPrinterBlendModeFromInk(uint1 p_function, MCCustomPrinterBlendMode& r_mode)
{
	switch(p_function)
	{
	case GXcopy: r_mode = kMCCustomPrinterBlendSrcOver; break;
	case GXblendSrc: r_mode = kMCCustomPrinterBlendSrc; break;
	case GXblendDst: r_mode = kMCCustomPrinterBlendDst; break;
	case GXblendSrcOver: r_mode = kMCCustomPrinterBlendSrcOver; break;
	case GXblendDstOver: r_mode = kMCCustomPrinterBlendDstOver; break;
	case GXblendSrcIn: r_mode = kMCCustomPrinterBlendSrcIn; break;
	case GXblendDstIn: r_mode = kMCCustomPrinterBlendDstIn; break;
	case GXblendSrcOut: r_mode = kMCCustomPrinterBlendSrcOut; break;
	case GXblendDstOut: r_mode = kMCCustomPrinterBlendDstOut; break;
	case GXblendSrcAtop: r_mode = kMCCustomPrinterBlendSrcAtop; break;
	case GXblendDstAtop: r_mode = kMCCustomPrinterBlendDstAtop; break;
	case GXblendXor: r_mode = kMCCustomPrinterBlendXor; break;
	case GXblendPlus: r_mode = kMCCustomPrinterBlendPlus; break;
	case GXblendMultiply: r_mode = kMCCustomPrinterBlendMultiply; break;
	case GXblendScreen: r_mode = kMCCustomPrinterBlendScreen; break;
	case GXblendOverlay: r_mode = kMCCustomPrinterBlendOverlay; break;
	case GXblendDarken: r_mode = kMCCustomPrinterBlendDarken; break;
	case GXblendLighten: r_mode = kMCCustomPrinterBlendLighten; break;
	case GXblendDodge: r_mode = kMCCustomPrinterBlendDodge; break;
	case GXblendBurn: r_mode = kMCCustomPrinterBlendBurn; break;
	case GXblendHardLight: r_mode = kMCCustomPrinterBlendHardLight; break;
	case GXblendSoftLight: r_mode = kMCCustomPrinterBlendSoftLight; break;
	case GXblendDifference: r_mode = kMCCustomPrinterBlendDifference; break;
	case GXblendExclusion: r_mode = kMCCustomPrinterBlendExclusion; break;
	default:
		return false;
	}
	return true;
}

static bool MCCustomPrinterGradientFromMCGradient(MCGradientFillKind p_kind, MCCustomPrinterGradientType& r_type)
{
	switch(p_kind)
	{
	case kMCGradientKindLinear: r_type = kMCCustomPrinterGradientLinear; break;
	case kMCGradientKindRadial: r_type = kMCCustomPrinterGradientRadial; break;
	case kMCGradientKindConical: r_type = kMCCustomPrinterGradientConical; break;
	case kMCGradientKindDiamond: r_type = kMCCustomPrinterGradientDiamond; break;
	case kMCGradientKindSpiral: r_type = kMCCustomPrinterGradientSpiral; break;
	case kMCGradientKindXY: r_type = kMCCustomPrinterGradientXY; break;
	case kMCGradientKindSqrtXY: r_type = kMCCustomPrinterGradientSqrtXY; break;
	default:
		return false;
	}

	return true;
}

////////////////////////////////////////////////////////////////////////////////

static MCCustomPrinterTransform MCCustomPrinterTransformFromMCGAffineTransform(const MCGAffineTransform &p_transform)
{
	MCCustomPrinterTransform t_transform;
	t_transform.scale_x = p_transform.a;
	t_transform.skew_x = p_transform.c;
	t_transform.translate_x = p_transform.tx;
	t_transform.skew_y = p_transform.b;
	t_transform.scale_y = p_transform.d;
	t_transform.translate_y = p_transform.ty;

	return t_transform;
}

////////////////////////////////////////////////////////////////////////////////

bool MCCustomPrinterImageFromMCGImage(MCGImageRef p_image, MCCustomPrinterImage &r_image, void *&r_pixel_cache)
{
	MCGRaster t_raster;
	if (!MCGImageGetRaster(p_image, t_raster))
		return false;
	
	void *t_pixels;
	t_pixels = nil;
	
	void *t_pixel_cache;
	t_pixel_cache = nil;

#if kMCCustomPrinterImagePixelFormat == kMCGPixelFormatNative
    t_pixels = t_raster.pixels;
#else
    if (!MCMemoryAllocate(t_raster.stride * t_raster.height, t_pixel_cache))
        return false;
    
    uint8_t *t_src;
    t_src = (uint8_t*)t_raster.pixels;
    
    uint8_t *t_dst;
    t_dst = (uint8_t*)t_pixel_cache;
    
    for (uint32_t i = 0; i < t_raster.height; i++)
    {
        uint32_t *t_src_row;
        t_src_row = (uint32_t*)t_src;
        
        uint32_t *t_dst_row;
        t_dst_row = (uint32_t*)t_dst;
        
		for (uint32_t j = 0; j < t_raster.width; j++)
			*t_dst_row++ = MCGPixelFromNative(kMCCustomPrinterImagePixelFormat, *t_src_row++);
		
        t_src += t_raster.stride;
        t_dst += t_raster.stride;
    }
    
    t_pixels = t_pixel_cache;
#endif

	// Fill in the printer image info
	r_image.width = t_raster.width;
	r_image.height = t_raster.height;
	
	bool t_mask, t_alpha;
	t_mask = !MCGImageIsOpaque(p_image);
	t_alpha = t_mask && MCGImageHasPartialTransparency(p_image);
	// IM-2014-06-26: [[ Bug 12699 ]] Set image type appropriately.
	r_image . type = t_alpha ? kMCCustomPrinterImageRawARGB : (t_mask ? kMCCustomPrinterImageRawMRGB : kMCCustomPrinterImageRawXRGB);
	r_image . id = (uint32_t)(intptr_t)p_image;
	r_image . data = t_pixels;
	r_image . data_size = t_raster.stride * t_raster.height;
	
	r_pixel_cache = t_pixel_cache;
	
	return true;
}

////////////////////////////////////////////////////////////////////////////////

MCCustomMetaContext::MCCustomMetaContext(const MCRectangle& p_page)
	: MCMetaContext(p_page)
{
	m_composite_context = nil;
}

MCCustomMetaContext::~MCCustomMetaContext(void)
{
	MCGContextRelease(m_composite_context);
}

bool MCCustomMetaContext::render(MCCustomPrintingDevice *p_device, const MCPrinterRectangle& p_src_rect, const MCPrinterRectangle& p_dst_rect, const MCPrinterRectangle& p_page_rect)
{
	m_execute_error = false;
	m_device = p_device;
	m_scale_x = (p_dst_rect . right - p_dst_rect . left) / (p_src_rect . right - p_src_rect . left);
	m_scale_y = (p_dst_rect . bottom - p_dst_rect . top) / (p_src_rect . bottom - p_src_rect . top);
	m_translate_x = -p_src_rect . left * m_scale_x + p_dst_rect . left;
	m_translate_y = -p_src_rect . top * m_scale_y + p_dst_rect . top;

	m_page_rect = p_page_rect;

	// Run the display list
	execute();

	return !m_execute_error;
}

bool MCCustomMetaContext::candomark(MCMark *p_mark)
{
	// If an error has occurred during this execution, just return true to minimize
	// unnecessary rasterization (this is to make up for a lack of error handling
	// during the super-classes execution process).
	if (m_execute_error)
		return true;

	// This method is called for every mark to see if it needs rasterization.
	switch(p_mark -> type)
	{
	case MARK_TYPE_LINE:
	case MARK_TYPE_POLYGON:
	case MARK_TYPE_TEXT:
	case MARK_TYPE_RECTANGLE:
	case MARK_TYPE_ROUND_RECTANGLE:
	case MARK_TYPE_ARC:
	case MARK_TYPE_PATH:
		{
			MCCustomPrinterPaint t_paint;

			// Check to see if its a gradient
			if (p_mark -> fill -> gradient != nil)
			{
				if (!MCCustomPrinterGradientFromMCGradient((MCGradientFillKind)p_mark -> fill -> gradient -> kind, t_paint . gradient . type))
					return false;

				t_paint . type = kMCCustomPrinterPaintGradient;

				return m_device -> CanRenderPaint(t_paint);
			}

			// Check to see if its a pattern
			if (p_mark -> fill -> style == FillTiled)
			{
				t_paint . type = kMCCustomPrinterPaintPattern;
				t_paint . pattern . image . type = kMCCustomPrinterImageRawARGB;
				return m_device -> CanRenderPaint(t_paint);
			}

			// It is a solid color. (OXT-Beyond: the dots of FillStippled and
			// FillOpaqueStippled do not come here. They were printed black.)
			return true;
		}
	case MARK_TYPE_IMAGE:
		{
			// Devices have to support unmasked images (otherwise we couldn't
			// rasterize!).
			bool t_mask, t_alpha;
			t_mask = !MCGImageIsOpaque(p_mark->image.descriptor.image);
			t_alpha = t_mask && MCGImageHasPartialTransparency(p_mark->image.descriptor.image);

			if (!t_mask)
				return true;

			// Now check to see if the appropriate type of masked (raw) image
			// is supported.
			MCCustomPrinterImage t_image;
			if (t_alpha)
				t_image . type = kMCCustomPrinterImageRawARGB;
			else
				t_image . type = kMCCustomPrinterImageRawMRGB;

			return m_device -> CanRenderImage(t_image);
		}
	case MARK_TYPE_THEME:
		// These have to be rasterized!
		return false;
	case MARK_TYPE_GROUP:
		{
			// If the group has effects we can't do it (yet!)
			if (p_mark -> group . effects != nil)
				return false;

			// If the blend mode isn't a custom printer supported one, we can't
			// do it.
			MCCustomPrinterBlendMode t_blend_mode;
			if (!MCCustomPrinterBlendModeFromInk(p_mark -> group . function, t_blend_mode))
				return false;

			// Otherwise fill in the custom group struct and ask our device
			MCCustomPrinterGroup t_group;
			t_group . blend_mode = t_blend_mode;
			t_group . opacity = p_mark -> group . opacity / 255.0;
			return m_device -> CanRenderGroup(t_group);
		}
	case MARK_TYPE_LINK:
		// We can always render links natively - even if this is a no-op.
		return true;
	case MARK_TYPE_END:
		// Unknown mark so return false.
		return false;
	}

	MCUnreachableReturn(false);
}

MCRectangle MCCustomPrinterInsetRectangle(const MCRectangle &p_rect, uint32_t p_inset)
{
	/* TODO - fix half pixels lost when insetting by odd integers */
	return MCRectangleMake(p_rect.x + p_inset / 2,
							 p_rect.y + p_inset / 2,
							 MCMax(0, (int32_t)p_rect.width - p_inset),
							 MCMax(0, (int32_t)p_rect.height - p_inset));
}

void MCCustomMetaContext::domark(MCMark *p_mark)
{
	// If an error has occurred, we do nothing.
	if (m_execute_error)
		return;

	switch(p_mark -> type)
	{
	case MARK_TYPE_LINE:
		{
			MCPath *t_path;
			t_path = MCPath::create_line(p_mark -> line . start . x, p_mark -> line . start . y, p_mark -> line . end . x, p_mark -> line . end . y, true);
			if (t_path != nil)
			{
				dopathmark(p_mark, t_path);
				t_path -> release();
			}
			else
				m_execute_error = true;
		}
		break;
	case MARK_TYPE_POLYGON:
		{
			MCPath *t_path;
			if (p_mark -> polygon . closed)
				t_path = MCPath::create_polygon(p_mark -> polygon . vertices, p_mark -> polygon . count, true);
			else
				t_path = MCPath::create_polyline(p_mark -> polygon . vertices, p_mark -> polygon . count, true);
			if (t_path != nil)
			{
				dopathmark(p_mark, t_path);
				t_path -> release();
			}
			else
				m_execute_error = true;
		}
		break;
	case MARK_TYPE_TEXT:
		dotextmark(p_mark);
		break;
	case MARK_TYPE_RECTANGLE:
		{
			p_mark -> rectangle . bounds = MCCustomPrinterInsetRectangle(p_mark -> rectangle . bounds, p_mark -> rectangle . inset);
			
			MCPath *t_path;
			if (p_mark -> stroke != nil && p_mark -> rectangle . bounds . height == 1)
				t_path = MCPath::create_line(p_mark -> rectangle . bounds . x, p_mark -> rectangle . bounds . y, p_mark -> rectangle . bounds . x + p_mark -> rectangle . bounds . width - 1, p_mark -> rectangle . bounds . y, true);
			else if (p_mark -> stroke != nil && p_mark -> rectangle . bounds . width == 1)
				t_path = MCPath::create_line(p_mark -> rectangle . bounds . x, p_mark -> rectangle . bounds . y, p_mark -> rectangle . bounds . x, p_mark -> rectangle . bounds . y + p_mark -> rectangle . bounds . height - 1, true);
			else
				t_path = MCPath::create_rectangle(p_mark -> rectangle . bounds, p_mark -> stroke != nil);
			if (t_path != nil)
			{
				dopathmark(p_mark, t_path);
				t_path -> release();
			}
			else
				m_execute_error = true;
		}
		break;
	case MARK_TYPE_ROUND_RECTANGLE:
		{
			p_mark -> round_rectangle . bounds = MCCustomPrinterInsetRectangle(p_mark -> round_rectangle . bounds, p_mark -> round_rectangle . inset);
			
			MCPath *t_path;
			t_path = MCPath::create_rounded_rectangle(p_mark -> round_rectangle . bounds, p_mark -> round_rectangle . radius / 2, p_mark -> stroke != nil);
			if (t_path != nil)
			{
				dopathmark(p_mark, t_path);
				t_path -> release();
			}
			else
				m_execute_error = true;
		}
		break;
	case MARK_TYPE_ARC:
		{
			p_mark -> arc . bounds = MCCustomPrinterInsetRectangle(p_mark -> arc . bounds, p_mark -> arc . inset);
			
			MCPath *t_path;
			if (p_mark -> arc . complete)
				t_path = MCPath::create_segment(p_mark -> arc . bounds, p_mark -> arc . start, p_mark -> arc . angle, p_mark -> stroke != nil);
			else
				t_path = MCPath::create_arc(p_mark -> arc . bounds, p_mark -> arc . start, p_mark -> arc . angle, p_mark -> stroke != nil);
			if (t_path != nil)
			{
				dopathmark(p_mark, t_path);
				t_path -> release();
			}
			else
				m_execute_error = true;
		}
		break;
	case MARK_TYPE_PATH:
		dorawpathmark(p_mark, p_mark -> path . commands, p_mark -> path . command_count, p_mark -> path . ordinates, p_mark -> path . point_count, p_mark -> path . evenodd);
		break;

	case MARK_TYPE_IMAGE:
		doimagemark(p_mark);
		break;

	case MARK_TYPE_GROUP:
		{
			// Work out the custom group properties
			MCCustomPrinterGroup t_group;
			MCCustomPrinterBlendModeFromInk(p_mark -> group . function, t_group . blend_mode);
			t_group . opacity = p_mark -> group . opacity / 255.0;
			compute_clip(p_mark -> clip, t_group . region);

			// If the opacity if not 1, or the blend mode is not srcOver then we
			// generate a group. Otherwise, there's no need.
			if (t_group . opacity != 1.0 || t_group . blend_mode != kMCCustomPrinterBlendSrcOver)
			{
				if (!m_execute_error &&
					!m_device -> BeginGroup(t_group))
					m_execute_error = true;

				if (!m_execute_error)
					executegroup(p_mark);

				if (!m_execute_error &&
					!m_device -> EndGroup())
					m_execute_error = true;
			}
			else
				executegroup(p_mark);
		}
		break;

	case MARK_TYPE_LINK:
		dolinkmark(p_mark);
		break;

	default:
		break;
	}
}

void MCCustomMetaContext::doimagemark(MCMark *p_mark)
{
	// See if we can render the image using the original text
	MCCustomPrinterImageType t_image_type;
	t_image_type = kMCCustomPrinterImageNone;
	if (p_mark -> image . descriptor . data_type != kMCImageDataNone)
	{
		switch(p_mark -> image . descriptor . data_type)
		{
		case kMCImageDataGIF: t_image_type = kMCCustomPrinterImageGIF; break;
		case kMCImageDataPNG: t_image_type = kMCCustomPrinterImagePNG; break;
		case kMCImageDataJPEG: t_image_type = kMCCustomPrinterImageJPEG; break;
		default: assert(false);
		}

		MCCustomPrinterImage t_image;
		t_image . type = t_image_type;
		if (!m_device -> CanRenderImage(t_image))
			t_image_type = kMCCustomPrinterImageNone;
	}

	void *t_pixel_cache;
	t_pixel_cache = nil;
	
	// Fill in the printer image info
	MCCustomPrinterImage t_image;
	if (!m_execute_error)
	{
		if (t_image_type == kMCCustomPrinterImageNone)
		{
			if (!MCCustomPrinterImageFromMCGImage(p_mark -> image . descriptor . image, t_image, t_pixel_cache))
				m_execute_error = true;
		}
		else
		{
			t_image . type = t_image_type;
			t_image . id = (uint32_t)(intptr_t)p_mark -> image . descriptor . data_bits;
			t_image . data = p_mark -> image . descriptor . data_bits;
			t_image . data_size = p_mark -> image . descriptor . data_size;
			t_image . width = MCGImageGetWidth(p_mark -> image . descriptor . image);
			t_image . height = MCGImageGetHeight(p_mark -> image . descriptor . image);
		}
	}
	
	if (!m_execute_error)
	{
		// Compute the transform that is needed - this transform goes from image
		// space to page space.
		// IM-2014-06-26: [[ Bug 12699 ]] Rework to ensure transforms are applied in the correct order - page transform -> image offset -> image transform
		MCGAffineTransform t_transform;
		t_transform = MCGAffineTransformMake(m_scale_x, 0, 0, m_scale_y, m_translate_x, m_translate_y);
		t_transform = MCGAffineTransformConcat(t_transform, MCGAffineTransformMakeTranslation(p_mark -> image . dx - p_mark -> image . sx, p_mark -> image . dy - p_mark -> image . sy));
		if (p_mark -> image . descriptor . has_transform)
			t_transform = MCGAffineTransformConcat(t_transform, p_mark -> image . descriptor . transform);

		// OXT-Beyond: an image with two pixels to a point was printed twice as large
		t_transform = MCGAffineTransformConcat(t_transform, MCGAffineTransformMakeScale(1 / p_mark -> image . xscale(), 1 / p_mark -> image . yscale()));

		// Compute the clip that is needed - the mark alreay has the appropriate clip set.
		MCCustomPrinterRectangle t_clip;
		compute_clip(p_mark -> clip, t_clip);

		// Render the primitive
		if (!m_device -> DrawImage(t_image, MCCustomPrinterTransformFromMCGAffineTransform(t_transform), t_clip))
			m_execute_error = true;
	}
	
	if (t_pixel_cache != nil)
		MCMemoryDeallocate(t_pixel_cache);
}

void MCCustomMetaContext::dolinkmark(MCMark *p_mark)
{
	MCCustomPrinterRectangle t_region;
	compute_clip(p_mark -> link . region, t_region);
	if (p_mark -> link . text == NULL ||
		!m_device -> MakeLink(t_region, p_mark -> link . text, kMCCustomPrinterLinkUnspecified))
		m_execute_error = true;
}

#define SCALE 4

bool MCCustomMetaContext::begincomposite(const MCRectangle &p_mark_clip, MCGContextRef &r_context)
{
	bool t_success = true;

	MCGContextRef t_gcontext = nil;

	// TODO: Make the rasterization scale depend in some way on current scaling,
	//   after all there's no point in making a large rasterized bitmap if it ends
	//   up being printed really really small!
	uint4 t_scale;
	t_scale = SCALE;

	uint32_t t_width = p_mark_clip.width * t_scale;
	uint32_t t_height = p_mark_clip.height * t_scale;

	if (t_success)
		t_success = MCGContextCreate(t_width, t_height, true, t_gcontext);

	if (t_success)
	{
		MCGContextScaleCTM(t_gcontext, t_scale, t_scale);
		MCGContextTranslateCTM(t_gcontext, -(MCGFloat)p_mark_clip . x, -(MCGFloat)p_mark_clip . y);
		
		m_composite_context = t_gcontext;
		m_composite_rect = p_mark_clip;
		m_composite_scale = t_scale;
		
		r_context = m_composite_context;
	}

	m_execute_error = !t_success;
	
	return t_success;
}

bool MCCustomMetaContext::cancompositeclear(void)
{
	MCCustomPrinterImage t_image;
	t_image . type = kMCCustomPrinterImageRawARGB;
	return m_device -> CanRenderImage(t_image);
}

void MCCustomMetaContext::endcomposite(void)
{
	bool t_success = true;
	
	MCGImageRef t_image;
	t_image = nil;
	
	t_success = nil != m_composite_context;
	
	if (t_success)
		t_success = MCGContextCopyImage(m_composite_context, t_image);
	
	MCGContextRelease(m_composite_context);
	m_composite_context = nil;
	
	void *t_pixel_cache;
	t_pixel_cache = nil;
	
	if (t_success)
	{
		// The picture hides only what is behind the things that are in it, which how clear
		// each pixel is says
		MCCustomPrinterImage t_img_data;
		
		t_success = MCCustomPrinterImageFromMCGImage(t_image, t_img_data, t_pixel_cache);
		
		MCCustomPrinterTransform t_img_transform;
		t_img_transform . scale_x = m_scale_x / m_composite_scale;
		t_img_transform . scale_y = m_scale_y / m_composite_scale;
		t_img_transform . skew_x = 0.0;
		t_img_transform . skew_y = 0.0;
		t_img_transform . translate_x = m_scale_x * m_composite_rect . x + m_translate_x;
		t_img_transform . translate_y = m_scale_y * m_composite_rect . y + m_translate_y;
		
		MCCustomPrinterRectangle t_img_clip;
		compute_clip(m_composite_rect, t_img_clip);
		
		if (t_success)
			t_success = m_device -> DrawImage(t_img_data, t_img_transform, t_img_clip);
	}

	if (t_image != nil)
		MCGImageRelease(t_image);
	
	if (t_pixel_cache != nil)
		MCMemoryDeallocate(t_pixel_cache);
	
	m_execute_error = !t_success;
}

void MCCustomMetaContext::dopathmark(MCMark *p_mark, MCPath *p_path)
{
	uint32_t t_command_count, t_point_count;
	p_path -> get_lengths(t_command_count, t_point_count);
	dorawpathmark(p_mark, p_path -> get_commands(), t_command_count, p_path -> get_ordinates(), t_point_count, false);
}

void MCCustomMetaContext::dorawpathmark(MCMark *p_mark, uint1 *p_commands, uint32_t p_command_count, int4 *p_ordinates, uint32_t p_point_count, bool p_evenodd)
{
	MCCustomPrinterPathCommand *t_out_commands;
	t_out_commands = new (nothrow) MCCustomPrinterPathCommand[p_command_count];

	MCCustomPrinterPoint *t_out_coords;
	t_out_coords = new (nothrow) MCCustomPrinterPoint[p_point_count];

	if (t_out_commands != nil && t_out_coords != nil)
	{
		for(uint32_t i = 0, j = 0; i < p_command_count; i++)
			switch(p_commands[i])
			{
			case PATH_COMMAND_END:
				t_out_commands[i] = kMCCustomPrinterPathEnd;
				break;
			case PATH_COMMAND_MOVE_TO:
				t_out_commands[i] = kMCCustomPrinterPathMoveTo;
				t_out_coords[j] . x = p_ordinates[j * 2] / 256.0;
				t_out_coords[j] . y = p_ordinates[j * 2 + 1] / 256.0;
				j++;
				break;
			case PATH_COMMAND_LINE_TO:
				t_out_commands[i] = kMCCustomPrinterPathLineTo;
				t_out_coords[j] . x = p_ordinates[j * 2] / 256.0;
				t_out_coords[j] . y = p_ordinates[j * 2 + 1] / 256.0;
				j++;
				break;
			case PATH_COMMAND_CUBIC_TO:
				t_out_commands[i] = kMCCustomPrinterPathCubicTo;
				t_out_coords[j] . x = p_ordinates[j * 2] / 256.0;
				t_out_coords[j] . y = p_ordinates[j * 2 + 1] / 256.0;
				j++;
				t_out_coords[j] . x = p_ordinates[j * 2] / 256.0;
				t_out_coords[j] . y = p_ordinates[j * 2 + 1] / 256.0;
				j++;
				t_out_coords[j] . x = p_ordinates[j * 2] / 256.0;
				t_out_coords[j] . y = p_ordinates[j * 2 + 1] / 256.0;
				j++;
				break;
			case PATH_COMMAND_QUADRATIC_TO:
				t_out_commands[i] = kMCCustomPrinterPathQuadraticTo;
				t_out_coords[j] . x = p_ordinates[j * 2] / 256.0;
				t_out_coords[j] . y = p_ordinates[j * 2 + 1] / 256.0;
				j++;
				t_out_coords[j] . x = p_ordinates[j * 2] / 256.0;
				t_out_coords[j] . y = p_ordinates[j * 2 + 1] / 256.0;
				j++;
				break;
			case PATH_COMMAND_CLOSE:
				t_out_commands[i] = kMCCustomPrinterPathClose;
				break;
			default:
				break;
			}

		// First construct the printer path.
		MCCustomPrinterPath t_path;
		t_path . commands = t_out_commands;
		t_path . coords = t_out_coords;

		// Now construct the printer paint.
		MCCustomPrinterPaint t_paint;
		t_paint . type = kMCCustomPrinterPaintNone;

		// This is a temporary array containing the gradient stops (if any).
		MCCustomPrinterGradientStop *t_paint_stops;
		t_paint_stops = nil;

		MCGImageRef t_image;
		t_image = nil;
		
		void *t_pixel_cache;
		t_pixel_cache = nil;
		
		// Note we have to check the fill in this order since 'gradient' is not
		// a fill style and is indicated by the gradient field not being nil.
		if (p_mark -> fill -> gradient != nil)
		{
			t_paint . type = kMCCustomPrinterPaintGradient;
			t_paint . gradient . mirror = p_mark -> fill -> gradient -> mirror != 0;
			t_paint . gradient . wrap = p_mark -> fill -> gradient -> wrap != 0;
			t_paint . gradient . repeat = p_mark -> fill -> gradient -> repeat;

			MCCustomPrinterGradientFromMCGradient((MCGradientFillKind)p_mark->fill->gradient->kind, t_paint.gradient.type);

			// compute the affine transform of the gradient from the origin/primary/secondary points.

			t_paint . gradient . transform . scale_x = p_mark->fill->gradient->primary.x - p_mark->fill->gradient->origin.x;
			t_paint . gradient . transform . scale_y = p_mark->fill->gradient->secondary.y - p_mark->fill->gradient->origin.y;
			t_paint . gradient . transform . skew_x = p_mark->fill->gradient->secondary.x - p_mark->fill->gradient->origin.x;
			t_paint . gradient . transform . skew_y = p_mark->fill->gradient->primary.y - p_mark->fill->gradient->origin.y;
			t_paint . gradient . transform . translate_x = p_mark->fill->gradient->origin.x;
			t_paint . gradient . transform . translate_y = p_mark->fill->gradient->origin.y;

			// Map the paint stops appropriately
			t_paint_stops = new (nothrow) MCCustomPrinterGradientStop[p_mark -> fill -> gradient -> ramp_length];
			if (t_paint_stops != nil)
			{
				for(uint32_t i = 0; i < p_mark -> fill -> gradient -> ramp_length; i++)
				{
					t_paint_stops[i] . color . red = ((p_mark -> fill -> gradient -> ramp[i] . color >> 16) & 0xff) / 255.0;
					t_paint_stops[i] . color . green = ((p_mark -> fill -> gradient -> ramp[i] . color >> 8) & 0xff) / 255.0;
					t_paint_stops[i] . color . blue = (p_mark -> fill -> gradient -> ramp[i] . color & 0xff) / 255.0;
					t_paint_stops[i] . alpha = (p_mark -> fill -> gradient -> ramp[i] . color >> 24) / 255.0;
					t_paint_stops[i] . offset = p_mark -> fill -> gradient -> ramp[i] . offset / 65535.0;
				}
				t_paint . gradient . stops = t_paint_stops;
				t_paint . gradient . stop_count = p_mark -> fill -> gradient -> ramp_length;
			}
			else
				m_execute_error = true;
		}
		else if (p_mark -> fill -> style == FillSolid)
		{
			t_paint . type = kMCCustomPrinterPaintSolid;
			t_paint . solid . red = p_mark -> fill -> colour . red / 65535.0;
			t_paint . solid . green = p_mark -> fill -> colour . green / 65535.0;
			t_paint . solid . blue = p_mark -> fill -> colour . blue / 65535.0;
		}
		else if (p_mark -> fill -> style == FillTiled)
		{
			// Fetch the size of the tile, and its data.
			
			MCGAffineTransform t_transform;
			
			// IM-2014-05-13: [[ HiResPatterns ]] Update pattern access to use lock function
			if (MCPatternLockForContextTransform(p_mark->fill->pattern, MCGAffineTransformMakeIdentity(), t_image, t_transform))
			{
				MCGRaster t_tile_raster;
				/* UNCHECKED */ MCGImageGetRaster(t_image, t_tile_raster);
				
				t_transform = MCGAffineTransformPreTranslate(t_transform, p_mark->fill->origin.x, p_mark->fill->origin.y);
				
				// Construct the paint pattern.
				t_paint . type = kMCCustomPrinterPaintPattern;
				t_paint . pattern . transform = MCCustomPrinterTransformFromMCGAffineTransform(t_transform);
				if (!MCCustomPrinterImageFromMCGImage(t_image, t_paint . pattern . image, t_pixel_cache))
					m_execute_error = true;
				
				MCGImageRetain(t_image);
				MCPatternUnlock(p_mark->fill->pattern, t_image);
			}
			else
				m_execute_error = true;
		}

		if (!m_execute_error)
		{
			// Compute the transform for the path. The path must be transformed by
			// the printing device because it needs to happen *after* a stroke has
			// been applied.
			MCCustomPrinterTransform t_transform;
			t_transform . scale_x = m_scale_x;
			t_transform . scale_y = m_scale_y;
			t_transform . skew_x = 0.0;
			t_transform . skew_y = 0.0;
			t_transform . translate_x = m_translate_x;
			t_transform . translate_y = m_translate_y;

			// Compute the clip for the path - the clip is in page-space, so we
			// transform here.
			MCCustomPrinterRectangle t_clip;
			compute_clip(p_mark -> clip, t_clip);

			if (p_mark -> stroke == nil)
			{
				if (!m_device -> FillPath(t_path, p_evenodd ? kMCCustomPrinterFillEvenOdd : kMCCustomPrinterFillNonZero, t_paint, t_transform, t_clip))
					m_execute_error = true;
			}
			else
			{
				MCCustomPrinterStroke t_stroke;

				// MW-2010-02-01: [[ Bug 8564 ]] If the width of the stroke is zero width, then the stroke
				//   parameters are: thickness == 1, cap == butt, join == miter.
				if (p_mark -> stroke -> width != 0)
				{
					t_stroke . thickness = p_mark -> stroke -> width;
					t_stroke . cap_style = p_mark -> stroke -> cap == CapButt ? kMCCustomPrinterCapButt :
											(p_mark -> stroke -> cap == CapRound ? kMCCustomPrinterCapRound :
												kMCCustomPrinterCapSquare);
					t_stroke . join_style = p_mark -> stroke -> join == JoinBevel ? kMCCustomPrinterJoinBevel :
												(p_mark -> stroke -> join == JoinRound ? kMCCustomPrinterJoinRound :
													kMCCustomPrinterJoinMiter);
					t_stroke . miter_limit = p_mark -> stroke -> miter_limit;
				}
				else
				{
					t_stroke . thickness = 1.0;
					t_stroke . cap_style = kMCCustomPrinterCapButt;
					t_stroke . join_style = kMCCustomPrinterJoinMiter;
					t_stroke . miter_limit = 10;
				}

				if (p_mark -> stroke -> dash . length != 0)
				{
					t_stroke . dash_count = p_mark -> stroke -> dash . length;
					t_stroke . dash_offset = p_mark -> stroke -> dash . offset;
					t_stroke . dashes = new (nothrow) double[p_mark -> stroke -> dash . length];
					if (t_stroke . dashes != nil)
					{
						for(uint32_t i = 0; i < p_mark -> stroke -> dash . length; i++)
							t_stroke . dashes[i] = p_mark -> stroke -> dash . data[i];
					}
					else
						m_execute_error = true;
				}
				else
				{
					t_stroke . dashes = nil;
					t_stroke . dash_count = 0;
					t_stroke . dash_offset = 0.0;
				}
				
				if (!m_execute_error)
					if (!m_device -> StrokePath(t_path, t_stroke, t_paint, t_transform, t_clip))
						m_execute_error = true;

				delete[] t_stroke . dashes;
			}
		}

		if (t_paint_stops != nil)
			delete[] t_paint_stops;
		
		if (t_image != nil)
			MCGImageRelease(t_image);
		
		if (t_pixel_cache != nil)
			MCMemoryDeallocate(t_pixel_cache);
	}
	else
		m_execute_error = true;

	delete[] t_out_coords;
	delete[] t_out_commands;
}

//////////

void MCCustomMetaContext::transform_rect(const MCRectangle& p_rect, MCCustomPrinterRectangle& r_out_rect)
{
	r_out_rect . left = p_rect . x * m_scale_x + m_translate_x;
	r_out_rect . top = p_rect . y * m_scale_y + m_translate_y;
	r_out_rect . right = r_out_rect . left + p_rect . width * m_scale_x;
	r_out_rect . bottom = r_out_rect . top + p_rect . height * m_scale_y;
}

void MCCustomMetaContext::compute_clip(const MCRectangle& p_rect, MCCustomPrinterRectangle& r_out_rect)
{
	transform_rect(p_rect, r_out_rect);

	r_out_rect . left = MCMax(r_out_rect . left, m_page_rect . left);
	r_out_rect . top = MCMax(r_out_rect . top, m_page_rect . top);
	r_out_rect . right = MCMin(r_out_rect . right, m_page_rect . right);
	r_out_rect . bottom = MCMin(r_out_rect . bottom, m_page_rect . bottom);
}
