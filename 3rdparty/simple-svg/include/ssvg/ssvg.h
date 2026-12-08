#ifndef SVG_SVG_H
#define SVG_SVG_H

#include <stdint.h>

#ifndef SSVG_CONFIG_DEBUG
#	define SSVG_CONFIG_DEBUG 0
#endif

#ifndef SSVG_CONFIG_ID_MAX_LEN
#	define SSVG_CONFIG_ID_MAX_LEN  64
#endif

#ifndef SSVG_CONFIG_DASH_MAX
#	define SSVG_CONFIG_DASH_MAX  8
#endif

#ifndef SSVG_CONFIG_FONT_FAMILY_MAX_LEN
#	define SSVG_CONFIG_FONT_FAMILY_MAX_LEN  16
#endif

#ifndef SSVG_CONFIG_CLASS_MAX_LEN
#	define SSVG_CONFIG_CLASS_MAX_LEN 0
#endif

#ifndef SSVG_CONFIG_MINIFY_PATHS
#	define SSVG_CONFIG_MINIFY_PATHS 1
#endif

#if SSVG_CONFIG_DEBUG
#include <bx/debug.h>

#define SSVG_TRACE(_format, ...) \
	do { \
		bx::debugPrintf(BX_FILE_LINE_LITERAL "ssvg " _format "\n", ##__VA_ARGS__); \
	} while(0)

#define SSVG_WARN(_condition, _format, ...) \
	do { \
		if (!(_condition) ) { \
			SSVG_TRACE(BX_FILE_LINE_LITERAL _format, ##__VA_ARGS__); \
		} \
	} while(0)

#define SSVG_CHECK(_condition, _format, ...) \
	do { \
		if (!(_condition) ) { \
			SSVG_TRACE(BX_FILE_LINE_LITERAL _format, ##__VA_ARGS__); \
			bx::debugBreak(); \
		} \
	} while(0)
#else
#define SSVG_TRACE(_format, ...)
#define SSVG_WARN(_condition, _format, ...)
#define SSVG_CHECK(_condition, _format, ...)
#endif

namespace bx
{
struct AllocatorI;
struct WriterI;
class StringView;
}

namespace ssvg
{
struct Shape;

struct BaseProfile
{
	enum Enum : uint32_t
	{
		None = 0,
		Full,
		Basic,
		Tiny
	};
};

struct ShapeType
{
	enum Enum : uint32_t
	{
		Group = 0,
		Rect,
		Circle,
		Ellipse,
		Line,
		Polyline,
		Polygon,
		Path,
		Text,
		Image,

		NumTypes
	};
};

struct PathCmdType
{
	enum Enum : uint32_t
	{
		MoveTo,      // Data: [0] = x, [1] = y
		LineTo,      // Data: [0] = x, [1] = y
		CubicTo,     // Data: [0] = x1, [1] = y1, [2] = x2, [3] = y2, [4] = x, [5] = y
		QuadraticTo, // Data: [0] = x1, [1] = y1, [2] = x, [3] = y
		ArcTo,       // Data: [0] = rx, [1] = ry, [2] = x-axis-rotation, [3] = large-arc-flag, [4] = sweep-flag, [5] = x, [6] = y
		ClosePath,   // No data
	};
};

struct TextAnchor
{
	enum Enum : uint32_t
	{
		Start,
		Middle,
		End
	};
};

struct PaintType
{
	enum Enum : uint32_t
	{
		None = 0,
		Transparent, // Does it make sense?
		Color,
		Gradient,    // Image::m_Gradients[Paint::m_GradientID]
		CurrentColor // The element's color (ShapeAttributes::m_ColorABGR); flattened as Color.
	};
};

struct GradientType
{
	enum Enum : uint32_t
	{
		Linear,
		Radial
	};
};

struct GradientUnits
{
	enum Enum : uint32_t
	{
		ObjectBoundingBox,
		UserSpaceOnUse
	};
};

struct GradientSpread
{
	enum Enum : uint32_t
	{
		Pad,
		Reflect,
		Repeat
	};
};

struct GradientStop
{
	float m_Offset;     // 0..1, non-decreasing.
	uint32_t m_ColorABGR; // stop-opacity in its alpha.
};

struct Gradient
{
	GradientType::Enum m_Type;
	GradientUnits::Enum m_Units;
	GradientSpread::Enum m_Spread;
	float m_Transform[6];  // gradientTransform
	float m_Coords[5];     // Linear: x1, y1, x2, y2. Radial: cx, cy, r, fx, fy. Fractions of the bounding box (ObjectBoundingBox), else user units.
	GradientStop* m_Stops;
	uint32_t m_NumStops;
	bool m_Defined;        // False: referenced by url(#id) but never defined (paints nothing).
};

struct ClipPathUnits
{
	enum Enum : uint32_t
	{
		UserSpaceOnUse,    // The referencing element's user space.
		ObjectBoundingBox  // Fractions of the referencing element's bounding box.
	};
};

struct PreserveAspectRatio
{
	enum Enum : uint32_t
	{
		XMidYMid = 0, // NOTE: Align x: value % 3 (0 mid, 1 min, 2 max), y: (value / 3) % 3.
		XMinYMid,
		XMaxYMid,
		XMidYMin,
		XMinYMin,
		XMaxYMin,
		XMidYMax,
		XMinYMax,
		XMaxYMax,
		None
	};
};

struct LineJoin
{
	enum Enum : uint32_t
	{
		Miter,
		Round,
		Bevel
	};
};

struct LineCap
{
	enum Enum : uint32_t
	{
		Butt,
		Round,
		Square
	};
};

struct FillRule
{
	enum Enum : uint32_t
	{
		NonZero = 0,
		EvenOdd = 1
	};
};

struct ShapeList
{
	bx::AllocatorI* m_Allocator;
	Shape* m_Shapes;
	uint32_t m_NumShapes;
	uint32_t m_Capacity;
};

struct Rect
{
	float x;
	float y;
	float width;
	float height;
	float rx;
	float ry;
};

struct Circle
{
	float cx;
	float cy;
	float r;
};

struct Ellipse
{
	float cx;
	float cy;
	float rx;
	float ry;
};

struct Line
{
	float x1;
	float y1;
	float x2;
	float y2;
};

struct PointList
{
	bx::AllocatorI* m_Allocator;
	float* m_Coords;
	uint32_t m_NumPoints;
	uint32_t m_Capacity;
};

struct PathCmd
{
	PathCmdType::Enum m_Type;
	float m_Data[7]; // NOTE: The amount and meaning of each value depends on m_Type (see PathCmdType::Enum)
};

struct Path
{
	bx::AllocatorI* m_Allocator;
	PathCmd* m_Commands;
	uint32_t m_NumCommands;
	uint32_t m_Capacity;
};

// TODO: alignment-baseline
struct Text
{
	char* m_String;
	float x;
	float y;
	TextAnchor::Enum m_Anchor;
};

// An <image>: what its href names drawn in its viewport, as its preserveAspectRatio says.
struct ImageRef
{
	char* m_Href;            // Null terminated, m_HrefLength long (a data: URI can be large).
	uint32_t m_HrefLength;
	float x;
	float y;
	float width;             // Negative: auto (the image's own, or what its height and aspect give).
	float height;
	PreserveAspectRatio::Enum m_Align;
	bool m_Slice;
};

// TODO: Gradients
// TODO: Images (???)
struct Paint
{
	PaintType::Enum m_Type;

	union
	{
		uint32_t m_ColorABGR;
		uint32_t m_GradientID;
	};
};

struct AttribFlags
{
	enum Enum : uint32_t
	{
		StrokePaintInherit      = 1 << 0,
		StrokeMiterLimitInherit = 1 << 1,
		StrokeOpacityInherit    = 1 << 2,
		StrokeWidthInherit      = 1 << 3,
		StrokeLineJoinInherit   = 1 << 4,
		StrokeLineCapInherit    = 1 << 5,
		FillPaintInherit        = 1 << 6,
		FillOpacityInherit      = 1 << 7,
		FillRuleInherit         = 1 << 8,
		FontSizeInherit         = 1 << 9,
		FontFamilyInherit       = 1 << 10,
		StrokeDashArrayInherit  = 1 << 11,
		StrokeDashOffsetInherit = 1 << 12,
		VisibilityInherit       = 1 << 13,
		ClipRuleInherit         = 1 << 14,
		ColorInherit            = 1 << 15,

		InheritAll = StrokePaintInherit | StrokeMiterLimitInherit | StrokeOpacityInherit | StrokeWidthInherit | StrokeLineJoinInherit | StrokeLineCapInherit
		           | FillPaintInherit | FillOpacityInherit | FillRuleInherit | FontSizeInherit | FontFamilyInherit
		           | StrokeDashArrayInherit | StrokeDashOffsetInherit | VisibilityInherit | ClipRuleInherit | ColorInherit
	};
};

struct ShapeAttributes
{
	const ShapeAttributes* m_Parent;
	Paint m_StrokePaint;
	Paint m_FillPaint;
	float m_Transform[6];
	float m_StrokeMiterLimit;
	float m_StrokeOpacity;
	float m_StrokeWidth;
	float m_FillOpacity;
	float m_FontSize;
	float m_Opacity;
	float m_StrokeDashArray[SSVG_CONFIG_DASH_MAX];
	float m_StrokeDashOffset;
	uint32_t m_StrokeDashCount; // 0: solid.
	uint32_t m_ClipPathID;      // clip-path's: Image::m_ClipPaths index + 1, 0 none (not inherited: a group's clips what's in it).
	uint32_t m_ColorABGR;       // color (inherited): what currentColor paints.
	uint32_t m_Flags;
	bool m_Visible;             // visibility (inherited)
	bool m_Displayed;           // display (not inherited: none hides it and what's in it)
	LineJoin::Enum m_StrokeLineJoin;
	LineCap::Enum m_StrokeLineCap;
	FillRule::Enum m_FillRule;
	FillRule::Enum m_ClipRule;  // clip-rule: a <clipPath>'s shapes' fill rule.
	char m_ID[SSVG_CONFIG_ID_MAX_LEN];
	char m_FontFamily[SSVG_CONFIG_FONT_FAMILY_MAX_LEN];
#if SSVG_CONFIG_CLASS_MAX_LEN
	char m_Class[SSVG_CONFIG_CLASS_MAX_LEN];
#endif
};

struct Shape
{
	bx::AllocatorI* m_Allocator; // NOTE: Its list's: its attributes, its text, its children, its points, its commands.
	ShapeType::Enum m_Type;
	ShapeAttributes* m_Attrs;
	float m_BoundingRect[4]; // NOTE: Transformation independent axis-aligned bounding rect {minx, miny, maxx, maxy}

	union
	{
		ShapeList m_ShapeList; // NOTE: Used for ShapeType::Group
		PointList m_PointList; // NOTE: Used for ShapeType::Polyline and ShapeType::Polygon
		Rect m_Rect;
		Circle m_Circle;
		Ellipse m_Ellipse;
		Line m_Line;
		Path m_Path;
		Text m_Text;
		ImageRef m_ImageRef;
	};
};

struct ClipPath
{
	ShapeList m_ShapeList;       // One group: the <clipPath> (its transform, its attributes), its shapes in it.
	ClipPathUnits::Enum m_Units;
	bool m_Defined;              // False: referenced by url(#id) but never defined (doesn't clip).
};

struct Image
{
	bx::AllocatorI* m_Allocator;
	ShapeList m_ShapeList;
	ShapeAttributes m_BaseAttrs;
	float m_Width;
	float m_Height;
	float m_ViewBox[4];
	PreserveAspectRatio::Enum m_PreserveAspectRatio;
	bool m_Slice;            // preserveAspectRatio's "slice", else "meet".
	float m_BoundingRect[4];
	Gradient* m_Gradients;
	uint32_t m_NumGradients;
	ClipPath* m_ClipPaths;
	uint32_t m_NumClipPaths;
	uint32_t m_BackgroundABGR; // CSS's background (a color) on <svg>: under everything, over the whole viewport; 0 none.
	BaseProfile::Enum m_BaseProfile;
	uint16_t m_VerMajor;
	uint16_t m_VerMinor;
};

struct ImageLoadFlags
{
	enum Enum : uint32_t
	{
		ConvertPolygonsToPaths = 1 << 0,
		ConvertPolylinesToPaths = 1 << 1,
		ConvertQuadToCubicBezier = 1 << 2,
		ConvertArcToCubicBezier = 1 << 3,
		CalcShapeBounds = 1 << 4,
		CalcPathConvexity = 1 << 5,
	};
};

// baseAttrs: what the root's shapes inherit, nullptr SVG's initial values (shapeAttrsSetDefaults()).
Image* imageLoad(bx::AllocatorI* allocator, const char* xmlStr, uint32_t flags, const ShapeAttributes* baseAttrs = nullptr);
bool imageSave(const Image* img, bx::WriterI* writer);
Image* imageCreate(bx::AllocatorI* allocator, const ShapeAttributes* baseAttrs = nullptr);
void imageDestroy(Image* img);

Shape* shapeListAllocShape(ShapeList* shapeList, ShapeType::Enum type, const ShapeAttributes* parentAttrs);
void shapeListShrinkToFit(ShapeList* shapeList);
void shapeListFree(ShapeList* shapeList);
uint32_t shapeListAddShape(ShapeList* shapeList, const Shape* shape);
uint32_t shapeListAddGroup(ShapeList* shapeList, const ShapeAttributes* parentAttrs, const Shape* children, uint32_t numChildren);
uint32_t shapeListAddRect(ShapeList* shapeList, const ShapeAttributes* parentAttrs, float x, float y, float w, float h, float rx, float ry);
uint32_t shapeListAddCircle(ShapeList* shapeList, const ShapeAttributes* parentAttrs, float x, float y, float r);
uint32_t shapeListAddEllipse(ShapeList* shapeList, const ShapeAttributes* parentAttrs, float x, float y, float rx, float ry);
uint32_t shapeListAddLine(ShapeList* shapeList, const ShapeAttributes* parentAttrs, float x1, float y1, float x2, float y2);
uint32_t shapeListAddPolyline(ShapeList* shapeList, const ShapeAttributes* parentAttrs, const float* coords, uint32_t numPoints);
uint32_t shapeListAddPolygon(ShapeList* shapeList, const ShapeAttributes* parentAttrs, const float* coords, uint32_t numPoints);
uint32_t shapeListAddPath(ShapeList* shapeList, const ShapeAttributes* parentAttrs, const PathCmd* pathCommands, uint32_t commands);
uint32_t shapeListAddText(ShapeList* shapeList, const ShapeAttributes* parentAttrs, float x, float y, TextAnchor::Enum anchor, const char* text);
uint32_t shapeListMoveShapeToBack(ShapeList* shapeList, uint32_t shapeID);
uint32_t shapeListMoveShapeToFront(ShapeList* shapeList, uint32_t shapeID);
void shapeListDeleteShape(ShapeList* shapeList, uint32_t shapeID);
void shapeListCalcBounds(ShapeList* shapeList, float* bounds);

PathCmd* pathAllocCommand(Path* path, PathCmdType::Enum type);
PathCmd* pathAllocCommands(Path* path, uint32_t n);
PathCmd* pathInsertCommands(Path* path, uint32_t at, uint32_t n);
void pathShrinkToFit(Path* path);
void pathFree(Path* path);
bool pathFromString(Path* path, const bx::StringView& str, uint32_t flags);
bool pathToString(const Path* path, bx::WriterI* writer);
uint32_t pathMoveTo(Path* path, float x, float y);
uint32_t pathLineTo(Path* path, float x, float y);
uint32_t pathCubicTo(Path* path, float x1, float y1, float x2, float y2, float x, float y);
uint32_t pathQuadraticTo(Path* path, float x1, float y1, float x, float y);
uint32_t pathArcTo(Path* path, float rx, float ry, float xAxisRotation, int largeArcFlag, int sweepFlag, float x, float y);
uint32_t pathClose(Path* path);
void pathCalcBounds(const Path* path, float* bounds);
void pathConvertCommand(Path* path, uint32_t cmdID, PathCmdType::Enum newType);

float* pointListAllocPoints(PointList* ptList, uint32_t n);
void pointListShrinkToFit(PointList* ptList);
void pointListFree(PointList* ptList);
bool pointListFromString(PointList* ptList, const bx::StringView& str);
bool pointListToString(const PointList* ptList, bx::WriterI* writer);
void pointListCalcBounds(const PointList* ptList, float* bounds);

// SVG's initial values: black fill, no stroke, width 1, miter limit 4, opacities 1, visible.
void shapeAttrsSetDefaults(ShapeAttributes* attrs);
void shapeAttrsSetID(ShapeAttributes* attrs, const bx::StringView& id);
void shapeAttrsSetFontFamily(ShapeAttributes* attrs, const bx::StringView& fontFamily);
void shapeAttrsSetClass(ShapeAttributes* attrs, const bx::StringView& c);

void shapeFree(Shape* shape);
bool shapeCopy(Shape* dst, const Shape* src, bool copyAttrs = true);
void shapeUpdateBounds(Shape* shape);

// Flattened for drawing: each visible shape, in order, its outline as cubic Beziers in the image's
// space (its viewBox to its width and height, preserveAspectRatio's), its paints resolved.
struct FlatPaint
{
	PaintType::Enum m_Type;        // None, Color or Gradient.
	uint32_t m_ColorABGR;          // Color's: its opacities (the paint's, the shape's, its groups') in its alpha.
	const Gradient* m_Gradient;    // Gradient's.
	float m_ImageToGradient[6];    // Gradient's: image space to its coordinates' (Gradient::m_Coords).
	float m_Opacity;               // Gradient's: its stops' alpha times this.
};

struct FlatPath
{
	const float* m_Points; // x, y: the start, then 3 points (control, control, end) a cubic.
	uint32_t m_NumPoints;
	bool m_Closed;
};

struct FlatClipShape
{
	const FlatPath* m_Paths;  // Image space.
	uint32_t m_NumPaths;
	FillRule::Enum m_Rule;    // Its clip-rule.
};

// What's drawn of a shape: inside one of m_Shapes (filled as their rules say), and inside m_Next's.
struct FlatClip
{
	const FlatClipShape* m_Shapes;
	uint32_t m_NumShapes;
	float m_Bounds[4];        // Its shapes' in image space {minx, miny, maxx, maxy}; empty when it has none.
	uint32_t m_ID;            // Unique in an imageFlatten(): the same clip (same <clipPath>, same transform, same m_Next) again, the same id.
	const FlatClip* m_Next;   // An enclosing group's clip, nullptr none.
};

struct FlatShape
{
	FlatPaint m_Fill;
	FlatPaint m_Stroke;
	FillRule::Enum m_FillRule;
	float m_StrokeWidth;           // Image space.
	float m_StrokeMiterLimit;
	LineJoin::Enum m_StrokeLineJoin;
	LineCap::Enum m_StrokeLineCap;
	const float* m_StrokeDashArray; // Image space, m_StrokeDashCount of them (0: solid).
	uint32_t m_StrokeDashCount;
	float m_StrokeDashOffset;
	const FlatPath* m_Paths;
	uint32_t m_NumPaths;
	float m_Bounds[4];             // Its outline's in image space {minx, miny, maxx, maxy}.
	const FlatClip* m_Clip;        // nullptr: not clipped.
	const ImageRef* m_ImageRef;    // An <image>'s (m_Fill and m_Stroke None; m_Paths its viewport, none when its size is auto), else nullptr.
	float m_ImageTransform[6];     // m_ImageRef's: its user space to image space.
	float m_ImageOpacity;          // m_ImageRef's: its opacity times its groups'.
};

using FlatShapeFn = void (*)(const FlatShape* shape, void* userData);

// The image's size: width and height (theirs, else its viewBox's, else its shapes' bounds').
void imageGetSize(const Image* img, float* width, float* height);

// Each visible shape of img, scale times the image's size, to fn.
void imageFlatten(const Image* img, float scale, FlatShapeFn fn, void* userData);

void transformIdentity(float* transform);
void transformTranslation(float* transform, float x, float y);
void transformMultiply(float* a, const float* b);
void transformTranslate(float* transform, float x, float y);
void transformPoint(const float* transform, const float* localPos, float* globalPos);
void transformBoundingRect(const float* transform, const float* localRect, float* globalRect);
bool transformInverse(float* inverse, const float* transform);

// A viewBox {x, y, width, height} onto a viewport width x height, aligned and scaled as
// preserveAspectRatio says (slice: covering it, else fitting in it).
void transformViewBox(float* transform, const float* viewBox, float width, float height, PreserveAspectRatio::Enum align, bool slice);
}

#endif
