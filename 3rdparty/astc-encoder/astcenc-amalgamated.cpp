/* bimg: amalgamated astc-encoder sources (but astcenc_symbolic_physical.cpp: its read_bits() and write_bits() clash). */

#if defined(_MSC_VER)
#	pragma warning(push)
#	pragma warning(disable: 4244) // warning C4244: conversion, possible loss of data
#endif //

#include "source/astcenc_averages_and_directions.cpp"
#include "source/astcenc_block_sizes.cpp"
#include "source/astcenc_color_quantize.cpp"
#include "source/astcenc_color_unquantize.cpp"
#include "source/astcenc_compress_symbolic.cpp"
#include "source/astcenc_compute_variance.cpp"
#include "source/astcenc_decompress_symbolic.cpp"
#include "source/astcenc_diagnostic_trace.cpp"
#include "source/astcenc_entry.cpp"
#include "source/astcenc_find_best_partitioning.cpp"
#include "source/astcenc_ideal_endpoints_and_weights.cpp"
#include "source/astcenc_image.cpp"
#include "source/astcenc_integer_sequence.cpp"
#include "source/astcenc_mathlib.cpp"
#include "source/astcenc_mathlib_softfloat.cpp"
#include "source/astcenc_partition_tables.cpp"
#include "source/astcenc_percentile_tables.cpp"
#include "source/astcenc_pick_best_endpoint_format.cpp"
#include "source/astcenc_quantization.cpp"
#include "source/astcenc_weight_align.cpp"
#include "source/astcenc_weight_quant_xfer_tables.cpp"
