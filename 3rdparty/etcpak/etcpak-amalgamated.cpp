/* bimg: amalgamated etcpak sources. */

#if defined(_MSC_VER)
#	pragma warning(push)
#	pragma warning(disable: 4244) // warning C4244: conversion, possible loss of data
#	pragma warning(disable: 4456) // warning C4456: declaration hides previous local declaration
#	pragma warning(disable: 4701) // warning C4701: potentially uninitialized local variable used
#elif defined(__GNUC__) || defined(__clang__)
#	pragma GCC diagnostic push
#	pragma GCC diagnostic ignored "-Wparentheses"
#	pragma GCC diagnostic ignored "-Wreturn-type"
#	pragma GCC diagnostic ignored "-Wshadow"
#	pragma GCC diagnostic ignored "-Wsign-compare"

#	if !defined(__clang__)
#		pragma GCC diagnostic ignored "-Wmaybe-uninitialized"
#	endif //
#endif //

#include "Dither.cpp"
#include "ProcessRGB.cpp"
#include "Tables.cpp"
