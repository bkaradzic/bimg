/*
 * Copyright 2011-2026 Branimir Karadzic. All rights reserved.
 * License: https://github.com/bkaradzic/bimg/blob/master/LICENSE
 */

#include "bimg_p.h"

#if BIMG_CONFIG_PARSE_SVG

#include <bimg/decode.h>
#include <bx/base64.h>
#include <bx/math.h>
#include <bx/sort.h>
#include <ssvg/ssvg.h>

namespace bimg
{
	static constexpr float    kSvgTolerance     = 0.25f;
	static constexpr uint32_t kSvgCurveDepth    = 10;
	static constexpr float    kSvgRoundSegment  = 0.4f;
	static constexpr uint32_t kSvgGradientSteps = 256;
	static constexpr uint32_t kSvgImageMaxSize  = 4096;
	static constexpr float    kSvgImageMipRatio = 2.0f;

	struct SvgEdge
	{
		float x0;
		float y0;
		float x1;
		float y1;
		float dxdy;
		float dir;
	};

	struct SvgRasterizer
	{
		bx::AllocatorI* allocator;
		uint8_t*  rgba;
		uint32_t  width;
		uint32_t  height;

		SvgEdge*  edges;
		uint32_t  numEdges;
		uint32_t  edgeCapacity;

		float*    points;
		uint32_t  numPoints;
		uint32_t  pointCapacity;

		float*    polygon;
		uint32_t  numPolygon;
		uint32_t  polygonCapacity;

		uint32_t* active;
		uint32_t  activeCapacity;
		float*    acc;

		uint8_t*  clip;
		uint8_t*  clipTemp;
		uint8_t*  maskTarget;
		int32_t   clipRect[4];
		uint32_t  clipId;
		bool      clipValid;
		bool      clipActive;

		float     gradient[kSvgGradientSteps][4];
	};

	template<typename Ty>
	static void svgGrow(bx::AllocatorI* _allocator, Ty*& _data, uint32_t& _capacity, uint32_t _num)
	{
		if (_num > _capacity)
		{
			_capacity = bx::max<uint32_t>(_num, bx::max<uint32_t>(64, _capacity*2) );
			_data = (Ty*)bx::realloc(_allocator, _data, _capacity*sizeof(Ty) );
		}
	}

	static void svgEdgeAdd(SvgRasterizer& _ras, float _x0, float _y0, float _x1, float _y1, float _dir)
	{
		if (_y0 == _y1)
		{
			return;
		}

		svgGrow(_ras.allocator, _ras.edges, _ras.edgeCapacity, _ras.numEdges + 1);
		SvgEdge& edge = _ras.edges[_ras.numEdges++];

		if (_y0 < _y1)
		{
			edge = { _x0, _y0, _x1, _y1, (_x1 - _x0)/(_y1 - _y0), _dir };
			return;
		}

		edge = { _x1, _y1, _x0, _y0, (_x0 - _x1)/(_y0 - _y1), -_dir };
	}

	static void svgPointAdd(SvgRasterizer& _ras, float _x, float _y)
	{
		if (0 < _ras.numPoints)
		{
			const float* last = &_ras.points[(_ras.numPoints - 1)*2];
			if (bx::abs(last[0] - _x) < 1e-6f
			&&  bx::abs(last[1] - _y) < 1e-6f)
			{
				return;
			}
		}

		svgGrow(_ras.allocator, _ras.points, _ras.pointCapacity, (_ras.numPoints + 1)*2);
		_ras.points[_ras.numPoints*2 + 0] = _x;
		_ras.points[_ras.numPoints*2 + 1] = _y;
		++_ras.numPoints;
	}

	static void svgCubicFlatten(SvgRasterizer& _ras, float _x0, float _y0, float _x1, float _y1, float _x2, float _y2, float _x3, float _y3, uint32_t _depth)
	{
		const float dx = _x3 - _x0;
		const float dy = _y3 - _y0;
		const float d1 = bx::abs( (_x1 - _x3)*dy - (_y1 - _y3)*dx);
		const float d2 = bx::abs( (_x2 - _x3)*dy - (_y2 - _y3)*dx);

		if ( (d1 + d2)*(d1 + d2) <= kSvgTolerance*kSvgTolerance*(dx*dx + dy*dy)
		||  _depth >= kSvgCurveDepth)
		{
			svgPointAdd(_ras, _x3, _y3);
			return;
		}

		const float x01   = (_x0 + _x1)*0.5f;
		const float y01   = (_y0 + _y1)*0.5f;
		const float x12   = (_x1 + _x2)*0.5f;
		const float y12   = (_y1 + _y2)*0.5f;
		const float x23   = (_x2 + _x3)*0.5f;
		const float y23   = (_y2 + _y3)*0.5f;
		const float x012  = (x01 + x12)*0.5f;
		const float y012  = (y01 + y12)*0.5f;
		const float x123  = (x12 + x23)*0.5f;
		const float y123  = (y12 + y23)*0.5f;
		const float x0123 = (x012 + x123)*0.5f;
		const float y0123 = (y012 + y123)*0.5f;

		svgCubicFlatten(_ras, _x0, _y0, x01, y01, x012, y012, x0123, y0123, _depth + 1);
		svgCubicFlatten(_ras, x0123, y0123, x123, y123, x23, y23, _x3, _y3, _depth + 1);
	}

	static void svgPathFlatten(SvgRasterizer& _ras, const ssvg::FlatPath& _path)
	{
		_ras.numPoints = 0;
		const float* pts = _path.m_Points;
		svgPointAdd(_ras, pts[0], pts[1]);

		for (uint32_t ii = 1; ii + 2 < _path.m_NumPoints; ii += 3)
		{
			const float* p = &pts[(ii - 1)*2];
			svgCubicFlatten(_ras, p[0], p[1], p[2], p[3], p[4], p[5], p[6], p[7], 0);
		}
	}

	static void svgAccumulate(float* _acc, float _x0, float _x1, float _d)
	{
		const float xa = bx::min(_x0, _x1);
		const float xb = bx::max(_x0, _x1);
		const float xaFloor = bx::floor(xa);
		const float xbCeil  = bx::ceil(xb);
		const int32_t ia = int32_t(xaFloor);
		const int32_t ib = int32_t(xbCeil);

		if (ib <= ia + 1)
		{
			const float xmf = 0.5f*(xa + xb) - xaFloor;
			_acc[ia    ] += _d - _d*xmf;
			_acc[ia + 1] += _d*xmf;
			return;
		}

		const float s   = 1.0f/(xb - xa);
		const float xaf = xa - xaFloor;
		const float a0  = 0.5f*s*(1.0f - xaf)*(1.0f - xaf);
		const float xbf = xb - xbCeil + 1.0f;
		const float am  = 0.5f*s*xbf*xbf;

		_acc[ia] += _d*a0;

		if (ib == ia + 2)
		{
			_acc[ia + 1] += _d*(1.0f - a0 - am);
		}
		else
		{
			const float a1 = s*(1.5f - xaf);
			_acc[ia + 1] += _d*(a1 - a0);

			for (int32_t xx = ia + 2; xx < ib - 1; ++xx)
			{
				_acc[xx] += _d*s;
			}

			const float a2 = a1 + float(ib - ia - 3)*s;
			_acc[ib - 1] += _d*(1.0f - a2 - am);
		}

		_acc[ib] += _d*am;
	}

	static int32_t svgEdgeCompare(const void* _lhs, const void* _rhs)
	{
		const float lhs = ( (const SvgEdge*)_lhs)->y0;
		const float rhs = ( (const SvgEdge*)_rhs)->y0;
		return lhs < rhs ? -1 : (lhs > rhs ? 1 : 0);
	}

	struct SvgPaint
	{
		const ssvg::FlatPaint* paint;
		const float (*lut)[4];
		float color[4];
		const uint8_t* image;
		uint32_t imageWidth;
		uint32_t imageHeight;
		float imageFromPixel[6];
		float imageOpacity;
	};

	static void svgPaintPrepare(SvgRasterizer& _ras, const ssvg::FlatPaint& _paint, SvgPaint& _out)
	{
		_out.paint = &_paint;
		_out.lut   = NULL;
		_out.image = NULL;

		if (ssvg::PaintType::Color == _paint.m_Type)
		{
			const uint32_t abgr = _paint.m_ColorABGR;
			const float a = float(abgr >> 24)/255.0f;
			_out.color[0] = float( (abgr >>  0) & 0xff)/255.0f*a;
			_out.color[1] = float( (abgr >>  8) & 0xff)/255.0f*a;
			_out.color[2] = float( (abgr >> 16) & 0xff)/255.0f*a;
			_out.color[3] = a;
			return;
		}

		// Interpolated premultiplied, as browsers do.
		const ssvg::Gradient* gradient = _paint.m_Gradient;
		const ssvg::GradientStop* stops = gradient->m_Stops;
		const uint32_t numStops = gradient->m_NumStops;

		uint32_t stop = 0;
		for (uint32_t ii = 0; ii < kSvgGradientSteps; ++ii)
		{
			const float t = float(ii)/float(kSvgGradientSteps - 1);

			while (stop + 1 < numStops
			&&     stops[stop + 1].m_Offset < t)
			{
				++stop;
			}

			const ssvg::GradientStop& s0 = stops[stop];
			const ssvg::GradientStop& s1 = stops[bx::min(stop + 1, numStops - 1)];
			const float range = s1.m_Offset - s0.m_Offset;
			const float f = t <= s0.m_Offset ? 0.0f
				: t >= s1.m_Offset ? 1.0f
				: (range > 0.0f ? (t - s0.m_Offset)/range : 1.0f)
				;

			float c0[4];
			float c1[4];
			const uint32_t colors[2] = { s0.m_ColorABGR, s1.m_ColorABGR };
			float* dst[2] = { c0, c1 };
			for (uint32_t cc = 0; cc < 2; ++cc)
			{
				const float a = float(colors[cc] >> 24)/255.0f*_paint.m_Opacity;
				dst[cc][0] = float( (colors[cc] >>  0) & 0xff)/255.0f*a;
				dst[cc][1] = float( (colors[cc] >>  8) & 0xff)/255.0f*a;
				dst[cc][2] = float( (colors[cc] >> 16) & 0xff)/255.0f*a;
				dst[cc][3] = a;
			}

			for (uint32_t cc = 0; cc < 4; ++cc)
			{
				_ras.gradient[ii][cc] = bx::lerp(c0[cc], c1[cc], f);
			}
		}

		_out.lut = _ras.gradient;
	}

	static float svgSpread(float _t, ssvg::GradientSpread::Enum _spread)
	{
		switch (_spread)
		{
		case ssvg::GradientSpread::Repeat:
			return _t - bx::floor(_t);

		case ssvg::GradientSpread::Reflect:
			{
				const float t = bx::abs(_t) - 2.0f*bx::floor(bx::abs(_t)*0.5f);
				return t > 1.0f ? 2.0f - t : t;
			}

		default:
			return bx::clamp(_t, 0.0f, 1.0f);
		}
	}

	static const float* svgPaintAt(const SvgPaint& _paint, float _x, float _y)
	{
		if (NULL == _paint.lut)
		{
			return _paint.color;
		}

		const ssvg::FlatPaint& paint = *_paint.paint;
		const ssvg::Gradient* gradient = paint.m_Gradient;
		const float* m = paint.m_ImageToGradient;
		const float gx = m[0]*_x + m[2]*_y + m[4];
		const float gy = m[1]*_x + m[3]*_y + m[5];
		const float* c = gradient->m_Coords;

		float t;

		if (ssvg::GradientType::Linear == gradient->m_Type)
		{
			const float dx = c[2] - c[0];
			const float dy = c[3] - c[1];
			const float len2 = dx*dx + dy*dy;
			t = len2 > 0.0f ? ( (gx - c[0])*dx + (gy - c[1])*dy)/len2 : 1.0f;
		}
		else
		{
			// |p - f - t (c - f)| = t r; SVG 1.1 moves a focus outside the circle onto it.
			const float cx = c[0];
			const float cy = c[1];
			const float r  = bx::max(c[2], 1e-6f);
			float fx = c[3];
			float fy = c[4];
			const float fdx = fx - cx;
			const float fdy = fy - cy;
			const float fd  = bx::sqrt(fdx*fdx + fdy*fdy);
			if (fd > r*0.999f)
			{
				fx = cx + fdx*r*0.999f/fd;
				fy = cy + fdy*r*0.999f/fd;
			}

			const float dx  = cx - fx;
			const float dy  = cy - fy;
			const float px  = gx - fx;
			const float py  = gy - fy;
			const float a   = dx*dx + dy*dy - r*r;
			const float b   = px*dx + py*dy;
			const float cc  = px*px + py*py;
			t = (b - bx::sqrt(bx::max(b*b - a*cc, 0.0f) ) )/a;
		}

		t = svgSpread(t, gradient->m_Spread);
		const uint32_t index = uint32_t(t*float(kSvgGradientSteps - 1) + 0.5f);
		return _paint.lut[bx::min(index, kSvgGradientSteps - 1)];
	}

	static constexpr float kSvgCoverageMin = 1.0f/512.0f;

	static void svgComposite(uint8_t* _dst, const float* _src, float _coverage)
	{
		const float sa  = _src[3]*_coverage;
		const float inv = 1.0f - sa;
		_dst[0] = uint8_t(_src[0]*_coverage*255.0f + float(_dst[0])*inv + 0.5f);
		_dst[1] = uint8_t(_src[1]*_coverage*255.0f + float(_dst[1])*inv + 0.5f);
		_dst[2] = uint8_t(_src[2]*_coverage*255.0f + float(_dst[2])*inv + 0.5f);
		_dst[3] = uint8_t(sa*255.0f + float(_dst[3])*inv + 0.5f);
	}

	static void svgCompositeSolid(uint8_t* _row, const float* _coverage, int32_t _num, const float* _color)
	{
		const bool opaque = _color[3] >= 1.0f;
		const uint8_t full[4] =
		{
			uint8_t(_color[0]*255.0f + 0.5f),
			uint8_t(_color[1]*255.0f + 0.5f),
			uint8_t(_color[2]*255.0f + 0.5f),
			uint8_t(_color[3]*255.0f + 0.5f),
		};

		for (int32_t xx = 0; xx < _num; ++xx)
		{
			const float coverage = _coverage[xx];
			if (coverage < kSvgCoverageMin)
			{
				continue;
			}

			uint8_t* dst = &_row[xx*4];
			if (opaque
			&&  coverage >= 1.0f)
			{
				bx::memCopy(dst, full, 4);
				continue;
			}

			svgComposite(dst, _color, coverage);
		}
	}

	static constexpr uint32_t kSvgLanes  = 0x00ff00ff;
	static constexpr uint32_t kSvgWeight = 256;

	static uint32_t svgTexel(const uint8_t* _image, uint32_t _index)
	{
		uint32_t texel;
		bx::memCopy(&texel, &_image[_index*4], 4);
		return texel;
	}

	static uint32_t svgTexelLerp(uint32_t _a, uint32_t _b, uint32_t _weight)
	{
		const uint32_t inv = kSvgWeight - _weight;
		const uint32_t rb  = ( ( (_a & kSvgLanes)*inv + (_b & kSvgLanes)*_weight) >> 8) & kSvgLanes;
		const uint32_t ga  = ( ( (_a >> 8) & kSvgLanes)*inv + ( (_b >> 8) & kSvgLanes)*_weight) & ~kSvgLanes;
		return rb | ga;
	}

	static void svgCompositeImage(uint8_t* _row, const float* _coverage, int32_t _num, const SvgPaint& _paint, float _x, float _y)
	{
		const float* m = _paint.imageFromPixel;
		const float width  = float(_paint.imageWidth);
		const float height = float(_paint.imageHeight);
		const int32_t maxX = int32_t(_paint.imageWidth)  - 1;
		const int32_t maxY = int32_t(_paint.imageHeight) - 1;
		const uint32_t pitch   = _paint.imageWidth;
		const uint32_t opacity = uint32_t(_paint.imageOpacity*float(kSvgWeight) + 0.5f);
		const uint8_t* image   = _paint.image;

		float uu = m[0]*_x + m[2]*_y + m[4] - 0.5f;
		float vv = m[1]*_x + m[3]*_y + m[5] - 0.5f;

		for (int32_t xx = 0; xx < _num; ++xx, uu += m[0], vv += m[1])
		{
			const float coverage = _coverage[xx];
			if (coverage < kSvgCoverageMin)
			{
				continue;
			}

			const float u  = bx::clamp(uu, -1.0f, width);
			const float v  = bx::clamp(vv, -1.0f, height);
			const float fu = bx::floor(u);
			const float fv = bx::floor(v);
			const int32_t iu = int32_t(fu);
			const int32_t iv = int32_t(fv);
			const uint32_t wu = uint32_t( (u - fu)*float(kSvgWeight) );
			const uint32_t wv = uint32_t( (v - fv)*float(kSvgWeight) );

			const uint32_t x0 = uint32_t(bx::clamp(iu,     0, maxX) );
			const uint32_t x1 = uint32_t(bx::clamp(iu + 1, 0, maxX) );
			const uint32_t y0 = uint32_t(bx::clamp(iv,     0, maxY) )*pitch;
			const uint32_t y1 = uint32_t(bx::clamp(iv + 1, 0, maxY) )*pitch;

			const uint32_t top    = svgTexelLerp(svgTexel(image, y0 + x0), svgTexel(image, y0 + x1), wu);
			const uint32_t bottom = svgTexelLerp(svgTexel(image, y1 + x0), svgTexel(image, y1 + x1), wu);
			const uint32_t texel  = svgTexelLerp(0, svgTexelLerp(top, bottom, wv), opacity);

			uint8_t color[4];
			bx::memCopy(color, &texel, 4);

			uint8_t* dst = &_row[xx*4];
			if (255 == color[3]
			&&  coverage >= 1.0f)
			{
				bx::memCopy(dst, color, 4);
				continue;
			}

			const float src[4] =
			{
				float(color[0])*(1.0f/255.0f),
				float(color[1])*(1.0f/255.0f),
				float(color[2])*(1.0f/255.0f),
				float(color[3])*(1.0f/255.0f),
			};

			svgComposite(dst, src, coverage);
		}
	}

	static void svgFill(SvgRasterizer& _ras, bool _evenOdd, const SvgPaint& _paint)
	{
		const uint32_t numEdges = _ras.numEdges;
		if (0 == numEdges)
		{
			return;
		}

		float minX = bx::kFloatLargest;
		float maxX = -bx::kFloatLargest;
		float minY = bx::kFloatLargest;
		float maxY = -bx::kFloatLargest;

		for (uint32_t ii = 0; ii < numEdges; ++ii)
		{
			const SvgEdge& edge = _ras.edges[ii];
			minX = bx::min(minX, bx::min(edge.x0, edge.x1) );
			maxX = bx::max(maxX, bx::max(edge.x0, edge.x1) );
			minY = bx::min(minY, edge.y0);
			maxY = bx::max(maxY, edge.y1);
		}

		const int32_t width  = int32_t(_ras.width);
		const int32_t height = int32_t(_ras.height);
		int32_t left   = bx::max(int32_t(bx::floor(minX) ), 0);
		int32_t right  = bx::min(int32_t(bx::ceil(maxX) ) + 1, width);
		int32_t top    = bx::max(int32_t(bx::floor(minY) ), 0);
		int32_t bottom = bx::min(int32_t(bx::ceil(maxY) ), height);

		if (_ras.clipActive)
		{
			left   = bx::max(left,   _ras.clipRect[0]);
			top    = bx::max(top,    _ras.clipRect[1]);
			right  = bx::min(right,  _ras.clipRect[2]);
			bottom = bx::min(bottom, _ras.clipRect[3]);
		}

		if (left >= right
		||  top  >= bottom)
		{
			return;
		}

		bx::quickSort(_ras.edges, numEdges, sizeof(SvgEdge), svgEdgeCompare);
		svgGrow(_ras.allocator, _ras.active, _ras.activeCapacity, numEdges);

		const int32_t span = right - left;
		const float spanX  = float(span);
		uint32_t numActive = 0;
		uint32_t next      = 0;

		for (int32_t yy = top; yy < bottom; ++yy)
		{
			const float rowTop    = float(yy);
			const float rowBottom = rowTop + 1.0f;

			while (next < numEdges
			&&     _ras.edges[next].y0 < rowBottom)
			{
				_ras.active[numActive++] = next++;
			}

			bx::memSet(_ras.acc, 0, (span + 2)*sizeof(float) );

			for (uint32_t ii = 0; ii < numActive;)
			{
				const SvgEdge& edge = _ras.edges[_ras.active[ii] ];

				if (edge.y1 <= rowTop)
				{
					_ras.active[ii] = _ras.active[--numActive];
					continue;
				}

				const float ya = bx::max(edge.y0, rowTop);
				const float yb = bx::min(edge.y1, rowBottom);

				if (yb > ya)
				{
					const float xa = bx::clamp(edge.x0 + (ya - edge.y0)*edge.dxdy - float(left), 0.0f, spanX);
					const float xb = bx::clamp(edge.x0 + (yb - edge.y0)*edge.dxdy - float(left), 0.0f, spanX);
					svgAccumulate(_ras.acc, xa, xb, (yb - ya)*edge.dir);
				}

				++ii;
			}

			float* coverage = _ras.acc;
			float sum = 0.0f;

			for (int32_t xx = 0; xx < span; ++xx)
			{
				sum += coverage[xx];

				float value = bx::abs(sum);
				if (_evenOdd)
				{
					value -= 2.0f*bx::floor(value*0.5f);
					value  = value > 1.0f ? 2.0f - value : value;
				}

				coverage[xx] = bx::min(value, 1.0f);
			}

			if (NULL != _ras.maskTarget)
			{
				uint8_t* mask = &_ras.maskTarget[yy*width + left];
				for (int32_t xx = 0; xx < span; ++xx)
				{
					mask[xx] = bx::max(mask[xx], uint8_t(coverage[xx]*255.0f + 0.5f) );
				}

				continue;
			}

			if (_ras.clipActive)
			{
				const uint8_t* clip = &_ras.clip[yy*width + left];
				for (int32_t xx = 0; xx < span; ++xx)
				{
					coverage[xx] *= float(clip[xx])*(1.0f/255.0f);
				}
			}

			uint8_t* row = &_ras.rgba[(yy*width + left)*4];

			if (NULL != _paint.image)
			{
				svgCompositeImage(row, coverage, span, _paint, float(left) + 0.5f, rowTop + 0.5f);
			}
			else if (NULL == _paint.lut)
			{
				svgCompositeSolid(row, coverage, span, _paint.color);
			}
			else
			{
				for (int32_t xx = 0; xx < span; ++xx)
				{
					if (coverage[xx] >= kSvgCoverageMin)
					{
						svgComposite(&row[xx*4], svgPaintAt(_paint, float(left + xx) + 0.5f, rowTop + 0.5f), coverage[xx]);
					}
				}
			}
		}
	}

	static void svgPolygonAdd(SvgRasterizer& _ras)
	{
		const uint32_t num = _ras.numPolygon;
		if (num < 3)
		{
			_ras.numPolygon = 0;
			return;
		}

		const float* p = _ras.polygon;
		float area = 0.0f;
		for (uint32_t ii = 0, jj = num - 1; ii < num; jj = ii++)
		{
			area += p[jj*2]*p[ii*2 + 1] - p[ii*2]*p[jj*2 + 1];
		}

		const float dir = area < 0.0f ? -1.0f : 1.0f;
		for (uint32_t ii = 0, jj = num - 1; ii < num; jj = ii++)
		{
			svgEdgeAdd(_ras, p[jj*2], p[jj*2 + 1], p[ii*2], p[ii*2 + 1], dir);
		}

		_ras.numPolygon = 0;
	}

	static void svgPolygonPoint(SvgRasterizer& _ras, float _x, float _y)
	{
		svgGrow(_ras.allocator, _ras.polygon, _ras.polygonCapacity, (_ras.numPolygon + 1)*2);
		_ras.polygon[_ras.numPolygon*2 + 0] = _x;
		_ras.polygon[_ras.numPolygon*2 + 1] = _y;
		++_ras.numPolygon;
	}

	static void svgArcPoints(SvgRasterizer& _ras, float _cx, float _cy, float _r, float _a0, float _da)
	{
		const float step = 2.0f*bx::acos(bx::clamp(1.0f - kSvgRoundSegment/bx::max(_r, kSvgRoundSegment), -1.0f, 1.0f) );
		const uint32_t num = bx::max<uint32_t>(1, uint32_t(bx::ceil(bx::abs(_da)/bx::max(step, 0.01f) ) ) );
		for (uint32_t ii = 1; ii <= num; ++ii)
		{
			const float a = _a0 + _da*float(ii)/float(num);
			svgPolygonPoint(_ras, _cx + bx::cos(a)*_r, _cy + bx::sin(a)*_r);
		}
	}

	struct SvgStroke
	{
		float halfWidth;
		float miterLimit;
		ssvg::LineJoin::Enum join;
		ssvg::LineCap::Enum cap;
	};

	static void svgJoin(SvgRasterizer& _ras, const SvgStroke& _stroke, float _x, float _y, const float* _d0, const float* _d1)
	{
		const float cross = _d0[0]*_d1[1] - _d0[1]*_d1[0];
		const float dot   = _d0[0]*_d1[0] + _d0[1]*_d1[1];
		if (bx::abs(cross) < 1e-6f
		&&  dot > 0.0f)
		{
			return;
		}

		const float side = cross > 0.0f ? -1.0f : 1.0f;
		const float hw = _stroke.halfWidth;
		const float n0x = -_d0[1]*hw*side;
		const float n0y =  _d0[0]*hw*side;
		const float n1x = -_d1[1]*hw*side;
		const float n1y =  _d1[0]*hw*side;

		svgPolygonPoint(_ras, _x, _y);
		svgPolygonPoint(_ras, _x + n0x, _y + n0y);

		switch (_stroke.join)
		{
		case ssvg::LineJoin::Round:
			{
				const float a0 = bx::atan2(n0y, n0x);
				float da = bx::atan2(n1y, n1x) - a0;
				da -= da >  bx::kPi ? bx::kPi2 : 0.0f;
				da += da < -bx::kPi ? bx::kPi2 : 0.0f;
				svgArcPoints(_ras, _x, _y, hw, a0, da);
			}
			break;

		case ssvg::LineJoin::Miter:
			{
				const float cosHalf = bx::sqrt(bx::max( (1.0f + (n0x*n1x + n0y*n1y)/(hw*hw) )*0.5f, 0.0f) );
				if (cosHalf > 1e-6f
				&&  1.0f/cosHalf <= _stroke.miterLimit)
				{
					const float mx = n0x + n1x;
					const float my = n0y + n1y;
					const float mlen = bx::sqrt(mx*mx + my*my);
					if (mlen > 1e-6f)
					{
						const float len = hw/cosHalf;
						svgPolygonPoint(_ras, _x + mx/mlen*len, _y + my/mlen*len);
					}
				}

				svgPolygonPoint(_ras, _x + n1x, _y + n1y);
			}
			break;

		default:
			svgPolygonPoint(_ras, _x + n1x, _y + n1y);
			break;
		}

		svgPolygonAdd(_ras);
	}

	static void svgCap(SvgRasterizer& _ras, const SvgStroke& _stroke, float _x, float _y, const float* _d)
	{
		const float hw = _stroke.halfWidth;
		const float nx = -_d[1]*hw;
		const float ny =  _d[0]*hw;

		switch (_stroke.cap)
		{
		case ssvg::LineCap::Square:
			svgPolygonPoint(_ras, _x + nx, _y + ny);
			svgPolygonPoint(_ras, _x + nx + _d[0]*hw, _y + ny + _d[1]*hw);
			svgPolygonPoint(_ras, _x - nx + _d[0]*hw, _y - ny + _d[1]*hw);
			svgPolygonPoint(_ras, _x - nx, _y - ny);
			svgPolygonAdd(_ras);
			break;

		case ssvg::LineCap::Round:
			svgPolygonPoint(_ras, _x + nx, _y + ny);
			svgArcPoints(_ras, _x, _y, hw, bx::atan2(ny, nx), -bx::kPi);
			svgPolygonAdd(_ras);
			break;

		default:
			break;
		}
	}

	static void svgStrokePolyline(SvgRasterizer& _ras, const SvgStroke& _stroke, const float* _pts, uint32_t _num, bool _closed)
	{
		const float hw = _stroke.halfWidth;

		if (1 == _num)
		{
			const float d[2] = { 1.0f, 0.0f };
			const float b[2] = { -1.0f, 0.0f };
			svgCap(_ras, _stroke, _pts[0], _pts[1], d);
			svgCap(_ras, _stroke, _pts[0], _pts[1], b);
			return;
		}

		const uint32_t numSegments = _closed ? _num : _num - 1;
		float firstDir[2] = { 0.0f, 0.0f };
		float prevDir[2]  = { 0.0f, 0.0f };
		bool  first       = true;

		for (uint32_t ii = 0; ii < numSegments; ++ii)
		{
			const float* p0 = &_pts[ii*2];
			const float* p1 = &_pts[( (ii + 1) % _num)*2];
			const float dx = p1[0] - p0[0];
			const float dy = p1[1] - p0[1];
			const float len = bx::sqrt(dx*dx + dy*dy);
			if (len < 1e-6f)
			{
				continue;
			}

			const float d[2] = { dx/len, dy/len };
			const float nx = -d[1]*hw;
			const float ny =  d[0]*hw;

			svgPolygonPoint(_ras, p0[0] + nx, p0[1] + ny);
			svgPolygonPoint(_ras, p1[0] + nx, p1[1] + ny);
			svgPolygonPoint(_ras, p1[0] - nx, p1[1] - ny);
			svgPolygonPoint(_ras, p0[0] - nx, p0[1] - ny);
			svgPolygonAdd(_ras);

			if (first)
			{
				firstDir[0] = d[0];
				firstDir[1] = d[1];
				first = false;
			}
			else
			{
				svgJoin(_ras, _stroke, p0[0], p0[1], prevDir, d);
			}

			prevDir[0] = d[0];
			prevDir[1] = d[1];
		}

		if (_closed)
		{
			svgJoin(_ras, _stroke, _pts[0], _pts[1], prevDir, firstDir);
			return;
		}

		const float back[2] = { -firstDir[0], -firstDir[1] };
		svgCap(_ras, _stroke, _pts[0], _pts[1], back);
		svgCap(_ras, _stroke, _pts[(_num - 1)*2], _pts[(_num - 1)*2 + 1], prevDir);
	}

	static void svgStrokeDashed(SvgRasterizer& _ras, const SvgStroke& _stroke, const ssvg::FlatShape& _shape, bool _closed)
	{
		const float* dashes = _shape.m_StrokeDashArray;
		const uint32_t numDashes = _shape.m_StrokeDashCount;

		float total = 0.0f;
		for (uint32_t ii = 0; ii < numDashes; ++ii)
		{
			total += dashes[ii];
		}

		if (total <= 0.0f)
		{
			return;
		}

		float offset = _shape.m_StrokeDashOffset - total*bx::floor(_shape.m_StrokeDashOffset/total);
		uint32_t dash = 0;
		while (offset >= dashes[dash])
		{
			offset -= dashes[dash];
			dash = (dash + 1) % numDashes;
		}

		float left = dashes[dash] - offset;
		bool on = 0 == (dash & 1);

		const uint32_t num = _ras.numPoints;
		const uint32_t numSegments = _closed ? num : num - 1;
		float* piece = NULL;
		uint32_t numPiece = 0;
		uint32_t pieceCapacity = 0;

		if (on)
		{
			svgGrow(_ras.allocator, piece, pieceCapacity, 2);
			piece[0] = _ras.points[0];
			piece[1] = _ras.points[1];
			numPiece = 1;
		}

		for (uint32_t ii = 0; ii < numSegments; ++ii)
		{
			float x0 = _ras.points[ii*2 + 0];
			float y0 = _ras.points[ii*2 + 1];
			const float x1 = _ras.points[( (ii + 1) % num)*2 + 0];
			const float y1 = _ras.points[( (ii + 1) % num)*2 + 1];
			float len = bx::sqrt( (x1 - x0)*(x1 - x0) + (y1 - y0)*(y1 - y0) );

			while (len > 0.0f)
			{
				if (left > len)
				{
					left -= len;
					if (on)
					{
						svgGrow(_ras.allocator, piece, pieceCapacity, (numPiece + 1)*2);
						piece[numPiece*2 + 0] = x1;
						piece[numPiece*2 + 1] = y1;
						++numPiece;
					}
					break;
				}

				const float f = left/len;
				const float xm = x0 + (x1 - x0)*f;
				const float ym = y0 + (y1 - y0)*f;

				if (on)
				{
					svgGrow(_ras.allocator, piece, pieceCapacity, (numPiece + 1)*2);
					piece[numPiece*2 + 0] = xm;
					piece[numPiece*2 + 1] = ym;
					++numPiece;
					svgStrokePolyline(_ras, _stroke, piece, numPiece, false);
					numPiece = 0;
				}
				else
				{
					svgGrow(_ras.allocator, piece, pieceCapacity, 2);
					piece[0] = xm;
					piece[1] = ym;
					numPiece = 1;
				}

				len -= left;
				x0 = xm;
				y0 = ym;
				dash = (dash + 1) % numDashes;
				left = dashes[dash];
				on = !on;
			}
		}

		if (on
		&&  numPiece > 1)
		{
			svgStrokePolyline(_ras, _stroke, piece, numPiece, false);
		}

		bx::free(_ras.allocator, piece);
	}

	static void svgFillEdges(SvgRasterizer& _ras, const ssvg::FlatPath* _paths, uint32_t _numPaths)
	{
		_ras.numEdges = 0;
		for (uint32_t ii = 0; ii < _numPaths; ++ii)
		{
			svgPathFlatten(_ras, _paths[ii]);

			const uint32_t num = _ras.numPoints;
			for (uint32_t jj = 0, kk = num - 1; jj < num && num > 2; kk = jj++)
			{
				svgEdgeAdd(_ras, _ras.points[kk*2], _ras.points[kk*2 + 1], _ras.points[jj*2], _ras.points[jj*2 + 1], 1.0f);
			}
		}
	}

	static bool svgClipDraw(SvgRasterizer& _ras, const ssvg::FlatClip& _clip, uint8_t* _mask, int32_t* _rect)
	{
		if (0 == _clip.m_NumShapes)
		{
			return false;
		}

		const int32_t width  = int32_t(_ras.width);
		const int32_t height = int32_t(_ras.height);
		_rect[0] = bx::max(int32_t(bx::floor(_clip.m_Bounds[0]) ), 0);
		_rect[1] = bx::max(int32_t(bx::floor(_clip.m_Bounds[1]) ), 0);
		_rect[2] = bx::min(int32_t(bx::ceil(_clip.m_Bounds[2]) ) + 1, width);
		_rect[3] = bx::min(int32_t(bx::ceil(_clip.m_Bounds[3]) ) + 1, height);

		if (_rect[0] >= _rect[2]
		||  _rect[1] >= _rect[3])
		{
			return false;
		}

		for (int32_t yy = _rect[1]; yy < _rect[3]; ++yy)
		{
			bx::memSet(&_mask[yy*width + _rect[0] ], 0, _rect[2] - _rect[0]);
		}

		SvgPaint paint;
		bx::memSet(&paint, 0, sizeof(paint) );

		_ras.maskTarget = _mask;
		for (uint32_t ii = 0; ii < _clip.m_NumShapes; ++ii)
		{
			const ssvg::FlatClipShape& shape = _clip.m_Shapes[ii];
			svgFillEdges(_ras, shape.m_Paths, shape.m_NumPaths);
			svgFill(_ras, ssvg::FillRule::EvenOdd == shape.m_Rule, paint);
		}

		_ras.maskTarget = NULL;
		return true;
	}

	static bool svgClipPrepare(SvgRasterizer& _ras, const ssvg::FlatClip* _clip)
	{
		if (_ras.clipId == _clip->m_ID)
		{
			return _ras.clipValid;
		}

		const uint32_t size = _ras.width*_ras.height;
		if (NULL == _ras.clip)
		{
			_ras.clip     = (uint8_t*)bx::alloc(_ras.allocator, size);
			_ras.clipTemp = (uint8_t*)bx::alloc(_ras.allocator, size);
		}

		_ras.clipId     = _clip->m_ID;
		_ras.clipValid  = false;
		_ras.clipActive = false;

		if (!svgClipDraw(_ras, *_clip, _ras.clip, _ras.clipRect) )
		{
			return false;
		}

		const int32_t width = int32_t(_ras.width);
		for (const ssvg::FlatClip* next = _clip->m_Next; NULL != next; next = next->m_Next)
		{
			int32_t rect[4];
			if (!svgClipDraw(_ras, *next, _ras.clipTemp, rect) )
			{
				return false;
			}

			_ras.clipRect[0] = bx::max(_ras.clipRect[0], rect[0]);
			_ras.clipRect[1] = bx::max(_ras.clipRect[1], rect[1]);
			_ras.clipRect[2] = bx::min(_ras.clipRect[2], rect[2]);
			_ras.clipRect[3] = bx::min(_ras.clipRect[3], rect[3]);

			if (_ras.clipRect[0] >= _ras.clipRect[2]
			||  _ras.clipRect[1] >= _ras.clipRect[3])
			{
				return false;
			}

			for (int32_t yy = _ras.clipRect[1]; yy < _ras.clipRect[3]; ++yy)
			{
				uint8_t*       clip = &_ras.clip[yy*width];
				const uint8_t* temp = &_ras.clipTemp[yy*width];
				for (int32_t xx = _ras.clipRect[0]; xx < _ras.clipRect[2]; ++xx)
				{
					clip[xx] = uint8_t( (uint32_t(clip[xx])*temp[xx] + 127)/255);
				}
			}
		}

		_ras.clipValid = true;
		return true;
	}

	static uint8_t svgHexValue(char _ch)
	{
		return uint8_t(bx::isNumeric(_ch) ? _ch - '0' : (bx::toLower(_ch) - 'a' + 10) );
	}

	static uint8_t* svgDataUriDecode(bx::AllocatorI* _allocator, const bx::StringView& _uri, bx::StringView& _outType, uint32_t& _outSize)
	{
		const bx::StringView scheme("data:");
		if (0 != bx::strCmpI(_uri, scheme, scheme.getLength() ) )
		{
			return NULL;
		}

		const bx::StringView rest(_uri.getPtr() + scheme.getLength(), _uri.getTerm() );
		const bx::StringView comma = bx::strFind(rest, ',');
		if (comma.isEmpty() )
		{
			return NULL;
		}

		const bx::StringView header(rest.getPtr(), comma.getPtr() );
		const bx::StringView semicolon = bx::strFind(header, ';');
		_outType = bx::strTrimSpace(bx::StringView(header.getPtr(), semicolon.isEmpty() ? header.getTerm() : semicolon.getPtr() ) );

		const char*    payload = comma.getPtr() + 1;
		const uint32_t length  = uint32_t(_uri.getTerm() - payload);

		if (!bx::strFindI(header, ";base64").isEmpty() )
		{
			const uint32_t capacity = length/4*3 + 3;
			uint8_t* data = (uint8_t*)bx::alloc(_allocator, capacity);

			bx::MemoryReader memory(payload, length);
			bx::Base64Reader reader(&memory);
			bx::Error err;
			_outSize = uint32_t(reader.read(data, int32_t(capacity), &err) );

			if (!(err == bx::kErrorReaderWriterEof) )
			{
				bx::free(_allocator, data);
				return NULL;
			}

			return data;
		}

		uint8_t* data = (uint8_t*)bx::alloc(_allocator, bx::max<uint32_t>(length, 1) );
		uint32_t size = 0;

		for (uint32_t ii = 0; ii < length; ++ii)
		{
			if ('%' == payload[ii]
			&&  ii + 2 < length
			&&  bx::isHexNum(payload[ii + 1])
			&&  bx::isHexNum(payload[ii + 2]) )
			{
				data[size++] = uint8_t( (svgHexValue(payload[ii + 1]) << 4) | svgHexValue(payload[ii + 2]) );
				ii += 2;
				continue;
			}

			data[size++] = uint8_t(payload[ii]);
		}

		_outSize = size;
		return data;
	}

	static uint8_t* svgImageLoad(SvgRasterizer& _ras, const ssvg::ImageRef& _ref, float _scale, uint32_t& _outWidth, uint32_t& _outHeight)
	{
		bx::StringView type;
		uint32_t size = 0;
		uint8_t* data = svgDataUriDecode(_ras.allocator, bx::StringView(_ref.m_Href, int32_t(_ref.m_HrefLength) ), type, size);
		if (NULL == data)
		{
			return NULL;
		}

		bx::Error err;
		ImageContainer* image = NULL;

		if (0 == bx::strCmpI(type, "image/svg+xml") )
		{
			const float maxSize = float(kSvgImageMaxSize);
			const uint32_t width  = 0.0f < _ref.width  ? uint32_t(bx::clamp(bx::ceil(_ref.width *_scale), 1.0f, maxSize) ) : 0;
			const uint32_t height = 0.0f < _ref.height ? uint32_t(bx::clamp(bx::ceil(_ref.height*_scale), 1.0f, maxSize) ) : 0;
			image = imageParseSvg(_ras.allocator, data, size, width, height, &err);
		}
		else
		{
			image = imageParse(_ras.allocator, data, size, TextureFormat::RGBA8, &err);
		}

		bx::free(_ras.allocator, data);

		if (NULL == image)
		{
			return NULL;
		}

		ImageMip mip;
		if (TextureFormat::RGBA8 != image->m_format
		||  !imageGetRawData(*image, 0, 0, image->m_data, image->m_size, mip) )
		{
			imageFree(image);
			return NULL;
		}

		const uint32_t num = mip.m_width*mip.m_height;
		uint8_t* rgba = (uint8_t*)bx::alloc(_ras.allocator, num*4);

		for (uint32_t ii = 0; ii < num; ++ii)
		{
			const uint8_t* src = &mip.m_data[ii*4];
			uint8_t*       dst = &rgba[ii*4];
			const uint32_t a = src[3];
			dst[0] = uint8_t( (src[0]*a + 127)/255);
			dst[1] = uint8_t( (src[1]*a + 127)/255);
			dst[2] = uint8_t( (src[2]*a + 127)/255);
			dst[3] = uint8_t(a);
		}

		_outWidth  = mip.m_width;
		_outHeight = mip.m_height;
		imageFree(image);
		return rgba;
	}

	static void svgImageMapping(SvgPaint& _paint, const float* _inverse, const float* _place)
	{
		const float kx = float(_paint.imageWidth )/_place[2];
		const float ky = float(_paint.imageHeight)/_place[3];
		float* m = _paint.imageFromPixel;
		m[0] = _inverse[0]*kx;
		m[1] = _inverse[1]*ky;
		m[2] = _inverse[2]*kx;
		m[3] = _inverse[3]*ky;
		m[4] = (_inverse[4] - _place[0])*kx;
		m[5] = (_inverse[5] - _place[1])*ky;
	}

	static void svgImageDraw(SvgRasterizer& _ras, const ssvg::FlatShape& _shape)
	{
		const ssvg::ImageRef& ref = *_shape.m_ImageRef;
		const float* tm = _shape.m_ImageTransform;
		const float det = tm[0]*tm[3] - tm[1]*tm[2];
		if (!(0.0f != det)
		||  !bx::isFinite(det) )
		{
			return;
		}

		uint32_t width  = 0;
		uint32_t height = 0;
		uint8_t* rgba = svgImageLoad(_ras, ref, bx::sqrt(bx::abs(det) ), width, height);
		if (NULL == rgba)
		{
			return;
		}

		const float naturalWidth  = float(width);
		const float naturalHeight = float(height);
		float viewWidth  = ref.width;
		float viewHeight = ref.height;

		if (0.0f > viewWidth
		&&  0.0f > viewHeight)
		{
			viewWidth  = naturalWidth;
			viewHeight = naturalHeight;
		}
		else if (0.0f > viewWidth)
		{
			viewWidth = viewHeight*naturalWidth/naturalHeight;
		}
		else if (0.0f > viewHeight)
		{
			viewHeight = viewWidth*naturalHeight/naturalWidth;
		}

		float place[4] = { ref.x, ref.y, viewWidth, viewHeight };

		if (ssvg::PreserveAspectRatio::None != ref.m_Align)
		{
			static constexpr float kAlign[3] = { 0.5f, 0.0f, 1.0f }; // mid, min, max
			const float sx = viewWidth /naturalWidth;
			const float sy = viewHeight/naturalHeight;
			const float ss = ref.m_Slice ? bx::max(sx, sy) : bx::min(sx, sy);
			place[2] = naturalWidth *ss;
			place[3] = naturalHeight*ss;
			place[0] += (viewWidth  - place[2])*kAlign[ uint32_t(ref.m_Align)%3];
			place[1] += (viewHeight - place[3])*kAlign[(uint32_t(ref.m_Align)/3)%3];
		}

		const float x0 = bx::max(place[0], ref.x);
		const float y0 = bx::max(place[1], ref.y);
		const float x1 = bx::min(place[0] + place[2], ref.x + viewWidth);
		const float y1 = bx::min(place[1] + place[3], ref.y + viewHeight);

		if (!(x0 < x1)
		||  !(y0 < y1) )
		{
			bx::free(_ras.allocator, rgba);
			return;
		}

		const float invDet = 1.0f/det;
		const float inverse[6] =
		{
			 tm[3]*invDet,
			-tm[1]*invDet,
			-tm[2]*invDet,
			 tm[0]*invDet,
			(tm[2]*tm[5] - tm[3]*tm[4])*invDet,
			(tm[1]*tm[4] - tm[0]*tm[5])*invDet,
		};

		SvgPaint paint;
		bx::memSet(&paint, 0, sizeof(paint) );
		paint.image        = rgba;
		paint.imageWidth   = width;
		paint.imageHeight  = height;
		paint.imageOpacity = _shape.m_ImageOpacity;
		svgImageMapping(paint, inverse, place);

		for (;;)
		{
			const float* m = paint.imageFromPixel;
			const float ratio = bx::sqrt(bx::abs(m[0]*m[3] - m[1]*m[2]) );
			if (ratio < kSvgImageMipRatio
			||  (1 == paint.imageWidth && 1 == paint.imageHeight) )
			{
				break;
			}

			const uint32_t halfWidth  = bx::max<uint32_t>(1, paint.imageWidth /2);
			const uint32_t halfHeight = bx::max<uint32_t>(1, paint.imageHeight/2);
			uint8_t* half = (uint8_t*)bx::alloc(_ras.allocator, halfWidth*halfHeight*4);
			imageRgba8Downsample2x2(half, paint.imageWidth, paint.imageHeight, 1, paint.imageWidth*4, halfWidth*4, rgba, false);
			bx::free(_ras.allocator, rgba);

			rgba = half;
			paint.image       = rgba;
			paint.imageWidth  = halfWidth;
			paint.imageHeight = halfHeight;
			svgImageMapping(paint, inverse, place);
		}

		const float corners[4][2] =
		{
			{ x0, y0 },
			{ x1, y0 },
			{ x1, y1 },
			{ x0, y1 },
		};

		float points[4][2];
		for (uint32_t ii = 0; ii < 4; ++ii)
		{
			points[ii][0] = tm[0]*corners[ii][0] + tm[2]*corners[ii][1] + tm[4];
			points[ii][1] = tm[1]*corners[ii][0] + tm[3]*corners[ii][1] + tm[5];
		}

		_ras.numEdges = 0;
		for (uint32_t ii = 0, jj = 3; ii < 4; jj = ii++)
		{
			svgEdgeAdd(_ras, points[jj][0], points[jj][1], points[ii][0], points[ii][1], 1.0f);
		}

		svgFill(_ras, false, paint);
		bx::free(_ras.allocator, rgba);
	}

	static void svgShapeDraw(const ssvg::FlatShape* _shape, void* _userData)
	{
		SvgRasterizer& ras = *(SvgRasterizer*)_userData;
		const ssvg::FlatShape& shape = *_shape;

		ras.clipActive = false;
		if (NULL != shape.m_Clip)
		{
			if (!svgClipPrepare(ras, shape.m_Clip) )
			{
				return;
			}

			ras.clipActive = true;
		}

		if (NULL != shape.m_ImageRef)
		{
			svgImageDraw(ras, shape);
			return;
		}

		if (ssvg::PaintType::None != shape.m_Fill.m_Type)
		{
			svgFillEdges(ras, shape.m_Paths, shape.m_NumPaths);

			SvgPaint paint;
			svgPaintPrepare(ras, shape.m_Fill, paint);
			svgFill(ras, ssvg::FillRule::EvenOdd == shape.m_FillRule, paint);
		}

		if (ssvg::PaintType::None != shape.m_Stroke.m_Type
		&&  shape.m_StrokeWidth > 0.0f)
		{
			SvgStroke stroke;
			stroke.halfWidth  = shape.m_StrokeWidth*0.5f;
			stroke.miterLimit = shape.m_StrokeMiterLimit;
			stroke.join       = shape.m_StrokeLineJoin;
			stroke.cap        = shape.m_StrokeLineCap;

			ras.numEdges   = 0;
			ras.numPolygon = 0;
			for (uint32_t ii = 0; ii < shape.m_NumPaths; ++ii)
			{
				svgPathFlatten(ras, shape.m_Paths[ii]);

				bool closed = shape.m_Paths[ii].m_Closed;
				if (closed
				&&  ras.numPoints > 1)
				{
					const float* first = &ras.points[0];
					const float* last  = &ras.points[(ras.numPoints - 1)*2];
					if (bx::abs(first[0] - last[0]) < 1e-5f
					&&  bx::abs(first[1] - last[1]) < 1e-5f)
					{
						--ras.numPoints;
					}
				}

				closed = closed && ras.numPoints > 2;

				if (0 != shape.m_StrokeDashCount)
				{
					svgStrokeDashed(ras, stroke, shape, closed);
				}
				else
				{
					svgStrokePolyline(ras, stroke, ras.points, ras.numPoints, closed);
				}
			}

			SvgPaint paint;
			svgPaintPrepare(ras, shape.m_Stroke, paint);
			svgFill(ras, false, paint);
		}
	}

	static void svgUnpremultiply(bx::AllocatorI* _allocator, uint8_t* _rgba, uint32_t _width, uint32_t _height)
	{
		uint8_t* drawn = (uint8_t*)bx::alloc(_allocator, _height + 2);
		bx::memSet(drawn, 0, _height + 2);

		for (uint32_t yy = 0; yy < _height; ++yy)
		{
			uint8_t* row = &_rgba[yy*_width*4];
			uint8_t any = 0;

			for (uint32_t xx = 0; xx < _width; ++xx)
			{
				uint8_t* pixel = &row[xx*4];
				const uint32_t a = pixel[3];
				any |= uint8_t(a);

				if (0 != a
				&&  255 != a)
				{
					pixel[0] = uint8_t(bx::min<uint32_t>( (pixel[0]*255 + a/2)/a, 255) );
					pixel[1] = uint8_t(bx::min<uint32_t>( (pixel[1]*255 + a/2)/a, 255) );
					pixel[2] = uint8_t(bx::min<uint32_t>( (pixel[2]*255 + a/2)/a, 255) );
				}
			}

			drawn[yy + 1] = any;
		}

		const uint32_t pitch = _width*4;

		for (uint32_t yy = 0; yy < _height; ++yy)
		{
			if (0 == (drawn[yy] | drawn[yy + 1] | drawn[yy + 2]) )
			{
				continue;
			}

			uint8_t* row = &_rgba[yy*pitch];

			for (uint32_t xx = 0; xx < _width; ++xx)
			{
				uint8_t* pixel = &row[xx*4];
				if (0 != pixel[3])
				{
					continue;
				}

				uint32_t r = 0;
				uint32_t g = 0;
				uint32_t b = 0;
				uint32_t num = 0;

				const uint8_t* neighbor[4] =
				{
					0 < xx           ? pixel - 4     : NULL,
					xx + 1 < _width  ? pixel + 4     : NULL,
					0 < yy           ? pixel - pitch : NULL,
					yy + 1 < _height ? pixel + pitch : NULL,
				};

				for (uint32_t ii = 0; ii < 4; ++ii)
				{
					if (NULL != neighbor[ii]
					&&  0 != neighbor[ii][3])
					{
						r += neighbor[ii][0];
						g += neighbor[ii][1];
						b += neighbor[ii][2];
						++num;
					}
				}

				if (0 != num)
				{
					pixel[0] = uint8_t(r/num);
					pixel[1] = uint8_t(g/num);
					pixel[2] = uint8_t(b/num);
				}
			}
		}

		bx::free(_allocator, drawn);
	}

	ssvg::Image* svgParse(bx::AllocatorI* _allocator, const void* _data, uint32_t _size, float& _outWidth, float& _outHeight)
	{
		char* text = (char*)bx::alloc(_allocator, _size + 1);
		bx::memCopy(text, _data, _size);
		text[_size] = '\0';

		ssvg::Image* image = ssvg::imageLoad(_allocator, text, 0);
		bx::free(_allocator, text);

		if (NULL == image)
		{
			return NULL;
		}

		ssvg::imageGetSize(image, &_outWidth, &_outHeight);
		return image;
	}

	void svgRasterize(bx::AllocatorI* _allocator, const ssvg::Image* _image, float _scale, uint8_t* _rgba, uint32_t _width, uint32_t _height)
	{
		SvgRasterizer ras;
		bx::memSet(&ras, 0, sizeof(ras) );
		ras.allocator = _allocator;
		ras.rgba      = _rgba;
		ras.width     = _width;
		ras.height    = _height;
		ras.acc       = (float*)bx::alloc(_allocator, (_width + 2)*sizeof(float) );
		ras.clipId    = UINT32_MAX;

		bx::memSet(_rgba, 0, _width*_height*4);

		ssvg::imageFlatten(_image, _scale, svgShapeDraw, &ras);

		svgUnpremultiply(_allocator, _rgba, _width, _height);

		bx::free(_allocator, ras.acc);
		bx::free(_allocator, ras.clip);
		bx::free(_allocator, ras.clipTemp);
		bx::free(_allocator, ras.active);
		bx::free(_allocator, ras.edges);
		bx::free(_allocator, ras.points);
		bx::free(_allocator, ras.polygon);
	}

	void svgFree(ssvg::Image* _image)
	{
		ssvg::imageDestroy(_image);
	}

} // namespace bimg

#endif // BIMG_CONFIG_PARSE_SVG
