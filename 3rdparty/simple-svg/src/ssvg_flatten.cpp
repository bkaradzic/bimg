#include <ssvg/ssvg.h>
#include <bx/allocator.h>
#include <bx/bx.h>
#include <bx/math.h>

namespace ssvg
{
static const float kKappa90 = 0.5522847493f; // A quarter circle's cubic's control points, along its tangents.

// A built FlatClip, with what it was built for (the same again: it's reused).
struct ClipEntry
{
	FlatClip m_Clip;
	ClipEntry* m_Prev;        // Every one built, to free.
	float m_Transform[6];
	bool m_BoxUnits;          // Built for one element's box: not reused.
};

struct FlattenState
{
	bx::AllocatorI* m_Allocator;
	const Image* m_Image;
	FlatShapeFn m_Fn;
	void* m_UserData;
	float* m_Points;       // x, y pairs.
	uint32_t m_NumPoints;
	uint32_t m_PointCapacity;
	FlatPath* m_Paths;
	uint32_t m_NumPaths;
	uint32_t m_PathCapacity;
	uint32_t m_PathStart;  // The open path's first point, UINT32_MAX none.
	float m_DashArray[SSVG_CONFIG_DASH_MAX];
	float m_Bounds[4];     // Every shape's, imageGetSize()'s.
	const FlatClip* m_Clip; // What's drawn now is clipped by.
	ClipEntry* m_ClipEntries;
	ClipEntry** m_ClipCache; // Image::m_ClipPaths's: the last built.
	uint32_t m_NextClipID;
	bool m_Geometry;       // Shapes' outlines only (clips, bounding boxes): filled whatever their paint, clip-rule's rule.
};

// A clip's shapes as they're flattened: offsets, the arrays grow.
struct ClipBuilder
{
	bx::AllocatorI* m_Allocator;
	float* m_Points;
	uint32_t m_NumPoints;
	uint32_t m_PointCapacity;
	FlatPath* m_Paths;
	uint32_t m_NumPaths;
	uint32_t m_PathCapacity;
	FlatClipShape* m_Shapes;
	uint32_t m_NumShapes;
	uint32_t m_ShapeCapacity;
	float m_Bounds[4];
};

static void addPoint(FlattenState* state, float x, float y)
{
	if (state->m_NumPoints == state->m_PointCapacity) {
		state->m_PointCapacity = bx::max<uint32_t>(64, state->m_PointCapacity * 2);
		state->m_Points = (float*)bx::realloc(state->m_Allocator, state->m_Points, sizeof(float) * 2 * state->m_PointCapacity);
	}

	state->m_Points[state->m_NumPoints * 2 + 0] = x;
	state->m_Points[state->m_NumPoints * 2 + 1] = y;
	++state->m_NumPoints;
}

static void endPath(FlattenState* state, bool closed)
{
	const uint32_t start = state->m_PathStart;
	state->m_PathStart = UINT32_MAX;
	if (start == UINT32_MAX || state->m_NumPoints - start < 4) {
		state->m_NumPoints = start == UINT32_MAX ? state->m_NumPoints : start;
		return;
	}

	if (state->m_NumPaths == state->m_PathCapacity) {
		state->m_PathCapacity = bx::max<uint32_t>(8, state->m_PathCapacity * 2);
		state->m_Paths = (FlatPath*)bx::realloc(state->m_Allocator, state->m_Paths, sizeof(FlatPath) * state->m_PathCapacity);
	}

	FlatPath* path = &state->m_Paths[state->m_NumPaths++];
	path->m_Points = (const float*)uintptr_t(start); // An offset till the shape's done (m_Points grows).
	path->m_NumPoints = state->m_NumPoints - start;
	path->m_Closed = closed;
}

static void moveTo(FlattenState* state, float x, float y)
{
	endPath(state, false);
	state->m_PathStart = state->m_NumPoints;
	addPoint(state, x, y);
}

static void lastPoint(const FlattenState* state, float* x, float* y)
{
	*x = state->m_Points[state->m_NumPoints * 2 - 2];
	*y = state->m_Points[state->m_NumPoints * 2 - 1];
}

static void cubicTo(FlattenState* state, float c1x, float c1y, float c2x, float c2y, float x, float y)
{
	addPoint(state, c1x, c1y);
	addPoint(state, c2x, c2y);
	addPoint(state, x, y);
}

static void lineTo(FlattenState* state, float x, float y)
{
	float px, py;
	lastPoint(state, &px, &py);
	const float dx = x - px;
	const float dy = y - py;
	cubicTo(state, px + dx / 3.0f, py + dy / 3.0f, x - dx / 3.0f, y - dy / 3.0f, x, y);
}

static void closePath(FlattenState* state)
{
	if (state->m_PathStart == UINT32_MAX) {
		return;
	}

	const float x = state->m_Points[state->m_PathStart * 2 + 0];
	const float y = state->m_Points[state->m_PathStart * 2 + 1];
	float px, py;
	lastPoint(state, &px, &py);
	if (px != x || py != y) {
		lineTo(state, x, y);
	}

	endPath(state, true);
}

static float vectorAngle(float ux, float uy, float vx, float vy)
{
	const float umag = bx::sqrt(ux * ux + uy * uy);
	const float vmag = bx::sqrt(vx * vx + vy * vy);
	const float r = bx::clamp( (ux * vx + uy * vy) / (umag * vmag), -1.0f, 1.0f);
	return (ux * vy < uy * vx ? -1.0f : 1.0f) * bx::acos(r);
}

// An elliptical arc as cubics (SVG's implementation notes' center parameterization, as canvg and
// nanosvg do it).
static void arcTo(FlattenState* state, const float* args)
{
	float x1, y1;
	lastPoint(state, &x1, &y1);
	float rx = bx::abs(args[0]);
	float ry = bx::abs(args[1]);
	const float rotx = bx::toRad(args[2]);
	const bool largeArc = bx::abs(args[3]) > 1e-6f;
	const bool sweep = bx::abs(args[4]) > 1e-6f;
	const float x2 = args[5];
	const float y2 = args[6];

	// A radius this many chords or more, the short way: the line (it strays under an 8000th of
	// the chord), where floats' acos can't tell the arc's angle from none.
	const float kArcLineRatio = 1000.0f;

	const float dx = x1 - x2;
	const float dy = y1 - y2;
	const float chord = bx::sqrt(dx * dx + dy * dy);
	if (chord < 1e-6f || rx < 1e-6f || ry < 1e-6f || (!largeArc && bx::min(rx, ry) > kArcLineRatio * chord) ) {
		lineTo(state, x2, y2);
		return;
	}

	const float sinrx = bx::sin(rotx);
	const float cosrx = bx::cos(rotx);
	const float x1p = cosrx * dx / 2.0f + sinrx * dy / 2.0f;
	const float y1p = -sinrx * dx / 2.0f + cosrx * dy / 2.0f;
	const float lambda = (x1p * x1p) / (rx * rx) + (y1p * y1p) / (ry * ry);
	if (lambda > 1.0f) {
		rx *= bx::sqrt(lambda);
		ry *= bx::sqrt(lambda);
	}

	float s = 0.0f;
	const float sa = bx::max( (rx * rx) * (ry * ry) - (rx * rx) * (y1p * y1p) - (ry * ry) * (x1p * x1p), 0.0f);
	const float sb = (rx * rx) * (y1p * y1p) + (ry * ry) * (x1p * x1p);
	if (sb > 0.0f) {
		s = bx::sqrt(sa / sb);
	}

	s = largeArc == sweep ? -s : s;
	const float cxp = s * rx * y1p / ry;
	const float cyp = s * -ry * x1p / rx;
	const float cx = (x1 + x2) / 2.0f + cosrx * cxp - sinrx * cyp;
	const float cy = (y1 + y2) / 2.0f + sinrx * cxp + cosrx * cyp;

	const float ux = (x1p - cxp) / rx;
	const float uy = (y1p - cyp) / ry;
	const float vx = (-x1p - cxp) / rx;
	const float vy = (-y1p - cyp) / ry;
	const float a1 = vectorAngle(1.0f, 0.0f, ux, uy);
	float da = vectorAngle(ux, uy, vx, vy);

	if (!sweep && da > 0.0f) {
		da -= bx::kPi2;
	} else if (sweep && da < 0.0f) {
		da += bx::kPi2;
	}

	if (!(bx::abs(da) > 0.0f) ) {
		lineTo(state, x2, y2);
		return;
	}

	// At most a quarter turn a cubic.
	const uint32_t ndivs = uint32_t(bx::abs(da) / (bx::kPiHalf) + 1.0f);
	const float hda = (da / float(ndivs) ) / 2.0f;
	float kappa = bx::abs(4.0f / 3.0f * (1.0f - bx::cos(hda) ) / bx::sin(hda) );
	kappa = da < 0.0f ? -kappa : kappa;

	float px = x1;
	float py = y1;
	float ptanx = 0.0f;
	float ptany = 0.0f;
	for (uint32_t i = 0; i <= ndivs; ++i) {
		const float a = a1 + da * (float(i) / float(ndivs) );
		const float ex = bx::cos(a) * rx;
		const float ey = bx::sin(a) * ry;
		const float x = cosrx * ex - sinrx * ey + cx;
		const float y = sinrx * ex + cosrx * ey + cy;
		const float tanx = -(cosrx * bx::sin(a) * rx) - sinrx * bx::cos(a) * ry;
		const float tany = -(sinrx * bx::sin(a) * rx) + cosrx * bx::cos(a) * ry;
		if (i > 0) {
			cubicTo(state, px + ptanx * kappa, py + ptany * kappa, x - tanx * kappa, y - tany * kappa, i == ndivs ? x2 : x, i == ndivs ? y2 : y);
		}

		px = x;
		py = y;
		ptanx = tanx;
		ptany = tany;
	}
}

static void ellipse(FlattenState* state, float cx, float cy, float rx, float ry)
{
	const float kx = rx * kKappa90;
	const float ky = ry * kKappa90;
	moveTo(state, cx + rx, cy);
	cubicTo(state, cx + rx, cy + ky, cx + kx, cy + ry, cx, cy + ry);
	cubicTo(state, cx - kx, cy + ry, cx - rx, cy + ky, cx - rx, cy);
	cubicTo(state, cx - rx, cy - ky, cx - kx, cy - ry, cx, cy - ry);
	cubicTo(state, cx + kx, cy - ry, cx + rx, cy - ky, cx + rx, cy);
	endPath(state, true);
}

static void rect(FlattenState* state, const Rect& r)
{
	if (r.width <= 0.0f || r.height <= 0.0f) {
		return;
	}

	// One radius said: both that.
	float rx = r.rx > 0.0f ? r.rx : bx::max(r.ry, 0.0f);
	float ry = r.ry > 0.0f ? r.ry : bx::max(r.rx, 0.0f);
	rx = bx::min(rx, r.width * 0.5f);
	ry = bx::min(ry, r.height * 0.5f);

	const float x = r.x;
	const float y = r.y;
	const float w = r.width;
	const float h = r.height;

	if (rx < 1e-4f || ry < 1e-4f) {
		moveTo(state, x, y);
		lineTo(state, x + w, y);
		lineTo(state, x + w, y + h);
		lineTo(state, x, y + h);
		closePath(state);
		return;
	}

	const float kx = rx * (1.0f - kKappa90);
	const float ky = ry * (1.0f - kKappa90);
	moveTo(state, x + rx, y);
	lineTo(state, x + w - rx, y);
	cubicTo(state, x + w - kx, y, x + w, y + ky, x + w, y + ry);
	lineTo(state, x + w, y + h - ry);
	cubicTo(state, x + w, y + h - ky, x + w - kx, y + h, x + w - rx, y + h);
	lineTo(state, x + rx, y + h);
	cubicTo(state, x + kx, y + h, x, y + h - ky, x, y + h - ry);
	lineTo(state, x, y + ry);
	cubicTo(state, x, y + ky, x + kx, y, x + rx, y);
	closePath(state);
}

static void path(FlattenState* state, const Path& p)
{
	float startX = 0.0f;
	float startY = 0.0f;
	for (uint32_t i = 0; i < p.m_NumCommands; ++i) {
		const PathCmd& cmd = p.m_Commands[i];
		const float* d = cmd.m_Data;

		// Drawing with no move before it: from where the last subpath started.
		if (cmd.m_Type != PathCmdType::MoveTo && cmd.m_Type != PathCmdType::ClosePath && state->m_PathStart == UINT32_MAX) {
			moveTo(state, startX, startY);
		}

		switch (cmd.m_Type) {
		case PathCmdType::MoveTo:
			moveTo(state, d[0], d[1]);
			startX = d[0];
			startY = d[1];
			break;
		case PathCmdType::LineTo:
			lineTo(state, d[0], d[1]);
			break;
		case PathCmdType::CubicTo:
			cubicTo(state, d[0], d[1], d[2], d[3], d[4], d[5]);
			break;
		case PathCmdType::QuadraticTo: {
			float px, py;
			lastPoint(state, &px, &py);
			cubicTo(state
				, px + 2.0f / 3.0f * (d[0] - px), py + 2.0f / 3.0f * (d[1] - py)
				, d[2] + 2.0f / 3.0f * (d[0] - d[2]), d[3] + 2.0f / 3.0f * (d[1] - d[3])
				, d[2], d[3]
				);
		}
		break;
		case PathCmdType::ArcTo:
			arcTo(state, d);
			break;
		case PathCmdType::ClosePath:
			closePath(state);
			break;
		}
	}

	endPath(state, false);
}

static void pointList(FlattenState* state, const PointList& list, bool closed)
{
	if (list.m_NumPoints < 2) {
		return;
	}

	moveTo(state, list.m_Coords[0], list.m_Coords[1]);
	for (uint32_t i = 1; i < list.m_NumPoints; ++i) {
		lineTo(state, list.m_Coords[i * 2 + 0], list.m_Coords[i * 2 + 1]);
	}

	if (closed) {
		closePath(state);
	} else {
		endPath(state, false);
	}
}

static void boundsAdd(float* bounds, float x, float y)
{
	bounds[0] = bx::min(bounds[0], x);
	bounds[1] = bx::min(bounds[1], y);
	bounds[2] = bx::max(bounds[2], x);
	bounds[3] = bx::max(bounds[3], y);
}

// A cubic's tight bounds: its ends and its extremes (its derivative's roots in 0..1).
static void cubicBounds(float* bounds, const float* p)
{
	boundsAdd(bounds, p[0], p[1]);
	boundsAdd(bounds, p[6], p[7]);

	for (uint32_t axis = 0; axis < 2; ++axis) {
		const float p0 = p[axis + 0];
		const float p1 = p[axis + 2];
		const float p2 = p[axis + 4];
		const float p3 = p[axis + 6];
		const float a = -p0 + 3.0f * p1 - 3.0f * p2 + p3;
		const float b = 2.0f * (p0 - 2.0f * p1 + p2);
		const float c = p1 - p0;

		float roots[2];
		uint32_t numRoots = 0;
		if (bx::abs(a) < 1e-12f) {
			if (bx::abs(b) > 1e-12f) {
				roots[numRoots++] = -c / b;
			}
		} else {
			const float disc = b * b - 4.0f * a * c;
			if (disc >= 0.0f) {
				const float sq = bx::sqrt(disc);
				roots[numRoots++] = (-b + sq) / (2.0f * a);
				roots[numRoots++] = (-b - sq) / (2.0f * a);
			}
		}

		for (uint32_t r = 0; r < numRoots; ++r) {
			const float t = roots[r];
			if (t > 0.0f && t < 1.0f) {
				const float it = 1.0f - t;
				const float v = it * it * it * p0 + 3.0f * it * it * t * p1 + 3.0f * it * t * t * p2 + t * t * t * p3;
				bounds[axis + 0] = bx::min(bounds[axis + 0], v);
				bounds[axis + 2] = bx::max(bounds[axis + 2], v);
			}
		}
	}
}

static void pathsBounds(const FlattenState* state, float* bounds)
{
	bounds[0] = bounds[1] = bx::kFloatLargest;
	bounds[2] = bounds[3] = -bx::kFloatLargest;
	for (uint32_t i = 0; i < state->m_NumPaths; ++i) {
		const FlatPath& p = state->m_Paths[i];
		const float* pts = &state->m_Points[uintptr_t(p.m_Points) * 2];
		for (uint32_t j = 0; j + 3 < p.m_NumPoints; j += 3) {
			cubicBounds(bounds, &pts[j * 2]);
		}
	}
}

static const ShapeAttributes* attrsFor(const ShapeAttributes* attrs, uint32_t flag)
{
	while (nullptr != attrs->m_Parent && (attrs->m_Flags & flag) != 0) {
		attrs = attrs->m_Parent;
	}

	return attrs;
}

static uint32_t withAlpha(uint32_t abgr, float opacity)
{
	const float alpha = float(abgr >> 24) * bx::clamp(opacity, 0.0f, 1.0f);
	return (abgr & 0x00FFFFFF) | (uint32_t(alpha + 0.5f) << 24);
}

static void resolvePaint(const FlattenState* state, const Paint& paint, uint32_t currentColor, float opacity, const float* transform, const float* localBounds, FlatPaint* out)
{
	bx::memSet(out, 0, sizeof(FlatPaint) );
	out->m_Type = PaintType::None;

	if (paint.m_Type == PaintType::Color || paint.m_Type == PaintType::CurrentColor) {
		out->m_Type = PaintType::Color;
		out->m_ColorABGR = withAlpha(paint.m_Type == PaintType::Color ? paint.m_ColorABGR : currentColor, opacity);
		return;
	}

	if (paint.m_Type != PaintType::Gradient || paint.m_GradientID >= state->m_Image->m_NumGradients) {
		return;
	}

	const Gradient* gradient = &state->m_Image->m_Gradients[paint.m_GradientID];
	if (!gradient->m_Defined || gradient->m_NumStops == 0) {
		return;
	}

	// One stop: its color all over.
	if (gradient->m_NumStops == 1) {
		out->m_Type = PaintType::Color;
		out->m_ColorABGR = withAlpha(gradient->m_Stops[0].m_ColorABGR, opacity);
		return;
	}

	float toImage[6];
	bx::memCopy(toImage, transform, sizeof(toImage) );

	if (gradient->m_Units == GradientUnits::ObjectBoundingBox) {
		const float w = localBounds[2] - localBounds[0];
		const float h = localBounds[3] - localBounds[1];
		if (w <= 0.0f || h <= 0.0f) {
			return; // A box with no area: not painted (SVG's).
		}

		const float box[6] = { w, 0.0f, 0.0f, h, localBounds[0], localBounds[1] };
		transformMultiply(toImage, box);
	}

	transformMultiply(toImage, gradient->m_Transform);
	if (!transformInverse(out->m_ImageToGradient, toImage) ) {
		return;
	}

	out->m_Type = PaintType::Gradient;
	out->m_Gradient = gradient;
	out->m_Opacity = bx::clamp(opacity, 0.0f, 1.0f);
}

// The shape's paths (state's) into flat, its bounds, to the callback.
static void flattenShapeEmit(FlattenState* state, FlatShape* flat)
{
	for (uint32_t i = 0; i < state->m_NumPaths; ++i) {
		FlatPath& p = state->m_Paths[i];
		p.m_Points = &state->m_Points[uintptr_t(p.m_Points) * 2];
	}

	flat->m_Paths = state->m_Paths;
	flat->m_NumPaths = state->m_NumPaths;

	// Bounds in image space: the paths' again (an affine transform's extremes aren't the box's).
	flat->m_Bounds[0] = flat->m_Bounds[1] = bx::kFloatLargest;
	flat->m_Bounds[2] = flat->m_Bounds[3] = -bx::kFloatLargest;
	for (uint32_t i = 0; i < state->m_NumPaths; ++i) {
		const FlatPath& p = state->m_Paths[i];
		for (uint32_t j = 0; j + 3 < p.m_NumPoints; j += 3) {
			cubicBounds(flat->m_Bounds, &p.m_Points[j * 2]);
		}
	}

	if (state->m_NumPaths != 0) {
		boundsAdd(state->m_Bounds, flat->m_Bounds[0], flat->m_Bounds[1]);
		boundsAdd(state->m_Bounds, flat->m_Bounds[2], flat->m_Bounds[3]);
	}

	if (nullptr != state->m_Fn) {
		state->m_Fn(flat, state->m_UserData);
	}
}

static void clipShapeAdd(const FlatShape* shape, void* userData);

// An <image>: its viewport's rect its path (bounds', objectBoundingBox's), the image the callback's
// to draw. Not a clip's: a <clipPath> has no images.
static void flattenImage(FlattenState* state, const Shape* shape, const float* transform, float opacity)
{
	const ImageRef& ref = shape->m_ImageRef;
	if (nullptr == ref.m_Href || ref.width == 0.0f || ref.height == 0.0f || state->m_Fn == clipShapeAdd) {
		return;
	}

	if (ref.width > 0.0f && ref.height > 0.0f) {
		const Rect viewport = { ref.x, ref.y, ref.width, ref.height, 0.0f, 0.0f };
		rect(state, viewport);

		for (uint32_t i = 0; i < state->m_NumPoints; ++i) {
			float* pt = &state->m_Points[i * 2];
			const float local[2] = { pt[0], pt[1] };
			transformPoint(transform, local, pt);
		}
	}

	FlatShape flat;
	bx::memSet(&flat, 0, sizeof(FlatShape) );
	flat.m_Clip = state->m_Clip;

	if (state->m_Geometry) {
		if (state->m_NumPaths == 0) {
			return;
		}

		flat.m_Fill.m_Type = PaintType::Color;
		flat.m_Fill.m_ColorABGR = 0xFF000000;
		flat.m_FillRule = FillRule::NonZero;
		flattenShapeEmit(state, &flat);
		return;
	}

	flat.m_ImageRef = &ref;
	bx::memCopy(flat.m_ImageTransform, transform, sizeof(flat.m_ImageTransform) );
	flat.m_ImageOpacity = bx::clamp(opacity, 0.0f, 1.0f);
	flattenShapeEmit(state, &flat);
}

static void flattenShape(FlattenState* state, const Shape* shape, const float* transform, float opacity)
{
	const ShapeAttributes* attrs = shape->m_Attrs;
	if (!attrsFor(attrs, AttribFlags::VisibilityInherit)->m_Visible) {
		return;
	}

	state->m_NumPoints = 0;
	state->m_NumPaths = 0;
	state->m_PathStart = UINT32_MAX;

	switch (shape->m_Type) {
	case ShapeType::Rect:
		rect(state, shape->m_Rect);
		break;
	case ShapeType::Circle:
		if (shape->m_Circle.r > 0.0f) {
			ellipse(state, shape->m_Circle.cx, shape->m_Circle.cy, shape->m_Circle.r, shape->m_Circle.r);
		}
		break;
	case ShapeType::Ellipse:
		if (shape->m_Ellipse.rx > 0.0f && shape->m_Ellipse.ry > 0.0f) {
			ellipse(state, shape->m_Ellipse.cx, shape->m_Ellipse.cy, shape->m_Ellipse.rx, shape->m_Ellipse.ry);
		}
		break;
	case ShapeType::Line:
		moveTo(state, shape->m_Line.x1, shape->m_Line.y1);
		lineTo(state, shape->m_Line.x2, shape->m_Line.y2);
		endPath(state, false);
		break;
	case ShapeType::Polyline:
		pointList(state, shape->m_PointList, false);
		break;
	case ShapeType::Polygon:
		pointList(state, shape->m_PointList, true);
		break;
	case ShapeType::Path:
		path(state, shape->m_Path);
		break;
	case ShapeType::Image:
		flattenImage(state, shape, transform, opacity);
		return;
	default:
		return;
	}

	if (state->m_NumPaths == 0) {
		return;
	}

	float localBounds[4];
	pathsBounds(state, localBounds);

	for (uint32_t i = 0; i < state->m_NumPoints; ++i) {
		float* pt = &state->m_Points[i * 2];
		const float local[2] = { pt[0], pt[1] };
		transformPoint(transform, local, pt);
	}

	FlatShape flat;
	bx::memSet(&flat, 0, sizeof(FlatShape) );
	flat.m_Clip = state->m_Clip;

	if (state->m_Geometry) {
		flat.m_Fill.m_Type = PaintType::Color;
		flat.m_Fill.m_ColorABGR = 0xFF000000;
		flat.m_FillRule = attrsFor(attrs, AttribFlags::ClipRuleInherit)->m_ClipRule;
		flat.m_Stroke.m_Type = PaintType::None;
		flattenShapeEmit(state, &flat);
		return;
	}

	const uint32_t currentColor = attrsFor(attrs, AttribFlags::ColorInherit)->m_ColorABGR;
	const ShapeAttributes* fillPaint = attrsFor(attrs, AttribFlags::FillPaintInherit);
	const ShapeAttributes* fillOpacity = attrsFor(attrs, AttribFlags::FillOpacityInherit);
	resolvePaint(state, fillPaint->m_FillPaint, currentColor, fillOpacity->m_FillOpacity * opacity, transform, localBounds, &flat.m_Fill);
	flat.m_FillRule = attrsFor(attrs, AttribFlags::FillRuleInherit)->m_FillRule;

	// Stroke widths, dashes: the transform's average scale.
	const float scale = bx::sqrt(bx::abs(transform[0] * transform[3] - transform[1] * transform[2]) );
	const ShapeAttributes* strokePaint = attrsFor(attrs, AttribFlags::StrokePaintInherit);
	const ShapeAttributes* strokeOpacity = attrsFor(attrs, AttribFlags::StrokeOpacityInherit);
	flat.m_StrokeWidth = attrsFor(attrs, AttribFlags::StrokeWidthInherit)->m_StrokeWidth * scale;
	if (flat.m_StrokeWidth > 0.0f) {
		resolvePaint(state, strokePaint->m_StrokePaint, currentColor, strokeOpacity->m_StrokeOpacity * opacity, transform, localBounds, &flat.m_Stroke);
	}

	flat.m_StrokeMiterLimit = attrsFor(attrs, AttribFlags::StrokeMiterLimitInherit)->m_StrokeMiterLimit;
	flat.m_StrokeLineJoin = attrsFor(attrs, AttribFlags::StrokeLineJoinInherit)->m_StrokeLineJoin;
	flat.m_StrokeLineCap = attrsFor(attrs, AttribFlags::StrokeLineCapInherit)->m_StrokeLineCap;

	const ShapeAttributes* dashes = attrsFor(attrs, AttribFlags::StrokeDashArrayInherit);
	flat.m_StrokeDashCount = dashes->m_StrokeDashCount;
	for (uint32_t i = 0; i < flat.m_StrokeDashCount; ++i) {
		state->m_DashArray[i] = dashes->m_StrokeDashArray[i] * scale;
	}
	flat.m_StrokeDashArray = state->m_DashArray;
	flat.m_StrokeDashOffset = attrsFor(attrs, AttribFlags::StrokeDashOffsetInherit)->m_StrokeDashOffset * scale;

	if (flat.m_Fill.m_Type == PaintType::None && flat.m_Stroke.m_Type == PaintType::None) {
		return;
	}

	flattenShapeEmit(state, &flat);
}

static void flattenList(FlattenState* state, const ShapeList* list, const float* parentTransform, float parentOpacity);

template<typename Ty>
static void clipGrow(bx::AllocatorI* allocator, Ty*& data, uint32_t& capacity, uint32_t num)
{
	if (num > capacity) {
		capacity = bx::max<uint32_t>(num, bx::max<uint32_t>(16, capacity * 2) );
		data = (Ty*)bx::realloc(allocator, data, sizeof(Ty) * capacity);
	}
}

// A clip's shape, as offsets into the builder's arrays.
static void clipShapeAdd(const FlatShape* shape, void* userData)
{
	ClipBuilder* builder = (ClipBuilder*)userData;

	clipGrow(builder->m_Allocator, builder->m_Shapes, builder->m_ShapeCapacity, builder->m_NumShapes + 1);
	FlatClipShape* clipShape = &builder->m_Shapes[builder->m_NumShapes++];
	clipShape->m_Paths = (const FlatPath*)uintptr_t(builder->m_NumPaths);
	clipShape->m_NumPaths = shape->m_NumPaths;
	clipShape->m_Rule = shape->m_FillRule;

	clipGrow(builder->m_Allocator, builder->m_Paths, builder->m_PathCapacity, builder->m_NumPaths + shape->m_NumPaths);
	for (uint32_t i = 0; i < shape->m_NumPaths; ++i) {
		const FlatPath& src = shape->m_Paths[i];
		FlatPath* dst = &builder->m_Paths[builder->m_NumPaths++];
		dst->m_Points = (const float*)uintptr_t(builder->m_NumPoints);
		dst->m_NumPoints = src.m_NumPoints;
		dst->m_Closed = src.m_Closed;

		clipGrow(builder->m_Allocator, builder->m_Points, builder->m_PointCapacity, (builder->m_NumPoints + src.m_NumPoints) * 2);
		bx::memCopy(&builder->m_Points[builder->m_NumPoints * 2], src.m_Points, sizeof(float) * 2 * src.m_NumPoints);
		builder->m_NumPoints += src.m_NumPoints;
	}

	boundsAdd(builder->m_Bounds, shape->m_Bounds[0], shape->m_Bounds[1]);
	boundsAdd(builder->m_Bounds, shape->m_Bounds[2], shape->m_Bounds[3]);
}

// The element's outline's bounding box in its user space (its own transform applied, not its
// parents'); false when it has none.
static bool elementBounds(const FlattenState* state, const Shape* shape, float* bounds)
{
	FlattenState sub;
	bx::memSet(&sub, 0, sizeof(FlattenState) );
	sub.m_Allocator = state->m_Allocator;
	sub.m_Image = state->m_Image;
	sub.m_PathStart = UINT32_MAX;
	sub.m_Geometry = true;
	sub.m_Bounds[0] = sub.m_Bounds[1] = bx::kFloatLargest;
	sub.m_Bounds[2] = sub.m_Bounds[3] = -bx::kFloatLargest;

	float identity[6];
	transformIdentity(identity);
	if (shape->m_Type == ShapeType::Group) {
		flattenList(&sub, &shape->m_ShapeList, identity, 1.0f);
	} else {
		flattenShape(&sub, shape, identity, 1.0f);
	}

	bx::free(sub.m_Allocator, sub.m_Points);
	bx::free(sub.m_Allocator, sub.m_Paths);
	bx::memCopy(bounds, sub.m_Bounds, sizeof(sub.m_Bounds) );
	return bounds[2] > bounds[0] && bounds[3] > bounds[1];
}

// The clip shape's clip-path (Image::m_ClipPaths index) gives it, transform its user space's, over
// what clips now; false: it clips everything away.
static bool clipPush(FlattenState* state, uint32_t index, const Shape* shape, const float* transform)
{
	const Image* img = state->m_Image;
	if (index >= img->m_NumClipPaths || !img->m_ClipPaths[index].m_Defined) {
		return true; // A reference to nothing: not clipped (CSS Masking).
	}

	const ClipPath* clipPath = &img->m_ClipPaths[index];
	const bool boxUnits = clipPath->m_Units == ClipPathUnits::ObjectBoundingBox;

	ClipEntry* cached = state->m_ClipCache[index];
	if (!boxUnits && nullptr != cached && cached->m_Clip.m_Next == state->m_Clip
	&& 0 == bx::memCmp(cached->m_Transform, transform, sizeof(cached->m_Transform) ) ) {
		state->m_Clip = &cached->m_Clip;
		return cached->m_Clip.m_NumShapes != 0;
	}

	if (clipPath->m_ShapeList.m_NumShapes == 0) {
		return false;
	}

	// Its group: its transform, then (objectBoundingBox) the element's box, then its shapes.
	const Shape* group = &clipPath->m_ShapeList.m_Shapes[0];
	float clipTransform[6];
	bx::memCopy(clipTransform, transform, sizeof(clipTransform) );
	transformMultiply(clipTransform, group->m_Attrs->m_Transform);

	if (boxUnits) {
		float box[4];
		if (!elementBounds(state, shape, box) ) {
			return false;
		}

		const float boxTransform[6] = { box[2] - box[0], 0.0f, 0.0f, box[3] - box[1], box[0], box[1] };
		transformMultiply(clipTransform, boxTransform);
	}

	ClipBuilder builder;
	bx::memSet(&builder, 0, sizeof(ClipBuilder) );
	builder.m_Allocator = state->m_Allocator;
	builder.m_Bounds[0] = builder.m_Bounds[1] = bx::kFloatLargest;
	builder.m_Bounds[2] = builder.m_Bounds[3] = -bx::kFloatLargest;

	FlattenState sub;
	bx::memSet(&sub, 0, sizeof(FlattenState) );
	sub.m_Allocator = state->m_Allocator;
	sub.m_Image = img;
	sub.m_Fn = clipShapeAdd;
	sub.m_UserData = &builder;
	sub.m_PathStart = UINT32_MAX;
	sub.m_Geometry = true;
	sub.m_Bounds[0] = sub.m_Bounds[1] = bx::kFloatLargest;
	sub.m_Bounds[2] = sub.m_Bounds[3] = -bx::kFloatLargest;
	if (group->m_Attrs->m_Displayed) {
		flattenList(&sub, &group->m_ShapeList, clipTransform, 1.0f);
	}

	bx::free(sub.m_Allocator, sub.m_Points);
	bx::free(sub.m_Allocator, sub.m_Paths);

	// One block: the entry, its shapes, its paths, their points.
	const uint32_t shapesSize = sizeof(FlatClipShape) * builder.m_NumShapes;
	const uint32_t pathsSize = sizeof(FlatPath) * builder.m_NumPaths;
	const uint32_t pointsSize = sizeof(float) * 2 * builder.m_NumPoints;
	uint8_t* block = (uint8_t*)bx::alloc(state->m_Allocator, sizeof(ClipEntry) + shapesSize + pathsSize + pointsSize);
	ClipEntry* entry = (ClipEntry*)block;
	FlatClipShape* shapes = (FlatClipShape*)(block + sizeof(ClipEntry) );
	FlatPath* paths = (FlatPath*)( (uint8_t*)shapes + shapesSize);
	float* points = (float*)( (uint8_t*)paths + pathsSize);

	bx::memCopy(points, builder.m_Points, pointsSize);
	for (uint32_t i = 0; i < builder.m_NumPaths; ++i) {
		paths[i] = builder.m_Paths[i];
		paths[i].m_Points = &points[uintptr_t(builder.m_Paths[i].m_Points) * 2];
	}

	for (uint32_t i = 0; i < builder.m_NumShapes; ++i) {
		shapes[i] = builder.m_Shapes[i];
		shapes[i].m_Paths = &paths[uintptr_t(builder.m_Shapes[i].m_Paths)];
	}

	bx::free(state->m_Allocator, builder.m_Points);
	bx::free(state->m_Allocator, builder.m_Paths);
	bx::free(state->m_Allocator, builder.m_Shapes);

	entry->m_Clip.m_Shapes = shapes;
	entry->m_Clip.m_NumShapes = builder.m_NumShapes;
	bx::memCopy(entry->m_Clip.m_Bounds, builder.m_Bounds, sizeof(builder.m_Bounds) );
	entry->m_Clip.m_ID = state->m_NextClipID++;
	entry->m_Clip.m_Next = state->m_Clip;
	entry->m_Prev = state->m_ClipEntries;
	bx::memCopy(entry->m_Transform, transform, sizeof(entry->m_Transform) );
	entry->m_BoxUnits = boxUnits;
	state->m_ClipEntries = entry;
	state->m_ClipCache[index] = boxUnits ? state->m_ClipCache[index] : entry;

	state->m_Clip = &entry->m_Clip;
	return builder.m_NumShapes != 0;
}

static void flattenList(FlattenState* state, const ShapeList* list, const float* parentTransform, float parentOpacity)
{
	for (uint32_t i = 0; i < list->m_NumShapes; ++i) {
		const Shape* shape = &list->m_Shapes[i];
		const ShapeAttributes* attrs = shape->m_Attrs;
		if (!attrs->m_Displayed) {
			continue;
		}

		float transform[6];
		bx::memCopy(transform, parentTransform, sizeof(transform) );
		transformMultiply(transform, attrs->m_Transform);
		const float opacity = parentOpacity * attrs->m_Opacity;

		// Clips: drawing's (not a clip's shapes', not bounds', not imageGetSize()'s).
		const FlatClip* clip = state->m_Clip;
		if (attrs->m_ClipPathID != 0 && !state->m_Geometry && nullptr != state->m_Fn && !clipPush(state, attrs->m_ClipPathID - 1, shape, transform) ) {
			state->m_Clip = clip;
			continue;
		}

		if (shape->m_Type == ShapeType::Group) {
			flattenList(state, &shape->m_ShapeList, transform, opacity);
		} else {
			flattenShape(state, shape, transform, opacity);
		}

		state->m_Clip = clip;
	}
}

static void flatten(const Image* img, const float* transform, FlatShapeFn fn, void* userData, float* bounds)
{
	FlattenState state;
	bx::memSet(&state, 0, sizeof(FlattenState) );
	state.m_Allocator = img->m_Allocator;
	state.m_Image = img;
	state.m_Fn = fn;
	state.m_UserData = userData;
	state.m_PathStart = UINT32_MAX;
	state.m_Bounds[0] = state.m_Bounds[1] = bx::kFloatLargest;
	state.m_Bounds[2] = state.m_Bounds[3] = -bx::kFloatLargest;

	state.m_ClipCache = (ClipEntry**)bx::alloc(state.m_Allocator, sizeof(ClipEntry*) * bx::max<uint32_t>(img->m_NumClipPaths, 1) );
	bx::memSet(state.m_ClipCache, 0, sizeof(ClipEntry*) * bx::max<uint32_t>(img->m_NumClipPaths, 1) );

	const float opacity = img->m_BaseAttrs.m_Opacity;
	flattenList(&state, &img->m_ShapeList, transform, opacity);

	while (nullptr != state.m_ClipEntries) {
		ClipEntry* prev = state.m_ClipEntries->m_Prev;
		bx::free(state.m_Allocator, state.m_ClipEntries);
		state.m_ClipEntries = prev;
	}

	bx::free(state.m_Allocator, state.m_ClipCache);
	bx::free(state.m_Allocator, state.m_Points);
	bx::free(state.m_Allocator, state.m_Paths);

	if (nullptr != bounds) {
		bx::memCopy(bounds, state.m_Bounds, sizeof(state.m_Bounds) );
	}
}

void imageGetSize(const Image* img, float* width, float* height)
{
	const float vbw = img->m_ViewBox[2];
	const float vbh = img->m_ViewBox[3];
	const bool hasViewBox = vbw > 0.0f && vbh > 0.0f;
	float w = img->m_Width;
	float h = img->m_Height;

	// One said: the other the viewBox's aspect's.
	if (hasViewBox) {
		if (w <= 0.0f && h > 0.0f) {
			w = h * vbw / vbh;
		} else if (h <= 0.0f && w > 0.0f) {
			h = w * vbh / vbw;
		} else if (w <= 0.0f && h <= 0.0f) {
			w = vbw;
			h = vbh;
		}
	}

	if (w <= 0.0f || h <= 0.0f) {
		float identity[6];
		transformIdentity(identity);
		float bounds[4];
		flatten(img, identity, nullptr, nullptr, bounds);
		w = w > 0.0f ? w : bx::max(bounds[2], 0.0f);
		h = h > 0.0f ? h : bx::max(bounds[3], 0.0f);
	}

	*width = w;
	*height = h;
}

void imageFlatten(const Image* img, float scale, FlatShapeFn fn, void* userData)
{
	float width, height;
	imageGetSize(img, &width, &height);

	float transform[6];
	transformIdentity(transform);
	transform[0] = scale;
	transform[3] = scale;

	if (img->m_ViewBox[2] > 0.0f && img->m_ViewBox[3] > 0.0f) {
		float viewBox[6];
		transformViewBox(viewBox, img->m_ViewBox, width, height, img->m_PreserveAspectRatio, img->m_Slice);
		transformMultiply(transform, viewBox);
	}

	// Its background: the whole viewport's, under everything.
	const float opacity = bx::clamp(img->m_BaseAttrs.m_Opacity, 0.0f, 1.0f);
	const uint32_t background = withAlpha(img->m_BackgroundABGR, opacity);
	if (0 != (background >> 24) && nullptr != fn) {
		FlattenState state;
		bx::memSet(&state, 0, sizeof(FlattenState) );
		state.m_Allocator = img->m_Allocator;
		state.m_Image = img;
		state.m_Fn = fn;
		state.m_UserData = userData;
		state.m_PathStart = UINT32_MAX;
		state.m_Bounds[0] = state.m_Bounds[1] = bx::kFloatLargest;
		state.m_Bounds[2] = state.m_Bounds[3] = -bx::kFloatLargest;

		const Rect viewport = { 0.0f, 0.0f, width * scale, height * scale, 0.0f, 0.0f };
		rect(&state, viewport);

		FlatShape flat;
		bx::memSet(&flat, 0, sizeof(FlatShape) );
		flat.m_Fill.m_Type = PaintType::Color;
		flat.m_Fill.m_ColorABGR = background;
		flat.m_FillRule = FillRule::NonZero;
		flattenShapeEmit(&state, &flat);

		bx::free(state.m_Allocator, state.m_Points);
		bx::free(state.m_Allocator, state.m_Paths);
	}

	flatten(img, transform, fn, userData, nullptr);
}
} // namespace ssvg
