/*
 * Copyright 2011-2026 Branimir Karadzic. All rights reserved.
 * License: https://github.com/bkaradzic/bimg/blob/master/LICENSE
 */

#include "bimg_p.h"

#include <bx/sort.h>
#include <bx/scanner.h>

BX_PRAGMA_DIAGNOSTIC_IGNORED_CLANG_GCC("-Wunused-function")

namespace bimg
{
	static BX_THREAD_LOCAL bx::AllocatorI* s_decodeAllocator = NULL;

	struct DecodeAllocatorScope
	{
		DecodeAllocatorScope(bx::AllocatorI* _allocator)
			: m_prev(s_decodeAllocator)
		{
			s_decodeAllocator = _allocator;
		}

		~DecodeAllocatorScope()
		{
			s_decodeAllocator = m_prev;
		}

		bx::AllocatorI* m_prev;
	};

	static void* decodeRealloc(void* _ptr, size_t _size)
	{
		BX_ASSERT(NULL != s_decodeAllocator, "Decoder allocates outside of DecodeAllocatorScope.");
		return bx::realloc(s_decodeAllocator, _ptr, bx::max<size_t>(_size, 1) );
	}

	static void decodeFree(void* _ptr)
	{
		if (NULL != _ptr)
		{
			BX_ASSERT(NULL != s_decodeAllocator, "Decoder frees outside of DecodeAllocatorScope.");
			bx::free(s_decodeAllocator, _ptr);
		}
	}

} // namespace bimg

#if BIMG_CONFIG_PARSE_EXR
BX_PRAGMA_DIAGNOSTIC_PUSH()
BX_PRAGMA_DIAGNOSTIC_IGNORED_CLANG_GCC("-Wtype-limits")
BX_PRAGMA_DIAGNOSTIC_IGNORED_CLANG_GCC("-Wunused-parameter")
BX_PRAGMA_DIAGNOSTIC_IGNORED_CLANG_GCC("-Wunused-value")
BX_PRAGMA_DIAGNOSTIC_IGNORED_CLANG("-Wdeprecated-declarations")
BX_PRAGMA_DIAGNOSTIC_IGNORED_MSVC(4018) // warning C4018:  '<': signed/unsigned mismatch
BX_PRAGMA_DIAGNOSTIC_IGNORED_MSVC(4100) // error C4100: '' : unreferenced formal parameter
BX_PRAGMA_DIAGNOSTIC_IGNORED_MSVC(4245) // warning C4245: 'return': conversion from 'int' to 'size_t', signed/unsigned mismatch
BX_PRAGMA_DIAGNOSTIC_IGNORED_MSVC(4389) // warning C4389 : '==' : signed / unsigned mismatch
BX_PRAGMA_DIAGNOSTIC_IGNORED_MSVC(4505) // warning C4505: 'tinyexr::miniz::def_realloc_func': unreferenced local function has been removed
BX_PRAGMA_DIAGNOSTIC_IGNORED_MSVC(4702) // warning C4702: unreachable code
#define MINIZ_NO_ARCHIVE_APIS
#define MINIZ_NO_ARCHIVE_WRITING_APIS
#define MINIZ_NO_STDIO
#define MINIZ_NO_ZLIB_COMPATIBLE_NAMES
#define TINYEXR_IMPLEMENTATION
#include <miniz/miniz.c>
#include <tinyexr/tinyexr.h>
BX_PRAGMA_DIAGNOSTIC_POP()
#endif // BIMG_CONFIG_PARSE_EXR

#if BIMG_CONFIG_PARSE_PNG && !BIMG_CONFIG_USE_WIC
BX_PRAGMA_DIAGNOSTIC_PUSH();
BX_PRAGMA_DIAGNOSTIC_IGNORED_MSVC(4127) // warning C4127: conditional expression is constant
BX_PRAGMA_DIAGNOSTIC_IGNORED_MSVC(4267) // warning C4267: '=' : conversion from 'size_t' to 'unsigned short', possible loss of data
BX_PRAGMA_DIAGNOSTIC_IGNORED_MSVC(4334) // warning C4334: '<<' : result of 32 - bit shift implicitly converted to 64 bits(was 64 - bit shift intended ? )
#define LODEPNG_NO_COMPILE_ENCODER
#define LODEPNG_NO_COMPILE_DISK
#define LODEPNG_NO_COMPILE_ANCILLARY_CHUNKS
#define LODEPNG_NO_COMPILE_ALLOCATORS
#define LODEPNG_NO_COMPILE_CPP
#include <lodepng/lodepng.cpp>
BX_PRAGMA_DIAGNOSTIC_POP();
#endif // BIMG_CONFIG_PARSE_PNG && !BIMG_CONFIG_USE_WIC

void* lodepng_malloc(size_t _size)
{
	return bimg::decodeRealloc(NULL, _size);
}

void* lodepng_realloc(void* _ptr, size_t _size)
{
	return bimg::decodeRealloc(_ptr, _size);
}

void lodepng_free(void* _ptr)
{
	bimg::decodeFree(_ptr);
}

#if BIMG_CONFIG_PARSE_HEIF
#	include <libheif/heif.h>
#endif // BIMG_CONFIG_PARSE_HEIF

#if BIMG_CONFIG_PARSE_AVIF
#	include <avif/avif.h>
#endif // BIMG_CONFIG_PARSE_AVIF

#if BIMG_CONFIG_PARSE_WEBP
BX_PRAGMA_DIAGNOSTIC_PUSH();
BX_PRAGMA_DIAGNOSTIC_IGNORED_CLANG_GCC("-Wunused-function")
BX_PRAGMA_DIAGNOSTIC_IGNORED_CLANG_GCC("-Wunused-parameter")
BX_PRAGMA_DIAGNOSTIC_IGNORED_CLANG_GCC("-Wunused-variable")
BX_PRAGMA_DIAGNOSTIC_IGNORED_CLANG_GCC("-Wsign-compare")
BX_PRAGMA_DIAGNOSTIC_IGNORED_CLANG_GCC("-Wshadow")
BX_PRAGMA_DIAGNOSTIC_IGNORED_CLANG_GCC("-Wmissing-field-initializers")
BX_PRAGMA_DIAGNOSTIC_IGNORED_CLANG_GCC("-Wparentheses")
BX_PRAGMA_DIAGNOSTIC_IGNORED_CLANG_GCC("-Wimplicit-fallthrough")
BX_PRAGMA_DIAGNOSTIC_IGNORED_GCC("-Wtype-limits")
BX_PRAGMA_DIAGNOSTIC_IGNORED_MSVC(4100) // warning C4100: unreferenced formal parameter
BX_PRAGMA_DIAGNOSTIC_IGNORED_MSVC(4127) // warning C4127: conditional expression is constant
BX_PRAGMA_DIAGNOSTIC_IGNORED_MSVC(4244) // warning C4244: conversion from 'X' to 'Y', possible loss of data
BX_PRAGMA_DIAGNOSTIC_IGNORED_MSVC(4245) // warning C4245: conversion from 'X' to 'Y', signed/unsigned mismatch
BX_PRAGMA_DIAGNOSTIC_IGNORED_MSVC(4267) // warning C4267: conversion from 'size_t' to 'X', possible loss of data
BX_PRAGMA_DIAGNOSTIC_IGNORED_MSVC(4505) // warning C4505: unreferenced function with internal linkage has been removed
BX_PRAGMA_DIAGNOSTIC_IGNORED_MSVC(4701) // warning C4701: potentially uninitialized local variable used
#define SIMPLEWEBP_IMPLEMENTATION
#define SIMPLEWEBP_DISABLE_STDIO
#include <simplewebp/simplewebp.h>
BX_PRAGMA_DIAGNOSTIC_POP();
#endif // BIMG_CONFIG_PARSE_WEBP

#if BIMG_CONFIG_USE_STB_IMAGE
BX_PRAGMA_DIAGNOSTIC_PUSH();
BX_PRAGMA_DIAGNOSTIC_IGNORED_CLANG_GCC("-Wint-to-pointer-cast")
BX_PRAGMA_DIAGNOSTIC_IGNORED_CLANG_GCC("-Wmissing-field-initializers");
BX_PRAGMA_DIAGNOSTIC_IGNORED_CLANG_GCC("-Wshadow");
BX_PRAGMA_DIAGNOSTIC_IGNORED_CLANG_GCC("-Wsign-compare");
BX_PRAGMA_DIAGNOSTIC_IGNORED_CLANG_GCC("-Wunused-parameter");
BX_PRAGMA_DIAGNOSTIC_IGNORED_GCC("-Wunused-but-set-variable");
BX_PRAGMA_DIAGNOSTIC_IGNORED_GCC("-Warray-bounds");
BX_PRAGMA_DIAGNOSTIC_IGNORED_GCC("-Wmisleading-indentation");
BX_PRAGMA_DIAGNOSTIC_IGNORED_GCC("-Wshift-negative-value");
BX_PRAGMA_DIAGNOSTIC_IGNORED_GCC("-Wimplicit-fallthrough");
BX_PRAGMA_DIAGNOSTIC_IGNORED_MSVC(4505); // unreferenced function with internal linkage has been removed
#define STBI_MALLOC(_size)        bimg::decodeRealloc(NULL, _size)
#define STBI_REALLOC(_ptr, _size) bimg::decodeRealloc(_ptr, _size)
#define STBI_FREE(_ptr)           bimg::decodeFree(_ptr)
#define STB_IMAGE_IMPLEMENTATION
#define STB_IMAGE_STATIC
#define STBI_NO_PNG // supported via LODEPNG

#if !BIMG_CONFIG_PARSE_JPEG || BIMG_CONFIG_USE_WIC
#	define STBI_NO_JPEG
#endif // !BIMG_CONFIG_PARSE_JPEG || BIMG_CONFIG_USE_WIC

#if !BIMG_CONFIG_PARSE_BMP || BIMG_CONFIG_USE_WIC
#	define STBI_NO_BMP
#endif // !BIMG_CONFIG_PARSE_BMP || BIMG_CONFIG_USE_WIC

#if !BIMG_CONFIG_PARSE_PSD
#	define STBI_NO_PSD
#endif // !BIMG_CONFIG_PARSE_PSD

#if !BIMG_CONFIG_PARSE_TGA
#	define STBI_NO_TGA
#endif // !BIMG_CONFIG_PARSE_TGA

#if !BIMG_CONFIG_PARSE_GIF || BIMG_CONFIG_USE_WIC
#	define STBI_NO_GIF
#endif // !BIMG_CONFIG_PARSE_GIF || BIMG_CONFIG_USE_WIC

#if !BIMG_CONFIG_PARSE_HDR
#	define STBI_NO_HDR
#endif // !BIMG_CONFIG_PARSE_HDR

#if !BIMG_CONFIG_PARSE_PIC
#	define STBI_NO_PIC
#endif // !BIMG_CONFIG_PARSE_PIC

#if !BIMG_CONFIG_PARSE_PNM
#	define STBI_NO_PNM
#endif // !BIMG_CONFIG_PARSE_PNM

#include <stb/stb_image.h>
BX_PRAGMA_DIAGNOSTIC_POP();
#endif // BIMG_CONFIG_USE_STB_IMAGE

namespace bimg
{
#if BIMG_CONFIG_PARSE_PNG && !BIMG_CONFIG_USE_WIC
	static uint32_t pngReadPackedSample(const uint8_t* _data, uint32_t _index, uint32_t _bitDepth)
	{
		const uint64_t bitOffset = uint64_t(_index)*_bitDepth;
		const uint32_t shift     = 8 - _bitDepth - uint32_t(bitOffset&7);
		return (_data[bitOffset>>3]>>shift) & ( (1u<<_bitDepth)-1);
	}

	static uint8_t pngExpandGraySample(uint32_t _sample, uint32_t _bitDepth)
	{
		return uint8_t(_sample*255 / ( (1u<<_bitDepth)-1) );
	}
#endif // BIMG_CONFIG_PARSE_PNG && !BIMG_CONFIG_USE_WIC

	static ColorPrimaries::Enum colorPrimariesFromCicp(uint32_t _code)
	{
		for (uint32_t ii = 0; ii < ColorPrimaries::Count; ++ii)
		{
			if (0 != _code
			&&  s_cicpColorPrimaries[ii] == _code)
			{
				return ColorPrimaries::Enum(ii);
			}
		}

		return ColorPrimaries::Count;
	}

	static ColorTransfer::Enum colorTransferFromCicp(uint32_t _code)
	{
		switch (_code)
		{
		case 6:  // BT.601
		case 14: // BT.2020, 10 bits
		case 15: // BT.2020, 12 bits
			return ColorTransfer::Bt709;

		default:
			break;
		}

		for (uint32_t ii = 0; ii < ColorTransfer::Count; ++ii)
		{
			if (0 != _code
			&&  s_cicpColorTransfer[ii] == _code)
			{
				return ColorTransfer::Enum(ii);
			}
		}

		return ColorTransfer::Count;
	}

	static const ColorPrimaries::Enum s_namedPrimaries[] =
	{
		ColorPrimaries::Bt709,
		ColorPrimaries::Bt601Pal,
		ColorPrimaries::Bt601Ntsc,
		ColorPrimaries::Bt2020,
		ColorPrimaries::DciP3,
		ColorPrimaries::DisplayP3,
		ColorPrimaries::AdobeRgb,
		ColorPrimaries::ProPhoto,
		ColorPrimaries::AcesAp0,
		ColorPrimaries::AcesAp1,
	};

	ColorPrimaries::Enum getColorPrimaries(const float* _chromaticities)
	{
		constexpr float kWithin = 0.003f;

		for (uint32_t ii = 0; ii < BX_COUNTOF(s_namedPrimaries); ++ii)
		{
			float xy[8];
			getChromaticities(xy, s_namedPrimaries[ii]);

			bool same = true;

			for (uint32_t jj = 0; jj < 8 && same; ++jj)
			{
				same = bx::abs(_chromaticities[jj] - xy[jj]) <= kWithin;
			}

			if (same)
			{
				return s_namedPrimaries[ii];
			}
		}

		return ColorPrimaries::Count;
	}

	static uint32_t iccBe32(const uint8_t* _ptr)
	{
		return uint32_t(_ptr[0])<<24 | uint32_t(_ptr[1])<<16 | uint32_t(_ptr[2])<<8 | uint32_t(_ptr[3]);
	}

	static double iccFixed(const uint8_t* _ptr)
	{
		return double(int32_t(iccBe32(_ptr) ) )/65536.0;
	}

	static void iccMul(double _out[9], const double _a[9], const double _b[9])
	{
		double result[9];

		for (uint32_t ii = 0; ii < 3; ++ii)
		{
			for (uint32_t jj = 0; jj < 3; ++jj)
			{
				result[ii*3 + jj] = _a[ii*3 + 0]*_b[0*3 + jj] + _a[ii*3 + 1]*_b[1*3 + jj] + _a[ii*3 + 2]*_b[2*3 + jj];
			}
		}

		bx::memCopy(_out, result, sizeof(result) );
	}

	static void iccInvert(double _out[9], const double _m[9])
	{
		const double c0  = _m[4]*_m[8] - _m[5]*_m[7];
		const double c1  = _m[5]*_m[6] - _m[3]*_m[8];
		const double c2  = _m[3]*_m[7] - _m[4]*_m[6];
		const double det = _m[0]*c0 + _m[1]*c1 + _m[2]*c2;
		const double inv = 0.0 != det ? 1.0/det : 0.0;
		const double result[9] =
		{
			c0*inv, (_m[2]*_m[7] - _m[1]*_m[8])*inv, (_m[1]*_m[5] - _m[2]*_m[4])*inv,
			c1*inv, (_m[0]*_m[8] - _m[2]*_m[6])*inv, (_m[2]*_m[3] - _m[0]*_m[5])*inv,
			c2*inv, (_m[1]*_m[6] - _m[0]*_m[7])*inv, (_m[0]*_m[4] - _m[1]*_m[3])*inv,
		};

		bx::memCopy(_out, result, sizeof(result) );
	}

	static void iccColorants(double _out[9], const float _xy[8])
	{
		double xyz[4][3];

		for (uint32_t ii = 0; ii < 4; ++ii)
		{
			const double xx = _xy[ii*2];
			const double yy = 0.0f != _xy[ii*2 + 1] ? double(_xy[ii*2 + 1]) : 1e-10;
			xyz[ii][0] = xx/yy;
			xyz[ii][1] = 1.0;
			xyz[ii][2] = (1.0 - xx - yy)/yy;
		}

		const double columns[9] =
		{
			xyz[0][0], xyz[1][0], xyz[2][0],
			xyz[0][1], xyz[1][1], xyz[2][1],
			xyz[0][2], xyz[1][2], xyz[2][2],
		};

		double inverse[9];
		iccInvert(inverse, columns);

		double toXyz[9];

		for (uint32_t jj = 0; jj < 3; ++jj)
		{
			const double scale = inverse[jj*3 + 0]*xyz[3][0] + inverse[jj*3 + 1]*xyz[3][1] + inverse[jj*3 + 2]*xyz[3][2];
			toXyz[0*3 + jj] = columns[0*3 + jj]*scale;
			toXyz[1*3 + jj] = columns[1*3 + jj]*scale;
			toXyz[2*3 + jj] = columns[2*3 + jj]*scale;
		}

		static const double kBradford[9] =
		{
			 0.8951,  0.2664, -0.1614,
			-0.7502,  1.7135,  0.0367,
			 0.0389, -0.0685,  1.0296,
		};
		static const double kD50[3] = { 0.9642, 1.0, 0.8249 };

		double gain[9] = {};

		for (uint32_t ii = 0; ii < 3; ++ii)
		{
			const double from = kBradford[ii*3 + 0]*xyz[3][0] + kBradford[ii*3 + 1]*xyz[3][1] + kBradford[ii*3 + 2]*xyz[3][2];
			const double to   = kBradford[ii*3 + 0]*kD50[0]   + kBradford[ii*3 + 1]*kD50[1]   + kBradford[ii*3 + 2]*kD50[2];
			gain[ii*3 + ii] = to/from;
		}

		double adapt[9];
		iccInvert(adapt, kBradford);
		iccMul(adapt, adapt, gain);
		iccMul(adapt, adapt, kBradford);
		iccMul(_out, adapt, toXyz);
	}

	static const uint8_t* iccTag(const uint8_t* _data, uint32_t _size, const char* _signature, uint32_t& _outSize)
	{
		const uint32_t num = iccBe32(&_data[128]);

		for (uint32_t ii = 0; ii < num && 132 + uint64_t(ii + 1)*12 <= _size; ++ii)
		{
			const uint8_t* entry = &_data[132 + ii*12];

			if (0 == bx::memCmp(entry, _signature, 4) )
			{
				const uint32_t offset = iccBe32(&entry[4]);
				const uint32_t size   = iccBe32(&entry[8]);

				if (uint64_t(offset) + size > _size
				||  8 > size)
				{
					return NULL;
				}

				_outSize = size;
				return &_data[offset];
			}
		}

		return NULL;
	}

	static bool iccCurve(double& _out, const uint8_t* _tag, uint32_t _size, double _xx)
	{
		if (0 == bx::memCmp(_tag, "curv", 4)
		&&  12 <= _size)
		{
			const uint32_t num = iccBe32(&_tag[8]);

			if (0 == num)
			{
				_out = _xx;
				return true;
			}

			if (uint64_t(12) + uint64_t(num)*2 > _size)
			{
				return false;
			}

			const auto entry = [&](uint32_t _index)
			{
				return double(uint32_t(_tag[12 + _index*2])<<8 | _tag[13 + _index*2]);
			};

			if (1 == num)
			{
				_out = bx::pow(float(_xx), float(entry(0)/256.0) ); // a power, 8.8 fixed
				return true;
			}

			const double   at    = _xx*double(num - 1);
			const uint32_t first = bx::min(uint32_t(at), num - 2);
			const double   frac  = at - double(first);
			_out = (entry(first)*(1.0 - frac) + entry(first + 1)*frac)/65535.0;
			return true;
		}

		if (0 == bx::memCmp(_tag, "para", 4)
		&&  16 <= _size)
		{
			static const uint8_t s_params[5] = { 1, 3, 4, 5, 7 };
			const uint32_t type = uint32_t(_tag[8])<<8 | _tag[9];

			if (4 < type
			||  12 + uint32_t(s_params[type])*4 > _size)
			{
				return false;
			}

			double pp[7] = { 1.0, 1.0, 0.0, 0.0, 0.0, 0.0, 0.0 }; // g, a, b, c, d, e, f

			for (uint32_t ii = 0; ii < s_params[type]; ++ii)
			{
				pp[ii] = iccFixed(&_tag[12 + ii*4]);
			}

			const double gg = pp[0];
			const double aa = pp[1];
			const double bb = pp[2];
			const double cc = pp[3];
			const double dd = pp[4];
			const double base = bx::max(aa*_xx + bb, 0.0);
			const double curve = bx::pow(float(base), float(gg) );

			switch (type)
			{
			case 0:  _out = bx::pow(float(_xx), float(gg) );                 break;
			case 1:  _out = _xx >= -bb/aa ? curve : 0.0;                      break;
			case 2:  _out = _xx >= -bb/aa ? curve + cc : cc;                  break;
			case 3:  _out = _xx >= dd ? curve : cc*_xx;                       break;
			default: _out = _xx >= dd ? curve + pp[5] : cc*_xx + pp[6];       break;
			}

			return true;
		}

		return false;
	}

	static double iccTransfer(ColorTransfer::Enum _transfer, double _xx)
	{
		const float xx = float(_xx);

		switch (_transfer)
		{
		case ColorTransfer::Linear:   return _xx;
		case ColorTransfer::Gamma22:  return bx::pow(xx, 2.2f);
		case ColorTransfer::Gamma24:  return bx::pow(xx, 2.4f);
		case ColorTransfer::Gamma26:  return bx::pow(xx, 2.6f);
		case ColorTransfer::Gamma28:  return bx::pow(xx, 2.8f);
		case ColorTransfer::AdobeRgb: return bx::pow(xx, 563.0f/256.0f);
		case ColorTransfer::ProPhoto: return 16.0f/512.0f > xx ? xx/16.0f : bx::pow(xx, 1.8f);
		case ColorTransfer::Bt709:    return 0.081f > xx ? xx/4.5f : bx::pow( (xx + 0.099f)/1.099f, 1.0f/0.45f);
		default:                      return 0.04045f >= xx ? xx/12.92f : bx::pow( (xx + 0.055f)/1.055f, 2.4f);
		}
	}

	bool colorSpaceFromIcc(ColorPrimaries::Enum& _outPrimaries, ColorTransfer::Enum& _outTransfer, const void* _data, uint32_t _size)
	{
		_outPrimaries = ColorPrimaries::Count;
		_outTransfer  = ColorTransfer::Count;

		const uint8_t* data = (const uint8_t*)_data;

		if (132 > _size
		||  0 != bx::memCmp(&data[36], "acsp", 4) )
		{
			return false;
		}

		uint32_t size = 0;
		const uint8_t* cicp = iccTag(data, _size, "cicp", size);

		if (NULL != cicp
		&&  12 <= size
		&&  0 == bx::memCmp(cicp, "cicp", 4) )
		{
			_outPrimaries = colorPrimariesFromCicp(cicp[8]);
			_outTransfer  = colorTransferFromCicp(cicp[9]);

			if (ColorPrimaries::Count != _outPrimaries
			&&  ColorTransfer::Count  != _outTransfer)
			{
				return true;
			}
		}

		const bool rgb  = 0 == bx::memCmp(&data[16], "RGB ", 4);
		const bool gray = 0 == bx::memCmp(&data[16], "GRAY", 4);

		if ( (!rgb && !gray)
		||  0 != bx::memCmp(&data[20], "XYZ ", 4) )
		{
			return false;
		}

		if (rgb
		&&  ColorPrimaries::Count == _outPrimaries)
		{
			static const char* s_colorants[3] = { "rXYZ", "gXYZ", "bXYZ" };
			double colorants[9];
			bool   have = true;

			for (uint32_t jj = 0; jj < 3 && have; ++jj)
			{
				const uint8_t* tag = iccTag(data, _size, s_colorants[jj], size);
				have = NULL != tag && 20 <= size && 0 == bx::memCmp(tag, "XYZ ", 4);

				for (uint32_t ii = 0; ii < 3 && have; ++ii)
				{
					colorants[ii*3 + jj] = iccFixed(&tag[8 + ii*4]);
				}
			}

			double nearest = 0.01;

			for (uint32_t ii = 0; ii < BX_COUNTOF(s_namedPrimaries) && have; ++ii)
			{
				float xy[8];
				getChromaticities(xy, s_namedPrimaries[ii]);

				double expected[9];
				iccColorants(expected, xy);

				double worst = 0.0;

				for (uint32_t jj = 0; jj < 9; ++jj)
				{
					worst = bx::max(worst, bx::abs(expected[jj] - colorants[jj]) );
				}

				if (worst < nearest)
				{
					nearest = worst;
					_outPrimaries = s_namedPrimaries[ii];
				}
			}
		}

		if (ColorTransfer::Count == _outTransfer)
		{
			static const char* s_curves[3] = { "rTRC", "gTRC", "bTRC" };
			static const double s_at[] = { 0.02, 0.1, 0.25, 0.4, 0.5, 0.6, 0.75, 0.9, 1.0 };
			double light[BX_COUNTOF(s_at)];
			bool   have = true;

			for (uint32_t cc = 0, num = rgb ? 3 : 1; cc < num && have; ++cc)
			{
				const uint8_t* tag = iccTag(data, _size, rgb ? s_curves[cc] : "kTRC", size);
				have = NULL != tag;

				for (uint32_t ii = 0; ii < BX_COUNTOF(s_at) && have; ++ii)
				{
					double value = 0.0;
					have = iccCurve(value, tag, size, s_at[ii]);
					have = have && (0 == cc || 1e-4 > bx::abs(value - light[ii]) );
					light[ii] = value;
				}
			}

			static const ColorTransfer::Enum s_transfers[] =
			{
				ColorTransfer::Srgb,
				ColorTransfer::Linear,
				ColorTransfer::Gamma22,
				ColorTransfer::Gamma24,
				ColorTransfer::Gamma26,
				ColorTransfer::Gamma28,
				ColorTransfer::ProPhoto,
				ColorTransfer::Bt709,
			};

			double nearest = 0.004;

			for (uint32_t ii = 0; ii < BX_COUNTOF(s_transfers) && have; ++ii)
			{
				double worst = 0.0;

				for (uint32_t jj = 0; jj < BX_COUNTOF(s_at); ++jj)
				{
					worst = bx::max(worst, bx::abs(iccTransfer(s_transfers[ii], s_at[jj]) - light[jj]) );
				}

				if (worst < nearest)
				{
					nearest = worst;
					_outTransfer = s_transfers[ii];
				}
			}

			// ICC can't tell Adobe RGB's 563/256 power from 2.2.
			if (ColorTransfer::Gamma22 == _outTransfer
			&&  ColorPrimaries::AdobeRgb == _outPrimaries)
			{
				_outTransfer = ColorTransfer::AdobeRgb;
			}
		}

		return true;
	}

	static void jpegColorSpace(ColorPrimaries::Enum& _primaries, ColorTransfer::Enum& _transfer, bx::AllocatorI* _allocator, const void* _data, uint32_t _size)
	{
		_primaries = ColorPrimaries::Count;
		_transfer  = ColorTransfer::Count;

		const uint8_t* data = (const uint8_t*)_data;

		constexpr uint32_t kHead = 18; // the marker, the length, "ICC_PROFILE\0", the two numbers

		const uint8_t* parts[256] = {};
		uint32_t sizes[256] = {};
		uint32_t count = 0;
		uint32_t total = 0;

		for (uint64_t offset = 2; offset + 4 <= _size && 0xff == data[offset];)
		{
			const uint8_t  marker = data[offset + 1];
			const uint32_t length = uint32_t(data[offset + 2])<<8 | data[offset + 3];

			if (0xda == marker
			||  0xd9 == marker
			||  2 > length
			||  offset + 2 + length > _size)
			{
				break;
			}

			if (0xe2 == marker
			&&  kHead - 2 <= length
			&&  0 == bx::memCmp(&data[offset + 4], "ICC_PROFILE", 12) )
			{
				const uint8_t index = data[offset + 16];

				if (0 != index
				&&  NULL == parts[index])
				{
					parts[index] = &data[offset + kHead];
					sizes[index] = length + 2 - kHead;
					total       += sizes[index];
					count        = bx::max<uint32_t>(count, data[offset + 17]);
				}
			}

			offset += 2 + uint64_t(length);
		}

		if (1 == count
		&&  NULL != parts[1])
		{
			colorSpaceFromIcc(_primaries, _transfer, parts[1], sizes[1]);
			return;
		}

		if (1 >= count
		||  NULL == _allocator)
		{
			return;
		}

		uint8_t* profile = (uint8_t*)bx::alloc(_allocator, total);
		uint32_t size = 0;
		bool whole = true;

		for (uint32_t ii = 1; ii <= count && whole; ++ii)
		{
			whole = NULL != parts[ii];

			if (whole)
			{
				bx::memCopy(&profile[size], parts[ii], sizes[ii]);
				size += sizes[ii];
			}
		}

		if (whole)
		{
			colorSpaceFromIcc(_primaries, _transfer, profile, size);
		}

		bx::free(_allocator, profile);
	}

	static void pngColorSpace(ColorPrimaries::Enum& _primaries, ColorTransfer::Enum& _transfer, const void* _data, uint32_t _size)
	{
		_primaries = ColorPrimaries::Count;
		_transfer  = ColorTransfer::Count;

		const uint8_t* data = (const uint8_t*)_data;

		const auto be32 = [](const uint8_t* _ptr)
		{
			return uint32_t(_ptr[0])<<24 | uint32_t(_ptr[1])<<16 | uint32_t(_ptr[2])<<8 | uint32_t(_ptr[3]);
		};

		ColorPrimaries::Enum chromaticities = ColorPrimaries::Count;
		ColorTransfer::Enum  gamma          = ColorTransfer::Count;
		bool srgb = false;

		for (uint64_t offset = 8; offset + 12 <= _size;)
		{
			const uint32_t length = be32(&data[offset]);
			const uint8_t* type   = &data[offset + 4];
			const uint8_t* chunk  = &data[offset + 8];

			if (offset + 12 + length > _size
			||  0 == bx::memCmp(type, "IDAT", 4)
			||  0 == bx::memCmp(type, "IEND", 4) )
			{
				break;
			}

			if (0 == bx::memCmp(type, "cICP", 4)
			&&  4 <= length)
			{
				_primaries = colorPrimariesFromCicp(chunk[0]);
				_transfer  = colorTransferFromCicp(chunk[1]);
				return;
			}

			if (0 == bx::memCmp(type, "iCCP", 4) )
			{
#if BIMG_CONFIG_PARSE_PNG && !BIMG_CONFIG_USE_WIC
				uint32_t name = 0;

				for (; name < length && '\0' != chunk[name]; ++name)
				{
				}

				if (name + 2 < length)
				{
					uint8_t* profile = NULL;
					size_t   size    = 0;

					if (0 == lodepng_zlib_decompress(&profile, &size, &chunk[name + 2], length - name - 2, &lodepng_default_decompress_settings) )
					{
						colorSpaceFromIcc(_primaries, _transfer, profile, uint32_t(size) );
					}

					lodepng_free(profile);
				}
#endif // BIMG_CONFIG_PARSE_PNG && !BIMG_CONFIG_USE_WIC
			}
			else if (0 == bx::memCmp(type, "sRGB", 4) )
			{
				srgb = true;
			}
			else if (0 == bx::memCmp(type, "gAMA", 4)
			     &&  4 <= length)
			{
				const float power = 100000.0f/bx::max(float(be32(chunk) ), 1.0f);
				gamma = bx::abs(power - 1.0f) < 0.02f ? ColorTransfer::Linear
					:   bx::abs(power - 2.2f) < 0.03f ? ColorTransfer::Gamma22
					:   bx::abs(power - 2.4f) < 0.03f ? ColorTransfer::Gamma24
					:   bx::abs(power - 2.6f) < 0.03f ? ColorTransfer::Gamma26
					:   bx::abs(power - 2.8f) < 0.03f ? ColorTransfer::Gamma28
					:   bx::abs(power - 1.8f) < 0.03f ? ColorTransfer::ProPhoto
					:   ColorTransfer::Count
					;
			}
			else if (0 == bx::memCmp(type, "cHRM", 4)
			     &&  32 <= length)
			{
				float xy[8];

				for (uint32_t ii = 0; ii < 8; ++ii)
				{
					xy[(ii + 6)%8] = float(be32(&chunk[ii*4]) )/100000.0f;
				}

				chromaticities = getColorPrimaries(xy);
			}

			offset += 12 + uint64_t(length);
		}

		if (ColorPrimaries::Count == _primaries)
		{
			_primaries = srgb ? ColorPrimaries::Bt709 : chromaticities;
		}

		if (ColorTransfer::Count == _transfer)
		{
			_transfer = srgb ? ColorTransfer::Srgb : gamma;

			// gAMA can't tell Adobe RGB's 563/256 and ProPhoto's 1.8 from a plain power.
			if (ColorTransfer::Gamma22 == _transfer
			&&  ColorPrimaries::AdobeRgb == _primaries)
			{
				_transfer = ColorTransfer::AdobeRgb;
			}
			else if (ColorTransfer::ProPhoto == _transfer
			     &&  ColorPrimaries::ProPhoto != _primaries)
			{
				_transfer = ColorTransfer::Count;
			}
		}
	}

	static ImageContainer* imageParseLodePng(bx::AllocatorI* _allocator, const void* _data, uint32_t _size, bx::Error* _err)
	{
		BX_ERROR_SCOPE(_err);
		DecodeAllocatorScope allocatorScope(_allocator);

		static uint8_t pngMagic[] = { 0x89, 0x50, 0x4E, 0x47, 0x0d, 0x0a };

		if (0 != bx::memCmp(_data, pngMagic, sizeof(pngMagic) ) )
		{
			return NULL;
		}

#if BIMG_CONFIG_PARSE_PNG && !BIMG_CONFIG_USE_WIC
		ImageContainer* output = NULL;
		bimg::TextureFormat::Enum format = bimg::TextureFormat::RGBA8;
		uint32_t width  = 0;
		uint32_t height = 0;

		LodePNGState state;
		lodepng_state_init(&state);
		state.decoder.color_convert = 0;

		uint8_t* data = NULL;
		const uint32_t lodePngError = lodepng_decode(&data, &width, &height, &state, (uint8_t*)_data, _size);

		if (0 != lodePngError)
		{
			BX_ERROR_SET(_err, BIMG_ERROR, "lodepng_decode failed.");
		}
		else
		{
			const bool colorKey  = 0 != state.info_raw.key_defined;
			bool       palette   = false;
			bool       supported = false;

			switch (state.info_raw.bitdepth)
			{
				case 1:
				case 2:
				case 4:
					palette   = LCT_PALETTE == state.info_raw.colortype;
					supported = true;

					if (palette)
					{
						format = bimg::TextureFormat::RGBA8;
					}
					else if (colorKey)
					{
						format = bimg::TextureFormat::RG8;
					}
					else
					{
						format = bimg::TextureFormat::R8;
					}
					break;

				case 8:
					switch (state.info_raw.colortype)
					{
						case LCT_GREY:
							format = colorKey ? bimg::TextureFormat::RG8 : bimg::TextureFormat::R8;
							supported = true;
							break;

						case LCT_GREY_ALPHA:
							format = bimg::TextureFormat::RG8;
							supported = true;
							break;

						case LCT_RGB:
							format = colorKey ? bimg::TextureFormat::RGBA8 : bimg::TextureFormat::RGB8;
							supported = true;
							break;

						case LCT_RGBA:
							format = bimg::TextureFormat::RGBA8;
							supported = true;
							break;

						case LCT_PALETTE:
							format  = bimg::TextureFormat::RGBA8;
							palette = true;
							supported = true;
							break;

						case LCT_MAX_OCTET_VALUE:
							break;
					}
					break;

				case 16:
					switch (state.info_raw.colortype)
					{
						case LCT_GREY:
							for (uint32_t ii = 0, num = width*height; ii < num; ++ii)
							{
								uint16_t* rgba = (uint16_t*)data + ii;
								rgba[0] = bx::toHostEndian(rgba[0], false);
							}
							format = colorKey ? bimg::TextureFormat::RG16 : bimg::TextureFormat::R16;
							supported = true;
							break;

						case LCT_GREY_ALPHA:
							for (uint32_t ii = 0, num = width*height; ii < num; ++ii)
							{
								uint16_t* rgba = (uint16_t*)data + ii*2;
								rgba[0] = bx::toHostEndian(rgba[0], false);
								rgba[1] = bx::toHostEndian(rgba[1], false);
							}
							format = bimg::TextureFormat::RG16;
							supported = true;
							break;

						case LCT_RGB:
							for (uint32_t ii = 0, num = width*height; ii < num; ++ii)
							{
								uint16_t* rgba = (uint16_t*)data + ii*3;
								rgba[0] = bx::toHostEndian(rgba[0], false);
								rgba[1] = bx::toHostEndian(rgba[1], false);
								rgba[2] = bx::toHostEndian(rgba[2], false);
							}
							format = bimg::TextureFormat::RGBA16;
							supported = true;
							break;

						case LCT_RGBA:
							for (uint32_t ii = 0, num = width*height; ii < num; ++ii)
							{
								uint16_t* rgba = (uint16_t*)data + ii*4;
								rgba[0] = bx::toHostEndian(rgba[0], false);
								rgba[1] = bx::toHostEndian(rgba[1], false);
								rgba[2] = bx::toHostEndian(rgba[2], false);
								rgba[3] = bx::toHostEndian(rgba[3], false);
							}
							format = bimg::TextureFormat::RGBA16;
							supported = true;
							break;

						case LCT_PALETTE:
							break;

						case LCT_MAX_OCTET_VALUE:
							break;
					}
					break;

				default:
					break;
			}

			if (supported)
			{
				const uint8_t* copyData = data;

				TextureFormat::Enum dstFormat = format;
				if (palette
				||  colorKey)
				{
					copyData = NULL;
				}
				else if (1 == state.info_raw.bitdepth
				||  2 == state.info_raw.bitdepth
				||  4 == state.info_raw.bitdepth)
				{
					copyData = NULL;
				}
				else if (16      == state.info_raw.bitdepth
					 &&  LCT_RGB == state.info_raw.colortype)
				{
					dstFormat = bimg::TextureFormat::RGBA16;
					copyData  = NULL;
				}

				output = imageAlloc(_allocator
					, dstFormat
					, width
					, height
					, 0
					, 1
					, false
					, false
					, copyData
					);

				if (NULL == output)
				{
					BX_ERROR_SET(_err, BIMG_ERROR, "PNG: Unsupported dimensions.");
				}
				else
				{
				if (palette)
				{
					if (8 > state.info_raw.bitdepth)
					{
						for (uint32_t ii = 0, num = width*height; ii < num; ++ii)
						{
							const uint32_t idx = pngReadPackedSample(data, ii, state.info_raw.bitdepth);
							bx::memCopy( (uint8_t*)output->m_data + ii*4, state.info_raw.palette + idx*4, 4);
						}
					}
					else
					{
						for (uint32_t ii = 0, num = width*height; ii < num; ++ii)
						{
							bx::memCopy( (uint8_t*)output->m_data + ii*4, state.info_raw.palette + data[ii]*4, 4);
						}
					}
				}
				else if (colorKey)
				{
					const uint32_t bitDepth = state.info_raw.bitdepth;
					const uint32_t keyR     = state.info_raw.key_r;
					const uint32_t keyG     = state.info_raw.key_g;
					const uint32_t keyB     = state.info_raw.key_b;

					bool hasAlpha = false;

					if (LCT_GREY == state.info_raw.colortype)
					{
						if (8 > bitDepth)
						{
							for (uint32_t ii = 0, num = width*height; ii < num; ++ii)
							{
								const uint32_t sample      = pngReadPackedSample(data, ii, bitDepth);
								const bool     transparent = keyR == sample;

								uint8_t* dst = (uint8_t*)output->m_data + ii*2;
								dst[0] = pngExpandGraySample(sample, bitDepth);
								dst[1] = transparent ? 0 : UINT8_MAX;

								hasAlpha |= transparent;
							}
						}
						else if (8 == bitDepth)
						{
							for (uint32_t ii = 0, num = width*height; ii < num; ++ii)
							{
								const uint8_t* src = (uint8_t*)data + ii;
								      uint8_t* dst = (uint8_t*)output->m_data + ii*2;
								const bool transparent = keyR == src[0];

								dst[0] = src[0];
								dst[1] = transparent ? 0 : UINT8_MAX;

								hasAlpha |= transparent;
							}
						}
						else
						{
							for (uint32_t ii = 0, num = width*height; ii < num; ++ii)
							{
								const uint16_t* src = (uint16_t*)data + ii;
								      uint16_t* dst = (uint16_t*)output->m_data + ii*2;
								const bool transparent = keyR == src[0];

								dst[0] = src[0];
								dst[1] = transparent ? 0 : UINT16_MAX;

								hasAlpha |= transparent;
							}
						}
					}
					else
					{
						if (8 == bitDepth)
						{
							for (uint32_t ii = 0, num = width*height; ii < num; ++ii)
							{
								const uint8_t* src = (uint8_t*)data + ii*3;
								      uint8_t* dst = (uint8_t*)output->m_data + ii*4;
								const bool transparent = keyR == src[0]
									&& keyG == src[1]
									&& keyB == src[2]
									;

								dst[0] = src[0];
								dst[1] = src[1];
								dst[2] = src[2];
								dst[3] = transparent ? 0 : UINT8_MAX;

								hasAlpha |= transparent;
							}
						}
						else
						{
							for (uint32_t ii = 0, num = width*height; ii < num; ++ii)
							{
								const uint16_t* src = (uint16_t*)data + ii*3;
								      uint16_t* dst = (uint16_t*)output->m_data + ii*4;
								const bool transparent = keyR == src[0]
									&& keyG == src[1]
									&& keyB == src[2]
									;

								dst[0] = src[0];
								dst[1] = src[1];
								dst[2] = src[2];
								dst[3] = transparent ? 0 : UINT16_MAX;

								hasAlpha |= transparent;
							}
						}
					}

					output->m_hasAlpha = hasAlpha;
				}
				else if (8 > state.info_raw.bitdepth)
				{
					uint8_t* dst = (uint8_t*)output->m_data;

					for (uint32_t ii = 0, num = width*height; ii < num; ++ii)
					{
						dst[ii] = pngExpandGraySample(pngReadPackedSample(data, ii, state.info_raw.bitdepth), state.info_raw.bitdepth);
					}
				}
				else if (16      == state.info_raw.bitdepth
					 &&  LCT_RGB == state.info_raw.colortype)
				{
					for (uint32_t ii = 0, num = width*height; ii < num; ++ii)
					{
						const uint16_t* src = (uint16_t*)data + ii*3;
						      uint16_t* dst = (uint16_t*)output->m_data + ii*4;
						dst[0] = src[0];
						dst[1] = src[1];
						dst[2] = src[2];
						dst[3] = UINT16_MAX;
					}
				}

				switch (state.info_raw.colortype) //Check for alpha values
				{
					case LCT_GREY:
					case LCT_RGB:
						break;

					case LCT_GREY_ALPHA:
						if (8 == state.info_raw.bitdepth)
						{
							for (uint32_t ii = 0, num = width * height; ii < num; ++ii)
							{
								const uint8_t* rgba = (uint8_t*)data + ii * 2;
								bool has_alpha = rgba[1] < UINT8_MAX;
								if (has_alpha)
								{
									output->m_hasAlpha = has_alpha;
									break;
								}
							}
						}
						else if (16 == state.info_raw.bitdepth)
						{
							for (uint32_t ii = 0, num = width * height; ii < num; ++ii)
							{
								const uint16_t* rgba = (uint16_t*)data + ii * 2;
								bool has_alpha = rgba[1] < UINT16_MAX;
								if (has_alpha)
								{
									output->m_hasAlpha = has_alpha;
									break;
								}
							}
						}
						break;

					case LCT_RGBA:
						if (8 == state.info_raw.bitdepth)
						{
							for (uint32_t ii = 0, num = width * height; ii < num; ++ii)
							{
								const uint8_t* dst = (uint8_t*)output->m_data + ii * 4;
								bool has_alpha = dst[3] < UINT8_MAX;
								if (has_alpha)
								{
									output->m_hasAlpha = has_alpha;
									break;
								}
							}
						}
						else if (16 == state.info_raw.bitdepth)
						{
							for (uint32_t ii = 0, num = width * height; ii < num; ++ii)
							{
								const uint16_t* dst = (uint16_t*)output->m_data + ii * 4;
								bool has_alpha = dst[3] < UINT16_MAX;
								if (has_alpha)
								{
									output->m_hasAlpha = has_alpha;
									break;
								}
							}
						}
						break;

					case LCT_PALETTE:
						output->m_hasAlpha = lodepng_has_palette_alpha(&state.info_raw);
						break;

					case LCT_MAX_OCTET_VALUE:
						break;
				}
				}
			}
			else
			{
				BX_ERROR_SET(_err, BIMG_ERROR, "PNG: Unsupported format.");
			}
		}

		lodepng_state_cleanup(&state);
		lodepng_free(data);

		if (NULL != output)
		{
			output->m_parser = ImageParser::Png;
			pngColorSpace(output->m_primaries, output->m_transfer, _data, _size);
		}

		return output;
#else
		BX_UNUSED(_allocator, _data, _size);
		BX_ERROR_SET(_err, BIMG_ERROR, "PNG parsing is disabled (BIMG_CONFIG_PARSE_PNG).");
		return NULL;
#endif // BIMG_CONFIG_PARSE_PNG && !BIMG_CONFIG_USE_WIC
	}

#if BIMG_CONFIG_PARSE_EXR
	static void errorSetTinyExr(int _result, bx::Error* _err)
	{
		switch (_result)
		{
		case TINYEXR_ERROR_INVALID_MAGIC_NUMBER: BX_ERROR_SET(_err, BIMG_ERROR, "EXR: Failed to parse image. Invalid magic number."); break;
		case TINYEXR_ERROR_INVALID_EXR_VERSION:	 BX_ERROR_SET(_err, BIMG_ERROR, "EXR: Failed to parse image. Invalid EXR version.");  break;
		case TINYEXR_ERROR_INVALID_ARGUMENT:     BX_ERROR_SET(_err, BIMG_ERROR, "EXR: Failed to parse image. Invalid argument.");     break;
		case TINYEXR_ERROR_INVALID_DATA:         BX_ERROR_SET(_err, BIMG_ERROR, "EXR: Failed to parse image. Invalid data.");         break;
		case TINYEXR_ERROR_INVALID_FILE:         BX_ERROR_SET(_err, BIMG_ERROR, "EXR: Failed to parse image. Invalid file.");         break;
//		case TINYEXR_ERROR_INVALID_PARAMETER:    BX_ERROR_SET(_err, BIMG_ERROR, "EXR: Failed to parse image. Invalid parameter.");    break;
		case TINYEXR_ERROR_CANT_OPEN_FILE:       BX_ERROR_SET(_err, BIMG_ERROR, "EXR: Failed to parse image. Can't open file.");      break;
		case TINYEXR_ERROR_UNSUPPORTED_FORMAT:   BX_ERROR_SET(_err, BIMG_ERROR, "EXR: Failed to parse image. Unsupported format.");   break;
		case TINYEXR_ERROR_INVALID_HEADER:       BX_ERROR_SET(_err, BIMG_ERROR, "EXR: Failed to parse image. Invalid header.");       break;
		case TINYEXR_ERROR_UNSUPPORTED_FEATURE:  BX_ERROR_SET(_err, BIMG_ERROR, "EXR: Failed to parse image. Unsupported feature.");  break;
		case TINYEXR_ERROR_CANT_WRITE_FILE:      BX_ERROR_SET(_err, BIMG_ERROR, "EXR: Failed to parse image. Can't write file.");     break;
		case TINYEXR_ERROR_SERIALIZATION_FAILED: BX_ERROR_SET(_err, BIMG_ERROR, "EXR: Failed to parse image. Serialization failed."); break;
		default:                                 BX_ERROR_SET(_err, BIMG_ERROR, "EXR: Failed to parse image.");                       break;
		}
	}
#endif // BIMG_CONFIG_PARSE_EXR

#if BIMG_CONFIG_PARSE_EXR
	static ColorPrimaries::Enum exrPrimaries(const EXRHeader& _header)
	{
		for (int ii = 0; ii < _header.num_custom_attributes; ++ii)
		{
			const EXRAttribute& attribute = _header.custom_attributes[ii];

			if (0 == bx::strCmp(attribute.name, "chromaticities")
			&&  int(8*sizeof(float) ) <= attribute.size)
			{
				float xy[8];
				bx::memCopy(xy, attribute.value, sizeof(xy) );
				return getColorPrimaries(xy);
			}
		}

		return ColorPrimaries::Bt709;
	}
#endif // BIMG_CONFIG_PARSE_EXR

	static ImageContainer* imageParseTinyExr(bx::AllocatorI* _allocator, const void* _data, uint32_t _size, bx::Error* _err)
	{
		BX_ERROR_SCOPE(_err);

		static uint8_t exrMagic[] = { 0x76, 0x2f, 0x31, 0x01 };

		if (0 != bx::memCmp(_data, exrMagic, sizeof(exrMagic) ) )
		{
			return NULL;
		}

#if BIMG_CONFIG_PARSE_EXR
		EXRVersion exrVersion;
		int result = ParseEXRVersionFromMemory(&exrVersion, (uint8_t*)_data, _size);
		if (TINYEXR_SUCCESS != result)
		{
			return NULL;
		}

		bimg::TextureFormat::Enum format = bimg::TextureFormat::RGBA8;
		uint32_t width  = 0;
		uint32_t height = 0;

		bool hasAlpha = false;

		uint8_t* data = NULL;
		const char* err = NULL;
		EXRHeader exrHeader;
		ColorPrimaries::Enum primaries = ColorPrimaries::Bt709;
		result = ParseEXRHeaderFromMemory(&exrHeader, &exrVersion, (uint8_t*)_data, _size, &err);
		if (TINYEXR_SUCCESS == result)
		{
			primaries = exrPrimaries(exrHeader);

			int uniformType = TINYEXR_PIXELTYPE_HALF;
			for (int ii = 0; ii < exrHeader.num_channels; ++ii)
			{
				if (0 == bx::strCmp(exrHeader.channels[ii].name, "R") )
				{
					uniformType = TINYEXR_PIXELTYPE_FLOAT == exrHeader.pixel_types[ii]
						? TINYEXR_PIXELTYPE_FLOAT
						: TINYEXR_PIXELTYPE_HALF
						;
					break;
				}
			}

			for (int ii = 0; ii < exrHeader.num_channels; ++ii)
			{
				const char* name = exrHeader.channels[ii].name;
				if (0 == bx::strCmp(name, "R")
				||  0 == bx::strCmp(name, "G")
				||  0 == bx::strCmp(name, "B")
				||  0 == bx::strCmp(name, "A") )
				{
					exrHeader.requested_pixel_types[ii] = uniformType;
				}
			}

			EXRImage exrImage;
			InitEXRImage(&exrImage);

			result = LoadEXRImageFromMemory(&exrImage, &exrHeader, (uint8_t*)_data, _size, &err);
			if (TINYEXR_SUCCESS == result)
			{
				uint8_t idxR = UINT8_MAX;
				uint8_t idxG = UINT8_MAX;
				uint8_t idxB = UINT8_MAX;
				uint8_t idxA = UINT8_MAX;
				for (uint8_t ii = 0, num = uint8_t(exrHeader.num_channels); ii < num; ++ii)
				{
					const EXRChannelInfo& channel = exrHeader.channels[ii];
					if (UINT8_MAX == idxR
					&&  0 == bx::strCmp(channel.name, "R") )
					{
						idxR = ii;
					}
					else if (UINT8_MAX == idxG
					&&  0 == bx::strCmp(channel.name, "G") )
					{
						idxG = ii;
					}
					else if (UINT8_MAX == idxB
					&&  0 == bx::strCmp(channel.name, "B") )
					{
						idxB = ii;
					}
					else if (UINT8_MAX == idxA
					&&  0 == bx::strCmp(channel.name, "A") )
					{
						idxA = ii;
					}
				}

				if (UINT8_MAX != idxR)
				{
					const bool asFloat = exrHeader.pixel_types[idxR] == TINYEXR_PIXELTYPE_FLOAT;
					uint32_t dstBpp = asFloat ? 32 : 16;
					format = asFloat ? TextureFormat::R32F : TextureFormat::R16F;
					uint32_t stepR = 1;
					uint32_t stepG = 0;
					uint32_t stepB = 0;
					uint32_t stepA = 0;

					if (UINT8_MAX != idxG)
					{
						dstBpp = asFloat ? 64 : 32;
						format = asFloat ? TextureFormat::RG32F : TextureFormat::RG16F;
						stepG  = 1;
					}

					if (UINT8_MAX != idxB)
					{
						dstBpp = asFloat ? 128 : 64;
						format = asFloat ? TextureFormat::RGBA32F : TextureFormat::RGBA16F;
						stepB  = 1;
					}

					if (UINT8_MAX != idxA)
					{
						dstBpp = asFloat ? 128 : 64;
						format = asFloat ? TextureFormat::RGBA32F : TextureFormat::RGBA16F;
						stepA  = 1;
					}

					data   = (uint8_t*)bx::alloc(_allocator, (size_t)exrImage.width * exrImage.height * dstBpp/8);
					width  = exrImage.width;
					height = exrImage.height;

					if (asFloat)
					{
						const float  zero = 0.0f;
						const float  one  = 1.0f;
						const float* srcR = UINT8_MAX == idxR ? &zero : (const float*)(exrImage.images)[idxR];
						const float* srcG = UINT8_MAX == idxG ? &zero : (const float*)(exrImage.images)[idxG];
						const float* srcB = UINT8_MAX == idxB ? &zero : (const float*)(exrImage.images)[idxB];
						const float* srcA = UINT8_MAX == idxA ? &one  : (const float*)(exrImage.images)[idxA];

						const uint32_t bytesPerPixel = dstBpp/8;
						for (uint32_t ii = 0, num = exrImage.width * exrImage.height; ii < num; ++ii)
						{
							float rgba[4] =
							{
								*srcR,
								*srcG,
								*srcB,
								*srcA,
							};
							bx::memCopy(&data[ii * bytesPerPixel], rgba, bytesPerPixel);

							hasAlpha |= (hasAlpha || rgba[3] < 1.0f);

							srcR += stepR;
							srcG += stepG;
							srcB += stepB;
							srcA += stepA;
						}
					}
					else
					{
						const uint16_t  zero = 0;
						const uint16_t  one  = bx::halfFromFloat(1.0f);
						const uint16_t* srcR = UINT8_MAX == idxR ? &zero : (const uint16_t*)(exrImage.images)[idxR];
						const uint16_t* srcG = UINT8_MAX == idxG ? &zero : (const uint16_t*)(exrImage.images)[idxG];
						const uint16_t* srcB = UINT8_MAX == idxB ? &zero : (const uint16_t*)(exrImage.images)[idxB];
						const uint16_t* srcA = UINT8_MAX == idxA ? &one  : (const uint16_t*)(exrImage.images)[idxA];

						const uint32_t bytesPerPixel = dstBpp/8;
						for (uint32_t ii = 0, num = exrImage.width * exrImage.height; ii < num; ++ii)
						{
							uint16_t rgba[4] =
							{
								*srcR,
								*srcG,
								*srcB,
								*srcA,
							};
							bx::memCopy(&data[ii * bytesPerPixel], rgba, bytesPerPixel);

							hasAlpha |= (hasAlpha || bx::halfToFloat(rgba[3]) < 1.0f);

							srcR += stepR;
							srcG += stepG;
							srcB += stepB;
							srcA += stepA;
						}
					}
				}
				else
				{
					BX_ERROR_SET(_err, BIMG_ERROR, "EXR: Couldn't find R channel.");
				}

				FreeEXRImage(&exrImage);
			}
			else
			{
				errorSetTinyExr(result, _err);
			}

			FreeEXRHeader(&exrHeader);
		}
		else
		{
			errorSetTinyExr(result, _err);
		}

		ImageContainer* output = NULL;
		if (NULL != data)
		{
			output = imageAlloc(_allocator
				, format
				, width
				, height
				, 0
				, 1
				, false
				, false
				, data
				);
			bx::free(_allocator, data);

			if (NULL == output)
			{
				BX_ERROR_SET(_err, BIMG_ERROR, "EXR: Unsupported dimensions.");
				return NULL;
			}

			output->m_hasAlpha  = hasAlpha;
			output->m_parser    = ImageParser::Exr;
			output->m_primaries = primaries;
			output->m_transfer  = ColorTransfer::Linear;
		}

		return output;
#else
		BX_UNUSED(_allocator, _data, _size);
		BX_ERROR_SET(_err, BIMG_ERROR, "EXR parsing is disabled (BIMG_CONFIG_PARSE_EXR).");
		return NULL;
#endif // BIMG_CONFIG_PARSE_PNG
	}

	static bx::StringView cubeText(const void* _data, uint32_t _size)
	{
		static const uint8_t utf8Bom[] = { 0xef, 0xbb, 0xbf };

		const char* data = (const char*)_data;
		const uint32_t skip = _size >= sizeof(utf8Bom) && 0 == bx::memCmp(data, utf8Bom, sizeof(utf8Bom) )
			? sizeof(utf8Bom)
			: 0
			;

		return bx::StringView(data + skip, int32_t(_size - skip) );
	}

	static uint32_t cubeWords(bx::StringView* _out, uint32_t _max, const bx::StringView& _line)
	{
		uint32_t num = 0;
		bx::StringView rest = bx::strLTrimSpace(_line);

		while (!rest.isEmpty()
		&&     num < _max)
		{
			const bx::StringView next = bx::strLTrimNonSpace(rest);
			_out[num++] = bx::StringView(rest.getPtr(), next.getPtr() );
			rest = bx::strLTrimSpace(next);
		}

		return num;
	}

	static bool cubeIsKeyword(const bx::StringView& _word)
	{
		static const char* s_keywords[] =
		{
			"DOMAIN_MAX",
			"DOMAIN_MIN",
			"LUT_1D_INPUT_RANGE",
			"LUT_1D_SIZE",
			"LUT_3D_INPUT_RANGE",
			"LUT_3D_SIZE",
			"TITLE",
		};

		for (uint32_t ii = 0; ii < BX_COUNTOF(s_keywords); ++ii)
		{
			if (0 == bx::strCmp(_word, s_keywords[ii]) )
			{
				return true;
			}
		}

		return false;
	}

	static bool cubeIsMagic(const void* _data, uint32_t _size)
	{
		bx::LineReader reader(cubeText(_data, _size) );

		while (!reader.isDone() )
		{
			const bx::StringView line = bx::strTrimSpace(reader.next() );

			if (line.isEmpty()
			||  '#' == line.getPtr()[0])
			{
				continue;
			}

			bx::StringView word;
			cubeWords(&word, 1, line);
			return cubeIsKeyword(word);
		}

		return false;
	}

#if BIMG_CONFIG_PARSE_CUBE
	struct CubeHeader
	{
		uint32_t       size;
		bx::StringView values;
	};

	static bool cubeParseHeader(const void* _data, uint32_t _size, CubeHeader& _header, bx::Error* _err)
	{
		const bx::StringView text = cubeText(_data, _size);
		bx::LineReader reader(text);

		_header.size   = 0;
		_header.values = bx::StringView(text.getTerm(), text.getTerm() );

		while (!reader.isDone() )
		{
			const bx::StringView raw  = reader.next();
			const bx::StringView line = bx::strTrimSpace(raw);

			if (line.isEmpty()
			||  '#' == line.getPtr()[0])
			{
				continue;
			}

			bx::StringView words[4];
			const uint32_t num = cubeWords(words, BX_COUNTOF(words), line);

			if (!cubeIsKeyword(words[0]) )
			{
				_header.values = bx::StringView(raw.getPtr(), text.getTerm() );
				break;
			}

			if (0 == bx::strCmp(words[0], "LUT_1D_SIZE") )
			{
				BX_ERROR_SET(_err, BIMG_ERROR, "CUBE: A 1D LUT, not a 3D one.");
				return false;
			}

			if (0 == bx::strCmp(words[0], "LUT_3D_SIZE") )
			{
				int32_t value = 0;

				if (2 > num
				||  !bx::fromString(&value, words[1])
				||  2 > value
				||  int32_t(kCubeLutSizeMax) < value
				||  0 != _header.size)
				{
					BX_ERROR_SET(_err, BIMG_ERROR, "CUBE: LUT_3D_SIZE isn't 2 to 256, or there are two.");
					return false;
				}

				_header.size = uint32_t(value);
				continue;
			}

			const bool domainMin = 0 == bx::strCmp(words[0], "DOMAIN_MIN");
			const bool domainMax = 0 == bx::strCmp(words[0], "DOMAIN_MAX");
			const bool range     = 0 == bx::strCmp(words[0], "LUT_3D_INPUT_RANGE");

			for (uint32_t ii = 1; ii < num && (domainMin || domainMax || range); ++ii)
			{
				const float expected = domainMin || (range && 1 == ii) ? 0.0f : 1.0f;
				float value = 0.0f;

				if (!bx::fromString(&value, words[ii])
				||  expected != value)
				{
					BX_ERROR_SET(_err, BIMG_ERROR, "CUBE: Its domain isn't 0 to 1.");
					return false;
				}
			}
		}

		if (0 == _header.size)
		{
			BX_ERROR_SET(_err, BIMG_ERROR, "CUBE: No LUT_3D_SIZE before its values.");
			return false;
		}

		return true;
	}

	static bool cubeParseValues(const CubeHeader& _header, float* _rgba, bx::Error* _err)
	{
		const uint32_t total = _header.size*_header.size*_header.size;
		uint32_t count = 0;

		bx::LineReader reader(_header.values);

		while (!reader.isDone() )
		{
			const bx::StringView line = bx::strTrimSpace(reader.next() );

			if (line.isEmpty()
			||  '#' == line.getPtr()[0])
			{
				continue;
			}

			bx::StringView words[3];

			if (3 != cubeWords(words, BX_COUNTOF(words), line)
			||  total == count)
			{
				BX_ERROR_SET(_err, BIMG_ERROR, "CUBE: Not three values on a line, or too many.");
				return false;
			}

			float* dst = &_rgba[uint64_t(count)*4];

			for (uint32_t ii = 0; ii < 3; ++ii)
			{
				if (!bx::fromString(&dst[ii], words[ii]) )
				{
					BX_ERROR_SET(_err, BIMG_ERROR, "CUBE: A value isn't a number.");
					return false;
				}
			}

			dst[3] = 1.0f;
			++count;
		}

		if (total != count)
		{
			BX_ERROR_SET(_err, BIMG_ERROR, "CUBE: Not LUT_3D_SIZE cubed of values.");
			return false;
		}

		return true;
	}
#endif // BIMG_CONFIG_PARSE_CUBE

	static ImageContainer* cubeParse(bx::AllocatorI* _allocator, const void* _data, uint32_t _size, bx::Error* _err)
	{
#if BIMG_CONFIG_PARSE_CUBE
		CubeHeader header;

		if (!cubeParseHeader(_data, _size, header, _err) )
		{
			return NULL;
		}

		ImageContainer* output = imageAlloc(_allocator
			, TextureFormat::RGBA32F
			, header.size
			, header.size
			, header.size
			, 1
			, false
			, false
			);

		if (NULL == output)
		{
			BX_ERROR_SET(_err, BIMG_ERROR, "CUBE: Unsupported dimensions.");
			return NULL;
		}

		if (!cubeParseValues(header, (float*)output->m_data, _err) )
		{
			imageFree(output);
			return NULL;
		}

		output->m_parser = ImageParser::Cube;

		return output;
#else
		BX_UNUSED(_allocator, _data, _size);
		BX_ERROR_SET(_err, BIMG_ERROR, "CUBE parsing is disabled (BIMG_CONFIG_PARSE_CUBE).");
		return NULL;
#endif // BIMG_CONFIG_PARSE_CUBE
	}

	static ImageContainer* imageParseCubeFile(bx::AllocatorI* _allocator, const void* _data, uint32_t _size, bx::Error* _err)
	{
		BX_ERROR_SCOPE(_err);

		if (!cubeIsMagic(_data, _size) )
		{
			return NULL;
		}

		return cubeParse(_allocator, _data, _size, _err);
	}

	ImageContainer* imageParseCube(bx::AllocatorI* _allocator, const void* _data, uint32_t _size, bx::Error* _err)
	{
		BX_ERROR_SCOPE(_err);

		if (!cubeIsMagic(_data, _size) )
		{
			BX_ERROR_SET(_err, BIMG_ERROR, "CUBE: Not a .cube 3D LUT.");
			return NULL;
		}

		return cubeParse(_allocator, _data, _size, _err);
	}

	struct Lut3dlLine
	{
		enum Enum
		{
			Skip,
			Mesh,
			Numbers,
			Bad,
		};
	};

	static constexpr uint32_t kLut3dlNumbers = kCubeLutSizeMax;

	static bool lut3dlNumber(uint32_t& _out, const bx::StringView& _word)
	{
		uint32_t value = 0;

		for (const char* ptr = _word.getPtr(); ptr != _word.getTerm(); ++ptr)
		{
			if (!bx::isNumeric(*ptr) )
			{
				return false;
			}

			value = value*10 + uint32_t(*ptr - '0');

			if (UINT16_MAX < value)
			{
				return false;
			}
		}

		_out = value;
		return !_word.isEmpty();
	}

	static Lut3dlLine::Enum lut3dlLine(const bx::StringView& _line, uint32_t* _out, uint32_t& _num)
	{
		_num = 0;
		bx::StringView rest = bx::strTrimSpace(_line);

		if (rest.isEmpty()
		||  '#' == rest.getPtr()[0]
		||  '<' == rest.getPtr()[0])
		{
			return Lut3dlLine::Skip;
		}

		const bool mesh = 0 == bx::strCmpI(rest, "Mesh", 4)
			&& 4 < rest.getLength()
			&& bx::isSpace(rest.getPtr()[4])
			;

		if (mesh)
		{
			rest = bx::strLTrimSpace(bx::StringView(rest.getPtr() + 4, rest.getTerm() ) );
		}
		else if (!bx::isNumeric(rest.getPtr()[0])
		     ||  0 == bx::strCmpI(rest, "3DMESH", 6) )
		{
			return Lut3dlLine::Skip;
		}

		while (!rest.isEmpty() )
		{
			const bx::StringView next = bx::strLTrimNonSpace(rest);

			if (kLut3dlNumbers == _num
			||  !lut3dlNumber(_out[_num], bx::StringView(rest.getPtr(), next.getPtr() ) ) )
			{
				return Lut3dlLine::Bad;
			}

			++_num;
			rest = bx::strLTrimSpace(next);
		}

		return mesh ? Lut3dlLine::Mesh : Lut3dlLine::Numbers;
	}

	static bool lut3dlIsLevels(const uint32_t* _levels, uint32_t _num)
	{
		bool levels = 2 <= _num && 0 == _levels[0];

		for (uint32_t ii = 1; ii < _num && levels; ++ii)
		{
			levels = _levels[ii - 1] < _levels[ii];
		}

		return levels;
	}

	static bool lut3dlIsMagic(const void* _data, uint32_t _size)
	{
		bx::LineReader reader(cubeText(_data, _size) );

		while (!reader.isDone() )
		{
			const bx::StringView line = bx::strTrimSpace(reader.next() );

			if (line.isEmpty()
			||  '#' == line.getPtr()[0]
			||  '<' == line.getPtr()[0])
			{
				continue;
			}

			if (0 == bx::strCmp(line, "3DMESH") )
			{
				return true;
			}

			uint32_t numbers[kLut3dlNumbers];
			uint32_t num = 0;
			const Lut3dlLine::Enum kind = lut3dlLine(line, numbers, num);

			return (Lut3dlLine::Mesh    == kind && 2 == num)
				|| (Lut3dlLine::Numbers == kind && lut3dlIsLevels(numbers, num) )
				;
		}

		return false;
	}

#if BIMG_CONFIG_PARSE_3DL
	struct Lut3dlHeader
	{
		uint32_t       size;
		uint32_t       white;
		bx::StringView values;
	};

	static bool lut3dlParseHeader(const void* _data, uint32_t _size, Lut3dlHeader& _header, bx::Error* _err)
	{
		const bx::StringView text = cubeText(_data, _size);
		bx::LineReader reader(text);

		uint32_t numbers[kLut3dlNumbers];
		uint32_t num    = 0;
		uint32_t levels = 0;
		uint32_t last   = 0;
		uint32_t bits   = 0;
		uint32_t most   = 0;
		uint32_t count  = 0;
		bool     even   = true;

		_header.size   = 0;
		_header.white  = 0;
		_header.values = bx::StringView(text.getTerm(), text.getTerm() );

		while (!reader.isDone() )
		{
			const bx::StringView raw = reader.next();
			const Lut3dlLine::Enum kind = lut3dlLine(raw, numbers, num);

			if (Lut3dlLine::Bad == kind)
			{
				BX_ERROR_SET(_err, BIMG_ERROR, "3DL: A value isn't an integer 0 to 65535.");
				return false;
			}

			if (Lut3dlLine::Mesh == kind)
			{
				bits = 2 == num ? numbers[1] : 0;
				continue;
			}

			if (Lut3dlLine::Numbers != kind)
			{
				continue;
			}

			if (0 == levels)
			{
				if (!lut3dlIsLevels(numbers, num) )
				{
					BX_ERROR_SET(_err, BIMG_ERROR, "3DL: No line of the input's levels before its values.");
					return false;
				}

				levels = num;
				last   = numbers[num - 1];
				const float step = float(last)/float(num - 1);

				for (uint32_t ii = 0; ii < num; ++ii)
				{
					even = even && bx::abs(float(numbers[ii]) - float(ii)*step) <= step*0.25f;
				}

				_header.values = bx::StringView(raw.getTerm(), text.getTerm() );
				continue;
			}

			if (3 != num)
			{
				BX_ERROR_SET(_err, BIMG_ERROR, "3DL: Not three values on a line.");
				return false;
			}

			most = bx::max(most, numbers[0], numbers[1], numbers[2]);
			++count;
		}

		if (0 == levels)
		{
			BX_ERROR_SET(_err, BIMG_ERROR, "3DL: No line of the input's levels.");
			return false;
		}

		if (!even)
		{
			BX_ERROR_SET(_err, BIMG_ERROR, "3DL: The input's levels aren't evenly spaced.");
			return false;
		}

		uint32_t size = 2;

		for (; size < kCubeLutSizeMax && size*size*size < count; ++size)
		{
		}

		if (size*size*size != count)
		{
			BX_ERROR_SET(_err, BIMG_ERROR, "3DL: Its values aren't a cube of 2 to 256 points a side.");
			return false;
		}

		if (size != levels)
		{
			BX_ERROR_SET(_err, BIMG_ERROR, "3DL: The input's levels aren't a point a side each.");
			return false;
		}

		const bool said = 8 <= bits && 16 >= bits && most <= (1u << bits) - 1;

		if (!said)
		{
			for (bits = 8; bits < 16 && most > (1u << bits) - 1; bits += 2)
			{
			}
		}

		_header.size  = size;
		_header.white = (1u << bits) - 1;
		return true;
	}

	static void lut3dlParseValues(const Lut3dlHeader& _header, float* _rgba)
	{
		const uint32_t size  = _header.size;
		const float    scale = 1.0f/float(_header.white);
		uint32_t numbers[kLut3dlNumbers];
		uint32_t num   = 0;
		uint32_t count = 0;

		bx::LineReader reader(_header.values);

		while (!reader.isDone() )
		{
			if (Lut3dlLine::Numbers != lut3dlLine(reader.next(), numbers, num) )
			{
				continue;
			}

			const uint32_t rr = count/(size*size);
			const uint32_t gg = count/size%size;
			const uint32_t bb = count%size;
			float* dst = &_rgba[(rr + uint64_t(gg)*size + uint64_t(bb)*size*size)*4];
			dst[0] = float(numbers[0])*scale;
			dst[1] = float(numbers[1])*scale;
			dst[2] = float(numbers[2])*scale;
			dst[3] = 1.0f;
			++count;
		}
	}
#endif // BIMG_CONFIG_PARSE_3DL

	static ImageContainer* lut3dlParse(bx::AllocatorI* _allocator, const void* _data, uint32_t _size, bx::Error* _err)
	{
#if BIMG_CONFIG_PARSE_3DL
		Lut3dlHeader header;

		if (!lut3dlParseHeader(_data, _size, header, _err) )
		{
			return NULL;
		}

		ImageContainer* output = imageAlloc(_allocator
			, TextureFormat::RGBA32F
			, header.size
			, header.size
			, header.size
			, 1
			, false
			, false
			);

		if (NULL == output)
		{
			BX_ERROR_SET(_err, BIMG_ERROR, "3DL: Unsupported dimensions.");
			return NULL;
		}

		lut3dlParseValues(header, (float*)output->m_data);
		output->m_parser = ImageParser::Lut3dl;

		return output;
#else
		BX_UNUSED(_allocator, _data, _size);
		BX_ERROR_SET(_err, BIMG_ERROR, "3DL parsing is disabled (BIMG_CONFIG_PARSE_3DL).");
		return NULL;
#endif // BIMG_CONFIG_PARSE_3DL
	}

	static ImageContainer* imageParse3dlFile(bx::AllocatorI* _allocator, const void* _data, uint32_t _size, bx::Error* _err)
	{
		BX_ERROR_SCOPE(_err);

		if (!lut3dlIsMagic(_data, _size) )
		{
			return NULL;
		}

		return lut3dlParse(_allocator, _data, _size, _err);
	}

	ImageContainer* imageParse3dl(bx::AllocatorI* _allocator, const void* _data, uint32_t _size, bx::Error* _err)
	{
		BX_ERROR_SCOPE(_err);

		if (!lut3dlIsMagic(_data, _size) )
		{
			BX_ERROR_SET(_err, BIMG_ERROR, "3DL: Not a .3dl 3D LUT.");
			return NULL;
		}

		return lut3dlParse(_allocator, _data, _size, _err);
	}

	static bool pfmIsMagic(const void* _data, uint32_t _size)
	{
		const char* data = (const char*)_data;

		return 3 <= _size
			&& 'P' == data[0]
			&& ('F' == data[1] || 'f' == data[1])
			&& bx::isSpace(data[2])
			;
	}

#if BIMG_CONFIG_PARSE_PFM
	struct PfmHeader
	{
		uint32_t width;
		uint32_t height;
		uint32_t numChannels;
		uint32_t offset;
		bool     bigEndian;
	};

	static bool pfmParseHeader(const void* _data, uint32_t _size, PfmHeader& _header, bx::Error* _err)
	{
		bx::Scanner scanner(bx::StringView( (const char*)_data, int32_t(_size) ) );

		if (scanner.accept("PF").isEmpty() )
		{
			if (scanner.accept("Pf").isEmpty() )
			{
				return false;
			}

			_header.numChannels = 1;
		}
		else
		{
			_header.numChannels = 3;
		}

		if (scanner.accept(bx::Scanner::Class::Space).isEmpty() )
		{
			return false;
		}

		const bx::StringView width = scanner.accept(bx::Scanner::Class::NonSpace);
		scanner.accept(bx::Scanner::Class::Space);
		const bx::StringView height = scanner.accept(bx::Scanner::Class::NonSpace);
		scanner.accept(bx::Scanner::Class::Space);
		const bx::StringView scale = scanner.accept(bx::Scanner::Class::NonSpace);

		float scaleValue = 0.0f;

		if (!bx::fromString(&_header.width, width)
		||  !bx::fromString(&_header.height, height)
		||  !bx::fromString(&scaleValue, scale)
		||  0.0f == scaleValue
		||  scanner.accept(bx::isSpace).isEmpty() )
		{
			BX_ERROR_SET(_err, BIMG_ERROR, "PFM: Invalid header.");
			return false;
		}

		_header.bigEndian = 0.0f < scaleValue;
		_header.offset    = uint32_t(scanner.getCursor().getPtr() - (const char*)_data);

		if (0 == _header.width
		||  0 == _header.height
		||  _header.width  > UINT16_MAX
		||  _header.height > UINT16_MAX)
		{
			BX_ERROR_SET(_err, BIMG_ERROR, "PFM: Unsupported image dimensions.");
			return false;
		}

		const uint64_t dataSize = uint64_t(_header.width)*_header.height*_header.numChannels*sizeof(float);

		if (dataSize > _size - _header.offset)
		{
			BX_ERROR_SET(_err, BIMG_ERROR, "PFM: Truncated image data.");
			return false;
		}

		return true;
	}

#endif // BIMG_CONFIG_PARSE_PFM

	static ImageContainer* imageParsePfm(bx::AllocatorI* _allocator, const void* _data, uint32_t _size, bx::Error* _err)
	{
		BX_ERROR_SCOPE(_err);

		if (!pfmIsMagic(_data, _size) )
		{
			return NULL;
		}

#if BIMG_CONFIG_PARSE_PFM
		PfmHeader header;

		if (!pfmParseHeader(_data, _size, header, _err) )
		{
			return NULL;
		}

		const TextureFormat::Enum format = 1 == header.numChannels
			? TextureFormat::R32F
			: TextureFormat::RGBA32F
			;

		ImageContainer* output = imageAlloc(_allocator
			, format
			, header.width
			, header.height
			, 0
			, 1
			, false
			, false
			);

		if (NULL == output)
		{
			BX_ERROR_SET(_err, BIMG_ERROR, "PFM: Unsupported dimensions.");
			return NULL;
		}

		const uint8_t* src = (const uint8_t*)_data + header.offset;
		float* dst = (float*)output->m_data;
		const uint32_t dstChannels = 1 == header.numChannels ? 1 : 4;

		for (uint32_t yy = 0; yy < header.height; ++yy)
		{
			const uint8_t* row = &src[uint64_t(header.height - 1 - yy)*header.width*header.numChannels*sizeof(float)];
			float* dstRow = &dst[uint64_t(yy)*header.width*dstChannels];

			for (uint32_t xx = 0; xx < header.width; ++xx)
			{
				for (uint32_t ii = 0; ii < header.numChannels; ++ii)
				{
					uint32_t bits;
					bx::memCopy(&bits, &row[(xx*header.numChannels + ii)*sizeof(float)], sizeof(bits) );
					bits = header.bigEndian ? bx::toBigEndian(bits) : bx::toLittleEndian(bits);
					bx::memCopy(&dstRow[xx*dstChannels + ii], &bits, sizeof(bits) );
				}

				if (4 == dstChannels)
				{
					dstRow[xx*4 + 3] = 1.0f;
				}
			}
		}

		output->m_parser   = ImageParser::Pfm;
		output->m_transfer = ColorTransfer::Linear;

		return output;
#else
		BX_UNUSED(_allocator);
		BX_ERROR_SET(_err, BIMG_ERROR, "PFM parsing is disabled (BIMG_CONFIG_PARSE_PFM).");
		return NULL;
#endif // BIMG_CONFIG_PARSE_PFM
	}

#if BIMG_CONFIG_USE_STB_IMAGE
	static ImageParser::Enum imageStbImageFormat(const void* _data, uint32_t _size)
	{
		const uint8_t* data = (const uint8_t*)_data;

		if (_size >= 2
		&&  'B' == data[0]
		&&  'M' == data[1])
		{
			return ImageParser::Bmp;
		}

		if (_size >= 6
		&&  0 == bx::memCmp(data, "GIF8", 4)
		&&  ('7' == data[4] || '9' == data[4])
		&&  'a' == data[5])
		{
			return ImageParser::Gif;
		}

		if (_size >= 4
		&&  0 == bx::memCmp(data, "8BPS", 4) )
		{
			return ImageParser::Psd;
		}

		static const uint8_t picMagic[] = { 0x53, 0x80, 0xf6, 0x34 };
		if (_size >= sizeof(picMagic)
		&&  0 == bx::memCmp(data, picMagic, sizeof(picMagic) ) )
		{
			return ImageParser::Pic;
		}

		if (_size >= 2
		&&  'P' == data[0]
		&&  ('5' == data[1] || '6' == data[1]) )
		{
			return ImageParser::Pnm;
		}

		if ( (_size >= 11 && 0 == bx::memCmp(data, "#?RADIANCE\n", 11) )
		||   (_size >=  7 && 0 == bx::memCmp(data, "#?RGBE\n",      7) ) )
		{
			return ImageParser::Hdr;
		}

		// TGA has no signature; stb_image probes it last.
		return ImageParser::Tga;
	}
#endif // BIMG_CONFIG_USE_STB_IMAGE

	static ImageContainer* imageParseStbImage(bx::AllocatorI* _allocator, const void* _data, uint32_t _size, bx::Error* _err)
	{
		BX_ERROR_SCOPE(_err);
		DecodeAllocatorScope allocatorScope(_allocator);

#if BIMG_CONFIG_USE_STB_IMAGE
		const int isHdr = stbi_is_hdr_from_memory( (const uint8_t*)_data, (int)_size);

		void* data;
		uint32_t width  = 0;
		uint32_t height = 0;
		int comp = 0;
		if (isHdr)
		{
			data = stbi_loadf_from_memory( (const uint8_t*)_data, (int)_size, (int*)&width, (int*)&height, &comp, 4);
		}
		else
		{
			data = stbi_load_from_memory ( (const uint8_t*)_data, (int)_size, (int*)&width, (int*)&height, &comp, 0);
		}

		if (NULL == data)
		{
			return NULL;
		}

		if (0 == width
		||  0 == height)
		{
			stbi_image_free(data);
			BX_ERROR_SET(_err, BIMG_ERROR, "stb_image: Invalid image dimensions.");
			return NULL;
		}

		bimg::TextureFormat::Enum format = bimg::TextureFormat::RGBA8;

		if (isHdr)
		{
			format = bimg::TextureFormat::RGBA32F;
		}
		else
		{
			switch (comp)
			{
				case 1:  format = bimg::TextureFormat::R8;   break;
				case 2:  format = bimg::TextureFormat::RG8;  break;
				case 3:  format = bimg::TextureFormat::RGB8; break;
				default: break;
			}
		}

		ImageContainer* output = imageAlloc(_allocator
			, format
			, width
			, height
			, 0
			, 1
			, false
			, false
			, data
			);
		stbi_image_free(data);

		if (NULL == output)
		{
			BX_ERROR_SET(_err, BIMG_ERROR, "stb_image: Unsupported dimensions.");
			return NULL;
		}

		output->m_parser   = imageStbImageFormat(_data, _size);
		output->m_transfer = ImageParser::Hdr == output->m_parser ? ColorTransfer::Linear : ColorTransfer::Count;

		return output;
#else
		BX_UNUSED(_allocator, _data, _size);
		return NULL;
#endif
	}

	static ImageContainer* imageParseJpeg(bx::AllocatorI* _allocator, const void* _data, uint32_t _size, bx::Error* _err)
	{
		BX_ERROR_SCOPE(_err);

		bx::MemoryReader reader(_data, _size);

		uint16_t magic = 0;
		bx::readHE(&reader, magic, false, _err);

		if (!_err->isOk()
		||  0xffd8 != magic)
		{
			return NULL;
		}

#if BIMG_CONFIG_PARSE_JPEG && !BIMG_CONFIG_USE_WIC
		Orientation::Enum orientation = Orientation::R0;

		bx::Error exifErr;

		while (exifErr.isOk() )
		{
			bx::readHE(&reader, magic, false, &exifErr);

			uint16_t size;
			bx::readHE(&reader, size, false, &exifErr);

			if (!exifErr.isOk() )
			{
				break;
			}

			if (0xffe1 != magic)
			{
				bx::seek(&reader, size-2);
				continue;
			}

			char exif00[6];
			bx::read(&reader, exif00, 6, &exifErr);

			if (0 == bx::memCmp(exif00, "Exif\0\0", 6) )
			{
				uint16_t iimm = 0;
				bx::read(&reader, iimm, &exifErr);

				const bool littleEndian = iimm == 0x4949; //II - Intel - little endian
				if (!exifErr.isOk()
				|| (!littleEndian && iimm != 0x4d4d) ) // MM - Motorola - big endian
				{
					break;
				}

				bx::readHE(&reader, magic, littleEndian, &exifErr);
				if (!exifErr.isOk()
				||  0x2a != magic)
				{
					break;
				}

				uint32_t ifd0;
				bx::readHE(&reader, ifd0, littleEndian, &exifErr);

				if (!exifErr.isOk()
				||  8 > ifd0)
				{
					break;
				}

				bx::seek(&reader, ifd0-8);

				uint16_t numEntries;
				bx::readHE(&reader, numEntries, littleEndian, &exifErr);

				for (uint32_t ii = 0; exifErr.isOk() && ii < numEntries; ++ii)
				{
					// Reference(s):
					// - EXIF Tags
					//   https://web.archive.org/web/20190218005249/https://sno.phy.queensu.ca/~phil/exiftool/TagNames/EXIF.html
					//
					uint16_t tag;
					bx::readHE(&reader, tag, littleEndian, &exifErr);

					uint16_t format;
					bx::readHE(&reader, format, littleEndian, &exifErr);

					uint32_t length;
					bx::readHE(&reader, length, littleEndian, &exifErr);

					uint32_t data;
					bx::readHE(&reader, data, littleEndian, &exifErr);

					switch (tag)
					{
					case 0x112: // orientation
						if (3 == format)
						{
							bx::seek(&reader, -4);

							uint16_t u16;
							bx::readHE(&reader, u16, littleEndian, &exifErr);

							uint16_t pad;
							bx::read(&reader, pad, &exifErr);

							switch (u16)
							{
							default:
							case 1: orientation = Orientation::R0;        break; // Horizontal (normal)
							case 2: orientation = Orientation::HFlip;     break; // Mirror horizontal
							case 3: orientation = Orientation::R180;      break; // Rotate 180
							case 4: orientation = Orientation::VFlip;     break; // Mirror vertical
							case 5: orientation = Orientation::HFlipR270; break; // Mirror horizontal and rotate 270 CW
							case 6: orientation = Orientation::R90;       break; // Rotate 90 CW
							case 7: orientation = Orientation::HFlipR90;  break; // Mirror horizontal and rotate 90 CW
							case 8: orientation = Orientation::R270;      break; // Rotate 270 CW
							}
						}
						break;

					default:
						break;
					}
				}
			}

			break;
		}

		ImageContainer* image = imageParseStbImage(_allocator, _data, _size, _err);
		if (NULL != image)
		{
			image->m_orientation = orientation;
			image->m_parser      = ImageParser::Jpeg;
			jpegColorSpace(image->m_primaries, image->m_transfer, _allocator, _data, _size);
		}

		return image;
#else
		BX_UNUSED(_allocator, _data, _size);
		BX_ERROR_SET(_err, BIMG_ERROR, "JPEG parsing is disabled (BIMG_CONFIG_PARSE_JPEG).");
		return NULL;
#endif // BIMG_CONFIG_PARSE_JPEG && !BIMG_CONFIG_USE_WIC
	}

	static bool imageIsAvifBrand(const void* _data, uint32_t _size)
	{
		const uint8_t* data = (const uint8_t*)_data;

		// ftyp box: [size:4]["ftyp":4][major_brand:4][minor_version:4][compatible_brands...]
		const uint32_t boxSize = 0
			| uint32_t(data[0])<<24
			| uint32_t(data[1])<<16
			| uint32_t(data[2])<< 8
			| uint32_t(data[3])
			;
		const uint32_t end = bx::min(boxSize, _size);

		for (uint32_t offset = 8; offset + 4 <= end; offset += 4)
		{
			if (0 == bx::memCmp(data + offset, "avif", 4)
			||  0 == bx::memCmp(data + offset, "avis", 4) )
			{
				return true;
			}
		}

		return false;
	}

	static ImageContainer* imageParseLibHeif(bx::AllocatorI* _allocator, const void* _data, uint32_t _size, bx::Error* _err)
	{
		BX_ERROR_SCOPE(_err);

		static uint8_t heifMagic[] = { 0x66, 0x74, 0x79, 0x70 }; // "ftyp" at offset 4

		if (12 > _size
		||  0 != bx::memCmp( (const uint8_t*)_data + 4, heifMagic, sizeof(heifMagic) ) )
		{
			return NULL;
		}

		if (imageIsAvifBrand(_data, _size) )
		{
			return NULL;
		}

#if BIMG_CONFIG_PARSE_HEIF
		heif_context* ctx = heif_context_alloc();

		heif_context_read_from_memory_without_copy(ctx, _data, _size, NULL);

		heif_image_handle* handle;
		heif_context_get_primary_image_handle(ctx, &handle);

		heif_image* image;
		heif_decode_image(handle, &image, heif_colorspace_RGB, heif_chroma_interleaved_RGBA, NULL);

		int32_t srcStride;
		const uint8_t* data = heif_image_get_plane_readonly(image, heif_channel_interleaved, &srcStride);

		ImageContainer* output = NULL;
		if (NULL != data)
		{
			const bimg::TextureFormat::Enum format = bimg::TextureFormat::RGBA8;
			const int32_t width  = heif_image_handle_get_width(handle);
			const int32_t height = heif_image_handle_get_height(handle);
			const int32_t dstStride = width*4;

			output = imageAlloc(_allocator
				, format
				, width
				, height
				, 0
				, 1
				, false
				, false
				, NULL
				);

			if (NULL != output)
			{
				bx::memCopy(output->m_data, dstStride, data, srcStride, dstStride, height);
				output->m_parser = ImageParser::Heif;
			}
		}

		heif_image_release(image);
		heif_image_handle_release(handle);

		heif_context_free(ctx);

		BX_UNUSED(_err);
		return output;
#else
		BX_UNUSED(_allocator, _data, _size);
		BX_ERROR_SET(_err, BIMG_ERROR, "HEIF parsing is disabled (BIMG_CONFIG_PARSE_HEIF).");
		return NULL;
#endif // BIMG_CONFIG_PARSE_HEIF
	}

	static ImageContainer* imageParseLibAvif(bx::AllocatorI* _allocator, const void* _data, uint32_t _size, bx::Error* _err)
	{
		BX_ERROR_SCOPE(_err);

		static uint8_t ftypMagic[] = { 0x66, 0x74, 0x79, 0x70 }; // "ftyp" at offset 4

		if (12 > _size
		||  0 != bx::memCmp( (const uint8_t*)_data + 4, ftypMagic, sizeof(ftypMagic) ) )
		{
			return NULL;
		}

		if (!imageIsAvifBrand(_data, _size) )
		{
			return NULL;
		}

#if BIMG_CONFIG_PARSE_AVIF
		avifDecoder* decoder = avifDecoderCreate();
		if (NULL == decoder)
		{
			BX_ERROR_SET(_err, BIMG_ERROR, "AVIF: Failed to create decoder.");
			return NULL;
		}

		avifResult result = avifDecoderSetIOMemory(decoder, (const uint8_t*)_data, _size);
		if (AVIF_RESULT_OK == result)
		{
			result = avifDecoderParse(decoder);
		}
		if (AVIF_RESULT_OK == result)
		{
			result = avifDecoderNextImage(decoder);
		}

		if (AVIF_RESULT_OK != result)
		{
			avifDecoderDestroy(decoder);
			BX_ERROR_SET(_err, BIMG_ERROR, "AVIF: Failed to decode image.");
			return NULL;
		}

		const uint32_t width    = decoder->image->width;
		const uint32_t height   = decoder->image->height;
		const bool     hasAlpha = 0 != decoder->alphaPresent;

		ImageContainer* output = imageAlloc(_allocator
			, bimg::TextureFormat::RGBA8
			, width
			, height
			, 0
			, 1
			, false
			, false
			, NULL
			);

		if (NULL == output)
		{
			avifDecoderDestroy(decoder);
			BX_ERROR_SET(_err, BIMG_ERROR, "AVIF: Unsupported dimensions.");
			return NULL;
		}

		avifRGBImage rgb;
		avifRGBImageSetDefaults(&rgb, decoder->image);
		rgb.format   = AVIF_RGB_FORMAT_RGBA;
		rgb.depth    = 8;
		rgb.pixels   = (uint8_t*)output->m_data;
		rgb.rowBytes = width*4;

		result = avifImageYUVToRGB(decoder->image, &rgb);

		ColorPrimaries::Enum primaries = ColorPrimaries::Count;
		ColorTransfer::Enum  transfer  = ColorTransfer::Count;

		if (0 != decoder->image->icc.size)
		{
			colorSpaceFromIcc(primaries, transfer, decoder->image->icc.data, uint32_t(decoder->image->icc.size) );
		}

		primaries = ColorPrimaries::Count == primaries ? colorPrimariesFromCicp(decoder->image->colorPrimaries)        : primaries;
		transfer  = ColorTransfer::Count  == transfer  ? colorTransferFromCicp(decoder->image->transferCharacteristics) : transfer;

		avifDecoderDestroy(decoder);

		if (AVIF_RESULT_OK != result)
		{
			imageFree(output);
			BX_ERROR_SET(_err, BIMG_ERROR, "AVIF: Failed to convert to RGBA.");
			return NULL;
		}

		output->m_hasAlpha  = hasAlpha;
		output->m_parser    = ImageParser::Avif;
		output->m_primaries = primaries;
		output->m_transfer  = transfer;

		return output;
#else
		BX_UNUSED(_allocator);
		BX_ERROR_SET(_err, BIMG_ERROR, "AVIF parsing is disabled (BIMG_CONFIG_PARSE_AVIF).");
		return NULL;
#endif // BIMG_CONFIG_PARSE_AVIF
	}

#if BIMG_CONFIG_PARSE_WEBP
	static void* simpleWebpAlloc(void* _userdata, size_t _size)
	{
		bx::AllocatorI* allocator = (bx::AllocatorI*)_userdata;
		void* data = bx::alloc(allocator, _size);
		if (NULL != data)
		{
			bx::memSet(data, 0, _size);
		}
		return data;
	}

	static void simpleWebpFree(void* _userdata, void* _ptr)
	{
		bx::AllocatorI* allocator = (bx::AllocatorI*)_userdata;
		bx::free(allocator, _ptr);
	}

	static void errorSetSimpleWebp(simplewebp_error _result, bx::Error* _err)
	{
		switch (_result)
		{
		case SIMPLEWEBP_ALLOC_ERROR:       BX_ERROR_SET(_err, BIMG_ERROR, "WebP: Failed to allocate memory."); break;
		case SIMPLEWEBP_IO_ERROR:          BX_ERROR_SET(_err, BIMG_ERROR, "WebP: Input read error.");          break;
		case SIMPLEWEBP_NOT_WEBP_ERROR:    BX_ERROR_SET(_err, BIMG_ERROR, "WebP: Not a WebP image.");          break;
		case SIMPLEWEBP_CORRUPT_ERROR:     BX_ERROR_SET(_err, BIMG_ERROR, "WebP: Image corrupt.");             break;
		case SIMPLEWEBP_UNSUPPORTED_ERROR: BX_ERROR_SET(_err, BIMG_ERROR, "WebP: Image unsupported.");         break;
		case SIMPLEWEBP_IS_LOSSLESS_ERROR: BX_ERROR_SET(_err, BIMG_ERROR, "WebP: Image is lossless.");         break;
		default:                           BX_ERROR_SET(_err, BIMG_ERROR, "WebP: Failed to parse image.");     break;
		}
	}
#endif // BIMG_CONFIG_PARSE_WEBP

	static ImageContainer* imageParseSimpleWebp(bx::AllocatorI* _allocator, const void* _data, uint32_t _size, bx::Error* _err)
	{
		BX_ERROR_SCOPE(_err);

		// WebP file format:
		//   bytes 0-3 : "RIFF"
		//   bytes 4-7 : file size
		//   bytes 8-11: "WEBP"
		static uint8_t riffMagic[] = { 0x52, 0x49, 0x46, 0x46 }; // "RIFF"
		static uint8_t webpMagic[] = { 0x57, 0x45, 0x42, 0x50 }; // "WEBP"

		if (12 > _size
		||  0 != bx::memCmp(_data, riffMagic, sizeof(riffMagic) )
		||  0 != bx::memCmp( (const uint8_t*)_data + 8, webpMagic, sizeof(webpMagic) ) )
		{
			return NULL;
		}

#if BIMG_CONFIG_PARSE_WEBP
		simplewebp_allocator allocator;
		allocator.alloc    = simpleWebpAlloc;
		allocator.free     = simpleWebpFree;
		allocator.userdata = _allocator;

		simplewebp* webp = NULL;
		simplewebp_error err = simplewebp_load_from_memory( (void*)_data, _size, &allocator, &webp);

		if (SIMPLEWEBP_NO_ERROR != err)
		{
			errorSetSimpleWebp(err, _err);
			return NULL;
		}

		size_t width  = 0;
		size_t height = 0;
		simplewebp_get_dimensions(webp, &width, &height);

		const uint32_t bufferSize = uint32_t(width * height * 4);
		uint8_t* data = (uint8_t*)bx::alloc(_allocator, bufferSize);

		err = simplewebp_decode(webp, data, NULL);
		simplewebp_unload(webp);

		if (SIMPLEWEBP_NO_ERROR != err)
		{
			bx::free(_allocator, data);
			errorSetSimpleWebp(err, _err);
			return NULL;
		}

		ImageContainer* output = imageAlloc(_allocator
			, bimg::TextureFormat::RGBA8
			, uint32_t(width)
			, uint32_t(height)
			, 0
			, 1
			, false
			, false
			, data
			);

		if (NULL == output)
		{
			bx::free(_allocator, data);
			BX_ERROR_SET(_err, BIMG_ERROR, "WebP: Unsupported dimensions.");
			return NULL;
		}

		bool hasAlpha = false;

		for (uint32_t ii = 0, num = uint32_t(width * height); ii < num; ++ii)
		{
			if (data[ii * 4 + 3] < UINT8_MAX)
			{
				hasAlpha = true;
				break;
			}
		}

		output->m_hasAlpha = hasAlpha;
		output->m_parser = ImageParser::Webp;

		bx::free(_allocator, data);

		return output;
#else
		BX_UNUSED(_allocator, _data, _size);
		BX_ERROR_SET(_err, BIMG_ERROR, "WebP parsing is disabled (BIMG_CONFIG_PARSE_WEBP).");
		return NULL;
#endif // BIMG_CONFIG_PARSE_WEBP
	}

	static bool imageIsSvg(const void* _data, uint32_t _size)
	{
		const char* data = (const char*)_data;
		uint32_t pos = 0;

		static const uint8_t utf8Bom[] = { 0xef, 0xbb, 0xbf };

		if (_size >= sizeof(utf8Bom)
		&&  0 == bx::memCmp(data, utf8Bom, sizeof(utf8Bom) ) )
		{
			pos = sizeof(utf8Bom);
		}

		for (; pos < _size && bx::isSpace(data[pos]); ++pos)
		{
		}

		if (pos >= _size
		||  '<' != data[pos])
		{
			return false;
		}

		for (; pos + 4 < _size; ++pos)
		{
			if (0 == bx::memCmp(&data[pos], "<svg", 4)
			&&  (bx::isSpace(data[pos+4]) || '>' == data[pos+4]) )
			{
				return true;
			}
		}

		return false;
	}

#if BIMG_CONFIG_PARSE_SVG
	// Longer side of an image rasterized at the size stated in the document.
	static constexpr uint32_t kSvgMaxSize = 4096;

	static ssvg::Image* svgParse(bx::AllocatorI* _allocator, const void* _data, uint32_t _size, uint32_t _width, uint32_t _height, uint32_t& _outWidth, uint32_t& _outHeight, float& _outScale, bx::Error* _err)
	{
		if (_width  > UINT16_MAX
		||  _height > UINT16_MAX)
		{
			BX_ERROR_SET(_err, BIMG_ERROR, "SVG: Unsupported dimensions.");
			return NULL;
		}

		float width  = 0.0f;
		float height = 0.0f;
		ssvg::Image* image = svgParse(_allocator, _data, _size, width, height);

		if (NULL == image)
		{
			BX_ERROR_SET(_err, BIMG_ERROR, "SVG: Failed to parse.");
			return NULL;
		}

		if (!bx::isFinite(width)
		||  !bx::isFinite(height)
		||  !(0.0f < width)
		||  !(0.0f < height) )
		{
			svgFree(image);
			BX_ERROR_SET(_err, BIMG_ERROR, "SVG: Unsupported dimensions.");
			return NULL;
		}

		if (0 == _width
		&&  0 == _height)
		{
			if (width  <= float(kSvgMaxSize)
			&&  height <= float(kSvgMaxSize) )
			{
				_outWidth  = uint32_t(bx::floor(width  + 0.5f) );
				_outHeight = uint32_t(bx::floor(height + 0.5f) );
				if (0 == _outWidth
				||  0 == _outHeight)
				{
					svgFree(image);
					BX_ERROR_SET(_err, BIMG_ERROR, "SVG: Unsupported dimensions.");
					return NULL;
				}

				_outScale  = 1.0f;

				return image;
			}

			_width  = kSvgMaxSize;
			_height = kSvgMaxSize;
		}

		const float scaleX = 0 != _width  ? float(_width )/width  : bx::kFloatInfinity;
		const float scaleY = 0 != _height ? float(_height)/height : bx::kFloatInfinity;

		if (scaleX <= scaleY)
		{
			_outWidth  = _width;
			_outHeight = uint32_t(bx::ceil(height*scaleX) );
			_outScale  = scaleX;
		}
		else
		{
			_outWidth  = uint32_t(bx::ceil(width*scaleY) );
			_outHeight = _height;
			_outScale  = scaleY;
		}

		_outWidth  = bx::clamp<uint32_t>(_outWidth,  1, 0 != _width  ? _width  : UINT16_MAX);
		_outHeight = bx::clamp<uint32_t>(_outHeight, 1, 0 != _height ? _height : UINT16_MAX);

		return image;
	}
#endif // BIMG_CONFIG_PARSE_SVG

	ImageContainer* imageParseSvg(bx::AllocatorI* _allocator, const void* _data, uint32_t _size, uint32_t _width, uint32_t _height, bx::Error* _err)
	{
		BX_ERROR_SCOPE(_err);

		if (!imageIsSvg(_data, _size) )
		{
			return NULL;
		}

#if BIMG_CONFIG_PARSE_SVG
		uint32_t width  = 0;
		uint32_t height = 0;
		float    scale  = 1.0f;

		ssvg::Image* image = svgParse(_allocator, _data, _size, _width, _height, width, height, scale, _err);

		if (NULL == image)
		{
			return NULL;
		}

		ImageContainer* output = imageAlloc(_allocator
			, bimg::TextureFormat::RGBA8
			, width
			, height
			, 0
			, 1
			, false
			, false
			);

		if (NULL == output)
		{
			svgFree(image);
			BX_ERROR_SET(_err, BIMG_ERROR, "SVG: Unsupported dimensions.");
			return NULL;
		}

		uint8_t* data = (uint8_t*)output->m_data;
		svgRasterize(_allocator, image, scale, data, width, height);
		svgFree(image);

		bool hasAlpha = false;

		for (uint32_t ii = 0, num = width*height; ii < num; ++ii)
		{
			if (data[ii*4 + 3] < UINT8_MAX)
			{
				hasAlpha = true;
				break;
			}
		}

		output->m_hasAlpha = hasAlpha;
		output->m_parser   = ImageParser::Svg;

		return output;
#else
		BX_UNUSED(_allocator, _width, _height);
		BX_ERROR_SET(_err, BIMG_ERROR, "SVG parsing is disabled (BIMG_CONFIG_PARSE_SVG).");
		return NULL;
#endif // BIMG_CONFIG_PARSE_SVG
	}

	static ImageContainer* imageParseSvgFile(bx::AllocatorI* _allocator, const void* _data, uint32_t _size, bx::Error* _err)
	{
		return imageParseSvg(_allocator, _data, _size, 0, 0, _err);
	}

	bool imageInfoFinalize(ImageContainer& _imageContainer, ImageParser::Enum _parser, TextureFormat::Enum _format, uint32_t _width, uint32_t _height, bx::Error* _err)
	{
		if (0 == _width
		||  0 == _height
		||  _width  > UINT16_MAX
		||  _height > UINT16_MAX)
		{
			BX_ERROR_SET(_err, BIMG_ERROR, "Unsupported image dimensions.");
			return false;
		}

		const uint64_t size = imageGetSize(NULL, _width, _height, 1, false, false, 1, _format);
		if (size > UINT32_MAX)
		{
			BX_ERROR_SET(_err, BIMG_ERROR, "Unsupported image dimensions.");
			return false;
		}

		_imageContainer.m_allocator   = NULL;
		_imageContainer.m_data        = NULL;
		_imageContainer.m_format      = _format;
		_imageContainer.m_orientation = Orientation::R0;
		_imageContainer.m_parser      = _parser;
		_imageContainer.m_size        = uint32_t(size);
		_imageContainer.m_offset      = UINT32_MAX;
		_imageContainer.m_width       = _width;
		_imageContainer.m_height      = _height;
		_imageContainer.m_depth       = 0;
		_imageContainer.m_numLayers   = 1;
		_imageContainer.m_numMips     = 1;
		_imageContainer.m_hasAlpha    = false;
		_imageContainer.m_cubeMap     = false;
		_imageContainer.m_ktx         = false;
		_imageContainer.m_ktx2        = false;
		_imageContainer.m_pvr3        = false;
		_imageContainer.m_srgb        = false;
		_imageContainer.m_primaries   = ColorPrimaries::Count;
		_imageContainer.m_transfer    = ColorTransfer::Count;

		return true;
	}

	static bool imageParseInfoLodePng(bx::AllocatorI* _allocator, ImageContainer& _imageContainer, const void* _data, uint32_t _size, bx::Error* _err)
	{
		DecodeAllocatorScope allocatorScope(_allocator);

		static uint8_t pngMagic[] = { 0x89, 0x50, 0x4E, 0x47, 0x0d, 0x0a };

		if (_size < sizeof(pngMagic)
		||  0 != bx::memCmp(_data, pngMagic, sizeof(pngMagic) ) )
		{
			return false;
		}

#if BIMG_CONFIG_PARSE_PNG && !BIMG_CONFIG_USE_WIC
		LodePNGState state;
		lodepng_state_init(&state);

		unsigned width  = 0;
		unsigned height = 0;
		const unsigned error = lodepng_inspect(&width, &height, &state, (const unsigned char*)_data, _size);

		const LodePNGColorType colortype = state.info_png.color.colortype;
		const unsigned         bitdepth  = state.info_png.color.bitdepth;
		lodepng_state_cleanup(&state);

		if (0 != error)
		{
			BX_ERROR_SET(_err, BIMG_ERROR, "lodepng_inspect failed.");
			return false;
		}

		const uint8_t* begin = (const uint8_t*)_data + 8;
		const uint8_t* end   = (const uint8_t*)_data + _size;
		const bool colorKey  = true
			&& (LCT_GREY == colortype || LCT_RGB == colortype)
			&& NULL != lodepng_chunk_find_const(begin, end, "tRNS")
			;

		// Mirror the final container format selection in imageParseLodePng.
		bimg::TextureFormat::Enum format = bimg::TextureFormat::RGBA8;
		bool supported = false;

		switch (bitdepth)
		{
			case 1:
			case 2:
			case 4:
				supported = true;

				if (LCT_PALETTE == colortype)
				{
					format = bimg::TextureFormat::RGBA8;
				}
				else if (colorKey)
				{
					format = bimg::TextureFormat::RG8;
				}
				else
				{
					format = bimg::TextureFormat::R8;
				}
				break;

			case 8:
				switch (colortype)
				{
					case LCT_GREY:       format = colorKey ? bimg::TextureFormat::RG8   : bimg::TextureFormat::R8;   supported = true; break;
					case LCT_GREY_ALPHA: format = bimg::TextureFormat::RG8;                                          supported = true; break;
					case LCT_RGB:        format = colorKey ? bimg::TextureFormat::RGBA8 : bimg::TextureFormat::RGB8; supported = true; break;
					case LCT_RGBA:       format = bimg::TextureFormat::RGBA8;                                        supported = true; break;
					case LCT_PALETTE:    format = bimg::TextureFormat::RGBA8;                                        supported = true; break;
					default: break;
				}
				break;

			case 16:
				switch (colortype)
				{
					case LCT_GREY:       format = colorKey ? bimg::TextureFormat::RG16 : bimg::TextureFormat::R16; supported = true; break;
					case LCT_GREY_ALPHA: format = bimg::TextureFormat::RG16;                                       supported = true; break;
					case LCT_RGB:        format = bimg::TextureFormat::RGBA16;                                     supported = true; break;
					case LCT_RGBA:       format = bimg::TextureFormat::RGBA16;                                     supported = true; break;
					default: break;
				}
				break;

			default:
				break;
		}

		if (!supported)
		{
			BX_ERROR_SET(_err, BIMG_ERROR, "PNG: Unsupported color type/bit depth.");
			return false;
		}

		if (!imageInfoFinalize(_imageContainer, ImageParser::Png, format, width, height, _err) )
		{
			return false;
		}

		pngColorSpace(_imageContainer.m_primaries, _imageContainer.m_transfer, _data, _size);
		return true;
#else
		BX_UNUSED(_imageContainer, _data, _size);
		BX_ERROR_SET(_err, BIMG_ERROR, "PNG parsing is disabled (BIMG_CONFIG_PARSE_PNG).");
		return false;
#endif // BIMG_CONFIG_PARSE_PNG && !BIMG_CONFIG_USE_WIC
	}

	static bool imageParseInfoTinyExr(bx::AllocatorI* _allocator, ImageContainer& _imageContainer, const void* _data, uint32_t _size, bx::Error* _err)
	{
		BX_UNUSED(_allocator);

		static uint8_t exrMagic[] = { 0x76, 0x2f, 0x31, 0x01 };

		if (_size < sizeof(exrMagic)
		||  0 != bx::memCmp(_data, exrMagic, sizeof(exrMagic) ) )
		{
			return false;
		}

#if BIMG_CONFIG_PARSE_EXR
		EXRVersion exrVersion;
		if (TINYEXR_SUCCESS != ParseEXRVersionFromMemory(&exrVersion, (const uint8_t*)_data, _size) )
		{
			return false;
		}

		EXRHeader exrHeader;
		const char* err = NULL;
		const int result = ParseEXRHeaderFromMemory(&exrHeader, &exrVersion, (const uint8_t*)_data, _size, &err);
		if (TINYEXR_SUCCESS != result)
		{
			errorSetTinyExr(result, _err);
			return false;
		}

		uint8_t idxR = UINT8_MAX;
		uint8_t idxG = UINT8_MAX;
		uint8_t idxB = UINT8_MAX;
		uint8_t idxA = UINT8_MAX;
		for (uint8_t ii = 0, num = uint8_t(exrHeader.num_channels); ii < num; ++ii)
		{
			const EXRChannelInfo& channel = exrHeader.channels[ii];
			if      (UINT8_MAX == idxR && 0 == bx::strCmp(channel.name, "R") ) idxR = ii;
			else if (UINT8_MAX == idxG && 0 == bx::strCmp(channel.name, "G") ) idxG = ii;
			else if (UINT8_MAX == idxB && 0 == bx::strCmp(channel.name, "B") ) idxB = ii;
			else if (UINT8_MAX == idxA && 0 == bx::strCmp(channel.name, "A") ) idxA = ii;
		}

		bimg::TextureFormat::Enum format = bimg::TextureFormat::RGBA32F;
		bool ok = false;
		if (UINT8_MAX != idxR)
		{
			const bool asFloat = exrHeader.pixel_types[idxR] == TINYEXR_PIXELTYPE_FLOAT;
			format = asFloat ? bimg::TextureFormat::R32F : bimg::TextureFormat::R16F;
			if (UINT8_MAX != idxG) format = asFloat ? bimg::TextureFormat::RG32F   : bimg::TextureFormat::RG16F;
			if (UINT8_MAX != idxB) format = asFloat ? bimg::TextureFormat::RGBA32F : bimg::TextureFormat::RGBA16F;
			if (UINT8_MAX != idxA) format = asFloat ? bimg::TextureFormat::RGBA32F : bimg::TextureFormat::RGBA16F;
			ok = true;
		}

		const int  width    = exrHeader.data_window.max_x - exrHeader.data_window.min_x + 1;
		const int  height   = exrHeader.data_window.max_y - exrHeader.data_window.min_y + 1;
		const bool hasAlpha = UINT8_MAX != idxA;
		const ColorPrimaries::Enum primaries = exrPrimaries(exrHeader);

		FreeEXRHeader(&exrHeader);

		if (!ok)
		{
			BX_ERROR_SET(_err, BIMG_ERROR, "EXR: Couldn't find R channel.");
			return false;
		}

		if (0 >= width
		||  0 >= height)
		{
			BX_ERROR_SET(_err, BIMG_ERROR, "EXR: Invalid data window.");
			return false;
		}

		if (!imageInfoFinalize(_imageContainer, ImageParser::Exr, format, uint32_t(width), uint32_t(height), _err) )
		{
			return false;
		}

		_imageContainer.m_hasAlpha  = hasAlpha;
		_imageContainer.m_primaries = primaries;
		_imageContainer.m_transfer  = ColorTransfer::Linear;
		return true;
#else
		BX_UNUSED(_imageContainer, _data, _size);
		BX_ERROR_SET(_err, BIMG_ERROR, "EXR parsing is disabled (BIMG_CONFIG_PARSE_EXR).");
		return false;
#endif // BIMG_CONFIG_PARSE_EXR
	}

#if BIMG_CONFIG_PARSE_JPEG && !BIMG_CONFIG_USE_WIC
	static Orientation::Enum imageParseJpegOrientation(const void* _data, uint32_t _size)
	{
		Orientation::Enum orientation = Orientation::R0;

		bx::MemoryReader reader(_data, _size);

		bx::Error err;
		uint16_t magic = 0;
		bx::readHE(&reader, magic, false, &err);

		if (!err.isOk()
		||  0xffd8 != magic)
		{
			return orientation;
		}

		while (err.isOk() )
		{
			bx::readHE(&reader, magic, false, &err);

			uint16_t size;
			bx::readHE(&reader, size, false, &err);

			if (!err.isOk() )
			{
				break;
			}

			if (0xffe1 != magic)
			{
				bx::seek(&reader, size-2);
				continue;
			}

			char exif00[6];
			bx::read(&reader, exif00, 6, &err);

			if (0 != bx::memCmp(exif00, "Exif\0\0", 6) )
			{
				break;
			}

			uint16_t iimm = 0;
			bx::read(&reader, iimm, &err);

			const bool littleEndian = iimm == 0x4949; //II - Intel - little endian
			if (!err.isOk()
			|| (!littleEndian && iimm != 0x4d4d) ) // MM - Motorola - big endian
			{
				break;
			}

			bx::readHE(&reader, magic, littleEndian, &err);
			if (!err.isOk()
			||  0x2a != magic)
			{
				break;
			}

			uint32_t ifd0;
			bx::readHE(&reader, ifd0, littleEndian, &err);

			if (!err.isOk()
			||  8 > ifd0)
			{
				break;
			}

			bx::seek(&reader, ifd0-8);

			uint16_t numEntries;
			bx::readHE(&reader, numEntries, littleEndian, &err);

			for (uint32_t ii = 0; err.isOk() && ii < numEntries; ++ii)
			{
				uint16_t tag;
				bx::readHE(&reader, tag, littleEndian, &err);

				uint16_t format;
				bx::readHE(&reader, format, littleEndian, &err);

				uint32_t length;
				bx::readHE(&reader, length, littleEndian, &err);

				uint32_t data;
				bx::readHE(&reader, data, littleEndian, &err);

				BX_UNUSED(length, data);

				if (0x112 == tag // orientation
				&&  3 == format)
				{
					bx::seek(&reader, -4);

					uint16_t u16;
					bx::readHE(&reader, u16, littleEndian, &err);

					uint16_t pad;
					bx::read(&reader, pad, &err);

					switch (u16)
					{
					default:
					case 1: orientation = Orientation::R0;        break; // Horizontal (normal)
					case 2: orientation = Orientation::HFlip;     break; // Mirror horizontal
					case 3: orientation = Orientation::R180;      break; // Rotate 180
					case 4: orientation = Orientation::VFlip;     break; // Mirror vertical
					case 5: orientation = Orientation::HFlipR270; break; // Mirror horizontal and rotate 270 CW
					case 6: orientation = Orientation::R90;       break; // Rotate 90 CW
					case 7: orientation = Orientation::HFlipR90;  break; // Mirror horizontal and rotate 90 CW
					case 8: orientation = Orientation::R270;      break; // Rotate 270 CW
					}
				}
			}

			break;
		}

		return orientation;
	}
#endif // BIMG_CONFIG_PARSE_JPEG && !BIMG_CONFIG_USE_WIC

	static bool imageParseInfoCube(bx::AllocatorI* _allocator, ImageContainer& _imageContainer, const void* _data, uint32_t _size, bx::Error* _err)
	{
		BX_UNUSED(_allocator);

		if (!cubeIsMagic(_data, _size) )
		{
			return false;
		}

#if BIMG_CONFIG_PARSE_CUBE
		CubeHeader header;

		if (!cubeParseHeader(_data, _size, header, _err)
		||  !imageInfoFinalize(_imageContainer, ImageParser::Cube, TextureFormat::RGBA32F, header.size, header.size, _err) )
		{
			return false;
		}

		_imageContainer.m_depth = header.size;
		_imageContainer.m_size  = header.size*header.size*header.size*uint32_t(4*sizeof(float) );
		return true;
#else
		BX_UNUSED(_imageContainer);
		BX_ERROR_SET(_err, BIMG_ERROR, "CUBE parsing is disabled (BIMG_CONFIG_PARSE_CUBE).");
		return false;
#endif // BIMG_CONFIG_PARSE_CUBE
	}

	static bool imageParseInfo3dl(bx::AllocatorI* _allocator, ImageContainer& _imageContainer, const void* _data, uint32_t _size, bx::Error* _err)
	{
		BX_UNUSED(_allocator);

		if (!lut3dlIsMagic(_data, _size) )
		{
			return false;
		}

#if BIMG_CONFIG_PARSE_3DL
		Lut3dlHeader header;

		if (!lut3dlParseHeader(_data, _size, header, _err)
		||  !imageInfoFinalize(_imageContainer, ImageParser::Lut3dl, TextureFormat::RGBA32F, header.size, header.size, _err) )
		{
			return false;
		}

		_imageContainer.m_depth = header.size;
		_imageContainer.m_size  = header.size*header.size*header.size*uint32_t(4*sizeof(float) );
		return true;
#else
		BX_UNUSED(_imageContainer);
		BX_ERROR_SET(_err, BIMG_ERROR, "3DL parsing is disabled (BIMG_CONFIG_PARSE_3DL).");
		return false;
#endif // BIMG_CONFIG_PARSE_3DL
	}

	static bool imageParseInfoPfm(bx::AllocatorI* _allocator, ImageContainer& _imageContainer, const void* _data, uint32_t _size, bx::Error* _err)
	{
		BX_UNUSED(_allocator);

		if (!pfmIsMagic(_data, _size) )
		{
			return false;
		}

#if BIMG_CONFIG_PARSE_PFM
		PfmHeader header;

		if (!pfmParseHeader(_data, _size, header, _err) )
		{
			return false;
		}

		return imageInfoFinalize(_imageContainer
			, ImageParser::Pfm
			, 1 == header.numChannels ? TextureFormat::R32F : TextureFormat::RGBA32F
			, header.width
			, header.height
			, _err
			);
#else
		BX_UNUSED(_imageContainer);
		BX_ERROR_SET(_err, BIMG_ERROR, "PFM parsing is disabled (BIMG_CONFIG_PARSE_PFM).");
		return false;
#endif // BIMG_CONFIG_PARSE_PFM
	}

	static bool imageParseInfoStbImage(bx::AllocatorI* _allocator, ImageContainer& _imageContainer, const void* _data, uint32_t _size, bx::Error* _err)
	{
		DecodeAllocatorScope allocatorScope(_allocator);

#if BIMG_CONFIG_USE_STB_IMAGE
		int width  = 0;
		int height = 0;
		int comp   = 0;
		if (0 == stbi_info_from_memory( (const stbi_uc*)_data, (int)_size, &width, &height, &comp) )
		{
			return false;
		}

		bimg::TextureFormat::Enum format = bimg::TextureFormat::RGBA8;
		if (0 != stbi_is_hdr_from_memory( (const stbi_uc*)_data, (int)_size) )
		{
			format = bimg::TextureFormat::RGBA32F;
		}
		else
		{
			switch (comp)
			{
				case 1:  format = bimg::TextureFormat::R8;   break;
				case 2:  format = bimg::TextureFormat::RG8;  break;
				case 3:  format = bimg::TextureFormat::RGB8; break;
				default: break;
			}
		}

		return imageInfoFinalize(_imageContainer, imageStbImageFormat(_data, _size), format, uint32_t(width), uint32_t(height), _err);
#else
		BX_UNUSED(_imageContainer, _data, _size, _err);
		return false;
#endif // BIMG_CONFIG_USE_STB_IMAGE
	}

	static bool imageParseInfoJpeg(bx::AllocatorI* _allocator, ImageContainer& _imageContainer, const void* _data, uint32_t _size, bx::Error* _err)
	{
		DecodeAllocatorScope allocatorScope(_allocator);

		if (_size < 2
		||  0xff != ( (const uint8_t*)_data)[0]
		||  0xd8 != ( (const uint8_t*)_data)[1])
		{
			return false;
		}

#if BIMG_CONFIG_PARSE_JPEG && !BIMG_CONFIG_USE_WIC && BIMG_CONFIG_USE_STB_IMAGE
		const Orientation::Enum orientation = imageParseJpegOrientation(_data, _size);

		int width  = 0;
		int height = 0;
		int comp   = 0;
		if (0 == stbi_info_from_memory( (const stbi_uc*)_data, (int)_size, &width, &height, &comp) )
		{
			BX_ERROR_SET(_err, BIMG_ERROR, "JPEG: Failed to read header.");
			return false;
		}

		bimg::TextureFormat::Enum format = bimg::TextureFormat::RGBA8;
		switch (comp)
		{
			case 1:  format = bimg::TextureFormat::R8;   break;
			case 2:  format = bimg::TextureFormat::RG8;  break;
			case 3:  format = bimg::TextureFormat::RGB8; break;
			default: break;
		}

		if (!imageInfoFinalize(_imageContainer, ImageParser::Jpeg, format, uint32_t(width), uint32_t(height), _err) )
		{
			return false;
		}

		_imageContainer.m_orientation = orientation;
		jpegColorSpace(_imageContainer.m_primaries, _imageContainer.m_transfer, _allocator, _data, _size);
		return true;
#else
		BX_UNUSED(_imageContainer, _data, _size);
		BX_ERROR_SET(_err, BIMG_ERROR, "JPEG parsing is disabled (BIMG_CONFIG_PARSE_JPEG).");
		return false;
#endif // BIMG_CONFIG_PARSE_JPEG && !BIMG_CONFIG_USE_WIC && BIMG_CONFIG_USE_STB_IMAGE
	}

	static bool imageParseInfoSimpleWebp(bx::AllocatorI* _allocator, ImageContainer& _imageContainer, const void* _data, uint32_t _size, bx::Error* _err)
	{
		static uint8_t riffMagic[] = { 0x52, 0x49, 0x46, 0x46 }; // "RIFF"
		static uint8_t webpMagic[] = { 0x57, 0x45, 0x42, 0x50 }; // "WEBP"

		if (_size < 12
		||  0 != bx::memCmp(_data, riffMagic, sizeof(riffMagic) )
		||  0 != bx::memCmp( (const uint8_t*)_data + 8, webpMagic, sizeof(webpMagic) ) )
		{
			return false;
		}

#if BIMG_CONFIG_PARSE_WEBP
		simplewebp_allocator allocator;
		allocator.alloc    = simpleWebpAlloc;
		allocator.free     = simpleWebpFree;
		allocator.userdata = _allocator;

		simplewebp* webp = NULL;
		simplewebp_error err = simplewebp_load_from_memory( (void*)_data, _size, &allocator, &webp);

		if (SIMPLEWEBP_NO_ERROR != err)
		{
			errorSetSimpleWebp(err, _err);
			return false;
		}

		size_t width  = 0;
		size_t height = 0;
		simplewebp_get_dimensions(webp, &width, &height);
		simplewebp_unload(webp);

		return imageInfoFinalize(_imageContainer, ImageParser::Webp, bimg::TextureFormat::RGBA8, uint32_t(width), uint32_t(height), _err);
#else
		BX_UNUSED(_allocator, _imageContainer, _data, _size);
		BX_ERROR_SET(_err, BIMG_ERROR, "WebP parsing is disabled (BIMG_CONFIG_PARSE_WEBP).");
		return false;
#endif // BIMG_CONFIG_PARSE_WEBP
	}

	static bool imageParseInfoSvg(bx::AllocatorI* _allocator, ImageContainer& _imageContainer, const void* _data, uint32_t _size, bx::Error* _err)
	{
		if (!imageIsSvg(_data, _size) )
		{
			return false;
		}

#if BIMG_CONFIG_PARSE_SVG
		uint32_t width  = 0;
		uint32_t height = 0;
		float    scale  = 1.0f;

		ssvg::Image* image = svgParse(_allocator, _data, _size, 0, 0, width, height, scale, _err);

		if (NULL == image)
		{
			return false;
		}

		svgFree(image);

		return imageInfoFinalize(_imageContainer, ImageParser::Svg, bimg::TextureFormat::RGBA8, width, height, _err);
#else
		BX_UNUSED(_allocator, _imageContainer);
		BX_ERROR_SET(_err, BIMG_ERROR, "SVG parsing is disabled (BIMG_CONFIG_PARSE_SVG).");
		return false;
#endif // BIMG_CONFIG_PARSE_SVG
	}

	static bool imageParseInfoLibHeif(bx::AllocatorI* _allocator, ImageContainer& _imageContainer, const void* _data, uint32_t _size, bx::Error* _err)
	{
		BX_UNUSED(_allocator);

		static uint8_t heifMagic[] = { 0x66, 0x74, 0x79, 0x70 }; // "ftyp" at offset 4

		if (_size < 12
		||  0 != bx::memCmp( (const uint8_t*)_data + 4, heifMagic, sizeof(heifMagic) ) )
		{
			return false;
		}

		if (imageIsAvifBrand(_data, _size) )
		{
			return false;
		}

#if BIMG_CONFIG_PARSE_HEIF
		heif_context* ctx = heif_context_alloc();

		heif_context_read_from_memory_without_copy(ctx, _data, _size, NULL);

		heif_image_handle* handle = NULL;
		heif_context_get_primary_image_handle(ctx, &handle);

		bool ok = false;
		int width  = 0;
		int height = 0;
		if (NULL != handle)
		{
			width  = heif_image_handle_get_width(handle);
			height = heif_image_handle_get_height(handle);
			heif_image_handle_release(handle);
			ok = true;
		}

		heif_context_free(ctx);

		if (!ok)
		{
			BX_ERROR_SET(_err, BIMG_ERROR, "HEIF: Failed to read primary image.");
			return false;
		}

		return imageInfoFinalize(_imageContainer, ImageParser::Heif, bimg::TextureFormat::RGBA8, uint32_t(width), uint32_t(height), _err);
#else
		BX_UNUSED(_imageContainer, _data, _size);
		BX_ERROR_SET(_err, BIMG_ERROR, "HEIF parsing is disabled (BIMG_CONFIG_PARSE_HEIF).");
		return false;
#endif // BIMG_CONFIG_PARSE_HEIF
	}

	static bool imageParseInfoLibAvif(bx::AllocatorI* _allocator, ImageContainer& _imageContainer, const void* _data, uint32_t _size, bx::Error* _err)
	{
		BX_UNUSED(_allocator);

		static uint8_t ftypMagic[] = { 0x66, 0x74, 0x79, 0x70 }; // "ftyp" at offset 4

		if (_size < 12
		||  0 != bx::memCmp( (const uint8_t*)_data + 4, ftypMagic, sizeof(ftypMagic) ) )
		{
			return false;
		}

		if (!imageIsAvifBrand(_data, _size) )
		{
			return false;
		}

#if BIMG_CONFIG_PARSE_AVIF
		avifDecoder* decoder = avifDecoderCreate();
		if (NULL == decoder)
		{
			BX_ERROR_SET(_err, BIMG_ERROR, "AVIF: Failed to create decoder.");
			return false;
		}

		avifResult result = avifDecoderSetIOMemory(decoder, (const uint8_t*)_data, _size);
		if (AVIF_RESULT_OK == result)
		{
			result = avifDecoderParse(decoder);
		}

		const uint32_t width    = AVIF_RESULT_OK == result ? decoder->image->width  : 0;
		const uint32_t height   = AVIF_RESULT_OK == result ? decoder->image->height : 0;
		const bool     hasAlpha = AVIF_RESULT_OK == result && 0 != decoder->alphaPresent;

		avifDecoderDestroy(decoder);

		if (AVIF_RESULT_OK != result)
		{
			BX_ERROR_SET(_err, BIMG_ERROR, "AVIF: Failed to read primary image.");
			return false;
		}

		if (!imageInfoFinalize(_imageContainer, ImageParser::Avif, bimg::TextureFormat::RGBA8, width, height, _err) )
		{
			return false;
		}

		_imageContainer.m_hasAlpha = hasAlpha;
		return true;
#else
		BX_UNUSED(_imageContainer, _data, _size);
		BX_ERROR_SET(_err, BIMG_ERROR, "AVIF parsing is disabled (BIMG_CONFIG_PARSE_AVIF).");
		return false;
#endif // BIMG_CONFIG_PARSE_AVIF
	}

	bool imageParseInfo(bx::AllocatorI* _allocator, ImageContainer& _imageContainer, const void* _data, uint32_t _size, bx::Error* _err)
	{
		BX_ERROR_SCOPE(_err);

		// KTX2 must be probed before the generic container parse because KTX1
		// and KTX2 share the same first four bytes.
		static const uint8_t ktx2Identifier[] = { 0xAB, 0x4B, 0x54, 0x58, 0x20, 0x32, 0x30, 0xBB, 0x0D, 0x0A, 0x1A, 0x0A };
		if (_size >= sizeof(ktx2Identifier)
		&&  0 == bx::memCmp(_data, ktx2Identifier, sizeof(ktx2Identifier) ) )
		{
			if (imageParseKtx2(_imageContainer, _data, _size, _err) )
			{
				_imageContainer.m_allocator = NULL;
				_imageContainer.m_data      = NULL;
				_imageContainer.m_offset    = UINT32_MAX;
				return true;
			}

			if (!_err->isOk() )
			{
				return false;
			}

			BX_ERROR_SET(_err, BIMG_ERROR, "KTX2: Invalid or truncated header.");
			return false;
		}

		// Container formats (DDS/KTX/PVR3/TEX) are parsed header-only.
		{
			bx::Error containerErr;
			if (imageParse(_imageContainer, _data, _size, &containerErr) )
			{
				_imageContainer.m_allocator = NULL;
				_imageContainer.m_data      = NULL;
				_imageContainer.m_offset    = UINT32_MAX;
				return true;
			}
		}

		// Raster formats are inspected header-only (no pixel decode).
		typedef bool (*ImageParseInfoFn)(bx::AllocatorI*, ImageContainer&, const void*, uint32_t, bx::Error*);
		static const ImageParseInfoFn parsers[] =
		{
			imageParseInfoWic,
			imageParseInfoLodePng,
			imageParseInfoTinyExr,
			imageParseInfoJpeg,
			imageParseInfoSimpleWebp,
			imageParseInfoSvg,
			imageParseInfoPfm,
			imageParseInfoCube,
			imageParseInfo3dl,
			imageParseInfoStbImage,
			imageParseInfoLibAvif,
			imageParseInfoLibHeif,
		};

		for (uint32_t ii = 0; ii < BX_COUNTOF(parsers); ++ii)
		{
			if (parsers[ii](_allocator, _imageContainer, _data, _size, _err) )
			{
				return true;
			}

			// A parser recognized the format but failed; surface its error.
			if (!_err->isOk() )
			{
				return false;
			}
		}

		BX_ERROR_SET(_err, BIMG_ERROR, "Unrecognized image format.");
		return false;
	}

	ImageContainer* imageParse(bx::AllocatorI* _allocator, const void* _data, uint32_t _size, TextureFormat::Enum _dstFormat, bx::Error* _err)
	{
		BX_ERROR_SCOPE(_err);

		typedef ImageContainer* (*ImageParseFn)(bx::AllocatorI*, const void*, uint32_t, bx::Error*);
		static const ImageParseFn parsers[] =
		{
			imageParseDds,
			imageParseKtx2,
			imageParseKtx,
			imageParsePvr3,
			imageParseWic,
			imageParseLodePng,
			imageParseTinyExr,
			imageParseJpeg,
			imageParseSimpleWebp,
			imageParseSvgFile,
			imageParsePfm,
			imageParseCubeFile,
			imageParse3dlFile,
			imageParseStbImage,
			imageParseLibAvif,
			imageParseLibHeif,
		};

		ImageContainer* input = NULL;
		for (uint32_t ii = 0; ii < BX_COUNTOF(parsers); ++ii)
		{
			input = parsers[ii](_allocator, _data, _size, _err);
			if (NULL != input)
			{
				break;
			}

			// If a parser recognized the format but failed, surface its specific
			// error instead of letting the next parser overwrite it.
			if (!_err->isOk() )
			{
				return NULL;
			}
		}

		if (NULL == input)
		{
			if (_err->isOk() )
			{
				BX_ERROR_SET(_err, BIMG_ERROR, "Unrecognized image format.");
			}

			return NULL;
		}

		_dstFormat = TextureFormat::Count == _dstFormat
			? input->m_format
			: _dstFormat
			;

		if (_dstFormat == input->m_format)
		{
			return input;
		}

		ImageContainer* output = imageConvert(_allocator, _dstFormat, *input);
		imageFree(input);

		return output;
	}

	static constexpr const char* s_supportedExt[] =
	{
#if BIMG_CONFIG_PARSE_3DL
		"3dl",
#endif // BIMG_CONFIG_PARSE_3DL

#if BIMG_CONFIG_PARSE_AVIF
		"avif",
#endif // BIMG_CONFIG_PARSE_AVIF

#if BIMG_CONFIG_PARSE_BMP
		"bmp",
#endif // BIMG_CONFIG_PARSE_BMP

#if BIMG_CONFIG_PARSE_CUBE
		"cube",
#endif // BIMG_CONFIG_PARSE_CUBE

		"dds",
#if BIMG_CONFIG_PARSE_EXR
		"exr",
#endif // BIMG_CONFIG_PARSE_EXR
#if BIMG_CONFIG_PARSE_GIF
		"gif",
#endif // BIMG_CONFIG_PARSE_GIF
#if BIMG_CONFIG_PARSE_HDR
		"hdr",
#endif // BIMG_CONFIG_PARSE_HDR

#if BIMG_CONFIG_PARSE_HEIF
		"heic",
#endif // BIMG_CONFIG_PARSE_HEIF

#if BIMG_CONFIG_PARSE_JPEG
		"jpeg",
		"jpg",
#endif // BIMG_CONFIG_PARSE_JPEG

		"ktx",
		"ktx2",

#if BIMG_CONFIG_PARSE_PNM
		"pgm",
#endif // BIMG_CONFIG_PARSE_PNM

#if BIMG_CONFIG_PARSE_PNG
		"png",
#endif // BIMG_CONFIG_PARSE_PNG

#if BIMG_CONFIG_PARSE_PNM
		"ppm",
#endif // BIMG_CONFIG_PARSE_PNM

#if BIMG_CONFIG_PARSE_PSD
		"psd",
#endif // BIMG_CONFIG_PARSE_PSD

		"pvr",

#if BIMG_CONFIG_PARSE_SVG
		"svg",
#endif // BIMG_CONFIG_PARSE_SVG

#if BIMG_CONFIG_PARSE_TGA
		"tga",
#endif // BIMG_CONFIG_PARSE_TGA

#if BIMG_CONFIG_PARSE_WEBP
		"webp",
#endif // BIMG_CONFIG_PARSE_WEBP

		NULL,
	};
	static_assert(bx::isSorted(s_supportedExt, BX_COUNTOF(s_supportedExt)-1, [](const char* _lhs, const char* _rhs) { return 0 >= bx::strCmpI(_lhs, _rhs); }) );

	const char* const* getSupportedExt()
	{
		return s_supportedExt;
	}

} // namespace bimg
