/*
 * Copyright 2011-2026 Branimir Karadzic. All rights reserved.
 * License: https://github.com/bkaradzic/bimg/blob/master/LICENSE
 */

#ifndef BIMG_CONFIG_H_HEADER_GUARD
#define BIMG_CONFIG_H_HEADER_GUARD

#include <bx/bx.h>

// Decoders ---

#ifndef BIMG_CONFIG_DECODE_ENABLE
#	define BIMG_CONFIG_DECODE_ENABLE 1
#endif // BIMG_CONFIG_DECODE_ENABLE

#ifndef BIMG_CONFIG_DECODE_BC1
#	define BIMG_CONFIG_DECODE_BC1 BIMG_CONFIG_DECODE_ENABLE
#endif // BIMG_CONFIG_DECODE_BC1

#ifndef BIMG_CONFIG_DECODE_BC2
#	define BIMG_CONFIG_DECODE_BC2 BIMG_CONFIG_DECODE_ENABLE
#endif // BIMG_CONFIG_DECODE_BC2

#ifndef BIMG_CONFIG_DECODE_BC3
#	define BIMG_CONFIG_DECODE_BC3 BIMG_CONFIG_DECODE_ENABLE
#endif // BIMG_CONFIG_DECODE_BC3

#ifndef BIMG_CONFIG_DECODE_BC4
#	define BIMG_CONFIG_DECODE_BC4 BIMG_CONFIG_DECODE_ENABLE
#endif // BIMG_CONFIG_DECODE_BC4

#ifndef BIMG_CONFIG_DECODE_BC5
#	define BIMG_CONFIG_DECODE_BC5 BIMG_CONFIG_DECODE_ENABLE
#endif // BIMG_CONFIG_DECODE_BC5

#ifndef BIMG_CONFIG_DECODE_BC6
#	define BIMG_CONFIG_DECODE_BC6 BIMG_CONFIG_DECODE_ENABLE
#endif // BIMG_CONFIG_DECODE_BC6

#ifndef BIMG_CONFIG_DECODE_BC7
#	define BIMG_CONFIG_DECODE_BC7 BIMG_CONFIG_DECODE_ENABLE
#endif // BIMG_CONFIG_DECODE_BC7

#ifndef BIMG_CONFIG_DECODE_ATC
#	define BIMG_CONFIG_DECODE_ATC BIMG_CONFIG_DECODE_ENABLE
#endif // BIMG_CONFIG_DECODE_ATC

#ifndef BIMG_CONFIG_DECODE_ASTC
#	define BIMG_CONFIG_DECODE_ASTC BIMG_CONFIG_DECODE_ENABLE
#endif // BIMG_CONFIG_DECODE_ASTC

#ifndef BIMG_CONFIG_DECODE_ETC1
#	define BIMG_CONFIG_DECODE_ETC1 BIMG_CONFIG_DECODE_ENABLE
#endif // BIMG_CONFIG_DECODE_ETC1

#ifndef BIMG_CONFIG_DECODE_ETC2
#	define BIMG_CONFIG_DECODE_ETC2 BIMG_CONFIG_DECODE_ENABLE
#endif // BIMG_CONFIG_DECODE_ETC2

// Parsers ---

/// Enable or disable all image format parsers.
///
#ifndef BIMG_CONFIG_PARSE_ENABLE
#	define BIMG_CONFIG_PARSE_ENABLE 1
#endif // BIMG_CONFIG_PARSE_ENABLE

/// Use WIC (Windows Imaging Component) instead of the bundled decoders for PNG, JPEG, BMP and GIF.
/// Which of them it decodes is dictated by their `BIMG_CONFIG_PARSE_*`. Windows only.
///
#ifndef BIMG_CONFIG_USE_WIC
#	define BIMG_CONFIG_USE_WIC 0
#endif // BIMG_CONFIG_USE_WIC

#if BIMG_CONFIG_USE_WIC && !BX_PLATFORM_WINDOWS
#	undef  BIMG_CONFIG_USE_WIC
#	define BIMG_CONFIG_USE_WIC 0
#endif // BIMG_CONFIG_USE_WIC && !BX_PLATFORM_WINDOWS

/// Encode images with WIC when it's present at runtime, with no link time dependency. Bundled
/// writers are the fallback. Windows only.
///
#ifndef BIMG_CONFIG_ENCODE_WIC
#	define BIMG_CONFIG_ENCODE_WIC BX_PLATFORM_WINDOWS
#endif // BIMG_CONFIG_ENCODE_WIC

#if BIMG_CONFIG_ENCODE_WIC && !BX_PLATFORM_WINDOWS
#	undef  BIMG_CONFIG_ENCODE_WIC
#	define BIMG_CONFIG_ENCODE_WIC 0
#endif // BIMG_CONFIG_ENCODE_WIC && !BX_PLATFORM_WINDOWS

/// Use stb_image for BMP, GIF, HDR, JPEG, PIC, PNM, PSD and TGA. When disabled those formats are
/// not parsed, except for BMP, GIF and JPEG when `BIMG_CONFIG_USE_WIC` decodes them.
///
#ifndef BIMG_CONFIG_USE_STB_IMAGE
#	define BIMG_CONFIG_USE_STB_IMAGE 1
#endif // BIMG_CONFIG_USE_STB_IMAGE

/// AVIF (AV1 Image File Format) - image format based on AV1.
///
#ifndef BIMG_CONFIG_PARSE_AVIF
#	define BIMG_CONFIG_PARSE_AVIF BIMG_CONFIG_PARSE_ENABLE
#endif // BIMG_CONFIG_PARSE_AVIF

/// BMP (Windows Bitmap) - uncompressed raster image format.
///
#ifndef BIMG_CONFIG_PARSE_BMP
#	define BIMG_CONFIG_PARSE_BMP (BIMG_CONFIG_PARSE_ENABLE && (BIMG_CONFIG_USE_WIC || BIMG_CONFIG_USE_STB_IMAGE) )
#endif // BIMG_CONFIG_PARSE_BMP

/// CUBE (Adobe .cube) - 3D color lookup table as text.
///
#ifndef BIMG_CONFIG_PARSE_CUBE
#	define BIMG_CONFIG_PARSE_CUBE BIMG_CONFIG_PARSE_ENABLE
#endif // BIMG_CONFIG_PARSE_CUBE

/// 3DL (Autodesk .3dl) - 3D color lookup table as text.
///
#ifndef BIMG_CONFIG_PARSE_3DL
#	define BIMG_CONFIG_PARSE_3DL BIMG_CONFIG_PARSE_ENABLE
#endif // BIMG_CONFIG_PARSE_3DL

/// CSP (cineSpace .csp) - color lookup table as text: a prelut, then a 1D or a 3D table.
/// `lutParse`'s.
///
#ifndef BIMG_CONFIG_PARSE_CSP
#	define BIMG_CONFIG_PARSE_CSP BIMG_CONFIG_PARSE_ENABLE
#endif // BIMG_CONFIG_PARSE_CSP

/// CLF (Academy/ASC Common LUT Format, SMPTE ST 2136-1) - a list of color operations as XML.
/// `lutParse`'s.
///
#ifndef BIMG_CONFIG_PARSE_CLF
#	define BIMG_CONFIG_PARSE_CLF BIMG_CONFIG_PARSE_ENABLE
#endif // BIMG_CONFIG_PARSE_CLF

/// EXR (OpenEXR) - high dynamic range image format by ILM.
///
#ifndef BIMG_CONFIG_PARSE_EXR
#	define BIMG_CONFIG_PARSE_EXR BIMG_CONFIG_PARSE_ENABLE
#endif // BIMG_CONFIG_PARSE_EXR

/// GIF (Graphics Interchange Format) - indexed-color image format with animation support.
///
#ifndef BIMG_CONFIG_PARSE_GIF
#	define BIMG_CONFIG_PARSE_GIF (BIMG_CONFIG_PARSE_ENABLE && (BIMG_CONFIG_USE_WIC || BIMG_CONFIG_USE_STB_IMAGE) )
#endif // BIMG_CONFIG_PARSE_GIF

/// HDR (Radiance RGBE) - high dynamic range image format.
///
#ifndef BIMG_CONFIG_PARSE_HDR
#	define BIMG_CONFIG_PARSE_HDR (BIMG_CONFIG_PARSE_ENABLE && BIMG_CONFIG_USE_STB_IMAGE)
#endif // BIMG_CONFIG_PARSE_HDR

/// HEIF (High Efficiency Image File Format) - image format based on HEVC.
///
#ifndef BIMG_CONFIG_PARSE_HEIF
#	define BIMG_CONFIG_PARSE_HEIF 0
#endif // BIMG_CONFIG_PARSE_HEIF

/// JPEG (Joint Photographic Experts Group) - lossy compressed image format.
///
#ifndef BIMG_CONFIG_PARSE_JPEG
#	define BIMG_CONFIG_PARSE_JPEG (BIMG_CONFIG_PARSE_ENABLE && (BIMG_CONFIG_USE_WIC || BIMG_CONFIG_USE_STB_IMAGE) )
#endif // BIMG_CONFIG_PARSE_JPEG

/// PFM (Portable Float Map) - 32-bit floating point RGB or grayscale image format.
///
#ifndef BIMG_CONFIG_PARSE_PFM
#	define BIMG_CONFIG_PARSE_PFM BIMG_CONFIG_PARSE_ENABLE
#endif // BIMG_CONFIG_PARSE_PFM

/// PIC (Softimage) - image format used by Softimage 3D tools.
///
#ifndef BIMG_CONFIG_PARSE_PIC
#	define BIMG_CONFIG_PARSE_PIC (BIMG_CONFIG_PARSE_ENABLE && BIMG_CONFIG_USE_STB_IMAGE)
#endif // BIMG_CONFIG_PARSE_PIC

/// PNG (Portable Network Graphics) - lossless compressed image format.
///
#ifndef BIMG_CONFIG_PARSE_PNG
#	define BIMG_CONFIG_PARSE_PNG BIMG_CONFIG_PARSE_ENABLE
#endif // BIMG_CONFIG_PARSE_PNG

/// PNM (Portable Any Map) - family of simple image formats (PBM, PGM, PPM).
///
#ifndef BIMG_CONFIG_PARSE_PNM
#	define BIMG_CONFIG_PARSE_PNM (BIMG_CONFIG_PARSE_ENABLE && BIMG_CONFIG_USE_STB_IMAGE)
#endif // BIMG_CONFIG_PARSE_PNM

/// PSD (Adobe Photoshop Document) - layered image format.
///
#ifndef BIMG_CONFIG_PARSE_PSD
#	define BIMG_CONFIG_PARSE_PSD (BIMG_CONFIG_PARSE_ENABLE && BIMG_CONFIG_USE_STB_IMAGE)
#endif // BIMG_CONFIG_PARSE_PSD

/// SVG (Scalable Vector Graphics) - vector image format, rasterized when parsed.
///
#ifndef BIMG_CONFIG_PARSE_SVG
#	define BIMG_CONFIG_PARSE_SVG BIMG_CONFIG_PARSE_ENABLE
#endif // BIMG_CONFIG_PARSE_SVG

/// TGA (Truevision TGA) - raster image format with optional RLE compression.
///
#ifndef BIMG_CONFIG_PARSE_TGA
#	define BIMG_CONFIG_PARSE_TGA (BIMG_CONFIG_PARSE_ENABLE && BIMG_CONFIG_USE_STB_IMAGE)
#endif // BIMG_CONFIG_PARSE_TGA

/// WebP - lossy and lossless image format by Google.
///
#ifndef BIMG_CONFIG_PARSE_WEBP
#	define BIMG_CONFIG_PARSE_WEBP BIMG_CONFIG_PARSE_ENABLE
#endif // BIMG_CONFIG_PARSE_WEBP

static_assert(!BIMG_CONFIG_PARSE_BMP  || BIMG_CONFIG_USE_WIC || BIMG_CONFIG_USE_STB_IMAGE, "BIMG_CONFIG_PARSE_BMP requires BIMG_CONFIG_USE_WIC or BIMG_CONFIG_USE_STB_IMAGE.");
static_assert(!BIMG_CONFIG_PARSE_GIF  || BIMG_CONFIG_USE_WIC || BIMG_CONFIG_USE_STB_IMAGE, "BIMG_CONFIG_PARSE_GIF requires BIMG_CONFIG_USE_WIC or BIMG_CONFIG_USE_STB_IMAGE.");
static_assert(!BIMG_CONFIG_PARSE_JPEG || BIMG_CONFIG_USE_WIC || BIMG_CONFIG_USE_STB_IMAGE, "BIMG_CONFIG_PARSE_JPEG requires BIMG_CONFIG_USE_WIC or BIMG_CONFIG_USE_STB_IMAGE.");
static_assert(!BIMG_CONFIG_PARSE_HDR  || BIMG_CONFIG_USE_STB_IMAGE, "BIMG_CONFIG_PARSE_HDR requires BIMG_CONFIG_USE_STB_IMAGE.");
static_assert(!BIMG_CONFIG_PARSE_PIC  || BIMG_CONFIG_USE_STB_IMAGE, "BIMG_CONFIG_PARSE_PIC requires BIMG_CONFIG_USE_STB_IMAGE.");
static_assert(!BIMG_CONFIG_PARSE_PNM  || BIMG_CONFIG_USE_STB_IMAGE, "BIMG_CONFIG_PARSE_PNM requires BIMG_CONFIG_USE_STB_IMAGE.");
static_assert(!BIMG_CONFIG_PARSE_PSD  || BIMG_CONFIG_USE_STB_IMAGE, "BIMG_CONFIG_PARSE_PSD requires BIMG_CONFIG_USE_STB_IMAGE.");
static_assert(!BIMG_CONFIG_PARSE_TGA  || BIMG_CONFIG_USE_STB_IMAGE, "BIMG_CONFIG_PARSE_TGA requires BIMG_CONFIG_USE_STB_IMAGE.");

#if BIMG_CONFIG_USE_STB_IMAGE && !(0                     \
	||  (BIMG_CONFIG_PARSE_BMP  && !BIMG_CONFIG_USE_WIC) \
	||  (BIMG_CONFIG_PARSE_GIF  && !BIMG_CONFIG_USE_WIC) \
	||  (BIMG_CONFIG_PARSE_JPEG && !BIMG_CONFIG_USE_WIC) \
	||   BIMG_CONFIG_PARSE_HDR                           \
	||   BIMG_CONFIG_PARSE_PIC                           \
	||   BIMG_CONFIG_PARSE_PNM                           \
	||   BIMG_CONFIG_PARSE_PSD                           \
	||   BIMG_CONFIG_PARSE_TGA                           \
	)
#	undef  BIMG_CONFIG_USE_STB_IMAGE
#	define BIMG_CONFIG_USE_STB_IMAGE 0
#endif // BIMG_CONFIG_USE_STB_IMAGE && !(...)

#endif // BIMG_CONFIG_H_HEADER_GUARD
