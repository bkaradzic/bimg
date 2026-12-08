/*
 * Copyright 2011-2026 Branimir Karadzic. All rights reserved.
 * License: https://github.com/bkaradzic/bimg/blob/master/LICENSE
 */

#include "bimg_p.h"

#include <bimg/decode.h>
#include <bx/math.h>
#include <bx/scanner.h>
#include <bx/string.h>

namespace bimg
{
	static constexpr uint32_t kLutDataMax = 256u*256u*256u*3u + 4u*6u*kLut1dSizeMax;

	struct LutBuilder
	{
		explicit LutBuilder(bx::AllocatorI* _allocator)
			: m_allocator(_allocator)
			, m_data(NULL)
			, m_num(0)
			, m_capacity(0)
			, m_numSteps(0)
		{
		}

		~LutBuilder()
		{
			bx::free(m_allocator, m_data);
		}

		float* add(LutOp::Enum _op, uint32_t _style, uint32_t _size, uint32_t _count)
		{
			if (kLutStepsMax == m_numSteps
			||  kLutDataMax - m_num < _count)
			{
				return NULL;
			}

			if (m_capacity - m_num < _count)
			{
				const uint32_t capacity = bx::max<uint32_t>(m_num + _count, bx::min<uint32_t>(m_capacity*2, kLutDataMax) );
				float* data = (float*)bx::realloc(m_allocator, m_data, uint64_t(capacity)*sizeof(float) );

				if (NULL == data)
				{
					return NULL;
				}

				m_data     = data;
				m_capacity = capacity;
			}

			LutStep& step = m_steps[m_numSteps++];
			step.m_op     = _op;
			step.m_style  = _style;
			step.m_size   = _size;
			step.m_offset = m_num;
			m_num += _count;

			return &m_data[step.m_offset];
		}

		bx::AllocatorI* m_allocator;
		float*   m_data;
		uint32_t m_num;
		uint32_t m_capacity;
		LutStep  m_steps[kLutStepsMax];
		uint32_t m_numSteps;
	};

	static float lutLogBase(float _value, float _base)
	{
		return bx::log(bx::max(_value, bx::kFloatSmallest) )/bx::log(_base);
	}

	static float lutLogEval(uint32_t _style, const float* _params, float _value)
	{
		const float base      = _params[0];
		const float logSlope  = _params[1];
		const float logOffset = _params[2];
		const float linSlope  = _params[3];
		const float linOffset = _params[4];
		const float linBreak  = _params[5];
		const float linear    = _params[6];

		const float linearOffset = logSlope*lutLogBase(linSlope*linBreak + linOffset, base) + logOffset - linear*linBreak;

		switch (_style)
		{
		case LutLog::Log10:     return lutLogBase(_value, 10.0f);
		case LutLog::AntiLog10: return bx::pow(10.0f, _value);
		case LutLog::Log2:      return lutLogBase(_value, 2.0f);
		case LutLog::AntiLog2:  return bx::pow(2.0f, _value);

		case LutLog::CameraLinToLog:
			if (_value <= linBreak)
			{
				return linear*_value + linearOffset;
			}
			[[fallthrough]];

		case LutLog::LinToLog:
			return logSlope*lutLogBase(linSlope*_value + linOffset, base) + logOffset;

		case LutLog::CameraLogToLin:
			if (_value <= linear*linBreak + linearOffset)
			{
				return (_value - linearOffset)/linear;
			}
			[[fallthrough]];

		case LutLog::LogToLin:
			return (bx::pow(base, (_value - logOffset)/logSlope) - linOffset)/linSlope;

		default:
			break;
		}

		return _value;
	}

	static float lutExponentEval(uint32_t _style, float _power, float _offset, float _value)
	{
		const bool mon = LutExponent::MonCurveFwd <= _style
			&& 0.0f < _offset
			&& 1.0f < _power
			;

		if (!mon)
		{
			const bool  rev    = 0 != (_style & 1);
			const float power  = rev ? 1.0f/_power : _power;
			const uint32_t fwd = _style & ~1u;

			if (LutExponent::BasicFwd == fwd)
			{
				return bx::pow(bx::max(_value, 0.0f), power);
			}

			if (LutExponent::BasicPassThruFwd == fwd)
			{
				return 0.0f <= _value ? bx::pow(_value, power) : _value;
			}

			return bx::sign(_value)*bx::pow(bx::abs(_value), power); // mirrored
		}

		const bool  mirror = LutExponent::MonCurveMirrorFwd <= _style;
		const float mag    = mirror ? bx::abs(_value) : _value;
		const float sign   = mirror && 0.0f > _value ? -1.0f : 1.0f;

		const float knee  = _offset*_power/( (_power - 1.0f)*(1.0f + _offset) );
		const float slope = (_power - 1.0f)/_offset*bx::pow(knee, _power);

		if (0 == (_style & 1) )
		{
			const float xBreak = _offset/(_power - 1.0f);
			return sign*(mag >= xBreak ? bx::pow( (mag + _offset)/(1.0f + _offset), _power) : mag*slope);
		}

		const float yBreak = bx::pow(knee, _power);
		return sign*(mag >= yBreak ? (1.0f + _offset)*bx::pow(mag, 1.0f/_power) - _offset : mag/slope);
	}

	static void lutCdlEval(uint32_t _style, const float* _params, float* _rgb)
	{
		const float* slope  = &_params[0];
		const float* offset = &_params[3];
		const float* power  = &_params[6];
		const float  sat    = _params[9];

		const bool rev   = LutCdl::Rev == _style || LutCdl::RevNoClamp == _style;
		const bool clamp = LutCdl::Fwd == _style || LutCdl::Rev        == _style;

		const auto saturate = [&](float _sat)
		{
			const float luma = 0.2126f*_rgb[0] + 0.7152f*_rgb[1] + 0.0722f*_rgb[2];

			for (uint32_t ii = 0; ii < 3; ++ii)
			{
				_rgb[ii] = luma + _sat*(_rgb[ii] - luma);
				_rgb[ii] = clamp ? bx::clamp(_rgb[ii], 0.0f, 1.0f) : _rgb[ii];
			}
		};

		if (!rev)
		{
			for (uint32_t ii = 0; ii < 3; ++ii)
			{
				float value = _rgb[ii]*slope[ii] + offset[ii];
				value = clamp ? bx::clamp(value, 0.0f, 1.0f) : value;
				_rgb[ii] = 0.0f <= value ? bx::pow(value, power[ii]) : value;
			}

			saturate(sat);
			return;
		}

		for (uint32_t ii = 0; ii < 3; ++ii)
		{
			_rgb[ii] = clamp ? bx::clamp(_rgb[ii], 0.0f, 1.0f) : _rgb[ii];
		}

		saturate(1.0f/sat);

		for (uint32_t ii = 0; ii < 3; ++ii)
		{
			float value = 0.0f <= _rgb[ii] ? bx::pow(_rgb[ii], 1.0f/power[ii]) : _rgb[ii];
			value = (value - offset[ii])/slope[ii];
			_rgb[ii] = clamp ? bx::clamp(value, 0.0f, 1.0f) : value;
		}
	}

	static float lutRangeEval(uint32_t _style, const float* _params, float _value)
	{
		const bool min   = 0 != (_style & LutRange::Min);
		const bool max   = 0 != (_style & LutRange::Max);
		const bool clamp = 0 == (_style & LutRange::NoClamp);

		float value = _value;

		if (min
		&&  max)
		{
			const float scale = (_params[3] - _params[2])/(_params[1] - _params[0]);
			value = (_value - _params[0])*scale + _params[2];
		}

		if (clamp)
		{
			value = min ? bx::max(value, _params[2]) : value;
			value = max ? bx::min(value, _params[3]) : value;
		}

		return value;
	}

	static float lut1dEval(const float* _in, const float* _out, uint32_t _size, float _value)
	{
		if (!(_value > _in[0]) )
		{
			return _out[0];
		}

		if (_value >= _in[_size - 1])
		{
			return _out[_size - 1];
		}

		uint32_t lo = 0;
		uint32_t hi = _size - 1;

		while (1 < hi - lo)
		{
			const uint32_t mid = (lo + hi)/2;

			if (_in[mid] <= _value)
			{
				lo = mid;
			}
			else
			{
				hi = mid;
			}
		}

		const float width = _in[hi] - _in[lo];
		return 0.0f < width
			? bx::lerp(_out[lo], _out[hi], (_value - _in[lo])/width)
			: _out[hi]
			;
	}

	static void lut3dEval(const float* _table, uint32_t _size, float* _rgb)
	{
		uint32_t cell[3];
		float    frac[3];

		for (uint32_t ii = 0; ii < 3; ++ii)
		{
			const float value = bx::isNan(_rgb[ii]) ? 0.0f : bx::clamp(_rgb[ii], 0.0f, 1.0f);
			const float pos   = value*float(_size - 1);
			cell[ii] = bx::min(uint32_t(pos), _size - 2);
			frac[ii] = pos - float(cell[ii]);
		}

		const uint32_t sr = 3;
		const uint32_t sg = _size*3;
		const uint32_t sb = _size*_size*3;
		const float* c000 = &_table[( (uint64_t(cell[2])*_size + cell[1])*_size + cell[0])*3];
		const float* c111 = c000 + sr + sg + sb;

		const float fr = frac[0];
		const float fg = frac[1];
		const float fb = frac[2];

		const float* c1;
		const float* c2;
		float w0, w1, w2, w3;

		if (fr > fg)
		{
			if (fg > fb)      { c1 = c000 + sr; c2 = c000 + sr + sg; w0 = 1.0f - fr; w1 = fr - fg; w2 = fg - fb; w3 = fb; }
			else if (fr > fb) { c1 = c000 + sr; c2 = c000 + sr + sb; w0 = 1.0f - fr; w1 = fr - fb; w2 = fb - fg; w3 = fg; }
			else              { c1 = c000 + sb; c2 = c000 + sr + sb; w0 = 1.0f - fb; w1 = fb - fr; w2 = fr - fg; w3 = fg; }
		}
		else
		{
			if (fb > fg)      { c1 = c000 + sb; c2 = c000 + sg + sb; w0 = 1.0f - fb; w1 = fb - fg; w2 = fg - fr; w3 = fr; }
			else if (fb > fr) { c1 = c000 + sg; c2 = c000 + sg + sb; w0 = 1.0f - fg; w1 = fg - fb; w2 = fb - fr; w3 = fr; }
			else              { c1 = c000 + sg; c2 = c000 + sr + sg; w0 = 1.0f - fg; w1 = fg - fr; w2 = fr - fb; w3 = fb; }
		}

		for (uint32_t ii = 0; ii < 3; ++ii)
		{
			_rgb[ii] = w0*c000[ii] + w1*c1[ii] + w2*c2[ii] + w3*c111[ii];
		}
	}

	static void lutStepEval(const LutStep& _step, const float* _data, float* _rgb)
	{
		const float* params = &_data[_step.m_offset];

		switch (_step.m_op)
		{
		case LutOp::Lut1D:
			for (uint32_t ii = 0; ii < 3; ++ii)
			{
				_rgb[ii] = lut1dEval(&params[ii*_step.m_size], &params[(3 + ii)*_step.m_size], _step.m_size, _rgb[ii]);
			}
			break;

		case LutOp::Lut3D:
			lut3dEval(params, _step.m_size, _rgb);
			break;

		case LutOp::Matrix:
			{
				const float rgb[3] = { _rgb[0], _rgb[1], _rgb[2] };

				for (uint32_t ii = 0; ii < 3; ++ii)
				{
					const float* row = &params[ii*4];
					_rgb[ii] = row[0]*rgb[0] + row[1]*rgb[1] + row[2]*rgb[2] + row[3];
				}
			}
			break;

		case LutOp::Range:
			for (uint32_t ii = 0; ii < 3; ++ii)
			{
				_rgb[ii] = lutRangeEval(_step.m_style, params, _rgb[ii]);
			}
			break;

		case LutOp::Log:
			for (uint32_t ii = 0; ii < 3; ++ii)
			{
				_rgb[ii] = lutLogEval(_step.m_style, &params[ii*7], _rgb[ii]);
			}
			break;

		case LutOp::Exponent:
			for (uint32_t ii = 0; ii < 3; ++ii)
			{
				_rgb[ii] = lutExponentEval(_step.m_style, params[ii*2], params[ii*2 + 1], _rgb[ii]);
			}
			break;

		case LutOp::Cdl:
			lutCdlEval(_step.m_style, params, _rgb);
			break;

		default:
			break;
		}
	}

	void lutEval(float* _out, const LutContainer& _lut, const float* _rgb)
	{
		float rgb[3] = { _rgb[0], _rgb[1], _rgb[2] };

		for (uint32_t ii = 0; ii < _lut.m_numSteps; ++ii)
		{
			lutStepEval(_lut.m_steps[ii], _lut.m_data, rgb);
		}

		_out[0] = rgb[0];
		_out[1] = rgb[1];
		_out[2] = rgb[2];
	}

	static void lutDomain(LutContainer& _lut)
	{
		for (uint32_t ii = 0; ii < 3; ++ii)
		{
			_lut.m_domainMin[ii] = 0.0f;
			_lut.m_domainMax[ii] = 1.0f;
		}

		uint32_t table = 0;

		for (; table < _lut.m_numSteps; ++table)
		{
			const LutOp::Enum op = _lut.m_steps[table].m_op;

			if (LutOp::Lut1D == op
			||  LutOp::Lut3D == op)
			{
				break;
			}
		}

		if (table == _lut.m_numSteps)
		{
			return;
		}

		float lo[3] = { 0.0f, 0.0f, 0.0f };
		float hi[3] = { 1.0f, 1.0f, 1.0f };

		if (LutOp::Lut1D == _lut.m_steps[table].m_op)
		{
			const LutStep& step = _lut.m_steps[table];

			for (uint32_t ii = 0; ii < 3; ++ii)
			{
				lo[ii] = _lut.m_data[step.m_offset + ii*step.m_size];
				hi[ii] = _lut.m_data[step.m_offset + (ii + 1)*step.m_size - 1];
			}
		}

		for (uint32_t ii = table; 0 < ii; --ii)
		{
			const LutStep& step   = _lut.m_steps[ii - 1];
			const float*   params = &_lut.m_data[step.m_offset];

			for (uint32_t cc = 0; cc < 3; ++cc)
			{
				switch (step.m_op)
				{
				case LutOp::Matrix:
					{
						const float* row = &params[cc*4];
						const float  mix = bx::abs(row[(cc + 1)%3]) + bx::abs(row[(cc + 2)%3]);

						if (1e-6f < mix
						||  0.0f == row[cc])
						{
							return;
						}

						lo[cc] = (lo[cc] - row[3])/row[cc];
						hi[cc] = (hi[cc] - row[3])/row[cc];
					}
					break;

				case LutOp::Range:
					if ( (LutRange::Min | LutRange::Max) == (step.m_style & (LutRange::Min | LutRange::Max) )
					&&  params[3] != params[2])
					{
						const float scale = (params[1] - params[0])/(params[3] - params[2]);
						lo[cc] = (lo[cc] - params[2])*scale + params[0];
						hi[cc] = (hi[cc] - params[2])*scale + params[0];
					}
					break;

				case LutOp::Log:
					lo[cc] = lutLogEval(step.m_style ^ 1, &params[cc*7], lo[cc]);
					hi[cc] = lutLogEval(step.m_style ^ 1, &params[cc*7], hi[cc]);
					break;

				case LutOp::Exponent:
					lo[cc] = lutExponentEval(step.m_style ^ 1, params[cc*2], params[cc*2 + 1], lo[cc]);
					hi[cc] = lutExponentEval(step.m_style ^ 1, params[cc*2], params[cc*2 + 1], hi[cc]);
					break;

				default:
					return;
				}
			}
		}

		for (uint32_t ii = 0; ii < 3; ++ii)
		{
			if (!bx::isFinite(lo[ii])
			||  !bx::isFinite(hi[ii])
			||  lo[ii] == hi[ii])
			{
				return;
			}
		}

		for (uint32_t ii = 0; ii < 3; ++ii)
		{
			_lut.m_domainMin[ii] = bx::min(lo[ii], hi[ii]);
			_lut.m_domainMax[ii] = bx::max(lo[ii], hi[ii]);
		}
	}

	static LutContainer* lutFinish(LutBuilder& _builder, LutFormat::Enum _format, bx::Error* _err)
	{
		LutContainer* lut = (LutContainer*)bx::alloc(_builder.m_allocator, sizeof(LutContainer) );

		if (NULL == lut)
		{
			BX_ERROR_SET(_err, BIMG_ERROR, "LUT: Out of memory.");
			return NULL;
		}

		lut->m_allocator = _builder.m_allocator;
		lut->m_data      = _builder.m_data;
		lut->m_numData   = _builder.m_num;
		lut->m_numSteps  = _builder.m_numSteps;
		lut->m_format    = _format;
		bx::memCopy(lut->m_steps, _builder.m_steps, sizeof(lut->m_steps) );

		_builder.m_data     = NULL;
		_builder.m_num      = 0;
		_builder.m_capacity = 0;

		lutDomain(*lut);

		return lut;
	}

	void lutFree(LutContainer* _lut)
	{
		if (NULL != _lut)
		{
			bx::AllocatorI* allocator = _lut->m_allocator;
			bx::free(allocator, _lut->m_data);
			bx::free(allocator, _lut);
		}
	}

	static bx::StringView lutText(const void* _data, uint32_t _size)
	{
		const char* text = (const char*)_data;

		if (3 <= _size
		&&  0 == bx::memCmp(text, "\xef\xbb\xbf", 3) )
		{
			return bx::StringView(text + 3, int32_t(_size - 3) );
		}

		return bx::StringView(text, int32_t(_size) );
	}

	struct LutWords
	{
		explicit LutWords(const bx::StringView& _text)
			: m_ptr(_text.getPtr() )
			, m_term(_text.getTerm() )
		{
		}

		bool next(bx::StringView& _out)
		{
			for (; m_ptr != m_term && bx::isSpace(*m_ptr); ++m_ptr)
			{
			}

			const char* start = m_ptr;

			for (; m_ptr != m_term && !bx::isSpace(*m_ptr); ++m_ptr)
			{
			}

			_out = bx::StringView(start, m_ptr);
			return start != m_ptr;
		}

		bool next(float& _out)
		{
			return nextAny(_out) && !bx::isNan(_out);
		}

		bool nextAny(float& _out)
		{
			bx::StringView word;
			return next(word) && bx::fromString(&_out, word);
		}

		bool next(uint32_t& _out)
		{
			bx::StringView word;
			int32_t value = 0;

			if (!next(word)
			||  !bx::fromString(&value, word)
			||  0 > value)
			{
				return false;
			}

			_out = uint32_t(value);
			return true;
		}

		const char* m_ptr;
		const char* m_term;
	};

	static uint32_t lutLineWords(bx::StringView* _out, uint32_t _max, const bx::StringView& _line)
	{
		LutWords words(_line);
		bx::StringView word;
		uint32_t num = 0;

		while (words.next(word) )
		{
			if (num == _max)
			{
				return _max + 1;
			}

			_out[num++] = word;
		}

		return num;
	}

	static bool lutAddDomain(LutBuilder& _builder, const float* _min, const float* _max)
	{
		if (0.0f == _min[0] && 0.0f == _min[1] && 0.0f == _min[2]
		&&  1.0f == _max[0] && 1.0f == _max[1] && 1.0f == _max[2])
		{
			return true;
		}

		float* matrix = _builder.add(LutOp::Matrix, 0, 0, 12);

		if (NULL == matrix)
		{
			return false;
		}

		bx::memSet(matrix, 0, 12*sizeof(float) );

		for (uint32_t ii = 0; ii < 3; ++ii)
		{
			const float scale = 1.0f/(_max[ii] - _min[ii]);
			matrix[ii*4 + ii] = scale;
			matrix[ii*4 + 3]  = -_min[ii]*scale;
		}

		return true;
	}

	static const char* s_cubeKeywords[] =
	{
		"TITLE",
		"DOMAIN_MIN",
		"DOMAIN_MAX",
		"LUT_1D_SIZE",
		"LUT_3D_SIZE",
		"LUT_1D_INPUT_RANGE",
		"LUT_3D_INPUT_RANGE",
	};

	static bool cubeIsKeyword(const bx::StringView& _word)
	{
		for (uint32_t ii = 0; ii < BX_COUNTOF(s_cubeKeywords); ++ii)
		{
			if (0 == bx::strCmp(_word, s_cubeKeywords[ii]) )
			{
				return true;
			}
		}

		return false;
	}

	static bool cubeIsLut(const bx::StringView& _text)
	{
		bx::LineReader reader(_text);

		while (!reader.isDone() )
		{
			const bx::StringView line = bx::strTrimSpace(reader.next() );

			if (line.isEmpty()
			||  '#' == line.getPtr()[0])
			{
				continue;
			}

			bx::StringView word;
			lutLineWords(&word, 1, line);
			return cubeIsKeyword(word);
		}

		return false;
	}

	static LutContainer* cubeParse(bx::AllocatorI* _allocator, const bx::StringView& _text, bx::Error* _err)
	{
#if BIMG_CONFIG_PARSE_CUBE
		uint32_t size1d = 0;
		uint32_t size3d = 0;
		float domainMin[3] = { 0.0f, 0.0f, 0.0f };
		float domainMax[3] = { 1.0f, 1.0f, 1.0f };
		float range1d[2]   = { 0.0f, 1.0f };
		float range3d[2]   = { 0.0f, 1.0f };
		bool  hasRange1d   = false;
		bool  hasRange3d   = false;

		bx::LineReader reader(_text);
		bx::StringView values(_text.getTerm(), _text.getTerm() );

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
			const uint32_t num = lutLineWords(words, BX_COUNTOF(words), line);

			if (!cubeIsKeyword(words[0]) )
			{
				values = bx::StringView(raw.getPtr(), _text.getTerm() );
				break;
			}

			const bool is1d = 0 == bx::strCmp(words[0], "LUT_1D_SIZE");
			const bool is3d = 0 == bx::strCmp(words[0], "LUT_3D_SIZE");

			if (is1d
			||  is3d)
			{
				int32_t value = 0;
				uint32_t& size = is1d ? size1d : size3d;

				if (2 != num
				||  !bx::fromString(&value, words[1])
				||  2 > value
				||  int32_t(is1d ? kLut1dSizeMax : kCubeLutSizeMax) < value
				||  0 != size)
				{
					BX_ERROR_SET(_err, BIMG_ERROR, "CUBE: A size isn't 2 to 256 (a 1D LUT's: to 65536), or there are two.");
					return NULL;
				}

				size = uint32_t(value);
				continue;
			}

			const bool min   = 0 == bx::strCmp(words[0], "DOMAIN_MIN");
			const bool max   = 0 == bx::strCmp(words[0], "DOMAIN_MAX");
			const bool in1d  = 0 == bx::strCmp(words[0], "LUT_1D_INPUT_RANGE");
			const bool in3d  = 0 == bx::strCmp(words[0], "LUT_3D_INPUT_RANGE");

			if (min
			||  max
			||  in1d
			||  in3d)
			{
				const uint32_t count = min || max ? 3 : 2;
				float* out = min ? domainMin : max ? domainMax : in1d ? range1d : range3d;

				if (1 + count != num)
				{
					BX_ERROR_SET(_err, BIMG_ERROR, "CUBE: A domain isn't three numbers, or a range two.");
					return NULL;
				}

				for (uint32_t ii = 0; ii < count; ++ii)
				{
					if (!bx::fromString(&out[ii], words[1 + ii])
					||  !bx::isFinite(out[ii]) )
					{
						BX_ERROR_SET(_err, BIMG_ERROR, "CUBE: A domain's value isn't a number.");
						return NULL;
					}
				}

				hasRange1d = hasRange1d || in1d;
				hasRange3d = hasRange3d || in3d;
			}
		}

		if (0 == size1d
		&&  0 == size3d)
		{
			BX_ERROR_SET(_err, BIMG_ERROR, "CUBE: No LUT_1D_SIZE or LUT_3D_SIZE before its values.");
			return NULL;
		}

		float min1d[3], max1d[3], min3d[3], max3d[3];

		for (uint32_t ii = 0; ii < 3; ++ii)
		{
			min1d[ii] = hasRange1d ? range1d[0] : domainMin[ii];
			max1d[ii] = hasRange1d ? range1d[1] : domainMax[ii];
			min3d[ii] = hasRange3d ? range3d[0] : 0 != size1d ? 0.0f : domainMin[ii];
			max3d[ii] = hasRange3d ? range3d[1] : 0 != size1d ? 1.0f : domainMax[ii];

			if (!(min1d[ii] < max1d[ii])
			||  !(min3d[ii] < max3d[ii]) )
			{
				BX_ERROR_SET(_err, BIMG_ERROR, "CUBE: A domain's least isn't under its most.");
				return NULL;
			}
		}

		LutBuilder builder(_allocator);
		LutWords words(values);
		bool room = true;

		const auto triple = [&](float* _rgb)
		{
			for (uint32_t ii = 0; ii < 3; ++ii)
			{
				bx::StringView word;

				for (;;)
				{
					if (!words.next(word) )
					{
						return false;
					}

					if ('#' != word.getPtr()[0])
					{
						break;
					}

					for (; words.m_ptr != words.m_term && '\n' != *words.m_ptr; ++words.m_ptr)
					{
					}
				}

				if (!bx::fromString(&_rgb[ii], word)
				||  bx::isNan(_rgb[ii]) )
				{
					return false;
				}
			}

			return true;
		};

		if (0 != size1d)
		{
			float* data = builder.add(LutOp::Lut1D, 0, size1d, size1d*6);
			room = NULL != data;

			for (uint32_t ii = 0; ii < size1d && room; ++ii)
			{
				float rgb[3];

				if (!triple(rgb) )
				{
					BX_ERROR_SET(_err, BIMG_ERROR, "CUBE: Not LUT_1D_SIZE lines of three numbers.");
					return NULL;
				}

				for (uint32_t cc = 0; cc < 3; ++cc)
				{
					data[cc*size1d + ii]       = bx::lerp(min1d[cc], max1d[cc], float(ii)/float(size1d - 1) );
					data[(3 + cc)*size1d + ii] = rgb[cc];
				}
			}
		}

		if (0 != size3d
		&&  room)
		{
			const uint32_t total = size3d*size3d*size3d;
			room = lutAddDomain(builder, min3d, max3d);
			float* data = room ? builder.add(LutOp::Lut3D, 0, size3d, total*3) : NULL;
			room = NULL != data;

			for (uint32_t ii = 0; ii < total && room; ++ii)
			{
				if (!triple(&data[uint64_t(ii)*3]) )
				{
					BX_ERROR_SET(_err, BIMG_ERROR, "CUBE: Not LUT_3D_SIZE cubed lines of three numbers.");
					return NULL;
				}
			}
		}

		if (!room)
		{
			BX_ERROR_SET(_err, BIMG_ERROR, "CUBE: Out of memory.");
			return NULL;
		}

		float rest[3];

		if (triple(rest) )
		{
			BX_ERROR_SET(_err, BIMG_ERROR, "CUBE: More values than its sizes say.");
			return NULL;
		}

		return lutFinish(builder, LutFormat::Cube, _err);
#else
		BX_UNUSED(_allocator, _text);
		BX_ERROR_SET(_err, BIMG_ERROR, "CUBE parsing is disabled (BIMG_CONFIG_PARSE_CUBE).");
		return NULL;
#endif // BIMG_CONFIG_PARSE_CUBE
	}

	static constexpr uint32_t kLut3dlNumbers = kCubeLutSizeMax;

	static uint32_t lut3dlLine(const bx::StringView& _line, uint32_t* _out, bool& _outMesh, bool& _outBad)
	{
		_outMesh = false;
		_outBad  = false;

		LutWords words(_line);
		bx::StringView word;
		uint32_t num = 0;

		while (words.next(word) )
		{
			if (0 == num
			&&  !_outMesh)
			{
				if ('#' == word.getPtr()[0]
				||  '<' == word.getPtr()[0])
				{
					return 0;
				}

				if (0 == bx::strCmpI(word, "Mesh") )
				{
					_outMesh = true;
					continue;
				}
			}

			uint32_t value = 0;

			for (const char* ptr = word.getPtr(); ptr != word.getTerm(); ++ptr)
			{
				if (!bx::isNumeric(*ptr) )
				{
					_outBad  = 0 != num;
					_outMesh = false;
					return 0;
				}

				value = bx::min<uint32_t>(value*10 + uint32_t(*ptr - '0'), UINT16_MAX + 1);
			}

			if (UINT16_MAX < value
			||  kLut3dlNumbers == num)
			{
				_outBad = true;
				return 0;
			}

			_out[num++] = value;
		}

		return num;
	}

	static bool lut3dlIsLevels(const uint32_t* _numbers, uint32_t _num)
	{
		for (uint32_t ii = 1; ii < _num; ++ii)
		{
			if (_numbers[ii] <= _numbers[ii - 1])
			{
				return false;
			}
		}

		return 2 <= _num;
	}

	static bool lut3dlIsLut(const bx::StringView& _text)
	{
		bx::LineReader reader(_text);
		uint32_t numbers[kLut3dlNumbers];

		while (!reader.isDone() )
		{
			bool mesh = false;
			bool bad  = false;
			const uint32_t num = lut3dlLine(reader.next(), numbers, mesh, bad);

			if (bad)
			{
				return false;
			}

			if (mesh)
			{
				return 2 == num;
			}

			if (0 != num)
			{
				return lut3dlIsLevels(numbers, num);
			}
		}

		return false;
	}

	static LutContainer* lut3dlParse(bx::AllocatorI* _allocator, const bx::StringView& _text, bx::Error* _err)
	{
#if BIMG_CONFIG_PARSE_3DL
		uint32_t levels[kLut3dlNumbers];
		uint32_t numbers[kLut3dlNumbers];
		uint32_t numLevels = 0;
		uint32_t bits  = 0;
		uint32_t most  = 0;
		uint32_t count = 0;
		bx::StringView values(_text.getTerm(), _text.getTerm() );

		{
			bx::LineReader reader(_text);

			while (!reader.isDone() )
			{
				const bx::StringView raw = reader.next();
				bool mesh = false;
				bool bad  = false;
				const uint32_t num = lut3dlLine(raw, numbers, mesh, bad);

				if (bad)
				{
					BX_ERROR_SET(_err, BIMG_ERROR, "3DL: A value isn't an integer 0 to 65535.");
					return NULL;
				}

				if (mesh)
				{
					bits = 2 == num ? numbers[1] : 0;
					continue;
				}

				if (0 == num)
				{
					continue;
				}

				if (0 == numLevels)
				{
					if (!lut3dlIsLevels(numbers, num) )
					{
						BX_ERROR_SET(_err, BIMG_ERROR, "3DL: No line of the input's levels before its values.");
						return NULL;
					}

					numLevels = num;
					bx::memCopy(levels, numbers, num*sizeof(uint32_t) );
					values = bx::StringView(raw.getTerm(), _text.getTerm() );
					continue;
				}

				if (3 != num)
				{
					BX_ERROR_SET(_err, BIMG_ERROR, "3DL: Not three values on a line.");
					return NULL;
				}

				most = bx::max(most, numbers[0], numbers[1], numbers[2]);
				++count;
			}
		}

		if (0 == numLevels)
		{
			BX_ERROR_SET(_err, BIMG_ERROR, "3DL: No line of the input's levels.");
			return NULL;
		}

		uint32_t size = 2;

		for (; size < kCubeLutSizeMax && size*size*size < count; ++size)
		{
		}

		if (size*size*size != count
		||  size != numLevels)
		{
			BX_ERROR_SET(_err, BIMG_ERROR, "3DL: Its values aren't a cube of its levels a side (2 to 256).");
			return NULL;
		}

		const bool said = 8 <= bits && 16 >= bits && most <= (1u << bits) - 1;

		if (!said)
		{
			for (bits = 8; bits < 16 && most > (1u << bits) - 1; bits += 2)
			{
			}
		}

		const float scale = 1.0f/float( (1u << bits) - 1);

		const float last = float(levels[numLevels - 1]);
		const float step = last/float(numLevels - 1);
		bool even = true;

		for (uint32_t ii = 0; ii < numLevels; ++ii)
		{
			even = even && bx::abs(float(levels[ii]) - float(ii)*step) <= step*0.25f;
		}

		LutBuilder builder(_allocator);

		if (!even)
		{
			float* shaper = builder.add(LutOp::Lut1D, 0, size, size*6);

			if (NULL == shaper)
			{
				BX_ERROR_SET(_err, BIMG_ERROR, "3DL: Out of memory.");
				return NULL;
			}

			for (uint32_t cc = 0; cc < 3; ++cc)
			{
				for (uint32_t ii = 0; ii < size; ++ii)
				{
					shaper[cc*size + ii]       = float(levels[ii])/last;
					shaper[(3 + cc)*size + ii] = float(ii)/float(size - 1);
				}
			}
		}

		float* data = builder.add(LutOp::Lut3D, 0, size, count*3);

		if (NULL == data)
		{
			BX_ERROR_SET(_err, BIMG_ERROR, "3DL: Out of memory.");
			return NULL;
		}

		bx::LineReader reader(values);
		uint32_t index = 0;

		while (!reader.isDone() )
		{
			bool mesh = false;
			bool bad  = false;

			if (3 != lut3dlLine(reader.next(), numbers, mesh, bad)
			||  mesh)
			{
				continue;
			}

			const uint32_t rr = index/(size*size);
			const uint32_t gg = index/size%size;
			const uint32_t bb = index%size;
			float* dst = &data[(rr + uint64_t(gg)*size + uint64_t(bb)*size*size)*3];
			dst[0] = float(numbers[0])*scale;
			dst[1] = float(numbers[1])*scale;
			dst[2] = float(numbers[2])*scale;
			++index;
		}

		return lutFinish(builder, LutFormat::Lut3dl, _err);
#else
		BX_UNUSED(_allocator, _text);
		BX_ERROR_SET(_err, BIMG_ERROR, "3DL parsing is disabled (BIMG_CONFIG_PARSE_3DL).");
		return NULL;
#endif // BIMG_CONFIG_PARSE_3DL
	}

	static bool cspIsLut(const bx::StringView& _text)
	{
		LutWords words(_text);
		bx::StringView word;
		return words.next(word) && 0 == bx::strCmpI(word, "CSPLUTV100");
	}

	static LutContainer* cspParse(bx::AllocatorI* _allocator, const bx::StringView& _text, bx::Error* _err)
	{
#if BIMG_CONFIG_PARSE_CSP
		bx::StringView head = _text;
		bx::StringView tail(_text.getTerm(), _text.getTerm() );

		{
			bx::LineReader reader(_text);
			bool inside = false;

			while (!reader.isDone() )
			{
				const bx::StringView raw  = reader.next();
				const bx::StringView line = bx::strTrimSpace(raw);

				if (!inside
				&&  0 == bx::strCmpI(line, "BEGIN METADATA") )
				{
					head   = bx::StringView(_text.getPtr(), raw.getPtr() );
					inside = true;
				}
				else if (inside
				     &&  0 == bx::strCmpI(line, "END METADATA") )
				{
					tail   = bx::StringView(raw.getTerm(), _text.getTerm() );
					inside = false;
					break;
				}
			}

			if (inside)
			{
				BX_ERROR_SET(_err, BIMG_ERROR, "CSP: Its metadata has no end.");
				return NULL;
			}
		}

		LutWords words(head);
		bx::StringView word;

		const auto next = [&](bx::StringView& _out)
		{
			if (words.next(_out) )
			{
				return true;
			}

			if (words.m_term != tail.getTerm() )
			{
				words = LutWords(tail);
				return words.next(_out);
			}

			return false;
		};

		const auto nextFloat = [&](float& _out)
		{
			bx::StringView text;
			return next(text) && bx::fromString(&_out, text) && bx::isFinite(_out);
		};

		const auto nextUint = [&](uint32_t& _out)
		{
			bx::StringView text;
			int32_t value = 0;

			if (!next(text)
			||  !bx::fromString(&value, text)
			||  0 > value)
			{
				return false;
			}

			_out = uint32_t(value);
			return true;
		};

		next(word); // CSPLUTV100

		if (!next(word) )
		{
			BX_ERROR_SET(_err, BIMG_ERROR, "CSP: Neither 1D nor 3D.");
			return NULL;
		}

		const bool is1d = 0 == bx::strCmpI(word, "1D");
		const bool is3d = 0 == bx::strCmpI(word, "3D");

		if (!is1d
		&&  !is3d)
		{
			BX_ERROR_SET(_err, BIMG_ERROR, "CSP: Neither 1D nor 3D.");
			return NULL;
		}

		constexpr uint32_t kPrelutMax = 4096;
		LutBuilder builder(_allocator);
		float domainMin[3] = { 0.0f, 0.0f, 0.0f };
		float domainMax[3] = { 1.0f, 1.0f, 1.0f };

		{
			const LutWords start = words;
			uint32_t counts[3];
			uint32_t size = 0;

			for (uint32_t cc = 0; cc < 3; ++cc)
			{
				if (!nextUint(counts[cc])
				||  2 > counts[cc]
				||  kPrelutMax < counts[cc])
				{
					BX_ERROR_SET(_err, BIMG_ERROR, "CSP: A prelut isn't 2 to 4096 points.");
					return NULL;
				}

				size = bx::max(size, counts[cc]);

				for (uint32_t ii = 0; ii < counts[cc]*2; ++ii)
				{
					float value;

					if (!nextFloat(value) )
					{
						BX_ERROR_SET(_err, BIMG_ERROR, "CSP: A prelut's value isn't a number.");
						return NULL;
					}
				}
			}

			words = start;

			float* shaper = builder.add(LutOp::Lut1D, 0, size, size*6);

			if (NULL == shaper)
			{
				BX_ERROR_SET(_err, BIMG_ERROR, "CSP: Out of memory.");
				return NULL;
			}

			bool same = true;

			for (uint32_t cc = 0; cc < 3; ++cc)
			{
				uint32_t count = 0;
				nextUint(count);
				float* in  = &shaper[cc*size];
				float* out = &shaper[(3 + cc)*size];

				for (uint32_t ii = 0; ii < count; ++ii)
				{
					nextFloat(in[ii]);
				}

				for (uint32_t ii = 0; ii < count; ++ii)
				{
					nextFloat(out[ii]);
				}

				for (uint32_t ii = 1; ii < count; ++ii)
				{
					if (in[ii] <= in[ii - 1])
					{
						BX_ERROR_SET(_err, BIMG_ERROR, "CSP: A prelut's inputs aren't rising.");
						return NULL;
					}
				}

				for (uint32_t ii = count; ii < size; ++ii)
				{
					in[ii]  = in[count - 1];
					out[ii] = out[count - 1];
				}

				for (uint32_t ii = 0; ii < count; ++ii)
				{
					same = same && in[ii] == out[ii];
				}

				domainMin[cc] = in[0];
				domainMax[cc] = in[count - 1];
			}

			if (same
			&&  0.0f == domainMin[0] && 0.0f == domainMin[1] && 0.0f == domainMin[2]
			&&  1.0f == domainMax[0] && 1.0f == domainMax[1] && 1.0f == domainMax[2])
			{
				builder.m_numSteps = 0;
				builder.m_num      = 0;
			}
		}

		if (is1d)
		{
			uint32_t size = 0;

			if (!nextUint(size)
			||  2 > size
			||  kLut1dSizeMax < size)
			{
				BX_ERROR_SET(_err, BIMG_ERROR, "CSP: Its 1D table isn't 2 to 65536 points.");
				return NULL;
			}

			float* data = builder.add(LutOp::Lut1D, 0, size, size*6);

			if (NULL == data)
			{
				BX_ERROR_SET(_err, BIMG_ERROR, "CSP: Out of memory.");
				return NULL;
			}

			for (uint32_t ii = 0; ii < size; ++ii)
			{
				for (uint32_t cc = 0; cc < 3; ++cc)
				{
					data[cc*size + ii] = float(ii)/float(size - 1);

					if (!nextFloat(data[(3 + cc)*size + ii]) )
					{
						BX_ERROR_SET(_err, BIMG_ERROR, "CSP: Not as many lines of three numbers as its table's size.");
						return NULL;
					}
				}
			}
		}
		else
		{
			uint32_t sizes[3] = {};

			if (!nextUint(sizes[0])
			||  !nextUint(sizes[1])
			||  !nextUint(sizes[2])
			||  sizes[0] != sizes[1]
			||  sizes[0] != sizes[2]
			||  2 > sizes[0]
			||  kCubeLutSizeMax < sizes[0])
			{
				BX_ERROR_SET(_err, BIMG_ERROR, "CSP: Its 3D table isn't a cube of 2 to 256 points a side.");
				return NULL;
			}

			const uint32_t size  = sizes[0];
			const uint32_t total = size*size*size;
			float* data = builder.add(LutOp::Lut3D, 0, size, total*3);

			if (NULL == data)
			{
				BX_ERROR_SET(_err, BIMG_ERROR, "CSP: Out of memory.");
				return NULL;
			}

			for (uint32_t ii = 0; ii < total*3; ++ii)
			{
				if (!nextFloat(data[ii]) )
				{
					BX_ERROR_SET(_err, BIMG_ERROR, "CSP: Not as many lines of three numbers as its table's size.");
					return NULL;
				}
			}
		}

		return lutFinish(builder, LutFormat::Csp, _err);
#else
		BX_UNUSED(_allocator, _text);
		BX_ERROR_SET(_err, BIMG_ERROR, "CSP parsing is disabled (BIMG_CONFIG_PARSE_CSP).");
		return NULL;
#endif // BIMG_CONFIG_PARSE_CSP
	}

	static bool clfIsLut(const bx::StringView& _text)
	{
		return !bx::strFind(_text, "<ProcessList").isEmpty();
	}

#if BIMG_CONFIG_PARSE_CLF
	struct XmlToken
	{
		enum Enum
		{
			Open,
			Close,
			Text,
			End,
			Bad,
		};

		Enum           m_kind;
		bx::StringView m_name;
		bx::StringView m_text;
		bool           m_empty;
	};

	struct XmlReader
	{
		explicit XmlReader(const bx::StringView& _text)
			: m_ptr(_text.getPtr() )
			, m_term(_text.getTerm() )
		{
		}

		bool skipPast(const char* _end)
		{
			const bx::StringView found = bx::strFind(bx::StringView(m_ptr, m_term), _end);

			if (found.isEmpty() )
			{
				m_ptr = m_term;
				return false;
			}

			m_ptr = found.getTerm();
			return true;
		}

		XmlToken next()
		{
			XmlToken token;
			token.m_empty = false;

			for (;;)
			{
				const char* start = m_ptr;

				for (; m_ptr != m_term && '<' != *m_ptr; ++m_ptr)
				{
				}

				const bx::StringView text = bx::strTrimSpace(bx::StringView(start, m_ptr) );

				if (!text.isEmpty() )
				{
					token.m_kind = XmlToken::Text;
					token.m_text = text;
					return token;
				}

				if (m_ptr == m_term)
				{
					token.m_kind = XmlToken::End;
					return token;
				}

				const bx::StringView rest(m_ptr, m_term);

				if (0 == bx::strCmp(rest, "<!--", 4) )
				{
					if (!skipPast("-->") )
					{
						token.m_kind = XmlToken::Bad;
						return token;
					}

					continue;
				}

				if (0 == bx::strCmp(rest, "<?", 2)
				||  0 == bx::strCmp(rest, "<!", 2) )
				{
					if (!skipPast(">") )
					{
						token.m_kind = XmlToken::Bad;
						return token;
					}

					continue;
				}

				break;
			}

			++m_ptr; // <
			const bool close = m_ptr != m_term && '/' == *m_ptr;
			m_ptr += close ? 1 : 0;

			const char* name = m_ptr;

			for (; m_ptr != m_term && !bx::isSpace(*m_ptr) && '>' != *m_ptr && '/' != *m_ptr; ++m_ptr)
			{
			}

			token.m_name = bx::StringView(name, m_ptr);

			const char* attributes = m_ptr;
			char quote = '\0';

			for (; m_ptr != m_term && ('\0' != quote || '>' != *m_ptr); ++m_ptr)
			{
				if ('\0' != quote)
				{
					quote = quote == *m_ptr ? '\0' : quote;
				}
				else if ('"'  == *m_ptr
				     ||  '\'' == *m_ptr)
				{
					quote = *m_ptr;
				}
			}

			if (m_ptr == m_term
			||  token.m_name.isEmpty() )
			{
				token.m_kind = XmlToken::Bad;
				return token;
			}

			token.m_empty = !close && attributes != m_ptr && '/' == m_ptr[-1];
			token.m_text  = bx::StringView(attributes, token.m_empty ? m_ptr - 1 : m_ptr);
			token.m_kind  = close ? XmlToken::Close : XmlToken::Open;
			++m_ptr; // >

			return token;
		}

		bool skip(const XmlToken& _open)
		{
			if (_open.m_empty)
			{
				return true;
			}

			for (uint32_t depth = 1; 0 < depth;)
			{
				const XmlToken token = next();

				if (XmlToken::End == token.m_kind
				||  XmlToken::Bad == token.m_kind)
				{
					return false;
				}

				depth += XmlToken::Open  == token.m_kind && !token.m_empty ? 1 : 0;
				depth -= XmlToken::Close == token.m_kind ? 1 : 0;
			}

			return true;
		}

		const char* m_ptr;
		const char* m_term;
	};

	static bx::StringView xmlAttribute(const bx::StringView& _attributes, const char* _name)
	{
		const char* ptr  = _attributes.getPtr();
		const char* term = _attributes.getTerm();

		while (ptr != term)
		{
			for (; ptr != term && bx::isSpace(*ptr); ++ptr)
			{
			}

			const char* name = ptr;

			for (; ptr != term && '=' != *ptr && !bx::isSpace(*ptr); ++ptr)
			{
			}

			const bx::StringView found(name, ptr);

			for (; ptr != term && ('=' == *ptr || bx::isSpace(*ptr) ); ++ptr)
			{
			}

			if (ptr == term
			||  ('"' != *ptr && '\'' != *ptr) )
			{
				break;
			}

			const char quote = *ptr++;
			const char* value = ptr;

			for (; ptr != term && quote != *ptr; ++ptr)
			{
			}

			if (0 == bx::strCmp(found, _name) )
			{
				return bx::StringView(value, ptr);
			}

			ptr += ptr != term ? 1 : 0;
		}

		return bx::StringView();
	}

	static bx::StringView xmlLocalName(const bx::StringView& _name)
	{
		const bx::StringView colon = bx::strFind(_name, ':');
		return colon.isEmpty() ? _name : bx::StringView(colon.getTerm(), _name.getTerm() );
	}

	static float clfBitDepth(const bx::StringView& _depth)
	{
		if (_depth.isEmpty() )           { return 1.0f;     }
		if (0 == bx::strCmpI(_depth, "8i") )  { return 255.0f;   }
		if (0 == bx::strCmpI(_depth, "10i") ) { return 1023.0f;  }
		if (0 == bx::strCmpI(_depth, "12i") ) { return 4095.0f;  }
		if (0 == bx::strCmpI(_depth, "16i") ) { return 65535.0f; }
		if (0 == bx::strCmpI(_depth, "16f") ) { return 1.0f;     }
		if (0 == bx::strCmpI(_depth, "32f") ) { return 1.0f;     }

		return 0.0f;
	}

	static bool clfBool(const bx::StringView& _value)
	{
		return 0 == bx::strCmpI(_value, "true");
	}

	static uint32_t clfStyle(const bx::StringView& _name, const char* const* _names, uint32_t _num)
	{
		for (uint32_t ii = 0; ii < _num; ++ii)
		{
			if (0 == bx::strCmpI(_name, _names[ii]) )
			{
				return ii;
			}
		}

		return _num;
	}

	struct ClfNode
	{
		bx::StringView array;
		uint32_t       dims[4];
		uint32_t       numDims;

		float    range[4];
		uint32_t rangeHas;

		float    log[3][7];
		bool     logBreak[3];
		bool     logLinear[3];

		float    exponent[3][2];

		float    cdl[10];
	};

	static uint32_t clfChannels(const bx::StringView& _attributes)
	{
		const bx::StringView channel = xmlAttribute(_attributes, "channel");

		return channel.isEmpty()              ? 0x7
			:  0 == bx::strCmpI(channel, "R") ? 0x1
			:  0 == bx::strCmpI(channel, "G") ? 0x2
			:  0 == bx::strCmpI(channel, "B") ? 0x4
			:  0x0
			;
	}

	static bool clfAttribute(float& _out, const bx::StringView& _attributes, const char* _name)
	{
		const bx::StringView value = xmlAttribute(_attributes, _name);
		float number = 0.0f;

		if (value.isEmpty()
		||  !bx::fromString(&number, bx::strTrimSpace(value) )
		||  !bx::isFinite(number) )
		{
			return false;
		}

		_out = number;
		return true;
	}

	static bool clfNumbers(float* _out, uint32_t _num, const bx::StringView& _text)
	{
		LutWords words(_text);

		for (uint32_t ii = 0; ii < _num; ++ii)
		{
			if (!words.next(_out[ii]) )
			{
				return false;
			}
		}

		return true;
	}

	static bool clfParseNode(LutBuilder& _builder, XmlReader& _xml, const XmlToken& _open, bx::Error* _err)
	{
		static const char* s_ops[]       = { "LUT1D", "LUT3D", "Matrix", "Range", "Log", "Exponent", "ASC_CDL" };
		static const char* s_logs[]      = { "log10", "antiLog10", "log2", "antiLog2", "linToLog", "logToLin", "cameraLinToLog", "cameraLogToLin" };
		static const char* s_exponents[] = { "basicFwd", "basicRev", "basicMirrorFwd", "basicMirrorRev", "basicPassThruFwd", "basicPassThruRev", "monCurveFwd", "monCurveRev", "monCurveMirrorFwd", "monCurveMirrorRev" };
		static const char* s_cdls[]      = { "Fwd", "Rev", "FwdNoClamp", "RevNoClamp" };
		static_assert(BX_COUNTOF(s_ops)       == LutOp::Count);
		static_assert(BX_COUNTOF(s_logs)      == LutLog::Count);
		static_assert(BX_COUNTOF(s_exponents) == LutExponent::Count);
		static_assert(BX_COUNTOF(s_cdls)      == LutCdl::Count);

		const bx::StringView name = xmlLocalName(_open.m_name);
		const uint32_t op = clfStyle(name, s_ops, LutOp::Count);

		if (LutOp::Count == op)
		{
			BX_ERROR_SET(_err, BIMG_ERROR, "CLF: A process node that's none of LUT1D, LUT3D, Matrix, Range, Log, Exponent, ASC_CDL.");
			return false;
		}

		const float inScale  = clfBitDepth(xmlAttribute(_open.m_text, "inBitDepth") );
		const float outScale = clfBitDepth(xmlAttribute(_open.m_text, "outBitDepth") );

		if (0.0f == inScale
		||  0.0f == outScale)
		{
			BX_ERROR_SET(_err, BIMG_ERROR, "CLF: A bit depth that's none of 8i, 10i, 12i, 16i, 16f, 32f.");
			return false;
		}

		const bx::StringView style = xmlAttribute(_open.m_text, "style");

		ClfNode node;
		node.numDims  = 0;
		node.rangeHas = 0;

		for (uint32_t cc = 0; cc < 3; ++cc)
		{
			const float log[7] = { 2.0f, 1.0f, 0.0f, 1.0f, 0.0f, 0.0f, 1.0f };
			bx::memCopy(node.log[cc], log, sizeof(log) );
			node.logBreak[cc]    = false;
			node.logLinear[cc]   = false;
			node.exponent[cc][0] = 1.0f;
			node.exponent[cc][1] = 0.0f;
		}

		const float cdl[10] = { 1.0f, 1.0f, 1.0f, 0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 1.0f, 1.0f };
		bx::memCopy(node.cdl, cdl, sizeof(cdl) );

		bx::StringView leaf;

		for (uint32_t depth = _open.m_empty ? 0 : 1; 0 < depth;)
		{
			const XmlToken token = _xml.next();

			if (XmlToken::End == token.m_kind
			||  XmlToken::Bad == token.m_kind)
			{
				BX_ERROR_SET(_err, BIMG_ERROR, "CLF: A process node has no end.");
				return false;
			}

			if (XmlToken::Close == token.m_kind)
			{
				--depth;
				leaf = bx::StringView();
				continue;
			}

			if (XmlToken::Open == token.m_kind)
			{
				depth += token.m_empty ? 0 : 1;
				leaf   = token.m_empty ? bx::StringView() : xmlLocalName(token.m_name);

				const bx::StringView element = xmlLocalName(token.m_name);

				if (0 == bx::strCmp(element, "IndexMap") )
				{
					BX_ERROR_SET(_err, BIMG_ERROR, "CLF: An IndexMap (CLF 2's) isn't read.");
					return false;
				}

				if (0 == bx::strCmp(element, "Array") )
				{
					LutWords dims(xmlAttribute(token.m_text, "dim") );
					node.numDims = 0;

					for (uint32_t dim = 0; node.numDims < BX_COUNTOF(node.dims) && dims.next(dim); )
					{
						node.dims[node.numDims++] = dim;
					}
				}
				else if (0 == bx::strCmp(element, "LogParams") )
				{
					static const char* s_params[] = { "base", "logSideSlope", "logSideOffset", "linSideSlope", "linSideOffset", "linSideBreak", "linearSlope" };
					const uint32_t channels = clfChannels(token.m_text);

					for (uint32_t cc = 0; cc < 3; ++cc)
					{
						if (0 == (channels & (1u << cc) ) )
						{
							continue;
						}

						for (uint32_t ii = 0; ii < BX_COUNTOF(s_params); ++ii)
						{
							const bool said = clfAttribute(node.log[cc][ii], token.m_text, s_params[ii]);
							node.logBreak[cc]  = node.logBreak[cc]  || (5 == ii && said);
							node.logLinear[cc] = node.logLinear[cc] || (6 == ii && said);
						}
					}
				}
				else if (0 == bx::strCmp(element, "ExponentParams") )
				{
					const uint32_t channels = clfChannels(token.m_text);

					for (uint32_t cc = 0; cc < 3; ++cc)
					{
						if (0 != (channels & (1u << cc) ) )
						{
							clfAttribute(node.exponent[cc][0], token.m_text, "exponent");
							clfAttribute(node.exponent[cc][1], token.m_text, "offset");
						}
					}
				}

				continue;
			}

			if (0 == bx::strCmp(leaf, "Array") )
			{
				node.array = token.m_text;
				continue;
			}

			static const char* s_range[] = { "minInValue", "maxInValue", "minOutValue", "maxOutValue" };
			const uint32_t range = clfStyle(leaf, s_range, BX_COUNTOF(s_range) );

			if (BX_COUNTOF(s_range) != range)
			{
				if (!clfNumbers(&node.range[range], 1, token.m_text) )
				{
					BX_ERROR_SET(_err, BIMG_ERROR, "CLF: A Range's value isn't a number.");
					return false;
				}

				node.rangeHas |= 1u << range;
				continue;
			}

			static const char* s_sop[] = { "Slope", "Offset", "Power", "Saturation" };
			const uint32_t sop = clfStyle(leaf, s_sop, BX_COUNTOF(s_sop) );

			if (BX_COUNTOF(s_sop) != sop
			&&  !clfNumbers(&node.cdl[sop*3], 3 == sop ? 1 : 3, token.m_text) )
			{
				BX_ERROR_SET(_err, BIMG_ERROR, "CLF: An ASC_CDL's slope, offset or power isn't three numbers, or its saturation one.");
				return false;
			}
		}

		switch (op)
		{
		case LutOp::Lut1D:
			{
				const bool halfDomain = clfBool(xmlAttribute(_open.m_text, "halfDomain") );
				const bool rawHalfs   = clfBool(xmlAttribute(_open.m_text, "rawHalfs") );
				const uint32_t count    = 2 == node.numDims ? node.dims[0] : 0;
				const uint32_t channels = 2 == node.numDims ? node.dims[1] : 0;

				if (2 > count
				||  kLut1dSizeMax < count
				||  (1 != channels && 3 != channels)
				||  (halfDomain && kLut1dSizeMax != count) )
				{
					BX_ERROR_SET(_err, BIMG_ERROR, "CLF: A LUT1D's Array isn't 2 to 65536 points of 1 or 3 channels (a half-domain one's: 65536).");
					return false;
				}

				constexpr uint32_t kHalfs  = 0x7c00; // finite, a sign's
				const uint32_t size = halfDomain ? kHalfs*2 : count;
				float* data = _builder.add(LutOp::Lut1D, 0, size, size*6);

				if (NULL == data)
				{
					BX_ERROR_SET(_err, BIMG_ERROR, "CLF: Out of memory, or more than 16 steps.");
					return false;
				}

				LutWords words(node.array);

				for (uint32_t ii = 0; ii < count; ++ii)
				{
					float values[3];

					for (uint32_t cc = 0; cc < channels; ++cc)
					{
						if (!words.nextAny(values[cc]) )
						{
							BX_ERROR_SET(_err, BIMG_ERROR, "CLF: A LUT1D's Array has fewer numbers than its dim says.");
							return false;
						}

						values[cc] = rawHalfs
							? bx::halfToFloat(uint16_t(bx::clamp(values[cc], 0.0f, 65535.0f) ) )
							: values[cc]/outScale
							;
					}

					uint32_t index = ii;
					float    input = float(ii)/float(count - 1);

					if (halfDomain)
					{
						const uint32_t bits = ii & 0x7fff;

						if (kHalfs <= bits)
						{
							continue; // an infinity, a NaN
						}

						index = 0 != (ii & 0x8000) ? kHalfs - 1 - bits : kHalfs + bits;
						input = bx::halfToFloat(uint16_t(ii) );
					}

					for (uint32_t cc = 0; cc < 3; ++cc)
					{
						data[cc*size + index]       = input;
						data[(3 + cc)*size + index] = values[1 == channels ? 0 : cc];
					}
				}
			}
			break;

		case LutOp::Lut3D:
			{
				const uint32_t size = 4 == node.numDims ? node.dims[0] : 0;

				if (2 > size
				||  kCubeLutSizeMax < size
				||  size != node.dims[1]
				||  size != node.dims[2]
				||  3 != node.dims[3])
				{
					BX_ERROR_SET(_err, BIMG_ERROR, "CLF: A LUT3D's Array isn't a cube of 2 to 256 points a side, three numbers each.");
					return false;
				}

				const uint32_t total = size*size*size;
				float* data = _builder.add(LutOp::Lut3D, 0, size, total*3);

				if (NULL == data)
				{
					BX_ERROR_SET(_err, BIMG_ERROR, "CLF: Out of memory, or more than 16 steps.");
					return false;
				}

				LutWords words(node.array);

				for (uint32_t ii = 0; ii < total; ++ii)
				{
					const uint32_t rr = ii/(size*size);
					const uint32_t gg = ii/size%size;
					const uint32_t bb = ii%size;
					float* dst = &data[(rr + uint64_t(gg)*size + uint64_t(bb)*size*size)*3];

					for (uint32_t cc = 0; cc < 3; ++cc)
					{
						if (!words.next(dst[cc]) )
						{
							BX_ERROR_SET(_err, BIMG_ERROR, "CLF: A LUT3D's Array has fewer numbers than its dim says.");
							return false;
						}

						dst[cc] /= outScale;
					}
				}
			}
			break;

		case LutOp::Matrix:
			{
				const uint32_t rows    = 2 <= node.numDims ? node.dims[0] : 0;
				const uint32_t columns = 2 <= node.numDims ? node.dims[1] : 0;

				if (3 != rows
				||  (3 != columns && 4 != columns) )
				{
					BX_ERROR_SET(_err, BIMG_ERROR, "CLF: A Matrix's Array isn't 3 rows of 3 or 4.");
					return false;
				}

				float values[12];

				if (!clfNumbers(values, rows*columns, node.array) )
				{
					BX_ERROR_SET(_err, BIMG_ERROR, "CLF: A Matrix's Array has fewer numbers than its dim says.");
					return false;
				}

				float* data = _builder.add(LutOp::Matrix, 0, 0, 12);

				if (NULL == data)
				{
					BX_ERROR_SET(_err, BIMG_ERROR, "CLF: Out of memory, or more than 16 steps.");
					return false;
				}

				for (uint32_t ii = 0; ii < 3; ++ii)
				{
					for (uint32_t jj = 0; jj < 3; ++jj)
					{
						data[ii*4 + jj] = values[ii*columns + jj]*inScale/outScale;
					}

					data[ii*4 + 3] = 4 == columns ? values[ii*columns + 3]/outScale : 0.0f;
				}
			}
			break;

		case LutOp::Range:
			{
				const bool min = 0x5 == (node.rangeHas & 0x5);
				const bool max = 0xa == (node.rangeHas & 0xa);

				if ( (0 != (node.rangeHas & 0x5) && !min)
				||   (0 != (node.rangeHas & 0xa) && !max)
				||   (min && max && node.range[0] == node.range[1]) )
				{
					BX_ERROR_SET(_err, BIMG_ERROR, "CLF: A Range's least or most is in without out, or its least in is its most.");
					return false;
				}

				float* data = _builder.add(LutOp::Range
					, (min ? LutRange::Min : 0)
					| (max ? LutRange::Max : 0)
					| (0 == bx::strCmpI(style, "noClamp") ? LutRange::NoClamp : 0)
					, 0
					, 4
					);

				if (NULL == data)
				{
					BX_ERROR_SET(_err, BIMG_ERROR, "CLF: Out of memory, or more than 16 steps.");
					return false;
				}

				data[0] = min ? node.range[0]/inScale  : 0.0f;
				data[1] = max ? node.range[1]/inScale  : 1.0f;
				data[2] = min ? node.range[2]/outScale : 0.0f;
				data[3] = max ? node.range[3]/outScale : 1.0f;
			}
			break;

		case LutOp::Log:
			{
				const uint32_t log = clfStyle(style, s_logs, LutLog::Count);

				if (LutLog::Count == log)
				{
					BX_ERROR_SET(_err, BIMG_ERROR, "CLF: A Log's style is none of its eight.");
					return false;
				}

				const bool camera = LutLog::CameraLinToLog == log || LutLog::CameraLogToLin == log;

				for (uint32_t cc = 0; cc < 3; ++cc)
				{
					float* params = node.log[cc];

					if (1.0f == params[0]
					||  0.0f >= params[0]
					||  0.0f == params[1]
					||  0.0f == params[3]
					||  (camera && !node.logBreak[cc]) )
					{
						BX_ERROR_SET(_err, BIMG_ERROR, "CLF: A Log's base, a slope of its is 0 or 1, or a camera's has no linSideBreak.");
						return false;
					}

					if (camera
					&&  !node.logLinear[cc])
					{
						params[6] = params[1]*params[3]/( (params[3]*params[5] + params[4])*bx::log(params[0]) );
					}
				}

				float* data = _builder.add(LutOp::Log, log, 0, 21);

				if (NULL == data)
				{
					BX_ERROR_SET(_err, BIMG_ERROR, "CLF: Out of memory, or more than 16 steps.");
					return false;
				}

				bx::memCopy(data, node.log, 21*sizeof(float) );
			}
			break;

		case LutOp::Exponent:
			{
				const uint32_t exponent = clfStyle(style, s_exponents, LutExponent::Count);

				if (LutExponent::Count == exponent
				||  0.0f >= node.exponent[0][0]
				||  0.0f >= node.exponent[1][0]
				||  0.0f >= node.exponent[2][0])
				{
					BX_ERROR_SET(_err, BIMG_ERROR, "CLF: An Exponent's style is none of its ten, or its exponent isn't over 0.");
					return false;
				}

				float* data = _builder.add(LutOp::Exponent, exponent, 0, 6);

				if (NULL == data)
				{
					BX_ERROR_SET(_err, BIMG_ERROR, "CLF: Out of memory, or more than 16 steps.");
					return false;
				}

				bx::memCopy(data, node.exponent, 6*sizeof(float) );
			}
			break;

		default: // LutOp::Cdl
			{
				const uint32_t cdlStyle = style.isEmpty() ? uint32_t(LutCdl::Fwd) : clfStyle(style, s_cdls, LutCdl::Count);
				bool valid = LutCdl::Count != cdlStyle && 0.0f < node.cdl[9];

				for (uint32_t ii = 0; ii < 3; ++ii)
				{
					valid = valid && 0.0f < node.cdl[ii] && 0.0f < node.cdl[6 + ii];
				}

				if (!valid)
				{
					BX_ERROR_SET(_err, BIMG_ERROR, "CLF: An ASC_CDL's style is none of its four, or its slope, power or saturation isn't over 0.");
					return false;
				}

				float* data = _builder.add(LutOp::Cdl, cdlStyle, 0, 10);

				if (NULL == data)
				{
					BX_ERROR_SET(_err, BIMG_ERROR, "CLF: Out of memory, or more than 16 steps.");
					return false;
				}

				bx::memCopy(data, node.cdl, sizeof(node.cdl) );
			}
			break;
		}

		return true;
	}
#endif // BIMG_CONFIG_PARSE_CLF

	static LutContainer* clfParse(bx::AllocatorI* _allocator, const bx::StringView& _text, bx::Error* _err)
	{
#if BIMG_CONFIG_PARSE_CLF
		XmlReader xml(_text);
		XmlToken token = xml.next();

		if (XmlToken::Open != token.m_kind
		||  0 != bx::strCmp(xmlLocalName(token.m_name), "ProcessList")
		||  token.m_empty)
		{
			BX_ERROR_SET(_err, BIMG_ERROR, "CLF: Its first element isn't a ProcessList.");
			return NULL;
		}

		LutBuilder builder(_allocator);

		for (;;)
		{
			token = xml.next();

			if (XmlToken::Close == token.m_kind)
			{
				break;
			}

			if (XmlToken::Text == token.m_kind)
			{
				continue;
			}

			if (XmlToken::Open != token.m_kind)
			{
				BX_ERROR_SET(_err, BIMG_ERROR, "CLF: Its ProcessList has no end.");
				return NULL;
			}

			static const char* s_about[] = { "Description", "InputDescriptor", "OutputDescriptor", "Info" };

			if (BX_COUNTOF(s_about) != clfStyle(xmlLocalName(token.m_name), s_about, BX_COUNTOF(s_about) ) )
			{
				if (!xml.skip(token) )
				{
					BX_ERROR_SET(_err, BIMG_ERROR, "CLF: Its ProcessList has no end.");
					return NULL;
				}

				continue;
			}

			if (!clfParseNode(builder, xml, token, _err) )
			{
				return NULL;
			}
		}

		if (0 == builder.m_numSteps)
		{
			BX_ERROR_SET(_err, BIMG_ERROR, "CLF: Its ProcessList has no process node.");
			return NULL;
		}

		return lutFinish(builder, LutFormat::Clf, _err);
#else
		BX_UNUSED(_allocator, _text);
		BX_ERROR_SET(_err, BIMG_ERROR, "CLF parsing is disabled (BIMG_CONFIG_PARSE_CLF).");
		return NULL;
#endif // BIMG_CONFIG_PARSE_CLF
	}

	LutContainer* lutParse(bx::AllocatorI* _allocator, const void* _data, uint32_t _size, bx::Error* _err)
	{
		BX_ERROR_SCOPE(_err);

		const bx::StringView text = lutText(_data, _size);

		if (clfIsLut(text) )
		{
			return clfParse(_allocator, text, _err);
		}

		if (cspIsLut(text) )
		{
			return cspParse(_allocator, text, _err);
		}

		if (cubeIsLut(text) )
		{
			return cubeParse(_allocator, text, _err);
		}

		if (lut3dlIsLut(text) )
		{
			return lut3dlParse(_allocator, text, _err);
		}

		BX_ERROR_SET(_err, BIMG_ERROR, "LUT: Not a .cube, a .3dl, a .csp or a CLF.");
		return NULL;
	}

} // namespace bimg
