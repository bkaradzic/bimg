/*
 * Copyright 2011-2026 Branimir Karadzic. All rights reserved.
 * License: https://github.com/bkaradzic/bimg/blob/master/LICENSE
 */

#ifndef BIMG_DECODE_H_HEADER_GUARD
#define BIMG_DECODE_H_HEADER_GUARD

#include "bimg.h"

namespace bimg
{
	/// PNG color-key transparency preserves source RGB in fully transparent pixels.
	ImageContainer* imageParse(
		  bx::AllocatorI* _allocator
		, const void* _data
		, uint32_t _size
		, TextureFormat::Enum _dstFormat = TextureFormat::Count
		, bx::Error* _err = NULL
		);

	///
	bool imageParseInfo(
		  bx::AllocatorI* _allocator
		, ImageContainer& _imageContainer
		, const void* _data
		, uint32_t _size
		, bx::Error* _err = NULL
		);

	/// The named primaries `_chromaticities` are, within a few thousandths.
	///
	/// @param[in] _chromaticities CIE xy of red, green, blue and white: eight floats (EXR's
	///   `chromaticities` attribute as it is).
	///
	/// @returns The primaries, `ColorPrimaries::Count` when they're none of them.
	///
	ColorPrimaries::Enum getColorPrimaries(const float* _chromaticities);

	/// The color space an ICC profile describes, where it's a display's: its `cicp` tag's code
	/// points, else its colorants as named primaries (the nearest, as a profile has them:
	/// adapted to D50) and its tone curve as a transfer function (the nearest: sRGB, a power,
	/// BT.709, linear). A profile of tables (a printer's, Lab) isn't read.
	///
	/// @param[out] _outPrimaries Its primaries, `Count` when they're none bimg names.
	/// @param[out] _outTransfer Its transfer function, `Count` likewise.
	/// @param[in] _data The profile.
	/// @param[in] _size Its size in bytes.
	///
	/// @returns False when it isn't a profile, or not one of an RGB or gray display.
	///
	bool colorSpaceFromIcc(
		  ColorPrimaries::Enum& _outPrimaries
		, ColorTransfer::Enum& _outTransfer
		, const void* _data
		, uint32_t _size
		);

	/// Parses Adobe .cube 3D LUT: LUT_3D_SIZE 2 to kCubeLutSizeMax, DOMAIN_MIN and DOMAIN_MAX 0
	/// and 1. `imageParse` takes .cube text too.
	///
	/// @param[in] _allocator Allocator.
	/// @param[in] _data The file's text.
	/// @param[in] _size Its size in bytes.
	/// @param[in,out] _err Error, when not NULL: not a .cube, a 1D LUT, another domain, a value
	///   that isn't a number, too few or too many of them.
	///
	/// @returns 3D image, `RGBA32F`, LUT_3D_SIZE texels a side (alpha 1), red changing fastest,
	///   then green, then blue. NULL when it can't be parsed.
	///
	ImageContainer* imageParseCube(
		  bx::AllocatorI* _allocator
		, const void* _data
		, uint32_t _size
		, bx::Error* _err = NULL
		);

	/// Parses Autodesk .3dl 3D LUT (Lustre's, Flame's): a line of the input's levels (a point a
	/// side each, evenly spaced), then points³ lines of red, green, blue as integers, blue
	/// changing fastest; 2 to kCubeLutSizeMax points a side. The output's bits are its `Mesh`
	/// line's (Lustre's `3DMESH` header) where it has one, else told by its largest value (up to
	/// 255: 8; 1023: 10; 4095: 12; 16383: 14; 65535: 16). `imageParse` takes .3dl text too.
	///
	/// @param[in] _allocator Allocator.
	/// @param[in] _data The file's text.
	/// @param[in] _size Its size in bytes.
	/// @param[in,out] _err Error, when not NULL: not a .3dl, levels that aren't evenly spaced or
	///   aren't a point a side each, a line that isn't three integers, a count of them that
	///   isn't a cube.
	///
	/// @returns 3D image, `RGBA32F`, its points a side texels a side (alpha 1, white 1), red
	///   changing fastest, then green, then blue (a .cube's order). NULL when it can't be
	///   parsed.
	///
	ImageContainer* imageParse3dl(
		  bx::AllocatorI* _allocator
		, const void* _data
		, uint32_t _size
		, bx::Error* _err = NULL
		);

	/// What a LUT file does to a color, a step of it (`LutStep`).
	struct LutOp
	{
		enum Enum
		{
			/// A curve a channel. `LutStep::m_size` points each; its numbers the points' inputs
			/// (red's, green's, then blue's: rising, where the file puts them), then their
			/// outputs likewise: 6 times `m_size`. Linear between two, the first's and the
			/// last's past them.
			Lut1D,

			/// A table of colors, `LutStep::m_size` points a side, for a color 0 to 1 (past them
			/// its edge): `m_size`³ colors, red, green and blue each, red changing fastest, then
			/// green, then blue (a .cube's order). Between its points, tetrahedral.
			Lut3D,

			/// A matrix and an offset: 3 rows of 4 numbers, the row's three times the color plus
			/// its fourth.
			Matrix,

			/// CLF's Range: 4 numbers, the least and the most in, the least and the most out;
			/// `LutStep::m_style` its `LutRange` bits.
			Range,

			/// CLF's Log, `LutStep::m_style` its `LutLog`: 7 numbers a channel (red's, green's,
			/// blue's): the base, the log side's slope and offset, the linear side's slope,
			/// offset and break, the linear segment's slope.
			Log,

			/// CLF's Exponent, `LutStep::m_style` its `LutExponent`: 2 numbers a channel, the
			/// exponent and the offset.
			Exponent,

			/// ASC CDL, `LutStep::m_style` its `LutCdl`: the slope, the offset and the power, 3
			/// numbers each, then the saturation.
			Cdl,

			Count
		};
	};

	/// `LutOp::Range`'s style, bits.
	struct LutRange
	{
		enum Enum
		{
			Min     = 0x1, //!< It has a least value.
			Max     = 0x2, //!< It has a most value.
			NoClamp = 0x4, //!< What's past them isn't clamped.
		};
	};

	/// `LutOp::Log`'s style (CLF's): each and what undoes it, a pair.
	struct LutLog
	{
		enum Enum
		{
			Log10,
			AntiLog10,
			Log2,
			AntiLog2,
			LinToLog,
			LogToLin,
			CameraLinToLog,
			CameraLogToLin,

			Count
		};
	};

	/// `LutOp::Exponent`'s style (CLF's): each and what undoes it, a pair.
	struct LutExponent
	{
		enum Enum
		{
			BasicFwd,
			BasicRev,
			BasicMirrorFwd,
			BasicMirrorRev,
			BasicPassThruFwd,
			BasicPassThruRev,
			MonCurveFwd,
			MonCurveRev,
			MonCurveMirrorFwd,
			MonCurveMirrorRev,

			Count
		};
	};

	/// `LutOp::Cdl`'s style (CLF's).
	struct LutCdl
	{
		enum Enum
		{
			Fwd,
			Rev,
			FwdNoClamp,
			RevNoClamp,

			Count
		};
	};

	/// The LUT file a `LutContainer` was parsed from.
	struct LutFormat
	{
		enum Enum
		{
			Cube,   //!< Adobe .cube, Resolve's too (a shaper before its 3D table).
			Lut3dl, //!< Autodesk .3dl.
			Csp,    //!< cineSpace .csp.
			Clf,    //!< Common LUT Format (SMPTE ST 2136-1).

			Count
		};
	};

	constexpr uint32_t kLutStepsMax  = 16;    //!< A LUT file's steps at most.
	constexpr uint32_t kLut1dSizeMax = 65536; //!< A 1D LUT's points a channel at most.

	/// A step of a LUT file: what it does, where its numbers are.
	struct LutStep
	{
		LutOp::Enum m_op;
		uint32_t    m_style;  //!< The op's style (`LutRange`, `LutLog`, `LutExponent`, `LutCdl`).
		uint32_t    m_size;   //!< `LutOp::Lut1D`: points a channel. `LutOp::Lut3D`: points a side.
		uint32_t    m_offset; //!< Its numbers' first, in `LutContainer::m_data`.
	};

	/// A LUT file as it is: its steps in order, each one's numbers as the file has them (a
	/// color's parts scaled so that the file's white is 1). Nothing's resampled or baked:
	/// `lutEval` takes a color through it.
	struct LutContainer
	{
		bx::AllocatorI* m_allocator;
		float*          m_data;     //!< The steps' numbers.
		uint32_t        m_numData;
		LutStep         m_steps[kLutStepsMax];
		uint32_t        m_numSteps;
		LutFormat::Enum m_format;

		/// The colors it's made for: the least and the most its first table takes, a channel
		/// each (a .cube's DOMAIN_MIN and DOMAIN_MAX, a shaper's first and last points), taken
		/// back through the steps before it where they can be (a range, a log, an exponent, a
		/// matrix that doesn't mix channels); 0 and 1 where they can't, or it has no table.
		float m_domainMin[3];
		float m_domainMax[3];
	};

	/// Parses a LUT file: Adobe .cube (a 3D table, a 1D one, DOMAIN_MIN and DOMAIN_MAX,
	/// Resolve's shaper before a 3D table and its input ranges), Autodesk .3dl (its levels where
	/// they aren't evenly spaced a shaper), cineSpace .csp (its prelut, a 1D or a 3D table), CLF
	/// (LUT1D, half-domain too, LUT3D, Matrix, Range, Log, Exponent, ASC_CDL; not IndexMap).
	/// Which one is told by its text.
	///
	/// @param[in] _allocator Allocator.
	/// @param[in] _data The file's text.
	/// @param[in] _size Its size in bytes.
	/// @param[in,out] _err Error, when not NULL: none of them, or what's wrong with it.
	///
	/// @returns The LUT, to be freed with `lutFree`. NULL when it can't be parsed.
	///
	LutContainer* lutParse(
		  bx::AllocatorI* _allocator
		, const void* _data
		, uint32_t _size
		, bx::Error* _err = NULL
		);

	/// Frees a LUT `lutParse` returned.
	void lutFree(LutContainer* _lut);

	/// A color through a LUT: each of its steps, in order.
	///
	/// @param[out] _out The color out: three floats. May be `_rgb`.
	/// @param[in] _lut The LUT.
	/// @param[in] _rgb The color in: three floats.
	///
	void lutEval(float* _out, const LutContainer& _lut, const float* _rgb);

	/// Rasterizes SVG image at the requested size.
	///
	/// @param[in] _width Width in pixels. When 0 it follows from `_height`.
	/// @param[in] _height Height in pixels. When 0 it follows from `_width`.
	///
	/// @remarks
	///   Aspect ratio is always preserved. When both `_width` and `_height` are given the image is
	///   scaled to fit inside of them. When both are 0 documents that fit inside of 4096x4096 are
	///   rasterized at native scale, with pixel dimensions rounded to the nearest integer (half
	///   up). Dimensions rounding to 0 are rejected. Larger documents are scaled down to fit
	///   inside of 4096x4096. `bimg::imageParse` and `bimg::imageParseInfo` use the same size policy.
	///
	ImageContainer* imageParseSvg(
		  bx::AllocatorI* _allocator
		, const void* _data
		, uint32_t _size
		, uint32_t _width
		, uint32_t _height
		, bx::Error* _err = NULL
		);

	/// Returns a NULL-terminated list of the lower-case file name extensions for
	/// the image formats that are compiled into this build.
	const char* const* getSupportedExt();

} // namespace bimg

#endif // BIMG_DECODE_H_HEADER_GUARD
