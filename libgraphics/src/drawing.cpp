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

#include "graphics.h"
#include "graphics-internal.h"

/******************************************************************************/

inline OXTGPoint OXTGPointReflect(const OXTGPoint &origin, const OXTGPoint &point)
{
	return OXTGPointMake(origin.x - (point.x - origin.x), origin.y - (point.y - origin.y));
}

/*******************************************************************************
 *
 * DRAWING FORMAT - VERSION 0
 *
 * A drawing is a simple bytecode format for representing graphics expressed
 * using SVG. It consists of a header, followed by a sequence of bytecodes
 * encoded in bytes, and a sequence of scalars encoded as floats.
 *
 * The format is such that it requires no extra data structures at runtime
 * except whilst rendering.
 *
 * The header has the following format:
 *   uint8_t[4] ident = 'L', 'C', 'D', 0
 *   float width
 *   float height
 *   uint32_t scalar_count
 *   float[scalar_count] scalars
 *   uint32_t opcode_count
 *   uint8_t[opcode_count] opcodes
 *
 * The ident field is used to identify a drawing, allowing simple 'sniffing' of
 * the first four bytes to help determine the format.
 *
 * The last byte of the ident field is the version of the format - currently 0.
 * This will be incremented each time the format changes in a backwards
 * incompatible way.
 *
 * The width and height fields are the 'natural' size of the drawing. This is
 * used (in the engine) to present as the formattedWidth/Height and to provide
 * the 'natural' size used for generating pixels (in which case the ceiling is
 * used).
 *
 * There are several kinds of scalar which may be present:
 *
 *   - coordinate : any scalar value
 *
 *   - unit : a value between 0 and 1
 *
 *   - length : a value greater or equal to 0
 *
 *   - positive : a value greater or equal to 1
 *
 *   - size : a value greater or equal to -1; values less than 0 represent
 *     a percentage (divided by -100), values greater or equal to 0 represent
 *     absolute values.
 *
 */

/* OXTGSolidColor represents a rgba color value. */
typedef OXTGColor4f OXTGDrawingSolidColor;

struct OXTGDrawingRamp
{
    ssize_t count;
    const OXTGDrawingSolidColor *colors;
    const OXTGFloat *offsets;
};

struct OXTGDrawingGradient
{
    OXTGGradientSpreadMethod spread;
    OXTGAffineTransform transform;
    OXTGDrawingRamp ramp;
};

struct OXTGDrawingLinearGradient: public OXTGDrawingGradient
{
};

struct OXTGDrawingRadialGradient: public OXTGDrawingGradient
{
};

struct OXTGDrawingConicalGradient: public OXTGDrawingGradient
{
    OXTGPoint focal_point;
    OXTGFloat focal_radius;
};

enum OXTGDrawingPaintType
{
    kOXTGDrawingPaintTypeNone,
    kOXTGDrawingPaintTypeSolidColor,
    kOXTGDrawingPaintTypeLinearGradient,
    kOXTGDrawingPaintTypeRadialGradient,
    kOXTGDrawingPaintTypeConicalGradient,
    kOXTGDrawingPaintTypeCurrentColor,
};

struct OXTGDrawingPaint
{
    OXTGDrawingPaintType type;
    union
    {
        OXTGDrawingSolidColor solid_color;
        OXTGDrawingGradient gradient;
        OXTGDrawingLinearGradient linear_gradient;
        OXTGDrawingRadialGradient radial_gradient;
        OXTGDrawingConicalGradient conical_gradient;
    };
    
    OXTGDrawingPaint(void)
        : type(kOXTGDrawingPaintTypeNone)
    {
    }
};

/* Constants describing the first four bytes of a drawing */
enum : uint8_t
{
    kOXTGDrawingIdent0 = 'L',
    kOXTGDrawingIdent1 = 'C',
    kOXTGDrawingIdent2 = 'D',
    kOXTGDrawingVersion = 0,
};

/* OXTGDrawingHeaderFlags is a bit set indicating which 'initialization' fields
 * are present in the drawing. */
enum OXTGDrawingHeaderFlags : uint32_t
{
    /* The drawing has a width specified which is not 100% */
    kOXTGDrawingHeaderFlagHasWidthBit = 1 << 0,
    
    /* The drawing has a height specified which is not 100% */
    kOXTGDrawingHeaderFlagHasHeightBit = 1 << 1,
    
    /* The drawing has a viewport specified (viewBox and preserveAspectRatio) */
    kOXTGDrawingHeaderFlagHasViewportBit = 1 << 2,
    
    /* The mask to use to check no undefined flags are set. */
    kOXTGDrawingHeaderFlagValidMask = 0x07,
};

/* OXTGDrawingHeader defines the layout of a drawing's header.
 *
 * Note: The definition is partial as the scalar_count and opcode_count are
 * not fixed. */
struct OXTGDrawingHeader
{
    uint8_t ident[4];
    float width;
    float height;
    uint32_t scalar_count;
//  float[scalar_count] scalars;
//  uint32_t opcode_count;
//  uint8_t[opcode_count] opcodes;
};

/* MAIN OPCODES */

/* OXTGDrawingOpcode defines the main opcodes which appear in the opcode stream.
 */
enum OXTGDrawingOpcode : uint8_t
{
    /* End defines the end of an opcode stream */
    kOXTGDrawingOpcodeEnd = 0,
    
    /* Transform defines a transform attribute change. The transform is defined
     * by a following transform opcode stream. */
    kOXTGDrawingOpcodeTransform = 1,
    
    /* FillPaint defines a fill-paint attribute change. The paint is defined by
     * a following paint opcode stream. */
    kOXTGDrawingOpcodeFillPaint = 2,
    
    /* FillOpacity defines a fill-opacity attribute change. The opacity is
     * defined by a unit scalar. */
    kOXTGDrawingOpcodeFillOpacity = 3,
    
    /* FillRule defines a fill-rule attribute change. The fill rule is defined
     * by a FillRule opcode. */
    kOXTGDrawingOpcodeFillRule = 4,
    
    /* StrokePaint defines a stroke-paint attribute change. The paint is defined
     * by a following paint opcode stream. */
    kOXTGDrawingOpcodeStrokePaint = 5,
    
    /* StrokeOpacity defines a stroke-opacity attribute change. The opacity is
     * defined by a unit length scalar. */
    kOXTGDrawingOpcodeStrokeOpacity = 6,
    
    /* StrokeWidth defines a stroke-width attribute change. The stroke-width is
     * defined by a length scalar. */
    kOXTGDrawingOpcodeStrokeWidth = 7,
    
    /* StrokeLineJoin defines a stroke-line-join attribute change. The
     * stroke-line-join is defined by a StrokeLineJoin opcode. */
    kOXTGDrawingOpcodeStrokeLineJoin = 8,
    
    /* StrokeLineCap defines a stroke-line-cap attribute change. The
     * stroke-line-cap is defined by a StrokeLineCap opcode. */
    kOXTGDrawingOpcodeStrokeLineCap = 9,
    
    /* StrokeDashArray defines a stroke-dash-array attribute change. The
     * stroke-dash-array is defined by a length scalar array. */
    kOXTGDrawingOpcodeStrokeDashArray = 10,
    
    /* StrokeDashOffset defines a stroke-dash-offset attribute change. The
     * stroke-dash-offset is defined by a length scalar. */
    kOXTGDrawingOpcodeStrokeDashOffset = 11,
    
    /* StrokeMiterLimit defines a stroke-miter-limit attribute change. The
     * stroke-miter-limit is defined by a positive length scalar. */
    kOXTGDrawingOpcodeStrokeMiterLimit = 12,
    
    /* Rectangle defines a rectangle shape. The rectangle is defined as:
     *   x, y: coordinate scalars
     *   width, height: length scalars */
    kOXTGDrawingOpcodeRectangle = 13,
    
    /* RoundedRectangle defines a rounded rectangle shape. The rounded rectangle
     * is defined as:
     *   x, y: coordinate scalars
     *   width, height: length scalars
     *   rx, ry: length scalars */
    kOXTGDrawingOpcodeRoundedRectangle = 14,
    
    /* Circle defines a circle shape. The circle is defined as:
     *   x, y: coordinate scalars
     *   r: length scalar */
    kOXTGDrawingOpcodeCircle = 15,
    
    /* Ellipse defines an ellipse shape. The ellipse is defined as:
     *   x, y: coordinate scalars
     *   rx, ry: length scalars */
    kOXTGDrawingOpcodeEllipse = 16,
    
    /* Line defines a line shape. The line is defined as:
     *   x1, y1: coordinate scalars
     *   x2, y2: coordinate scalars */
    kOXTGDrawingOpcodeLine = 17,
    
    /* Polyline defines a polyline shape. The polyline is defined as an array
     * of coordinate scalar pairs. */
    kOXTGDrawingOpcodePolyline = 18,
    
    /* Polyline defines a polygon shape. The polygon is defined as an array
     * of coordinate scalar pairs. */
    kOXTGDrawingOpcodePolygon = 19,
    
    /* Path defines a path shape. The path is defined by a path opcode stream.
     */
    kOXTGDrawingOpcodePath = 20,
    
    /* ClipBegin saves the drawing's state (its attributes and its clip),
     * then the shapes up to the next ClipEnd are not drawn: together they
     * make a clip path, each under its own transform (OXT-Beyond, SVG's
     * clip-path). An engine before these opcodes stops at one, so the
     * drawing library writes them only when a compile asks for clipping. */
    kOXTGDrawingOpcodeClipBegin = 21,
    
    /* ClipEnd ends the clip path's shapes, and the clip becomes what it was
     * intersected with the clip path. */
    kOXTGDrawingOpcodeClipEnd = 22,
    
    /* ClipRestore restores the state ClipBegin saved: the clip, and every
     * attribute (the transform, paints, opacities and so on) as it was
     * before ClipBegin. */
    kOXTGDrawingOpcodeClipRestore = 23,
    
    /* _Last is used for range checking on the main opcodes. */
    kOXTGDrawingOpcode_Last = kOXTGDrawingOpcodeClipRestore,
};

/* TRANSFORM OPCODES */

/* OXTGDrawingTransformOpcode defines the opcodes used to build a transform. */
enum OXTGDrawingTransformOpcode : uint8_t
{
    /* Identity defines the identity transform */
    kOXTGDrawingTransformOpcodeIdentity = 0,
    
    /* Affine defines a general affine transformation. It is defined by 6
     * scalars - a b c d tx ty. */
    kOXTGDrawingTransformOpcodeAffine = 1,
    
    /* _Last is used for range checking on the transform opcodes. */
    kOXTGDrawingTransformOpcode_Last = kOXTGDrawingTransformOpcodeAffine,
};

/* PAINT OPCODES */

/* OXTGDrawingPaintOpcode defines the opcodes used to build a paint. */
enum OXTGDrawingPaintOpcode : uint8_t
{
    /* None defines no paint. */
    kOXTGDrawingPaintOpcodeNone = 0,
    
    /* SolidColor defines a solid color paint. It is defined by 4 unit scalars -
     * red green blue alpha. */
    kOXTGDrawingPaintOpcodeSolidColor = 1,
    
    /* SolidLinearGradient defines a linear gradient paint. It is defined by:
     *   spread method : spread method opcode
     *   transform : transform opcode stream
     *   count : ramp length
     *   colors : count sets of 4 unit scalars - red green blue alpha
     *   stops : count array of unit scalars
     */
    kOXTGDrawingPaintOpcodeLinearGradient = 2,
    
    kOXTGDrawingPaintOpcodeRadialGradient = 3,
    
    kOXTGDrawingPaintOpcodeConicalGradient = 4,
    
    kOXTGDrawingPaintOpcodeCurrentColor = 5,
    
    /* _Last is used for range checking on the paint opcodes. */
    kOXTGDrawingPaintOpcode_Last = kOXTGDrawingPaintOpcodeCurrentColor,
};

/* SPREAD METHOD OPCODES */

/* OXTGDrawingSpreadMethodOpcode defines the opcodes used to specify the spread
 * method of a gradient. */
enum OXTGDrawingSpreadMethodOpcode : uint8_t
{
    kOXTGDrawingSpreadMethodOpcodePad = 0,
    kOXTGDrawingSpreadMethodOpcodeReflect = 1,
    kOXTGDrawingSpreadMethodOpcodeRepeat = 2,
    
    kOXTGDrawingSpreadMethodOpcode_Last = kOXTGDrawingSpreadMethodOpcodeRepeat,
};

/* FILL RULE OPCODES */

/* OXTGDrawingFillRuleOpcode defines the opcodes used to specify the fill-rule
 * attribute. */
enum OXTGDrawingFillRuleOpcode : uint8_t
{
    /* NonZero indicates that the non-zero winding rule should be used. */
    kOXTGDrawingFillRuleOpcodeNonZero = 0,
    
    /* EvenOdd indicates that the even-odd rule should be used. */
    kOXTGDrawingFillRuleOpcodeEvenOdd = 1,
    
    /* _Last is used for range checking on the fill rule opcodes. */
    kOXTGDrawingFillRuleOpcode_Last = kOXTGDrawingFillRuleOpcodeEvenOdd,
};

/* LINE JOIN OPCODES */

/* OXTGDrawingStrokeLineJoinOpcode defines the opcodes used to specify the
 * stroke-line-join attribute. */
enum OXTGDrawingStrokeLineJoinOpcode : uint8_t
{
    /* Bevel indicates that the bevel line join should be used. A bevel line
     * join uses a single line segment between the outer points of a join. */
    kOXTGDrawingStrokeLineJoinOpcodeBevel = 0,
    
    /* Round indicates that the round line join should be used. A round line
     * join uses a circular arc between the outer points of a join. */
    kOXTGDrawingStrokeLineJoinOpcodeRound = 1,
    
    /* Miter indicates that the miter line join should be used. A miter line
     * join extends the outer edges of a join so they meet in a point. Miter
     * joins fallback to a bevel join if the ratio of the angle and size between
     * them exceeds the miter-limit. */
    kOXTGDrawingStrokeLineJoinOpcodeMiter = 2,
    
    /* _Last is used for range checking on the line join opcodes. */
    kOXTGDrawingStrokeLineJoinOpcode_Last = kOXTGDrawingStrokeLineJoinOpcodeMiter
};

/* LINE CAP OPCODES */

/* OXTGDrawingStrokeLineCapOpcode defines the opcodes used to specify the
 * stroke-line-cap attribute. */
enum OXTGDrawingStrokeLineCapOpcode : uint8_t
{
    /* Butt indicates that the butt line cap should be used. A butt line cap
     * adds no cap to the ends of stroked lines. */
    kOXTGDrawingStrokeLineCapOpcodeButt = 0,
    
    /* Round indicates that the round line cap should be used. A round line cap
     * adds a half circle of diameter the stroke width to the ends of stroked
     * lines. */
    kOXTGDrawingStrokeLineCapOpcodeRound = 1,
    
    /* Square indicates that the square line cap should be used. A square line
     * cap adds a half square of size the stroke width to the ends of stroked
     * lines. */
    kOXTGDrawingStrokeLineCapOpcodeSquare = 2,
    
    /* _Last is used for range checking on the line cap opcodes. */
    kOXTGDrawingStrokeLineCapOpcode_Last = kOXTGDrawingStrokeLineCapOpcodeSquare
};

/* PATH OPCODES */

/* MGDrawingPathOpcodes defines the opcodes used to specify a path shape. */
enum OXTGDrawingPathOpcode : uint8_t
{
    /* End terminates a path definition. */
    kOXTGDrawingPathOpcodeEnd = 0,
    
    kOXTGDrawingPathOpcodeMoveTo = 1,
    kOXTGDrawingPathOpcodeLineTo = 2,
    kOXTGDrawingPathOpcodeHorizontalTo = 3,
    kOXTGDrawingPathOpcodeVerticalTo = 4,
    kOXTGDrawingPathOpcodeCubicTo = 5,
    kOXTGDrawingPathOpcodeSmoothCubicTo = 6,
    kOXTGDrawingPathOpcodeQuadraticTo= 7,
    kOXTGDrawingPathOpcodeSmoothQuadraticTo = 8,
    kOXTGDrawingPathOpcodeArcTo = 9,
    kOXTGDrawingPathOpcodeReflexArcTo = 10,
    kOXTGDrawingPathOpcodeReverseArcTo = 11,
    kOXTGDrawingPathOpcodeReverseReflexArcTo = 12,
    kOXTGDrawingPathOpcodeCloseSubpath = 13,
    
    kOXTGDrawingPathOpcode_Last = kOXTGDrawingPathOpcodeCloseSubpath,
};

inline bool OXTGDrawingPathOpcodeIsReflexArcTo(OXTGDrawingPathOpcode p_opcode)
{
    switch(p_opcode)
    {
    case kOXTGDrawingPathOpcodeReflexArcTo:
    case kOXTGDrawingPathOpcodeReverseReflexArcTo:
        return true;
    default:
        break;
    }
    return false;
}

inline bool OXTGDrawingPathOpcodeIsReverseArcTo(OXTGDrawingPathOpcode p_opcode)
{
    switch(p_opcode)
    {
    case kOXTGDrawingPathOpcodeReverseArcTo:
    case kOXTGDrawingPathOpcodeReverseReflexArcTo:
        return true;
    default:
        break;
    }
    return false;
}

/**/

/* OXTGDrawingVisitor is the interface expected from the Visitor type used by
 * the Execute methods in OXTGDrawingContext. */
struct OXTGDrawingVisitor
{
    /* Path Operations */
    
    void PathBegin(void);
    void PathMoveTo(bool is_relative, OXTGPoint p_point);
    void PathLineTo(bool is_relative, OXTGPoint p_point);
    void PathHorizontalTo(bool is_relative, OXTGFloat x);
    void PathVerticalTo(bool is_relative, OXTGFloat y);
    void PathCubicTo(bool is_relative, OXTGPoint p_a, OXTGPoint p_b, OXTGPoint p_point);
    void PathSmoothCubicTo(bool is_relative, OXTGPoint p_b, OXTGPoint p_point);
    void PathQuadraticTo(bool is_relative, OXTGPoint p_a, OXTGPoint p_point);
    void PathSmoothQuadraticTo(bool is_relative, OXTGPoint p_point);
    void PathArcTo(bool is_relative, bool is_reflex, bool is_reverse, OXTGPoint p_center, OXTGFloat rotation, OXTGPoint p_point);
    void PathCloseSubpath(void);
    void PathEnd(void);
    
    /* General Attribute Operations */
    
    void Transform(OXTGAffineTransform transform);
    
    /* Fill Attribute Operations */
    
    void FillPaint(const OXTGDrawingPaint& paint);
    void FillOpacity(OXTGFloat opacity);
    void FillRule(OXTGFillRule fill_rule);
   
    /* Stroke Attribute Operations */
    
    void StrokePaint(const OXTGDrawingPaint& paint);
    void StrokeOpacity(OXTGFloat opacity);
    void StrokeWidth(OXTGFloat width);
    void StrokeLineJoin(OXTGJoinStyle join_style);
    void StrokeLineCap(OXTGCapStyle cap_style);
    void StrokeDashArray(OXTSpan<const OXTGFloat> lengths);
    void StrokeDashOffset(OXTGFloat offset);
    void StrokeMiterLimit(OXTGFloat miter_limit);
    
    /* Shape Operations */
    
    void Rectangle(OXTGRectangle p_bounds, OXTGPoint p_radii);
    void Circle(OXTGPoint p_center, OXTGFloat r);
    void Ellipse(OXTGPoint p_center, OXTGSize p_radii);
    void Line(OXTGPoint p_from, OXTGPoint p_to);
    void Polyline(OXTSpan<const OXTGPoint> p_points);
    void Polygon(OXTSpan<const OXTGPoint> p_points);
    
    /* Clip Operations */
    
    void ClipBegin(void);
    void ClipEnd(void);
    void ClipRestore(void);
    
    /* Lifecycle Operations */

    void Start(OXTGRectangle p_src_rect, OXTGRectangle p_dst_rect);
    void Finish(bool p_error);
};

/* DRAWING CONTEXT */

/* OXTGDrawingStatus is used to indicate the current status of playback of a
 * drawing. */
enum OXTGDrawingStatus
{
    /* None indicates that there are no problems with the drawing so far. */
    kOXTGDrawingStatusNone,
    
    /* InvalidDrawing indicates that the drawing data is malformed and cannot
     * be unpacked. */
    kOXTGDrawingStatusInvalidDrawing,
    
    /* InvalidIdent indicates that the 3 main ident bytes do not match 'LCD'. */
    kOXTGDrawingStatusInvalidIdent,
    
    /* InvalidVersion indicates that the version is not recognised. */
    kOXTGDrawingStatusInvalidVersion,
    
    /* InvalidWidth indicates that the width field is not a valid value. */
    kOXTGDrawingStatusInvalidWidth,
    
    /* InvalidHeight indicates that the height field is not a valid value. */
    kOXTGDrawingStatusInvalidHeight,
    
    /* ScalarOverflow indicates that more scalars are required than are present.
     */
    kOXTGDrawingStatusScalarOverflow,
    
    /* OpcodeOverflow indicates that more opcodes are required than are present.
     */
    kOXTGDrawingStatusOpcodeOverflow,
    
    /* InvalidOpcode indicates that an undefined main opcode has been
     * encountered. */
    kOXTGDrawingStatusInvalidOpcode,
    
    /* InvalidPathOpcode indicates that an undefined path opcode has been
     * encountered. */
    kOXTGDrawingStatusInvalidPathOpcode
    ,
    /* InvalidPaintOpcode indicates that an undefined paint opcode has been
     * encountered. */
    kOXTGDrawingStatusInvalidPaintOpcode,
    
    /* InvalidTransformOpcode indicates that an undefined transform opcode has
     * been encountered. */
    kOXTGDrawingStatusInvalidTransformOpcode,
    
    /* InvalidFillRuleOpcode indicates that an undefined fill rule opcode has
     * been encountered. */
    kOXTGDrawingStatusInvalidFillRuleOpcode,
    
    /* InvalidStrokeLineJoinOpcode indicates that an undefined line join opcode
     * has been encountered. */
    kOXTGDrawingStatusInvalidStrokeLineJoinOpcode,
    
    /* InvalidStrokeLineCapOpcode indicates that an undefined line cap opcode
     * has been encountered. */
    kOXTGDrawingStatusInvalidStrokeLineCapOpcode,
    
    /* InvalidSpreadMethodOpcode indicates that an undefined spread method
     * opcode has been encountered. */
    kOXTGDrawingStatusInvalidSpreadMethodOpcode,
    
    /* InvalidPointArray indicates that a point array with an odd number of
     * scalars has been encountered. */
    kOXTGDrawingStatusInvalidPointArray,
};

/* OXTGDrawingByteStream is a simple class which wraps a byte array, allowing
 * decoding of individual and sequences of specific types. It is used to unpack
 * the drawing header. */
class OXTGDrawingByteStream
{
public:
    OXTGDrawingByteStream(OXTSpan<const byte_t> p_bytes)
        : m_bytes(p_bytes)
    {
    }

    /* Returns true if there are no more bytes to process. */
    bool IsFinished(void) const
    {
        return m_bytes.empty();
    }

    /* Singleton attempts to unpack a single field of type T. It returns true
     * if successful, or false if there are not enough bytes (sizeof(T)). */
    template<typename T>
    bool Singleton(T& r_singleton)
    {
        ssize_t t_singleton_size = sizeof(T);
        
        if (m_bytes.size() < t_singleton_size)
        {
            return false;
        }
        
        auto t_singleton_ptr = reinterpret_cast<const T *>(m_bytes.data());
        r_singleton = *t_singleton_ptr;
        
        m_bytes = m_bytes.subspan(t_singleton_size);
        
        return true;
    }
    
    /* Array attempts to unpack p_count fields of type T. It returns true if
     * successful, or false if there are not enough bytes (sizeof(T) * p_count).
     */
    template<typename T>
    bool Sequence(OXTSpan<const T>& r_sequence)
    {
        uint32_t t_size;
        if (!Singleton(t_size))
        {
            return false;
        }
        
        ssize_t t_byte_size = t_size * sizeof(T);
        
        if (m_bytes.size() < t_byte_size)
        {
            return false;
        }
        
        auto t_seq_ptr = reinterpret_cast<const T *>(m_bytes.data());
        
        r_sequence = OXTMakeSpan(t_seq_ptr, t_size);
        
        m_bytes = m_bytes.subspan(t_byte_size);
        
        return true;
    }

private:
    OXTSpan<const byte_t> m_bytes;
};

/* OXTGDrawingContext is a class which implements a visitor pattern over a
 * drawing. It unpacks the header on construction, and then allows execution
 * of the drawing by calling 'Execute' and passing a suitably defined Visitor
 * type. */
class OXTGDrawingContext
{
public:
    /* OXTGDrawingContext is the main constructor. It attempts to unpack the
     * drawing header, and sets up for main execution. If an error occurs
     * with setting up, the status field is set appropriately. */
    OXTGDrawingContext(OXTSpan<const byte_t> p_bytes)
    {
        OXTGDrawingByteStream t_stream(p_bytes);
        
        /* Unpack the header. If the size of the provided data does not match
         * what is expected by unpacking the data, then it is an
         * 'InvalidDrawing' */
        uint8_t t_ident_0, t_ident_1, t_ident_2, t_ident_version;
        if (!t_stream.Singleton(t_ident_0) ||
            !t_stream.Singleton(t_ident_1) ||
            !t_stream.Singleton(t_ident_2) ||
            !t_stream.Singleton(t_ident_version) ||
            !t_stream.Singleton(m_width) ||
            !t_stream.Singleton(m_height) ||
            !t_stream.Sequence(m_scalars) ||
            !t_stream.Sequence(m_opcodes) ||
            !t_stream.IsFinished())
        {
            m_status = kOXTGDrawingStatusInvalidDrawing;
            return;
        }
        
        /* Check the ident field is correct. */
        if (t_ident_0 != kOXTGDrawingIdent0 ||
            t_ident_1 != kOXTGDrawingIdent1 ||
            t_ident_2 != kOXTGDrawingIdent2)
        {
            m_status = kOXTGDrawingStatusInvalidIdent;
            return;
        }
        
        /* Check the version field is correct. */
        if (t_ident_version != kOXTGDrawingVersion)
        {
            m_status = kOXTGDrawingStatusInvalidVersion;
            return;
        }
        
        /* Check the width is valid. */
        if (m_width < 0)
        {
            m_status = kOXTGDrawingStatusInvalidWidth;
            return;
        }
        
        /* Check the height is valid. */
        if (m_height < 0)
        {
            m_status = kOXTGDrawingStatusInvalidHeight;
            return;
        }
    }
    
    /* IsRunning() returns true if the execution has encountered no problems.
     */
    bool IsRunning(void) const
    {
        return m_status == kOXTGDrawingStatusNone;
    }
    
    /* Opcode attempts to read the next opcode as a main opcode. */
    bool Opcode(OXTGDrawingOpcode& r_opcode)
    {
        return GeneralOpcode<OXTGDrawingOpcode,
                             kOXTGDrawingOpcode_Last,
                             kOXTGDrawingStatusInvalidOpcode>(r_opcode);
    }
    
    /* TransformOpcode attempts to read the next opcode as a transform opcode. */
    bool TransformOpcode(OXTGDrawingTransformOpcode& r_opcode)
    {
        return GeneralOpcode<OXTGDrawingTransformOpcode,
                             kOXTGDrawingTransformOpcode_Last,
                             kOXTGDrawingStatusInvalidTransformOpcode>(r_opcode);
    }
    
    /* PaintOpcode attempts to read the next opcode as a paint opcode. */
    bool PaintOpcode(OXTGDrawingPaintOpcode& r_opcode)
    {
        return GeneralOpcode<OXTGDrawingPaintOpcode,
                             kOXTGDrawingPaintOpcode_Last,
                             kOXTGDrawingStatusInvalidPaintOpcode>(r_opcode);
    }
    
    /* PathOpcode attempts to read the next opcode as a path opcode. */
    bool PathOpcode(OXTGDrawingPathOpcode& r_opcode)
    {
        return GeneralOpcode<OXTGDrawingPathOpcode,
                             kOXTGDrawingPathOpcode_Last,
                             kOXTGDrawingStatusInvalidPathOpcode>(r_opcode);
    }
    
    /* FillRuleOpcode attempts to read the next opcode as a fill rule opcode. */
    bool FillRuleOpcode(OXTGDrawingFillRuleOpcode& r_opcode)
    {
        return GeneralOpcode<OXTGDrawingFillRuleOpcode,
                             kOXTGDrawingFillRuleOpcode_Last,
                             kOXTGDrawingStatusInvalidFillRuleOpcode>(r_opcode);
    }
    
    /* StrokeLineJoin attempts to read the next opcode as a line join opcode. */
    bool StrokeLineJoinOpcode(OXTGDrawingStrokeLineJoinOpcode& r_opcode)
    {
        return GeneralOpcode<OXTGDrawingStrokeLineJoinOpcode,
                             kOXTGDrawingStrokeLineJoinOpcode_Last,
                             kOXTGDrawingStatusInvalidStrokeLineJoinOpcode>(r_opcode);
    }
    
    /* StrokeLineCape attempts to read the next opcode as a line cap opcode. */
    bool StrokeLineCapOpcode(OXTGDrawingStrokeLineCapOpcode& r_opcode)
    {
        return GeneralOpcode<OXTGDrawingStrokeLineCapOpcode,
                             kOXTGDrawingStrokeLineCapOpcode_Last,
                             kOXTGDrawingStatusInvalidStrokeLineCapOpcode>(r_opcode);
    }
    
    /* SpreadMethodOpcode attempts to read the next opcode as a spread method
     * opcode. */
    bool SpreadMethodOpcode(OXTGDrawingSpreadMethodOpcode& r_opcode)
    {
        return GeneralOpcode<OXTGDrawingSpreadMethodOpcode,
                             kOXTGDrawingSpreadMethodOpcode_Last,
                             kOXTGDrawingStatusInvalidSpreadMethodOpcode>(r_opcode);
    }
    
    /* Count attempts to read an non-negative integer from the opcode stream.
     * Non-negative integers are encoded as the drawing library's compiler
     * writes them (_svgEncodeIndex): seven bits a byte, the least significant
     * first, with the top bit of every byte but the last set.
     *
     * OXT-Beyond: this used to take the first byte as the most significant,
     * shift by eight bits, and go on while bit 6 (0x40) was set, so any count
     * of 64 or more (a polygon or polyline of 32 points, read as a count of
     * scalars) was misread: the shape drew nothing, or garbage, and the rest
     * of the drawing was lost. Every count below 64 is one byte under both
     * readings, so a drawing that drew correctly before draws the same. */
    bool Count(ssize_t& r_count)
    {
        /* Start the read count at zero, each byte will be accumulated into it
         */
        ssize_t t_count = 0;
        unsigned int t_shift = 0;
    
        /* Opcode bytes are processed until we reach a termination condition. */
        for(;;)
        {
            /* If the end of the opcode stream is reached, then indicate 
             * overflow. */
            if (m_pc == m_opcodes.size())
            {
                m_status = kOXTGDrawingStatusOpcodeOverflow;
                return false;
            }
            
            /* A count wider than 28 bits is more than any drawing can hold:
             * treat it as running off the end of the stream. */
            if (t_shift > 21)
            {
                m_status = kOXTGDrawingStatusOpcodeOverflow;
                return false;
            }
            
            /* Fetch the next limb of the integer and increment the pc. */
            uint8_t t_next_limb = m_opcodes[m_pc++];
            
            /* Accumulate the limb into the current count, making sure to mask
             * out the top bit of the limb. */
            t_count |= ssize_t(t_next_limb & 0x7f) << t_shift;
            t_shift += 7;
            
            /* If the top bit of the limb is zero, then the integer is complete.
             */
            if ((t_next_limb & 0x80) == 0)
            {
                break;
            }
        }
    
        /* Return the accumulated integer. */
        r_count = t_count;
    
        return true;
    }
    
    /* Scalar attempts to read the next scalar from the scalar stream. If the
     * end of the scalar stream has been reached, ScalarOverflow is indicated
     * and false is returned. Otherwise, the next scalar is placed in r_scalar
     * and true is returned. */
    bool Scalar(OXTGFloat& r_scalar)
    {
        /* If the scalar counter is at the end of the scalar stream, then
         * indicate ScalarOverflow and return false. */
        if (m_sc == m_scalars.size())
        {
            m_status = kOXTGDrawingStatusScalarOverflow;
            return false;
        }
        
        /* Place the next scalar in r_scalar and increment the scalar counter. */
        r_scalar = m_scalars[m_sc++];
        
        return true;
    }
    
    /* Scalars attempts to read p_count scalars from the scalar stream. If there
     * are not enough scalars left then ScalarOverflow is indicated and false is
     * returned. Otherwise, the pointer to the base of the scalars is returned
     * in r_scalars and true is returned. */
    bool Scalars(ssize_t p_count, OXTSpan<const OXTGFloat>& r_scalars)
    {
        /* If there are not enough scalars left to satisfy the request then
         * indicate ScalarOverflow and return false. */
        if (m_sc + p_count > m_scalars.size())
        {
            m_status = kOXTGDrawingStatusScalarOverflow;
            return false;
        }
        
        /* Place the base of the scalar array in r_scalars. */
        r_scalars = m_scalars.subspan(m_sc, p_count);
        
        /* Increment the scalar counter */
        m_sc += p_count;
        
        return true;
    }
    
    bool UnitScalars(ssize_t p_count, OXTSpan<const OXTGFloat>& r_scalars)
    {
        return Scalars(p_count, r_scalars);
    }
    
    /* LengthScalars attempts to read p_count length scalars - a length scalar
     * is non-negative scalar. */
    bool LengthScalars(ssize_t p_count, OXTSpan<const OXTGFloat>& r_scalars)
    {
        return Scalars(p_count, r_scalars);
    }
    
    /* CoordinateScalars attempts to read p_count coordinate scalars. */
    bool CoordinateScalars(ssize_t p_count, OXTSpan<const OXTGFloat>& r_scalars)
    {
        return Scalars(p_count, r_scalars);
    }
    
    /* Coordinate scalar attempte to read a single coordinate scalar. */
    bool CoordinateScalar(OXTGFloat& r_coord_scalar)
    {
        return Scalar(r_coord_scalar);
    }
    
    /* UnitScalar attempts to read a single unit scalar - a unit scalar is a
     * scalar in the range [0, 1]. */
    bool UnitScalar(OXTGFloat& r_unit_scalar)
    {
        return Scalar(r_unit_scalar);
    }
    
    /* LengthScalar attempts to read a single length scalar. */
    bool LengthScalar(OXTGFloat& r_length_scalar)
    {
        return Scalar(r_length_scalar);
    }
    
    /* PositiveScalar attempts to read a single positive scalar - a positive
     * scalar is a scalar in the range [1, +inf). */
    bool PositiveScalar(OXTGFloat& r_positive_scalar)
    {
        return Scalar(r_positive_scalar);
    }
    
    /* AngleScalar attempts to read a single angle scalar. */
    bool AngleScalar(OXTGFloat& r_angle_scalar)
    {
        return Scalar(r_angle_scalar);
    }
    
    /* Point attempts to read a point defined as two coordinate scalars - x y. */
    bool Point(OXTGPoint& r_point)
    {
        if (!CoordinateScalar(r_point.x) ||
            !CoordinateScalar(r_point.y))
        {
            return false;
        }
        return true;
    }
    
    /* Size attempts to read a size defined as two length scalars - rx ry. */
    bool Size(OXTGSize& r_size)
    {
        if (!LengthScalar(r_size.width) ||
            !LengthScalar(r_size.height))
        {
            return false;
        }
        return true;
    }
    
    /* AffineTransform attempts to read an transform defined as size scalars. */
    bool AffineTransform(OXTGAffineTransform& r_transform)
    {
        if (!Scalar(r_transform.a) ||
            !Scalar(r_transform.b) ||
            !Scalar(r_transform.c) ||
            !Scalar(r_transform.d) ||
            !Scalar(r_transform.tx) ||
            !Scalar(r_transform.ty))
        {
            return false;
        }
        return true;
    }
    
    /* Rectangle attempts to read a rectangle defined as four scalars - x, y
     * width, height. */
    bool Rectangle(OXTGRectangle& r_rect)
    {
        if (!CoordinateScalar(r_rect.origin.x) ||
            !CoordinateScalar(r_rect.origin.y) ||
            !LengthScalar(r_rect.size.width) ||
            !LengthScalar(r_rect.size.height))
        {
            return false;
        }
        return true;
    }
    
    /* SolidColor attempts to read a solid color defined as three unit scalars -
     * red, green, blue. */
    bool SolidColor(OXTGDrawingSolidColor& r_color)
    {
        if (!UnitScalar(r_color.red) ||
            !UnitScalar(r_color.green) ||
            !UnitScalar(r_color.blue) ||
            !UnitScalar(r_color.alpha))
        {
            return false;
        }
        return true;
    }
    
    /* LengthArray attempts to read an array of scalars, using a count fetched
     * from the opcode stream. */
    bool LengthArray(OXTSpan<const OXTGFloat>& r_lengths)
    {
        ssize_t t_count;
        if (!Count(t_count))
        {
            return false;
        }
        
        if (!Scalars(t_count, r_lengths))
        {
            return false;
        }
        
        return true;
    }
    
    /* PointArray attempts to read an array of coordinate scalar pairs, using
     * a count fetched from the opcode stream. Currently the count encoded in
     * the opcode stream indicates the number of scalars, not points. If the
     * fetched count is odd, then InvalidPointArray is indicated and false is
     * returned. */
    bool PointArray(OXTSpan<const OXTGPoint>& r_points)
    {
        /* Read the number of scalars to expect from the opcode stream. */
        ssize_t t_scalar_count;
        if (!Count(t_scalar_count))
        {
            return false;
        }
        
        /* Check that the count is even. */
        if (t_scalar_count % 2 != 0)
        {
            m_status = kOXTGDrawingStatusInvalidPointArray;
            return false;
        }
        
        /* Fetch t_scalar_count scalars from the scalar stream. */
        OXTSpan<const OXTGFloat> t_scalars;
        if (!CoordinateScalars(t_scalar_count, t_scalars))
        {
            return false;
        }
        
        r_points = OXTMakeSpan(reinterpret_cast<const OXTGPoint*>(t_scalars.data()),
                              t_scalars.size() / 2);
        
        return true;
    }
    
    bool Ramp(OXTGDrawingRamp& r_ramp)
    {
        if (!Count(r_ramp.count))
        {
            return false;
        }
        
        OXTSpan<const OXTGFloat> t_color_scalars;
        if (!UnitScalars(r_ramp.count * 4, t_color_scalars))
        {
            return false;
        }
        r_ramp.colors = reinterpret_cast<const OXTGDrawingSolidColor*>(t_color_scalars.data());
        
        OXTSpan<const OXTGFloat> t_offset_scalars;
        if (!UnitScalars(r_ramp.count, t_offset_scalars))
        {
            return false;
        }
        r_ramp.offsets = t_offset_scalars.data();
        
        return true;
    }
    
    bool Gradient(OXTGDrawingGradient& r_gradient)
    {
        OXTGDrawingSpreadMethodOpcode t_spread_opcode;
        if (!SpreadMethodOpcode(t_spread_opcode))
        {
            return false;
        }
        switch(t_spread_opcode)
        {
            case kOXTGDrawingSpreadMethodOpcodePad:
                r_gradient.spread = kOXTGGradientSpreadMethodPad;
                break;
            case kOXTGDrawingSpreadMethodOpcodeReflect:
                r_gradient.spread = kOXTGGradientSpreadMethodReflect;
                break;
            case kOXTGDrawingSpreadMethodOpcodeRepeat:
                r_gradient.spread = kOXTGGradientSpreadMethodRepeat;
                break;
        }

        if (!Transform(r_gradient.transform))
        {
            return false;
        }
        if (!Ramp(r_gradient.ramp))
        {
            return false;
        }
        
        return true;
    }
    
    bool Transform(OXTGAffineTransform& r_transform)
    {
        OXTGDrawingTransformOpcode t_opcode;
        if (!TransformOpcode(t_opcode))
        {
            return false;
        }
        
        switch(t_opcode)
        {
            case kOXTGDrawingTransformOpcodeIdentity:
                r_transform = OXTGAffineTransformMakeIdentity();
                break;
                
            case kOXTGDrawingTransformOpcodeAffine:
                if (!AffineTransform(r_transform))
                {
                    return false;
                }
                break;
        }
        
        return true;
    }
    
    bool Paint(OXTGDrawingPaint& r_paint)
    {
        OXTGDrawingPaintOpcode t_opcode;
        if (!PaintOpcode(t_opcode))
        {
            return false;
        }
        
        switch(t_opcode)
        {
            case kOXTGDrawingPaintOpcodeNone:
                r_paint.type = kOXTGDrawingPaintTypeNone;
                break;
                
            case kOXTGDrawingPaintOpcodeSolidColor:
                r_paint.type = kOXTGDrawingPaintTypeSolidColor;
                if (!SolidColor(r_paint.solid_color))
                {
                    return false;
                }
                break;
            
            case kOXTGDrawingPaintOpcodeLinearGradient:
                r_paint.type = kOXTGDrawingPaintTypeLinearGradient;
                if (!Gradient(r_paint.gradient))
                {
                    return false;
                }
                break;
                
            case kOXTGDrawingPaintOpcodeRadialGradient:
                r_paint.type = kOXTGDrawingPaintTypeRadialGradient;
                if (!Gradient(r_paint.gradient))
                {
                    return false;
                }
                break;
                
            case kOXTGDrawingPaintOpcodeConicalGradient:
                r_paint.type = kOXTGDrawingPaintTypeConicalGradient;
                if (!Gradient(r_paint.gradient))
                {
                    return false;
                }
                if (!Point(r_paint.conical_gradient.focal_point))
                {
                    return false;
                }
                if (!LengthScalar(r_paint.conical_gradient.focal_radius))
                {
                    return false;
                }
                break;
            
            case kOXTGDrawingPaintOpcodeCurrentColor:
                r_paint.type = kOXTGDrawingPaintTypeCurrentColor;
                break;
        }
        
        return true;
    }
    
    /* Execute runs the drawing program using VisitorT to perform the
     * operations. The rect into which the drawing should be 'rendered' is
     * indicated in p_dst_rect. */
    template<typename VisitorT>
    void Execute(VisitorT& visitor, OXTGRectangle p_src_rect, OXTGRectangle p_dst_rect);
    
private:
     /* GeneralOpcode reads the next opcode from the opcode stream. If there is
     * no opcode then OpcodeOverflow is flagged and false is returned. The
     * retrieved opcode is checked to ensure it is defined (that is bounded by
     * LastV) and if it is not, then StatusV is flagged and false is returned.
     * Otherwise, the opcode is placed in r_opcode and true is returned. */
    template<typename T, T LastV, OXTGDrawingStatus StatusV>
    bool GeneralOpcode(T& r_opcode)
    {
        /* If the program counter is at the end of the opcode stream, then there
         * is no opcode to fetch, so flag Overflow. */
        if (m_pc == m_opcodes.size())
        {
            m_status = kOXTGDrawingStatusOpcodeOverflow;
            return false;
        }
        
        /* Fetch the next opcode as opcode type T and advance the program
         * counter by one. */
        T t_opcode = T(m_opcodes[m_pc++]);
        
        /* Check that the opcode is in bounds for the opcode type. */
        if (t_opcode > LastV)
        {
            m_status = StatusV;
            return false;
        }
        
        r_opcode = t_opcode;
        
        return true;
    }
    
    /* ExecutePath runs a path opcode stream into the provided
     * visitor. */
    template<typename VisitorT>
    void ExecutePath(VisitorT& visitor);
     
    /**/
    
    /* m_status indicates the current state of the context. If this is not
     * None, then an error has occured. */
    OXTGDrawingStatus m_status = kOXTGDrawingStatusNone;
    
    /* m_pc indicates the current position in the opcode stream. */
    ssize_t m_pc = 0;
    
    /* m_sc indicates the current position in the scalar stream. */
    ssize_t m_sc = 0;
    
    /* m_opcodes / m_opcode_count define the (const) array of opcodes which are
     * defined by the drawing. */
    OXTSpan<const byte_t> m_opcodes;
    
    /* m_scalars / m_scalar_count define the (const) array of scalars which are
     * defined by the drawing. */
    OXTSpan<const OXTGFloat> m_scalars;
    
    /* m_width is the unpacked width field from the drawing. This is initialized
     * on construction of the context. */
    OXTGFloat m_width = 0.0f;
    
    /* m_height is the unpacked height field from the drawing. This is initialized
     * on construction of the context. */
    OXTGFloat m_height = 0.0f;
};

/* The (template based) implementation of the Execute method. */
template<typename VisitorT>
void OXTGDrawingContext::Execute(VisitorT& p_visitor, OXTGRectangle p_src_rect, OXTGRectangle p_dst_rect)
{
    /* If the width / height are zero. Then do nothing. */
    if (m_width == 0.0 ||
        m_height == 0.0)
    {
        return;
    }

    /* Start the visitor. */
    p_visitor.Start(p_src_rect, p_dst_rect);
    
    /* Loop until the status ceases to be None. */
    while(m_status == kOXTGDrawingStatusNone)
    {
        /* Fetch the next (main) opcode. */
        OXTGDrawingOpcode t_opcode;
        if (!Opcode(t_opcode))
        {
            break;
        }
        
        /* If End is encountered, then the drawing is finished so break. */
        if (t_opcode == kOXTGDrawingOpcodeEnd)
        {
            break;
        }
        
        /* Dispatch to the appropriate method for each opcode. */
        switch(t_opcode)
        {
            /* End has already been handled, so this shouldn't happen. */
            case kOXTGDrawingOpcodeEnd:
            {
                OXTUnreachable();
            }
            break;
               
            /* Transform opcodes require executing a transform opcode stream. */
            case kOXTGDrawingOpcodeTransform:
            {
                OXTGAffineTransform t_transform;
                if (!Transform(t_transform))
                {
                    break;
                }
                p_visitor.Transform(t_transform);
            }
            break;
            
            /* FillPaint / StrokePaint require executing a paint opcode stream.
             * The attribute to apply is passed to the visitor after the paint
             * has been executed. */
            case kOXTGDrawingOpcodeFillPaint:
            case kOXTGDrawingOpcodeStrokePaint:
            {
                OXTGDrawingPaint t_paint;
                if (!Paint(t_paint))
                {
                    break;
                }
                if (t_opcode == kOXTGDrawingOpcodeFillPaint)
                {
                    p_visitor.FillPaint(t_paint);
                }
                else
                {
                    p_visitor.StrokePaint(t_paint);
                }
            }
            break;
                
            /* FillOpacity / StrokeOpacity set the corresponding attribute. */
            case kOXTGDrawingOpcodeFillOpacity:
            case kOXTGDrawingOpcodeStrokeOpacity:
            {
                /* Fetch the requested opacity as a unit scalar. */
                OXTGFloat t_opacity;
                if (!UnitScalar(t_opacity))
                {
                    break;
                }
                
                /* Visit the appropriate method depending on which opcode was
                 * encountered. */
                if (t_opcode == kOXTGDrawingOpcodeFillOpacity)
                {
                    p_visitor.FillOpacity(t_opacity);
                }
                else
                {
                    p_visitor.StrokeOpacity(t_opacity);
                }
            }
            break;
            
            /* FillRule visits the FillRule method of the visitor. */
            case kOXTGDrawingOpcodeFillRule:
            {
                /* Fetch the fill rule opcode to apply. */
                OXTGDrawingFillRuleOpcode t_fill_rule_opcode;
                if (!FillRuleOpcode(t_fill_rule_opcode))
                {
                    break;
                }
                
                /* Determine the fill rule type from the opcode. */
                OXTGFillRule t_fill_rule;
                switch(t_fill_rule_opcode)
                {
                    case kOXTGDrawingFillRuleOpcodeNonZero:
                        t_fill_rule = kOXTGFillRuleNonZero;
                        break;
                    case kOXTGDrawingFillRuleOpcodeEvenOdd:
                        t_fill_rule = kOXTGFillRuleEvenOdd;
                        break;
                }
                
                /* Visit the visitor method. */
                p_visitor.FillRule(t_fill_rule);
            }    
            break;
            
            /* StrokeWidth visits the StrokeWidth method of the visitor. */
            case kOXTGDrawingOpcodeStrokeWidth:
            {
                /* Fetch the requested width as a length scalar. */
                OXTGFloat t_width;
                if (!LengthScalar(t_width))
                {
                    break;
                }
                
                /* Visit the visitor method. */
                p_visitor.StrokeWidth(t_width);
            }
            break;
            
            /* StrokeLineJoin visits the StrokeLineJoin method of the visitor. */
            case kOXTGDrawingOpcodeStrokeLineJoin:
            {
                /* Fetch the requested line join as a LineJoin opcode. */
                OXTGDrawingStrokeLineJoinOpcode t_line_join_opcode;
                if (!StrokeLineJoinOpcode(t_line_join_opcode))
                {
                    break;
                }
                
                /* Determine the join style from the opcode. */
                OXTGJoinStyle t_join_style;
                switch(t_line_join_opcode)
                {
                    case kOXTGDrawingStrokeLineJoinOpcodeBevel:
                        t_join_style = kOXTGJoinStyleBevel;
                        break;
                    case kOXTGDrawingStrokeLineJoinOpcodeRound:
                        t_join_style = kOXTGJoinStyleRound;
                        break;
                    case kOXTGDrawingStrokeLineJoinOpcodeMiter:
                        t_join_style = kOXTGJoinStyleMiter;
                        break;
                }
                
                /* Visit the visitor method. */
                p_visitor.StrokeLineJoin(t_join_style);
            }    
            break;
                
            /* StrokeLineCap visits the StrokeLineCap method of the visitor. */
            case kOXTGDrawingOpcodeStrokeLineCap:
            {
                /* Fetch the requested line cap as a LineCapOpcode. */
                OXTGDrawingStrokeLineCapOpcode t_line_cap_opcode;
                if (!StrokeLineCapOpcode(t_line_cap_opcode))
                {
                    break;
                }
                
                /* Determine the cap style from the opcode. */
                OXTGCapStyle t_cap_style;
                switch(t_line_cap_opcode)
                {
                    case kOXTGDrawingStrokeLineCapOpcodeButt:
                        t_cap_style = kOXTGCapStyleButt;
                        break;
                    case kOXTGDrawingStrokeLineCapOpcodeRound:
                        t_cap_style = kOXTGCapStyleRound;
                        break;
                    case kOXTGDrawingStrokeLineCapOpcodeSquare:
                        t_cap_style = kOXTGCapStyleSquare;
                        break;
                }
                
                /* Visit the visitor method. */
                p_visitor.StrokeLineCap(t_cap_style);
            }    
            break;
                
            /* StrokeDashArray visits the StrokeDashArray method of the visitor.
             */
            case kOXTGDrawingOpcodeStrokeDashArray:
            {
                /* Fetch the requested dash array as a length array (the count
                 * is encoded in the opcode stream). */
                OXTSpan<const OXTGFloat> t_lengths;
                if (!LengthArray(t_lengths))
                {
                    break;
                }
                
                /* Visit the visitor method. */
                p_visitor.StrokeDashArray(t_lengths);
            }
            break;
            
            /* StrokeDashOffset visits the StrokeDashOffset method of the
             * visitor. */
            case kOXTGDrawingOpcodeStrokeDashOffset:
            {
                /* Fetch the requested dash offset as a length scalar. */
                OXTGFloat t_offset;
                if (!LengthScalar(t_offset))
                {
                    break;
                }
                
                /* Visit the visitor method. */
                p_visitor.StrokeDashOffset(t_offset);
            }
            break;
                
            /* StrokeMiterLimit visits the StrokeMiterLimit method of the
             * visitor. */
            case kOXTGDrawingOpcodeStrokeMiterLimit:
            {
                /* Fetch the requested miter limit as a positive scalar. */
                OXTGFloat t_miter_limit;
                if (!PositiveScalar(t_miter_limit))
                {
                    break;
                }
                
                /* Visit the visitor method. */
                p_visitor.StrokeMiterLimit(t_miter_limit);
            }
            break;
            
            /* Rectangle visits the Rectangle method of the visitor. */
            case kOXTGDrawingOpcodeRectangle:
            {
                /* Fetch the requested (rounded) rectangle's geometry. The
                 * geometry is encoded as scalars:
                 *   x, y : coordinate scalars
                 *   width, height : length scalars
                 */
                OXTGRectangle t_bounds;
                if (!Rectangle(t_bounds))
                {
                    break;
                }
                
                /* Visit the visitor method. */
                p_visitor.Rectangle(t_bounds);
            }
            break;
            
            /* RoundedRectangle visits the RoundedRectangle method of the visitor. */
            case kOXTGDrawingOpcodeRoundedRectangle:
            {
                /* Fetch the requested (rounded) rectangle's geometry. The
                 * geometry is encoded as scalars:
                 *   x, y : coordinate scalars
                 *   width, height : length scalars
                 *   rx, ry : length scalars
                 */
                OXTGRectangle t_bounds;
                OXTGSize t_radii;
                if (!Rectangle(t_bounds) ||
                    !Size(t_radii))
                {
                    break;
                }
                
                /* Visit the visitor method. */
                p_visitor.RoundedRectangle(t_bounds, t_radii);
            }
            break;
                
            /* Circle visits the Circle method of the visitor. */
            case kOXTGDrawingOpcodeCircle:
            {
                /* Fetch the requested circle's geometry. The geometry is
                 * encoded as scalars:
                 *   cx, cy : coordinate scalars
                 *   r : length scalar
                 */
                OXTGPoint t_center;
                OXTGFloat t_radius;
                if (!Point(t_center) ||
                    !LengthScalar(t_radius))
                {
                    break;
                }
                
                /* Visit the visitor method. */
                p_visitor.Circle(t_center, t_radius);
            }
            break;
            
            /* Ellipse visits the Ellipse method of the visitor. */
            case kOXTGDrawingOpcodeEllipse:
            {
                /* Fetch the requested ellipse's geometry. The geometry is
                 * encoded as scalars:
                 *   cx, cy : coordinate scalars
                 *   rx, ry : length scalars
                 */
                OXTGPoint t_center;
                OXTGSize t_radii;
                if (!Point(t_center) ||
                    !Size(t_radii))
                {
                    break;
                }
                
                /* Visit the visitor method. */
                p_visitor.Ellipse(t_center, t_radii);
            }
            break;
                
            /* Line visits the Line method of the visitor. */
            case kOXTGDrawingOpcodeLine:
            {
                /* Fetch the requested line's geometry. The geometry is
                 * encoded as scalars:
                 *   x1, y1 : coordinate scalars
                 *   x2, y2 : coordinate scalars
                 */
                OXTGPoint t_from, t_to;
                if (!Point(t_from) ||
                    !Point(t_to))
                {
                    break;
                }
                
                /* Visit the visitor method. */
                p_visitor.Line(t_from, t_to);
            }
            break;
                
            /* Polygon/Polyline visit the Polygon/Polyline methods of the
             * visitor. */
            case kOXTGDrawingOpcodePolygon:
            case kOXTGDrawingOpcodePolyline:
            {
                /* Fetch the requested shape's geometry. The geometry is 
                 * encoded as a point array - the number of points (reflected
                 * as scalar count) in the opcode stream. */
                OXTSpan<const OXTGPoint> t_points;
                if (!PointArray(t_points))
                {
                    break;
                }
                
                /* Visit the appropriate visitor method depending on the opcode.
                 */
                if (t_opcode == kOXTGDrawingOpcodePolygon)
                {
                    p_visitor.Polygon(t_points);
                }
                else
                {
                    p_visitor.Polyline(t_points);
                }
            }
            break;
            
            /* Path executes a path opcode stream, causing appropriate Path
             * methods to be visited in the visitor. The path visit is bounded
             * by a visit of PathBegin and PathEnd. */
            case kOXTGDrawingOpcodePath:
            {
                ExecutePath(p_visitor);
            }
            break;
            
            /* The clip opcodes have no operands. */
            case kOXTGDrawingOpcodeClipBegin:
                p_visitor.ClipBegin();
                break;
                
            case kOXTGDrawingOpcodeClipEnd:
                p_visitor.ClipEnd();
                break;
                
            case kOXTGDrawingOpcodeClipRestore:
                p_visitor.ClipRestore();
                break;
        }
    }
    
    /* Tell the visitor that visiting has terminated - whether an error occurred
     * or not is flagged by the bool parameter. (None means no error, everything
     * else means error). */
    p_visitor.Finish(m_status != kOXTGDrawingStatusNone);
}

/* The (template based) implementation of the ExecutePath method. */
template<typename VisitorT>
void OXTGDrawingContext::ExecutePath(VisitorT& p_visitor)
{
    p_visitor.PathBegin();
    
    while(IsRunning())
    {
        OXTGDrawingPathOpcode t_opcode;
        if (!PathOpcode(t_opcode))
        {
            break;
        }
        
        if (t_opcode == kOXTGDrawingPathOpcodeEnd)
        {
            p_visitor.PathEnd();
            break;
        }
        
        switch(t_opcode)
        {
            case kOXTGDrawingPathOpcodeEnd:
            {
                OXTUnreachable();
            }
            break;
                
            case kOXTGDrawingPathOpcodeMoveTo:
            {
                OXTGPoint t_point;
                if (!Point(t_point))
                {
                    break;
                }
                p_visitor.PathMoveTo(t_point);
            }
            break;
                
            case kOXTGDrawingPathOpcodeLineTo:
            {
                OXTGPoint t_point;
                if (!Point(t_point))
                {
                    break;
                }
                p_visitor.PathLineTo(t_point);
            }
            break; 
            
            case kOXTGDrawingPathOpcodeHorizontalTo:
            {
                OXTGFloat t_x;
                if (!CoordinateScalar(t_x))
                {
                    break;
                }
                p_visitor.PathHorizontalTo(t_x);
            }
            break;
                
            case kOXTGDrawingPathOpcodeVerticalTo:
            {
                OXTGFloat t_y;
                if (!CoordinateScalar(t_y))
                {
                    break;
                }
                p_visitor.PathVerticalTo(t_y);
            }
            break;
                
            case kOXTGDrawingPathOpcodeCubicTo:
            {
                OXTGPoint t_a, t_b, t_point;
                if (!Point(t_a) ||
                    !Point(t_b) ||
                    !Point(t_point))
                {
                    break;
                }
                p_visitor.PathCubicTo(t_a,
                                      t_b,
                                      t_point);
            }
            break;
                
            case kOXTGDrawingPathOpcodeSmoothCubicTo:
            {
                OXTGPoint t_a, t_point;
                if (!Point(t_a) ||
                    !Point(t_point))
                {
                    break;
                }
                p_visitor.PathSmoothCubicTo(t_a,
                                            t_point);
            }
            break;
                
            case kOXTGDrawingPathOpcodeQuadraticTo:
            {
                OXTGPoint t_a, t_point;
                if (!Point(t_a) ||
                    !Point(t_point))
                {
                    break;
                }
                p_visitor.PathQuadraticTo(t_a,
                                          t_point);
            }
            break;
                
            case kOXTGDrawingPathOpcodeSmoothQuadraticTo:
            {
                OXTGPoint t_point;
                if (!Point(t_point))
                {
                    break;
                }
                p_visitor.PathSmoothQuadraticTo(t_point);
            }
            break;
                
            case kOXTGDrawingPathOpcodeArcTo:
            case kOXTGDrawingPathOpcodeReflexArcTo:
            case kOXTGDrawingPathOpcodeReverseArcTo:
            case kOXTGDrawingPathOpcodeReverseReflexArcTo:
            {
                OXTGSize t_radii;
                OXTGFloat t_rotation;
                OXTGPoint t_point;
                if (!Size(t_radii) ||
                    !AngleScalar(t_rotation) ||
                    !Point(t_point))
                {
                    break;
                }
                
                p_visitor.PathArcTo(OXTGDrawingPathOpcodeIsReflexArcTo(t_opcode),
                                    OXTGDrawingPathOpcodeIsReverseArcTo(t_opcode),
                                    t_radii,
                                    t_rotation,
                                    t_point);
            }
            break;
            
            case kOXTGDrawingPathOpcodeCloseSubpath:
            {
                p_visitor.PathCloseSubpath();
            }
            break;
        }
    }
}

/******************************************************************************/

/* OXTGDrawingRenderVisitor implements a visitor for the Execute method(s)
 * required by OXTGDrawingContext. It performs rendering of a drawing using
 * a OXTGContext. */
struct OXTGDrawingRenderVisitor
{
    OXTGContextRef gcontext = nullptr;
    OXTGPaintRef current_color = nullptr;

    /**/
    
    OXTGPoint first_point = {0, 0};
    OXTGPoint last_point = {0, 0};
    OXTGPoint last_control_point = {0, 0};
    OXTGDrawingPathOpcode last_curve_opcode = kOXTGDrawingPathOpcodeEnd;
    
    /* Clipping (OXT-Beyond). transform is the drawing's transform as last
     * set; clip_path, between ClipBegin and ClipEnd, gathers the clip's
     * shapes, each built in shape_path and moved into clip_path under its
     * transform when it ends; clip_depth counts the states ClipBegin saved
     * that ClipRestore has not restored, so Finish can restore them. */
    OXTGAffineTransform transform = OXTGAffineTransformMakeIdentity();
    OXTGPathRef clip_path = nullptr;
    OXTGPathRef shape_path = nullptr;
    uindex_t clip_depth = 0;
    
    /**/

    OXTGPoint HorizontalPoint(OXTGFloat p_x)
    {
        return OXTGPointMake(p_x, last_point.y);
    }
    
    OXTGPoint VerticalPoint(OXTGFloat p_y)
    {
        return OXTGPointMake(last_point.x, p_y);
    }
    
    /**/
    
    void PathBegin(void)
    {
        if (clip_path == nullptr)
        {
            OXTGContextBeginPath(gcontext);
        }
        
        last_curve_opcode = kOXTGDrawingPathOpcodeEnd;
        first_point = last_point = OXTGPointMake(0.0, 0.0);
    }
    
    void PathMoveTo(OXTGPoint p_point)
    {
        if (Clipping())
            OXTGPathMoveTo(shape_path, p_point);
        else
            OXTGContextMoveTo(gcontext, p_point);
        
        last_curve_opcode = kOXTGDrawingPathOpcodeEnd;
        first_point = last_point = p_point;
    }
    
    void PathLineTo(OXTGPoint p_point)
    {
        AddLineTo(p_point);
        
        last_curve_opcode = kOXTGDrawingPathOpcodeEnd;
        last_point = p_point;
    }
    
    void PathHorizontalTo(OXTGFloat p_x)
    {
        OXTGPoint t_point = HorizontalPoint(p_x);
        AddLineTo(t_point);
        
        last_curve_opcode = kOXTGDrawingPathOpcodeEnd;
        last_point = t_point;
    }
    
    void PathVerticalTo(OXTGFloat p_y)
    {
        OXTGPoint t_point = VerticalPoint(p_y);
        AddLineTo(t_point);
        
        last_curve_opcode = kOXTGDrawingPathOpcodeEnd;
        last_point = t_point;
    }
    
    void PathCubicTo(OXTGPoint p_a, OXTGPoint p_b, OXTGPoint p_point)
    {
        AddCubicTo(p_a, p_b, p_point);
        
        last_curve_opcode = kOXTGDrawingPathOpcodeCubicTo;
        last_control_point = p_b;
        last_point = p_point;
    }
    
    void PathSmoothCubicTo(OXTGPoint p_b, OXTGPoint p_point)
    {
        OXTGPoint t_a;
        if (last_curve_opcode == kOXTGDrawingPathOpcodeCubicTo)
        {
            t_a = OXTGPointReflect(last_point, last_control_point);
        }
        else
        {
            t_a = last_point;
        }
        
        AddCubicTo(t_a, p_b, p_point);
        
        last_curve_opcode = kOXTGDrawingPathOpcodeCubicTo;
        last_control_point = p_b;
        last_point = p_point;
    }
    
    void PathQuadraticTo(OXTGPoint p_a, OXTGPoint p_point)
    {
        AddQuadraticTo(p_a, p_point);
        
        last_curve_opcode = kOXTGDrawingPathOpcodeQuadraticTo;
        last_control_point = p_a;
        last_point = p_point;
    }
    
    void PathSmoothQuadraticTo(OXTGPoint p_point)
    {
        OXTGPoint t_a;
        if (last_curve_opcode == kOXTGDrawingPathOpcodeQuadraticTo)
        {
            t_a = OXTGPointReflect(last_point, last_control_point);
        }
        else
        {
            t_a = last_point;
        }
        
        AddQuadraticTo(t_a, p_point);
        
        /* A quadratic, so that a T after it reflects this one's control
         * point; it said cubic, and the next T lost it (OXT-Beyond). */
        last_curve_opcode = kOXTGDrawingPathOpcodeQuadraticTo;
        last_control_point = t_a;
        last_point = p_point;
    }
    
    void PathArcTo(bool p_is_reflex, bool p_is_reverse, OXTGSize p_radii, OXTGFloat p_rotation, OXTGPoint p_point)
    {
        if (Clipping())
            OXTGPathArcTo(shape_path, p_radii, p_rotation, p_is_reflex, p_is_reverse, p_point);
        else
            OXTGContextArcTo(gcontext, p_radii, p_rotation, p_is_reflex, p_is_reverse, p_point);
        
        last_curve_opcode = kOXTGDrawingPathOpcodeEnd;
        last_point = p_point;
    }
    
    void PathCloseSubpath(void)
    {
        if (Clipping())
            OXTGPathCloseSubpath(shape_path);
        else
            OXTGContextCloseSubpath(gcontext);
        last_point = first_point;
    }
    
    void PathEnd(void)
    {
        Paint();
    }
    
    /**/
    
    void Start(OXTGRectangle p_src_rect, OXTGRectangle p_dst_rect)
    {
        OXTGContextSave(gcontext);
        OXTGContextTranslateCTM(gcontext, p_dst_rect.origin.x, p_dst_rect.origin.y);
        OXTGContextScaleCTM(gcontext, p_dst_rect.size.width / p_src_rect.size.width, p_dst_rect.size.height / p_src_rect.size.height);
        OXTGContextTranslateCTM(gcontext, -p_src_rect.origin.x, -p_src_rect.origin.y);
        OXTGContextSetShouldAntialias(gcontext, true);
        OXTGContextSave(gcontext);
    }
    
    void Finish(bool p_error)
    {
        /* A clip left open, or states left saved, by a drawing that ended
         * early or is malformed. */
        if (clip_path != nullptr)
        {
            OXTGPathRelease(clip_path);
            clip_path = nullptr;
        }
        if (shape_path != nullptr)
        {
            OXTGPathRelease(shape_path);
            shape_path = nullptr;
        }
        while (clip_depth > 0)
        {
            OXTGContextRestore(gcontext);
            clip_depth -= 1;
        }
        
        OXTGContextRestore(gcontext);
        OXTGContextRestore(gcontext);
    }
    
    void Transform(OXTGAffineTransform p_transform)
    {
        transform = p_transform;
        OXTGContextSetTransform(gcontext, p_transform);
    }
    
    void FillPaint(const OXTGDrawingPaint& p_paint)
    {
        ApplyPaint(false, p_paint);
    }
    
    void FillOpacity(OXTGFloat p_opacity)
    {
        OXTGContextSetFillOpacity(gcontext, p_opacity);
    }
    
    void FillRule(OXTGFillRule p_fill_rule)
    {
        OXTGContextSetFillRule(gcontext, p_fill_rule);
    }
    
    void StrokePaint(const OXTGDrawingPaint& p_paint)
    {
        ApplyPaint(true, p_paint);
    }
    
    void StrokeOpacity(OXTGFloat p_opacity)
    {
        OXTGContextSetStrokeOpacity(gcontext, p_opacity);
    }
    
    void StrokeWidth(OXTGFloat p_width)
    {
        OXTGContextSetStrokeWidth(gcontext, p_width);
    }
    
    void StrokeLineJoin(OXTGJoinStyle p_join_style)
    {
        OXTGContextSetStrokeJoinStyle(gcontext, p_join_style);
    }
    
    void StrokeLineCap(OXTGCapStyle p_cap_style)
    {
        OXTGContextSetStrokeCapStyle(gcontext, p_cap_style);
    }
    
    void StrokeDashArray(OXTSpan<const OXTGFloat> p_lengths)
    {
        OXTGContextSetStrokeDashArray(gcontext, p_lengths.data(), p_lengths.size());
    }
    
    void StrokeDashOffset(OXTGFloat p_offset)
    {
        OXTGContextSetStrokeDashOffset(gcontext, p_offset);
    }
    
    void StrokeMiterLimit(OXTGFloat p_miter_limit)
    {
        OXTGContextSetStrokeMiterLimit(gcontext, p_miter_limit);
    }
    
    void Rectangle(OXTGRectangle p_rect)
    {
        if (Clipping())
            OXTGPathAddRectangle(shape_path, p_rect);
        else
            OXTGContextAddRectangle(gcontext, p_rect);
        Paint();
    }
    
    void RoundedRectangle(OXTGRectangle p_rect, OXTGSize p_radii)
    {
        if (Clipping())
            OXTGPathAddRoundedRectangle(shape_path, p_rect, p_radii);
        else
            OXTGContextAddRoundedRectangle(gcontext, p_rect, p_radii);
        Paint();
    }

    void Circle(OXTGPoint p_center, OXTGFloat p_r)
    {
        if (Clipping())
            OXTGPathAddEllipse(shape_path, p_center, OXTGSizeMake(p_r, p_r), 0.0);
        else
            OXTGContextAddEllipse(gcontext, p_center, OXTGSizeMake(p_r, p_r), 0.0);
        Paint();
    }
    
    void Ellipse(OXTGPoint p_center, OXTGSize p_radii)
    {
        if (Clipping())
            OXTGPathAddEllipse(shape_path, p_center, p_radii, 0.0);
        else
            OXTGContextAddEllipse(gcontext, p_center, p_radii, 0.0);
        Paint();
    }
    
    void Line(OXTGPoint p_from, OXTGPoint p_to)
    {
        if (Clipping())
            OXTGPathAddLine(shape_path, p_from, p_to);
        else
            OXTGContextAddLine(gcontext, p_from, p_to);
        Paint();
    }
    
    void Polyline(OXTSpan<const OXTGPoint> p_points)
    {
        if (Clipping())
            OXTGPathAddPolyline(shape_path, p_points.data(), uindex_t(p_points.size()));
        else
            OXTGContextAddPolyline(gcontext, p_points.data(), uindex_t(p_points.size()));
        Paint();
    }
    
    void Polygon(OXTSpan<const OXTGPoint> p_points)
    {
        if (Clipping())
            OXTGPathAddPolygon(shape_path, p_points.data(), uindex_t(p_points.size()));
        else
            OXTGContextAddPolygon(gcontext, p_points.data(), uindex_t(p_points.size()));
        Paint();
    }
    
    void ClipBegin(void)
    {
        /* A clip path's shapes cannot themselves be clipped: a ClipBegin
         * among them is ignored. */
        if (clip_path != nullptr)
        {
            return;
        }
        
        /* The state is saved under the drawing's own transform (its base
         * is then the drawing's frame, which the Transform opcodes after it
         * are relative to). Restore brings back the identity, which the
         * library sets again after a ClipRestore if it is not. */
        OXTGContextSetTransform(gcontext, OXTGAffineTransformMakeIdentity());
        transform = OXTGAffineTransformMakeIdentity();
        OXTGContextSave(gcontext);
        clip_depth += 1;
        
        if (!OXTGPathCreateMutable(clip_path))
        {
            clip_path = nullptr;
        }
    }
    
    void ClipEnd(void)
    {
        if (clip_path == nullptr)
        {
            return;
        }
        
        /* The clip's shapes are in the drawing's frame already. */
        OXTGContextSetTransform(gcontext, OXTGAffineTransformMakeIdentity());
        OXTGContextClipToPath(gcontext, clip_path);
        OXTGContextSetTransform(gcontext, transform);
        
        OXTGPathRelease(clip_path);
        clip_path = nullptr;
    }
    
    void ClipRestore(void)
    {
        /* A ClipRestore with no ClipBegin to match is ignored. */
        if (clip_depth == 0)
        {
            return;
        }
        if (clip_path != nullptr)
        {
            OXTGPathRelease(clip_path);
            clip_path = nullptr;
        }
        OXTGContextRestore(gcontext);
        clip_depth -= 1;
        transform = OXTGAffineTransformMakeIdentity();
    }
    
private:
    /* Whether a shape goes into the clip path, not onto the context; the
     * shape's own path is made on first use. */
    bool Clipping(void)
    {
        if (clip_path == nullptr)
        {
            return false;
        }
        if (shape_path == nullptr &&
            !OXTGPathCreateMutable(shape_path))
        {
            shape_path = nullptr;
            return false;
        }
        return true;
    }
    
    void AddLineTo(OXTGPoint p_point)
    {
        if (Clipping())
            OXTGPathLineTo(shape_path, p_point);
        else
            OXTGContextLineTo(gcontext, p_point);
    }
    
    void AddCubicTo(OXTGPoint p_a, OXTGPoint p_b, OXTGPoint p_point)
    {
        if (Clipping())
            OXTGPathCubicTo(shape_path, p_a, p_b, p_point);
        else
            OXTGContextCubicTo(gcontext, p_a, p_b, p_point);
    }
    
    void AddQuadraticTo(OXTGPoint p_a, OXTGPoint p_point)
    {
        if (Clipping())
            OXTGPathQuadraticTo(shape_path, p_a, p_point);
        else
            OXTGContextQuadraticTo(gcontext, p_a, p_point);
    }
    
    /* The end of a shape: it is filled and stroked, or, while a clip path
     * is being made, its path is added to the clip path under the shape's
     * transform. */
    void Paint(void)
    {
        if (clip_path == nullptr)
        {
            OXTGContextFillAndStroke(gcontext);
            return;
        }
        if (shape_path != nullptr)
        {
            OXTGPathTransform(shape_path, transform);
            OXTGPathAddPath(clip_path, shape_path);
            OXTGPathRelease(shape_path);
            shape_path = nullptr;
        }
    }
    
    void ApplyPaint(bool p_is_stroke, const OXTGDrawingPaint& p_paint)
    {
        switch(p_paint.type)
        {
            case kOXTGDrawingPaintTypeNone:
                (!p_is_stroke ? OXTGContextSetFillNone
                              : OXTGContextSetStrokeNone)(gcontext);
            break;
            
            case kOXTGDrawingPaintTypeSolidColor:
                (!p_is_stroke ? OXTGContextSetFillRGBAColor
                              : OXTGContextSetStrokeRGBAColor)(gcontext,
                                                              p_paint.solid_color.red,
                                                              p_paint.solid_color.green,
                                                              p_paint.solid_color.blue,
                                                              p_paint.solid_color.alpha);
            break;
            
            case kOXTGDrawingPaintTypeLinearGradient:
            case kOXTGDrawingPaintTypeRadialGradient:
            case kOXTGDrawingPaintTypeConicalGradient:
            {
                OXTGRampRef t_ramp = nullptr;
                if (!OXTGRamp::Create4f(p_paint.gradient.ramp.offsets, p_paint.gradient.ramp.colors, p_paint.gradient.ramp.count, t_ramp))
                {
                    break;
                }
                
                OXTGGradientRef t_gradient = nullptr;
                if (p_paint.type == kOXTGDrawingPaintTypeLinearGradient)
                {
                    if (!OXTGLinearGradient::Create({0, 0}, {1, 0}, t_ramp, p_paint.gradient.spread, p_paint.gradient.transform, t_gradient))
                    {
                        OXTGRelease(t_ramp);
                        break;
                    }
                }
                else if (p_paint.type == kOXTGDrawingPaintTypeRadialGradient)
                {
                    if (!OXTGRadialGradient::Create({0, 0}, 1, t_ramp, p_paint.gradient.spread, p_paint.gradient.transform, t_gradient))
                    {
                        OXTGRelease(t_ramp);
                        break;
                    }
                }
                else if (p_paint.type == kOXTGDrawingPaintTypeConicalGradient)
                {
                    if (!OXTGConicalGradient::Create({0, 0}, 1,
                                                            p_paint.conical_gradient.focal_point,
                                                            p_paint.conical_gradient.focal_radius,
                                                            t_ramp,
                                                            p_paint.gradient.spread,
                                                            p_paint.gradient.transform,
                                                            t_gradient))
                    {
                        OXTGRelease(t_ramp);
                        break;
                    }
                }
                
                OXTGRelease(t_ramp);
                
                (!p_is_stroke ? OXTGContextSetFillPaint
                              : OXTGContextSetStrokePaint)(gcontext, t_gradient);
                
                OXTGRelease(t_gradient);
            }
            break;
                
            case kOXTGDrawingPaintTypeCurrentColor:
                if (current_color != nullptr)
                {
                    (!p_is_stroke ? OXTGContextSetFillPaint
                                  : OXTGContextSetStrokePaint)(gcontext, current_color);
                }
                else
                {
                    (!p_is_stroke ? OXTGContextSetFillNone
                                  : OXTGContextSetStrokeNone)(gcontext);
                }
            break;
        }
    }
};

void OXTGContextPlaybackRectOfDrawing(OXTGContextRef p_gcontext, OXTSpan<const byte_t> p_drawing, OXTGRectangle p_src_rect, OXTGRectangle p_dst_rect, OXTGPaintRef p_current_color)
{
    OXTGDrawingRenderVisitor t_render_visitor;
    t_render_visitor.gcontext = p_gcontext;
    t_render_visitor.current_color = p_current_color;
    
    OXTGDrawingContext t_context(p_drawing);
    t_context.Execute(t_render_visitor, p_src_rect, p_dst_rect);
}

/******************************************************************************/
