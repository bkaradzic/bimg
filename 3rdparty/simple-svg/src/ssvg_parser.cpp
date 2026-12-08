#include <ssvg/ssvg.h>
#include <bx/allocator.h>
#include <bx/bx.h>
#include <bx/math.h>
#include <bx/sort.h>
#include <bx/string.h>

namespace ssvg
{
struct CSSColor
{
	bx::StringView m_Name;
	uint32_t m_ABGR;
};

static const CSSColor kCSSColors[] = {
	{ "black",            0xFF000000 }, { "silver",               0xFFC0C0C0 }, { "gray",              0xFF808080 }, { "white",           0xFFFFFFFF },
	{ "maroon",           0xFF000080 }, { "red",                  0xFF0000FF }, { "purple",            0xFF800080 }, { "fuchsia",         0xFFFF00FF },
	{ "green",            0xFF008000 }, { "lime",                 0xFF00FF00 }, { "olive",             0xFF008080 }, { "yellow",          0xFF00FFFF },
	{ "navy",             0xFF800000 }, { "blue",                 0xFFFF0000 }, { "teal",              0xFF808000 }, { "aqua",            0xFFFFFF00 },
	{ "orange",           0xFF00A5FF }, { "aliceblue",            0xFFFFF8F0 }, { "antiquewhite",      0xFFD7EBFA }, { "aquamarine",      0xFFD4FF7F },
	{ "azure",            0xFFFFFFF0 }, { "beige",                0xFFDCF5F5 }, { "bisque",            0xFFC4E4FF }, { "blanchedalmond",  0xFFCDEBFF },
	{ "blueviolet",       0xFFE22B8A }, { "brown",                0xFF2A2AA5 }, { "burlywood",         0xFF87B8DE }, { "cadetblue",       0xFFA09E5F },
	{ "chartreuse",       0xFF00FF7F }, { "chocolate",            0xFF1E69D2 }, { "coral",             0xFF507FFF }, { "cornflowerblue",  0xFFED9564 },
	{ "cornsilk",         0xFFDCF8FF }, { "crimson",              0xFF3C14DC }, { "cyan",              0xFFFFFF00 }, { "darkblue",        0xFF8B0000 },
	{ "darkcyan",         0xFF8B8B00 }, { "darkgoldenrod",        0xFF0B86B8 }, { "darkgray",          0xFFA9A9A9 }, { "darkgreen",       0xFF006400 },
	{ "darkgrey",         0xFFA9A9A9 }, { "darkkhaki",            0xFF6BB7BD }, { "darkmagenta",       0xFF8B008B }, { "darkolivegreen",  0xFF2F6B55 },
	{ "darkorange",       0xFF008CFF }, { "darkorchid",           0xFFCC3299 }, { "darkred",           0xFF00008B }, { "darksalmon",      0xFF7A96E9 },
	{ "darkseagreen",     0xFF8FBC8F }, { "darkslateblue",        0xFF8B3D48 }, { "darkslategray",     0xFF4F4F2F }, { "darkslategrey",   0xFF4F4F2F },
	{ "darkturquoise",    0xFFD1CE00 }, { "darkviolet",           0xFFD30094 }, { "deeppink",          0xFF9314FF }, { "deepskyblue",     0xFFFFBF00 },
	{ "dimgray",          0xFF696969 }, { "dimgrey",              0xFF696969 }, { "dodgerblue",        0xFFFF901E }, { "firebrick",       0xFF2222B2 },
	{ "floralwhite",      0xFFF0FAFF }, { "forestgreen",          0xFF228B22 }, { "gainsboro",         0xFFDCDCDC }, { "ghostwhite",      0xFFFFF8F8 },
	{ "gold",             0xFF00D7FF }, { "goldenrod",            0xFF20A5DA }, { "greenyellow",       0xFF2FFFAD }, { "grey",            0xFF808080 },
	{ "honeydew",         0xFFF0FFF0 }, { "hotpink",              0xFFB469FF }, { "indianred",         0xFF5C5CCD }, { "indigo",          0xFF82004B },
	{ "ivory",            0xFFF0FFFF }, { "khaki",                0xFF8CE6F0 }, { "lavender",          0xFFF1E6E6 }, { "lavenderblush",   0xFFF5F0FF },
	{ "lawngreen",        0xFF00FC7C }, { "lemonchiffon",         0xFFCDFAFF }, { "lightblue",         0xFFE6D8AD }, { "lightcoral",      0xFF8080F0 },
	{ "lightcyan",        0xFFFFFFE0 }, { "lightgoldenrodyellow", 0xFFD2FAFA }, { "lightgray",         0xFFD3D3D3 }, { "lightgreen",      0xFF90EE90 },
	{ "lightgrey",        0xFFD3D3D3 }, { "lightpink",            0xFFC1B6FF }, { "lightsalmon",       0xFF7AA0FF }, { "lightseagreen",   0xFFAAB220 },
	{ "lightskyblue",     0xFFFACE87 }, { "lightslategray",       0xFF778899 }, { "lightslategrey",    0xFF778899 }, { "lightsteelblue",  0xFFDEC4B0 },
	{ "lightyellow",      0xFFE0FFFF }, { "limegreen",            0xFF32CD32 }, { "linen",             0xFFE6F0FA }, { "magenta",         0xFFFF00FF },
	{ "mediumaquamarine", 0xFFAACD66 }, { "mediumblue",           0xFFCD0000 }, { "mediumorchid",      0xFFD355BA }, { "mediumpurple",    0xFFDB7093 },
	{ "mediumseagreen",   0xFF71B33C }, { "mediumslateblue",      0xFFEE687B }, { "mediumspringgreen", 0xFF9AFA00 }, { "mediumturquoise", 0xFFCCD148 },
	{ "mediumvioletred",  0xFF8515C7 }, { "midnightblue",         0xFF701919 }, { "mintcream",         0xFFFAFFF5 }, { "mistyrose",       0xFFE1E4FF },
	{ "moccasin",         0xFFB5E4FF }, { "navajowhite",          0xFFADDEFF }, { "oldlace",           0xFFE6F5FD }, { "olivedrab",       0xFF238E6B },
	{ "orangered",        0xFF0045FF }, { "orchid",               0xFFD670DA }, { "palegoldenrod",     0xFFAAE8EE }, { "palegreen",       0xFF98FB98 },
	{ "paleturquoise",    0xFFEEEEAF }, { "palevioletred",        0xFF9370DB }, { "papayawhip",        0xFFF5EFFF }, { "peachpuff",       0xFFB9DAFF },
	{ "peru",             0xFF3F85CD }, { "pink",                 0xFFCBC0FF }, { "plum",              0xFFDDA0DD }, { "powderblue",      0xFFE6E0B0 },
	{ "rosybrown",        0xFF8F8FBC }, { "royalblue",            0xFFE16941 }, { "saddlebrown",       0xFF13458B }, { "salmon",          0xFF7280FA },
	{ "sandybrown",       0xFF60A4F4 }, { "seagreen",             0xFF578B2E }, { "seashell",          0xFFEEF5FF }, { "sienna",          0xFF2D52A0 },
	{ "skyblue",          0xFFEBCE87 }, { "slateblue",            0xFFCDA56A }, { "slategray",         0xFF908070 }, { "slategrey",       0xFF908070 },
	{ "snow",             0xFFFAFAFF }, { "springgreen",          0xFF7FFF00 }, { "steelblue",         0xFFB48246 }, { "tan",             0xFF8CB4D2 },
	{ "thistle",          0xFFD8BFD8 }, { "tomato",               0xFF4763FF }, { "turquoise",         0xFFD0E040 }, { "violet",          0xFFEE82EE },
	{ "wheat",            0xFFB3DEF5 }, { "whitesmoke",           0xFFF5F5F5 }, { "yellowgreen",       0xFF32CD9A }, { "rebeccapurple",   0xFF993366 },
};

static const uint32_t kNumCSSColors = BX_COUNTOF(kCSSColors);

struct ParseAttr
{
	enum Result : uint32_t
	{
		OK = 0,
		Fail = 1,
		Unknown = 2
	};
};

// What a gradient element said itself, for what its xlink:href fills in.
struct GradientSet
{
	enum Enum : uint32_t
	{
		Type      = 1 << 0,
		Units     = 1 << 1,
		Spread    = 1 << 2,
		Transform = 1 << 3,
		Stops     = 1 << 4,
		Coord0    = 1 << 5, // Coord0 << i: m_Coords[i]
	};
};

struct GradientInfo
{
	char m_ID[SSVG_CONFIG_ID_MAX_LEN];
	char m_Href[SSVG_CONFIG_ID_MAX_LEN];
	uint32_t m_Set;     // GradientSet
	uint32_t m_Percent; // 1 << i: m_Coords[i] is a fraction of the viewport (user space) or of the box.
	bool m_Resolved;
};

struct ClipInfo
{
	char m_ID[SSVG_CONFIG_ID_MAX_LEN];
};

struct Attribute
{
	bx::StringView m_Name;
	bx::StringView m_Value;
};

static const uint32_t kMaxAttributes = 64;

struct Element
{
	bx::StringView m_Name;
	Attribute m_Attrs[kMaxAttributes];
	uint32_t m_NumAttrs;
	bool m_Empty; // <name ... />
};

struct NodeType
{
	enum Enum : uint32_t
	{
		End,   // Out of text.
		Open,  // <name ...> or <name ... />
		Close  // </name>
	};
};

struct Axis
{
	enum Enum : uint32_t
	{
		X,
		Y,
		Diagonal
	};
};

// A <style> rule's selector (one of a comma list): a type, classes, an id, all of them that are said
// (no combinators).
struct CssRule
{
	bx::StringView m_Type;         // Empty: any (or "*").
	bx::StringView m_ID;
	bx::StringView m_Classes[4];
	uint32_t m_NumClasses;
	bx::StringView m_Declarations;
	uint32_t m_Specificity;        // id 100, class 10, type 1.
	uint32_t m_Order;
};

// An element with an id: where its tag starts, for a <use> naming it.
struct IdEntry
{
	bx::StringView m_ID;
	const char* m_Start;
};

static const uint32_t kMaxUseDepth = 16;       // <use>s in what a <use> names, in what that names...
static const uint32_t kMaxUseShapes = UINT32_C(1) << 16; // Shapes past which no <use> is drawn: <use>s can grow a document exponentially.

struct ParserState
{
	bx::AllocatorI* m_Allocator;
	CssRule* m_Rules;
	uint32_t m_NumRules;
	uint32_t m_RuleCapacity;
	const char* m_Ptr;
	const char* m_End;
	uint32_t m_Flags;
	Image* m_Image;
	GradientInfo* m_GradientInfos; // Image::m_Gradients's
	uint32_t m_GradientCapacity;
	ClipInfo* m_ClipInfos;         // Image::m_ClipPaths's
	uint32_t m_ClipCapacity;
	float m_ViewportWidth;
	float m_ViewportHeight;
	IdEntry* m_Ids; // Sorted by id, then by where they are.
	uint32_t m_NumIds;
	uint32_t m_IdCapacity;
	uint32_t m_UseDepth;
	uint32_t m_NumShapes;
	uint32_t* m_Background; // Set while <svg>'s styles are parsed: its background's color.
};

static const float kDPI = 96.0f;

static bool isSeparator(char ch)
{
	return bx::isSpace(ch) || ch == ',';
}

static const char* skipWhitespace(const char* ptr, const char* end)
{
	while (ptr != end && bx::isSpace(*ptr)) {
		++ptr;
	}

	return ptr;
}

static const char* skipCommaWhitespace(const char* ptr, const char* end)
{
	ptr = skipWhitespace(ptr, end);
	if (ptr != end && *ptr == ',') {
		ptr = skipWhitespace(ptr + 1, end);
	}

	return ptr;
}

static bx::StringView trim(const bx::StringView& str)
{
	const char* ptr = str.getPtr();
	const char* end = str.getTerm();
	while (ptr != end && bx::isSpace(*ptr)) {
		++ptr;
	}
	while (end != ptr && bx::isSpace(end[-1])) {
		--end;
	}

	return bx::StringView(ptr, end);
}

static bool equals(const bx::StringView& str, const char* literal)
{
	return 0 == bx::strCmp(str, literal);
}

static bool startsWith(const char* ptr, const char* end, const char* literal)
{
	const int32_t len = bx::strLen(literal);
	return end - ptr >= len && 0 == bx::strCmp(bx::StringView(ptr, len), bx::StringView(literal, len) );
}

// A number (sign, digits, fraction, exponent), nullptr where there's none.
static const char* parseFloat(const char* ptr, const char* end, float* value)
{
	double sign = 1.0;
	if (ptr != end && (*ptr == '+' || *ptr == '-')) {
		sign = *ptr == '-' ? -1.0 : 1.0;
		++ptr;
	}

	double number = 0.0;
	bool digits = false;
	while (ptr != end && bx::isNumeric(*ptr)) {
		number = number * 10.0 + double(*ptr - '0');
		digits = true;
		++ptr;
	}

	if (ptr != end && *ptr == '.') {
		++ptr;
		double scale = 0.1;
		while (ptr != end && bx::isNumeric(*ptr)) {
			number += double(*ptr - '0') * scale;
			scale *= 0.1;
			digits = true;
			++ptr;
		}
	}

	if (!digits) {
		return nullptr;
	}

	// An exponent only where digits follow (not "em", "ex").
	if (ptr != end && (*ptr == 'e' || *ptr == 'E')) {
		const char* exp = ptr + 1;
		int32_t expSign = 1;
		if (exp != end && (*exp == '+' || *exp == '-')) {
			expSign = *exp == '-' ? -1 : 1;
			++exp;
		}

		if (exp != end && bx::isNumeric(*exp)) {
			int32_t power = 0;
			while (exp != end && bx::isNumeric(*exp)) {
				power = bx::min(power * 10 + (*exp - '0'), 400);
				++exp;
			}

			double factor = 1.0;
			for (int32_t i = 0; i < power; ++i) {
				factor *= 10.0;
			}

			number = expSign > 0 ? number * factor : number / factor;
			ptr = exp;
		}
	}

	*value = float(sign * number);
	return ptr;
}

// A number, its separators after it skipped.
static const char* parseCoord(const char* ptr, const char* end, float* coord)
{
	ptr = skipCommaWhitespace(ptr, end);
	ptr = parseFloat(ptr, end, coord);
	return nullptr == ptr ? nullptr : skipCommaWhitespace(ptr, end);
}

// An arc's flag: one digit, 0 or 1, with nothing needed after it.
static const char* parseFlag(const char* ptr, const char* end, float* flag)
{
	ptr = skipCommaWhitespace(ptr, end);
	if (ptr == end || (*ptr != '0' && *ptr != '1')) {
		return nullptr;
	}

	*flag = *ptr == '1' ? 1.0f : 0.0f;
	return skipCommaWhitespace(ptr + 1, end);
}

static float viewportLength(const ParserState* parser, Axis::Enum axis)
{
	const float w = parser->m_ViewportWidth;
	const float h = parser->m_ViewportHeight;

	switch (axis) {
	case Axis::X:
		return w;
	case Axis::Y:
		return h;
	default:
		return bx::sqrt( (w * w + h * h) * 0.5f);
	}
}

// A length in user units (px): its unit's, a percentage the viewport's along `axis`.
static bool parseLength(const ParserState* parser, const bx::StringView& str, Axis::Enum axis, float* len)
{
	const bx::StringView value = trim(str);
	const char* end = value.getTerm();
	float number;
	const char* ptr = parseFloat(value.getPtr(), end, &number);
	if (!ptr) {
		return false;
	}

	const bx::StringView unit = trim(bx::StringView(ptr, end) );

	struct Unit
	{
		const char* m_Name;
		float m_Scale;
	};

	static const Unit kUnits[] = {
		{ "",   1.0f },
		{ "px", 1.0f },
		{ "pt", kDPI / 72.0f },
		{ "pc", kDPI / 6.0f },
		{ "mm", kDPI / 25.4f },
		{ "cm", kDPI / 2.54f },
		{ "in", kDPI },
		{ "em", 16.0f },
		{ "ex", 8.0f },
	};

	if (equals(unit, "%") ) {
		*len = number / 100.0f * viewportLength(parser, axis);
		return true;
	}

	for (uint32_t i = 0; i < BX_COUNTOF(kUnits); ++i) {
		if (equals(unit, kUnits[i].m_Name) ) {
			*len = number * kUnits[i].m_Scale;
			return true;
		}
	}

	return false;
}

// A number, or a percentage as a fraction (opacities, offsets).
static bool parseFraction(const bx::StringView& str, float* value)
{
	const bx::StringView trimmed = trim(str);
	const char* end = trimmed.getTerm();
	const char* ptr = parseFloat(trimmed.getPtr(), end, value);
	if (!ptr) {
		return false;
	}

	if (ptr != end && *ptr == '%') {
		*value /= 100.0f;
	}

	return true;
}

static uint8_t charToNibble(char ch)
{
	if (ch >= '0' && ch <= '9') {
		return uint8_t(ch - '0');
	} else if (ch >= 'a' && ch <= 'f') {
		return uint8_t(10 + (ch - 'a') );
	} else if (ch >= 'A' && ch <= 'F') {
		return uint8_t(10 + (ch - 'A') );
	}

	return 0;
}

static uint8_t toByte(float value)
{
	return uint8_t(bx::clamp(value, 0.0f, 255.0f) + 0.5f);
}

// rgb()/rgba()'s arguments: 0..255 or percentages, the alpha 0..1 or a percentage.
static bool parseColorFunction(const char* ptr, const char* end, uint32_t* abgr)
{
	float channel[4] = { 0.0f, 0.0f, 0.0f, 1.0f };
	uint32_t num = 0;
	while (num < 4) {
		ptr = skipWhitespace(ptr, end);
		if (ptr == end || *ptr == ')') {
			break;
		}

		float value;
		ptr = parseFloat(ptr, end, &value);
		if (!ptr) {
			return false;
		}

		if (ptr != end && *ptr == '%') {
			value = num < 3 ? value * 2.55f : value / 100.0f;
			++ptr;
		}

		channel[num++] = value;
		ptr = skipWhitespace(ptr, end);
		if (ptr != end && (*ptr == ',' || *ptr == '/') ) {
			++ptr;
		}
	}

	if (num < 3) {
		return false;
	}

	*abgr = uint32_t(toByte(channel[0]) )
		| (uint32_t(toByte(channel[1]) ) << 8)
		| (uint32_t(toByte(channel[2]) ) << 16)
		| (uint32_t(toByte(channel[3] * 255.0f) ) << 24)
		;
	return true;
}

static bool parseColor(const bx::StringView& str, uint32_t* abgr)
{
	const bx::StringView value = trim(str);
	const char* ptr = value.getPtr();
	const char* end = value.getTerm();
	const int32_t len = value.getLength();

	if (len > 0 && *ptr == '#') {
		uint8_t nibble[8];
		for (int32_t i = 1; i < len && i <= 8; ++i) {
			nibble[i - 1] = charToNibble(ptr[i]);
		}

		if (len == 4 || len == 5) {
			const uint32_t a = len == 5 ? nibble[3] * 17u : 255u;
			*abgr = nibble[0] * 17u | (nibble[1] * 17u << 8) | (nibble[2] * 17u << 16) | (a << 24);
			return true;
		} else if (len == 7 || len == 9) {
			const uint32_t a = len == 9 ? uint32_t(nibble[6] << 4 | nibble[7]) : 255u;
			*abgr = uint32_t(nibble[0] << 4 | nibble[1])
				| (uint32_t(nibble[2] << 4 | nibble[3]) << 8)
				| (uint32_t(nibble[4] << 4 | nibble[5]) << 16)
				| (a << 24)
				;
			return true;
		}

		return false;
	}

	if (startsWith(ptr, end, "rgba(") ) {
		return parseColorFunction(ptr + 5, end, abgr);
	}

	if (startsWith(ptr, end, "rgb(") ) {
		return parseColorFunction(ptr + 4, end, abgr);
	}

	if (equals(value, "currentColor") ) {
		*abgr = 0xFF000000;
		return true;
	}

	for (uint32_t i = 0; i < kNumCSSColors; ++i) {
		if (0 == bx::strCmpI(value, kCSSColors[i].m_Name) ) {
			*abgr = kCSSColors[i].m_ABGR;
			return true;
		}
	}

	return false;
}

static void copyID(char* dst, const bx::StringView& id)
{
	const uint32_t len = bx::min<uint32_t>(SSVG_CONFIG_ID_MAX_LEN - 1, uint32_t(id.getLength() ) );
	bx::memCopy(dst, id.getPtr(), len);
	dst[len] = '\0';
}

// The gradient named `id`: found, else made (not defined till its element is).
static uint32_t gradientFindOrAdd(ParserState* parser, const bx::StringView& id)
{
	Image* img = parser->m_Image;
	char name[SSVG_CONFIG_ID_MAX_LEN];
	copyID(name, id);

	for (uint32_t i = 0; i < img->m_NumGradients; ++i) {
		if (name[0] != '\0' && 0 == bx::strCmp(parser->m_GradientInfos[i].m_ID, name) ) {
			return i;
		}
	}

	if (img->m_NumGradients == parser->m_GradientCapacity) {
		const uint32_t capacity = bx::max<uint32_t>(8, parser->m_GradientCapacity * 2);
		img->m_Gradients = (Gradient*)bx::realloc(parser->m_Allocator, img->m_Gradients, sizeof(Gradient) * capacity);
		parser->m_GradientInfos = (GradientInfo*)bx::realloc(parser->m_Allocator, parser->m_GradientInfos, sizeof(GradientInfo) * capacity);
		parser->m_GradientCapacity = capacity;
	}

	const uint32_t index = img->m_NumGradients++;
	Gradient* gradient = &img->m_Gradients[index];
	bx::memSet(gradient, 0, sizeof(Gradient) );
	transformIdentity(gradient->m_Transform);

	GradientInfo* info = &parser->m_GradientInfos[index];
	bx::memSet(info, 0, sizeof(GradientInfo) );
	bx::memCopy(info->m_ID, name, sizeof(name) );

	return index;
}

static uint32_t clipFindOrAdd(ParserState* parser, const bx::StringView& id)
{
	Image* img = parser->m_Image;
	char name[SSVG_CONFIG_ID_MAX_LEN];
	copyID(name, id);

	for (uint32_t i = 0; i < img->m_NumClipPaths; ++i) {
		if (0 == bx::strCmp(parser->m_ClipInfos[i].m_ID, name) ) {
			return i;
		}
	}

	if (img->m_NumClipPaths == parser->m_ClipCapacity) {
		const uint32_t capacity = bx::max<uint32_t>(8, parser->m_ClipCapacity * 2);
		img->m_ClipPaths = (ClipPath*)bx::realloc(parser->m_Allocator, img->m_ClipPaths, sizeof(ClipPath) * capacity);
		parser->m_ClipInfos = (ClipInfo*)bx::realloc(parser->m_Allocator, parser->m_ClipInfos, sizeof(ClipInfo) * capacity);
		parser->m_ClipCapacity = capacity;
	}

	const uint32_t index = img->m_NumClipPaths++;
	ClipPath* clip = &img->m_ClipPaths[index];
	bx::memSet(clip, 0, sizeof(ClipPath) );
	clip->m_ShapeList.m_Allocator = parser->m_Allocator;
	bx::memCopy(parser->m_ClipInfos[index].m_ID, name, sizeof(name) );

	return index;
}

// url(#id)'s id (quoted or not).
static bool parseUrl(const bx::StringView& value, bx::StringView* id)
{
	const char* ptr = value.getPtr();
	const char* end = value.getTerm();
	if (!startsWith(ptr, end, "url(") ) {
		return false;
	}

	ptr = skipWhitespace(ptr + 4, end);
	if (ptr != end && (*ptr == '"' || *ptr == '\'') ) {
		++ptr;
	}

	if (ptr != end && *ptr == '#') {
		++ptr;
	}

	const char* idEnd = ptr;
	while (idEnd != end && *idEnd != ')' && *idEnd != '"' && *idEnd != '\'' && !bx::isSpace(*idEnd) ) {
		++idEnd;
	}

	id->set(ptr, idEnd);
	return true;
}

static bool parsePaint(ParserState* parser, const bx::StringView& str, Paint* paint)
{
	const bx::StringView value = trim(str);

	if (equals(value, "none") ) {
		paint->m_Type = PaintType::None;
		return true;
	}

	if (equals(value, "transparent") ) {
		paint->m_Type = PaintType::Transparent;
		return true;
	}

	if (equals(value, "currentColor") ) {
		paint->m_Type = PaintType::CurrentColor;
		return true;
	}

	bx::StringView id;
	if (parseUrl(value, &id) ) {
		paint->m_Type = PaintType::Gradient;
		paint->m_GradientID = gradientFindOrAdd(parser, id);
		return true;
	}

	uint32_t abgr;
	if (!parseColor(value, &abgr) ) {
		return false;
	}

	paint->m_Type = PaintType::Color;
	paint->m_ColorABGR = abgr;
	return true;
}

// Scans "type(value)", its separators after it skipped.
static const char* parseTransformComponent(const char* str, const char* end, bx::StringView* type, bx::StringView* value)
{
	const char* ptr = str;
	while (ptr != end && bx::isAlpha(*ptr) ) {
		++ptr;
	}

	type->set(str, ptr);
	ptr = skipWhitespace(ptr, end);
	if (ptr == end || *ptr != '(') {
		return nullptr;
	}

	const char* valuePtr = ++ptr;
	while (ptr != end && *ptr != ')') {
		++ptr;
	}

	if (ptr == end) {
		return nullptr;
	}

	value->set(valuePtr, ptr);
	return skipCommaWhitespace(ptr + 1, end);
}

static bool parseTransform(const bx::StringView& str, float* transform)
{
	const char* ptr = str.getPtr();
	const char* end = str.getTerm();

	transformIdentity(transform);
	ptr = skipWhitespace(ptr, end);
	while (ptr != end) {
		bx::StringView type, value;
		ptr = parseTransformComponent(ptr, end, &type, &value);
		if (!ptr) {
			return false;
		}

		float args[6];
		uint32_t numArgs = 0;
		const char* argPtr = value.getPtr();
		const char* argEnd = value.getTerm();
		argPtr = skipWhitespace(argPtr, argEnd);
		while (argPtr && argPtr != argEnd && numArgs < 6) {
			argPtr = parseCoord(argPtr, argEnd, &args[numArgs]);
			numArgs += argPtr ? 1 : 0;
		}

		float comp[6];
		transformIdentity(comp);
		if (equals(type, "matrix") && numArgs == 6) {
			bx::memCopy(comp, args, sizeof(comp) );
		} else if (equals(type, "translate") && numArgs >= 1) {
			comp[4] = args[0];
			comp[5] = numArgs > 1 ? args[1] : 0.0f;
		} else if (equals(type, "scale") && numArgs >= 1) {
			comp[0] = args[0];
			comp[3] = numArgs > 1 ? args[1] : args[0];
		} else if (equals(type, "rotate") && numArgs >= 1) {
			const float rad = bx::toRad(args[0]);
			const float c = bx::cos(rad);
			const float s = bx::sin(rad);
			comp[0] = c;
			comp[1] = s;
			comp[2] = -s;
			comp[3] = c;

			if (numArgs >= 3) {
				comp[4] = args[1] * (1.0f - c) + args[2] * s;
				comp[5] = args[2] * (1.0f - c) - args[1] * s;
			}
		} else if (equals(type, "skewX") && numArgs >= 1) {
			comp[2] = bx::tan(bx::toRad(args[0]) );
		} else if (equals(type, "skewY") && numArgs >= 1) {
			comp[1] = bx::tan(bx::toRad(args[0]) );
		} else {
			SSVG_WARN(false, "Unknown transform component %.*s(%.*s)", type.getLength(), type.getPtr(), value.getLength(), value.getPtr() );
		}

		transformMultiply(transform, comp);
	}

	return true;
}

static bool parseViewBox(const bx::StringView& str, float* viewBox)
{
	const char* ptr = str.getPtr();
	const char* end = str.getTerm();
	for (uint32_t i = 0; i < 4; ++i) {
		ptr = parseCoord(ptr, end, &viewBox[i]);
		if (!ptr) {
			return false;
		}
	}

	return viewBox[2] > 0.0f && viewBox[3] > 0.0f;
}

static void parsePreserveAspectRatio(const bx::StringView& str, PreserveAspectRatio::Enum* align, bool* slice)
{
	static const char* kAligns[] = {
		"xMidYMid", "xMinYMid", "xMaxYMid",
		"xMidYMin", "xMinYMin", "xMaxYMin",
		"xMidYMax", "xMinYMax", "xMaxYMax",
		"none",
	};

	const char* ptr = str.getPtr();
	const char* end = str.getTerm();
	while (ptr != end) {
		ptr = skipWhitespace(ptr, end);
		const char* word = ptr;
		while (ptr != end && !bx::isSpace(*ptr) ) {
			++ptr;
		}

		const bx::StringView token(word, ptr);
		for (uint32_t i = 0; i < BX_COUNTOF(kAligns); ++i) {
			if (equals(token, kAligns[i]) ) {
				*align = PreserveAspectRatio::Enum(i);
			}
		}

		if (equals(token, "slice") ) {
			*slice = true;
		} else if (equals(token, "meet") ) {
			*slice = false;
		}
	}
}

static bool parseDashArray(const ParserState* parser, const bx::StringView& str, ShapeAttributes* attrs)
{
	const bx::StringView value = trim(str);
	attrs->m_StrokeDashCount = 0;
	if (equals(value, "none") ) {
		return true;
	}

	float dashes[SSVG_CONFIG_DASH_MAX * 2];
	uint32_t num = 0;
	const char* ptr = value.getPtr();
	const char* end = value.getTerm();
	while (ptr != end && num < SSVG_CONFIG_DASH_MAX * 2) {
		ptr = skipCommaWhitespace(ptr, end);
		const char* start = ptr;
		while (ptr != end && !isSeparator(*ptr) ) {
			++ptr;
		}

		if (start == ptr) {
			break;
		}

		float dash;
		if (!parseLength(parser, bx::StringView(start, ptr), Axis::Diagonal, &dash) || dash < 0.0f) {
			return false;
		}

		dashes[num++] = dash;
	}

	// An odd count repeats (SVG's "5,3,2" is "5,3,2,5,3,2").
	const uint32_t count = (num & 1) ? num * 2 : num;
	float total = 0.0f;
	for (uint32_t i = 0; i < count && i < SSVG_CONFIG_DASH_MAX; ++i) {
		attrs->m_StrokeDashArray[i] = dashes[i % num];
		total += attrs->m_StrokeDashArray[i];
	}

	attrs->m_StrokeDashCount = total > 0.0f ? bx::min<uint32_t>(count, SSVG_CONFIG_DASH_MAX & ~1u) : 0;
	return true;
}

static ParseAttr::Result parseStyle(ParserState* parser, const bx::StringView& str, ShapeAttributes* attrs);

// CSS's background: its color (the value's, else a word of it's: "url(a.png) #fff"); none,
// transparent.
static void parseBackground(const bx::StringView& value, uint32_t* abgr)
{
	if (equals(value, "none") || equals(value, "transparent") ) {
		*abgr = 0;
		return;
	}

	if (parseColor(value, abgr) ) {
		return;
	}

	const char* ptr = value.getPtr();
	const char* end = value.getTerm();
	while (ptr != end) {
		ptr = skipWhitespace(ptr, end);
		const char* word = ptr;
		while (ptr != end && !bx::isSpace(*ptr) ) {
			++ptr;
		}

		if (word != ptr && parseColor(bx::StringView(word, ptr), abgr) ) {
			return;
		}
	}
}

static ParseAttr::Result parseGenericShapeAttribute(ParserState* parser, const bx::StringView& name, const bx::StringView& rawValue, ShapeAttributes* attrs)
{
	const bx::StringView value = trim(rawValue);
	const bool inherit = equals(value, "inherit");

	if (equals(name, "style") ) {
		return parseStyle(parser, value, attrs);
	} else if (equals(name, "fill") ) {
		if (!inherit && parsePaint(parser, value, &attrs->m_FillPaint) ) {
			attrs->m_Flags &= ~AttribFlags::FillPaintInherit;
		}
	} else if (equals(name, "fill-opacity") ) {
		if (!inherit && parseFraction(value, &attrs->m_FillOpacity) ) {
			attrs->m_FillOpacity = bx::clamp(attrs->m_FillOpacity, 0.0f, 1.0f);
			attrs->m_Flags &= ~AttribFlags::FillOpacityInherit;
		}
	} else if (equals(name, "fill-rule") ) {
		if (equals(value, "nonzero") || equals(value, "evenodd") ) {
			attrs->m_FillRule = equals(value, "evenodd") ? FillRule::EvenOdd : FillRule::NonZero;
			attrs->m_Flags &= ~AttribFlags::FillRuleInherit;
		}
	} else if (equals(name, "clip-rule") ) {
		if (equals(value, "nonzero") || equals(value, "evenodd") ) {
			attrs->m_ClipRule = equals(value, "evenodd") ? FillRule::EvenOdd : FillRule::NonZero;
			attrs->m_Flags &= ~AttribFlags::ClipRuleInherit;
		}
	} else if (equals(name, "clip-path") ) {
		bx::StringView id;
		if (parseUrl(value, &id) && !id.isEmpty() ) {
			attrs->m_ClipPathID = clipFindOrAdd(parser, id) + 1;
		} else if (equals(value, "none") ) {
			attrs->m_ClipPathID = 0;
		}
	} else if (equals(name, "stroke") ) {
		if (!inherit && parsePaint(parser, value, &attrs->m_StrokePaint) ) {
			attrs->m_Flags &= ~AttribFlags::StrokePaintInherit;
		}
	} else if (equals(name, "stroke-width") ) {
		if (!inherit && parseLength(parser, value, Axis::Diagonal, &attrs->m_StrokeWidth) ) {
			attrs->m_StrokeWidth = bx::max(attrs->m_StrokeWidth, 0.0f);
			attrs->m_Flags &= ~AttribFlags::StrokeWidthInherit;
		}
	} else if (equals(name, "stroke-opacity") ) {
		if (!inherit && parseFraction(value, &attrs->m_StrokeOpacity) ) {
			attrs->m_StrokeOpacity = bx::clamp(attrs->m_StrokeOpacity, 0.0f, 1.0f);
			attrs->m_Flags &= ~AttribFlags::StrokeOpacityInherit;
		}
	} else if (equals(name, "stroke-linecap") ) {
		static const char* kCaps[] = { "butt", "round", "square" };
		for (uint32_t i = 0; i < BX_COUNTOF(kCaps); ++i) {
			if (equals(value, kCaps[i]) ) {
				attrs->m_StrokeLineCap = LineCap::Enum(i);
				attrs->m_Flags &= ~AttribFlags::StrokeLineCapInherit;
			}
		}
	} else if (equals(name, "stroke-linejoin") ) {
		static const char* kJoins[] = { "miter", "round", "bevel" };
		for (uint32_t i = 0; i < BX_COUNTOF(kJoins); ++i) {
			if (equals(value, kJoins[i]) ) {
				attrs->m_StrokeLineJoin = LineJoin::Enum(i);
				attrs->m_Flags &= ~AttribFlags::StrokeLineJoinInherit;
			}
		}
	} else if (equals(name, "stroke-miterlimit") ) {
		if (!inherit && parseFraction(value, &attrs->m_StrokeMiterLimit) ) {
			attrs->m_StrokeMiterLimit = bx::max(attrs->m_StrokeMiterLimit, 1.0f);
			attrs->m_Flags &= ~AttribFlags::StrokeMiterLimitInherit;
		}
	} else if (equals(name, "stroke-dasharray") ) {
		if (!inherit && parseDashArray(parser, value, attrs) ) {
			attrs->m_Flags &= ~AttribFlags::StrokeDashArrayInherit;
		}
	} else if (equals(name, "stroke-dashoffset") ) {
		if (!inherit && parseLength(parser, value, Axis::Diagonal, &attrs->m_StrokeDashOffset) ) {
			attrs->m_Flags &= ~AttribFlags::StrokeDashOffsetInherit;
		}
	} else if (equals(name, "opacity") ) {
		if (parseFraction(value, &attrs->m_Opacity) ) {
			attrs->m_Opacity = bx::clamp(attrs->m_Opacity, 0.0f, 1.0f);
		}
	} else if (equals(name, "display") ) {
		attrs->m_Displayed = !equals(value, "none");
	} else if (equals(name, "color") ) {
		uint32_t abgr;
		if (!inherit && !equals(value, "currentColor") && parseColor(value, &abgr) ) {
			attrs->m_ColorABGR = abgr;
			attrs->m_Flags &= ~AttribFlags::ColorInherit;
		}
	} else if (equals(name, "visibility") ) {
		if (!inherit) {
			attrs->m_Visible = equals(value, "visible");
			attrs->m_Flags &= ~AttribFlags::VisibilityInherit;
		}
	} else if (equals(name, "transform") ) {
		float transform[6];
		if (parseTransform(value, transform) ) {
			bx::memCopy(attrs->m_Transform, transform, sizeof(transform) );
		}
	} else if (equals(name, "id") ) {
		shapeAttrsSetID(attrs, value);
	} else if (equals(name, "class") ) {
		shapeAttrsSetClass(attrs, value);
	} else if (equals(name, "font-family") ) {
		if (!inherit) {
			shapeAttrsSetFontFamily(attrs, value);
			attrs->m_Flags &= ~AttribFlags::FontFamilyInherit;
		}
	} else if (equals(name, "font-size") ) {
		if (!inherit && parseLength(parser, value, Axis::Diagonal, &attrs->m_FontSize) ) {
			attrs->m_Flags &= ~AttribFlags::FontSizeInherit;
		}
	} else {
		return ParseAttr::Unknown;
	}

	return ParseAttr::OK;
}

// "name: value; ...", each a presentation attribute.
static ParseAttr::Result parseStyle(ParserState* parser, const bx::StringView& str, ShapeAttributes* attrs)
{
	const char* ptr = str.getPtr();
	const char* end = str.getTerm();
	while (ptr != end) {
		const char* declaration = ptr;
		while (ptr != end && *ptr != ';') {
			++ptr;
		}

		const bx::StringView text(declaration, ptr);
		ptr = ptr != end ? ptr + 1 : ptr;

		const char* colon = text.getPtr();
		while (colon != text.getTerm() && *colon != ':') {
			++colon;
		}

		if (colon == text.getTerm() ) {
			continue;
		}

		const bx::StringView name = trim(bx::StringView(text.getPtr(), colon) );
		bx::StringView value = trim(bx::StringView(colon + 1, text.getTerm() ) );

		// "!important" changes nothing here.
		const char* bang = value.getPtr();
		while (bang != value.getTerm() && *bang != '!') {
			++bang;
		}

		value = trim(bx::StringView(value.getPtr(), bang) );
		if (nullptr != parser->m_Background && (equals(name, "background") || equals(name, "background-color") ) ) {
			parseBackground(value, parser->m_Background);
		} else if (!equals(name, "style") ) {
			parseGenericShapeAttribute(parser, name, value, attrs);
		}
	}

	return ParseAttr::OK;
}

// What's between the tags: skipped till the next '<'.
static NodeType::Enum parserNext(ParserState* parser, Element* element)
{
	const char* end = parser->m_End;
	for (;;) {
		const char* ptr = parser->m_Ptr;
		while (ptr != end && *ptr != '<') {
			++ptr;
		}

		if (ptr == end) {
			parser->m_Ptr = end;
			return NodeType::End;
		}

		if (startsWith(ptr, end, "<!--") ) {
			const char* close = ptr + 4;
			while (close != end && !startsWith(close, end, "-->") ) {
				++close;
			}
			parser->m_Ptr = close != end ? close + 3 : end;
			continue;
		}

		if (startsWith(ptr, end, "<![CDATA[") ) {
			const char* close = ptr + 9;
			while (close != end && !startsWith(close, end, "]]>") ) {
				++close;
			}
			parser->m_Ptr = close != end ? close + 3 : end;
			continue;
		}

		if (startsWith(ptr, end, "<?") ) {
			const char* close = ptr + 2;
			while (close != end && !startsWith(close, end, "?>") ) {
				++close;
			}
			parser->m_Ptr = close != end ? close + 2 : end;
			continue;
		}

		if (startsWith(ptr, end, "<!") ) {
			// <!DOCTYPE ... [ ... ]>: its internal subset's brackets nest.
			const char* close = ptr + 2;
			uint32_t depth = 0;
			while (close != end && !(*close == '>' && depth == 0) ) {
				depth += *close == '[' ? 1 : 0;
				depth -= *close == ']' && depth > 0 ? 1 : 0;
				++close;
			}
			parser->m_Ptr = close != end ? close + 1 : end;
			continue;
		}

		const bool closing = ptr + 1 != end && ptr[1] == '/';
		ptr = skipWhitespace(ptr + (closing ? 2 : 1), end);

		const char* name = ptr;
		while (ptr != end && !bx::isSpace(*ptr) && *ptr != '>' && *ptr != '/') {
			++ptr;
		}

		element->m_Name.set(name, ptr);
		element->m_NumAttrs = 0;
		element->m_Empty = false;

		if (closing) {
			while (ptr != end && *ptr != '>') {
				++ptr;
			}
			parser->m_Ptr = ptr != end ? ptr + 1 : end;
			return NodeType::Close;
		}

		for (;;) {
			ptr = skipWhitespace(ptr, end);
			if (ptr == end) {
				break;
			}

			if (*ptr == '>') {
				++ptr;
				break;
			}

			if (*ptr == '/') {
				element->m_Empty = ptr + 1 != end && ptr[1] == '>';
				ptr += element->m_Empty ? 2 : 1;
				if (element->m_Empty) {
					break;
				}
				continue;
			}

			const char* attrName = ptr;
			while (ptr != end && !bx::isSpace(*ptr) && *ptr != '=' && *ptr != '>' && *ptr != '/') {
				++ptr;
			}

			const char* attrNameEnd = ptr;
			ptr = skipWhitespace(ptr, end);
			if (ptr == end || *ptr != '=') {
				continue; // A name without a value: nothing.
			}

			ptr = skipWhitespace(ptr + 1, end);
			if (ptr == end || (*ptr != '"' && *ptr != '\'') ) {
				continue;
			}

			const char quote = *ptr++;
			const char* value = ptr;
			while (ptr != end && *ptr != quote) {
				++ptr;
			}

			if (element->m_NumAttrs < kMaxAttributes) {
				Attribute* attr = &element->m_Attrs[element->m_NumAttrs++];
				attr->m_Name.set(attrName, attrNameEnd);
				attr->m_Value.set(value, ptr);
			}

			ptr = ptr != end ? ptr + 1 : end;
		}

		parser->m_Ptr = ptr;
		return NodeType::Open;
	}
}

// What's in the element just opened, skipped to its end.
static void parserSkipChildren(ParserState* parser)
{
	uint32_t depth = 1;
	Element element;
	while (depth != 0) {
		switch (parserNext(parser, &element) ) {
		case NodeType::End:
			return;
		case NodeType::Close:
			--depth;
			break;
		case NodeType::Open:
			depth += element.m_Empty ? 0 : 1;
			break;
		}
	}
}

static const bx::StringView* findAttribute(const Element* element, const char* name)
{
	for (uint32_t i = 0; i < element->m_NumAttrs; ++i) {
		if (equals(element->m_Attrs[i].m_Name, name) ) {
			return &element->m_Attrs[i].m_Value;
		}
	}

	return nullptr;
}

bool pathFromString(Path* path, const bx::StringView& str, uint32_t flags)
{
	const char* ptr = str.getPtr();
	const char* end = str.getTerm();
	float firstX = 0.0f;
	float firstY = 0.0f;
	float lastX = 0.0f;
	float lastY = 0.0f;
	float lastCPX = 0.0f;
	float lastCPY = 0.0f;
	char command = 0;
	char lastCommand = 0;

	for (;;) {
		ptr = skipCommaWhitespace(ptr, end);
		if (ptr == end) {
			break;
		}

		if (bx::isAlpha(*ptr) ) {
			command = *ptr++;
		} else if (command == 0 || bx::toLower(command) == 'z') {
			break; // Numbers with no command for them: the rest's an error, what's before stays.
		}

		const char lower = bx::toLower(command);
		const bool relative = command == lower;
		float arg[7];
		uint32_t numArgs = 0;

		switch (lower) {
		case 'm':
		case 'l':
		case 't':
			numArgs = 2;
			break;
		case 'h':
		case 'v':
			numArgs = 1;
			break;
		case 'c':
			numArgs = 6;
			break;
		case 's':
		case 'q':
			numArgs = 4;
			break;
		case 'a':
			numArgs = 7;
			break;
		case 'z':
			numArgs = 0;
			break;
		default:
			ptr = end; // Not a command: the rest's an error.
			continue;
		}

		bool ok = true;
		for (uint32_t i = 0; i < numArgs && ok; ++i) {
			ptr = (lower == 'a' && (i == 3 || i == 4) )
				? parseFlag(ptr, end, &arg[i])
				: parseCoord(ptr, end, &arg[i])
				;
			ok = nullptr != ptr;
		}

		if (!ok) {
			break;
		}

		const float offsetX = relative ? lastX : 0.0f;
		const float offsetY = relative ? lastY : 0.0f;

		switch (lower) {
		case 'm': {
			PathCmd* cmd = pathAllocCommand(path, PathCmdType::MoveTo);
			cmd->m_Data[0] = firstX = lastX = arg[0] + offsetX;
			cmd->m_Data[1] = firstY = lastY = arg[1] + offsetY;

			// Pairs after a moveto are linetos, relative if it was.
			command = relative ? 'l' : 'L';
		}
		break;
		case 'l': {
			PathCmd* cmd = pathAllocCommand(path, PathCmdType::LineTo);
			cmd->m_Data[0] = lastX = arg[0] + offsetX;
			cmd->m_Data[1] = lastY = arg[1] + offsetY;
		}
		break;
		case 'h': {
			PathCmd* cmd = pathAllocCommand(path, PathCmdType::LineTo);
			cmd->m_Data[0] = lastX = arg[0] + offsetX;
			cmd->m_Data[1] = lastY;
		}
		break;
		case 'v': {
			PathCmd* cmd = pathAllocCommand(path, PathCmdType::LineTo);
			cmd->m_Data[0] = lastX;
			cmd->m_Data[1] = lastY = arg[0] + offsetY;
		}
		break;
		case 'z':
			pathAllocCommand(path, PathCmdType::ClosePath);
			lastX = firstX;
			lastY = firstY;
			break;
		case 'c': {
			PathCmd* cmd = pathAllocCommand(path, PathCmdType::CubicTo);
			for (uint32_t i = 0; i < 6; i += 2) {
				cmd->m_Data[i + 0] = arg[i + 0] + offsetX;
				cmd->m_Data[i + 1] = arg[i + 1] + offsetY;
			}
			lastCPX = cmd->m_Data[2];
			lastCPY = cmd->m_Data[3];
			lastX = cmd->m_Data[4];
			lastY = cmd->m_Data[5];
		}
		break;
		case 's': {
			PathCmd* cmd = pathAllocCommand(path, PathCmdType::CubicTo);
			const char previous = bx::toLower(lastCommand);
			const bool reflect = previous == 'c' || previous == 's';
			cmd->m_Data[0] = reflect ? 2.0f * lastX - lastCPX : lastX;
			cmd->m_Data[1] = reflect ? 2.0f * lastY - lastCPY : lastY;
			cmd->m_Data[2] = arg[0] + offsetX;
			cmd->m_Data[3] = arg[1] + offsetY;
			cmd->m_Data[4] = arg[2] + offsetX;
			cmd->m_Data[5] = arg[3] + offsetY;
			lastCPX = cmd->m_Data[2];
			lastCPY = cmd->m_Data[3];
			lastX = cmd->m_Data[4];
			lastY = cmd->m_Data[5];
		}
		break;
		case 'q': {
			PathCmd* cmd = pathAllocCommand(path, PathCmdType::QuadraticTo);
			cmd->m_Data[0] = lastCPX = arg[0] + offsetX;
			cmd->m_Data[1] = lastCPY = arg[1] + offsetY;
			cmd->m_Data[2] = lastX = arg[2] + offsetX;
			cmd->m_Data[3] = lastY = arg[3] + offsetY;

			if ( (flags & ImageLoadFlags::ConvertQuadToCubicBezier) != 0) {
				pathConvertCommand(path, path->m_NumCommands - 1, PathCmdType::CubicTo);
			}
		}
		break;
		case 't': {
			PathCmd* cmd = pathAllocCommand(path, PathCmdType::QuadraticTo);
			const char previous = bx::toLower(lastCommand);
			const bool reflect = previous == 'q' || previous == 't';
			cmd->m_Data[0] = lastCPX = reflect ? 2.0f * lastX - lastCPX : lastX;
			cmd->m_Data[1] = lastCPY = reflect ? 2.0f * lastY - lastCPY : lastY;
			cmd->m_Data[2] = lastX = arg[0] + offsetX;
			cmd->m_Data[3] = lastY = arg[1] + offsetY;

			if ( (flags & ImageLoadFlags::ConvertQuadToCubicBezier) != 0) {
				pathConvertCommand(path, path->m_NumCommands - 1, PathCmdType::CubicTo);
			}
		}
		break;
		case 'a': {
			PathCmd* cmd = pathAllocCommand(path, PathCmdType::ArcTo);
			cmd->m_Data[0] = bx::abs(arg[0]);
			cmd->m_Data[1] = bx::abs(arg[1]);
			cmd->m_Data[2] = arg[2];
			cmd->m_Data[3] = arg[3];
			cmd->m_Data[4] = arg[4];
			cmd->m_Data[5] = lastX = arg[5] + offsetX;
			cmd->m_Data[6] = lastY = arg[6] + offsetY;

			if ( (flags & ImageLoadFlags::ConvertArcToCubicBezier) != 0) {
				pathConvertCommand(path, path->m_NumCommands - 1, PathCmdType::CubicTo);
			}
		}
		break;
		default:
			break;
		}

		lastCommand = lower == 'm' ? 'm' : command;
	}

	pathShrinkToFit(path);

	return true;
}

bool pointListFromString(PointList* ptList, const bx::StringView& str)
{
	const char* ptr = str.getPtr();
	const char* end = str.getTerm();
	for (;;) {
		float x = 0.0f;
		float y = 0.0f;
		ptr = parseCoord(ptr, end, &x);
		ptr = nullptr != ptr ? parseCoord(ptr, end, &y) : nullptr;
		if (nullptr == ptr) {
			break;
		}

		float* pt = pointListAllocPoints(ptList, 1);
		pt[0] = x;
		pt[1] = y;
	}

	pointListShrinkToFit(ptList);

	return true;
}

static void parseShapeAttribute(ParserState* parser, Shape* shape, const bx::StringView& name, const bx::StringView& value)
{
	struct Field
	{
		ShapeType::Enum m_Type;
		const char* m_Name;
		ptrdiff_t m_Offset;
		Axis::Enum m_Axis;
	};

	static const Field kFields[] = {
		{ ShapeType::Rect,    "x",      BX_OFFSETOF(Shape, m_Rect.x),          Axis::X        },
		{ ShapeType::Rect,    "y",      BX_OFFSETOF(Shape, m_Rect.y),          Axis::Y        },
		{ ShapeType::Rect,    "width",  BX_OFFSETOF(Shape, m_Rect.width),      Axis::X        },
		{ ShapeType::Rect,    "height", BX_OFFSETOF(Shape, m_Rect.height),     Axis::Y        },
		{ ShapeType::Rect,    "rx",     BX_OFFSETOF(Shape, m_Rect.rx),         Axis::X        },
		{ ShapeType::Rect,    "ry",     BX_OFFSETOF(Shape, m_Rect.ry),         Axis::Y        },
		{ ShapeType::Circle,  "cx",     BX_OFFSETOF(Shape, m_Circle.cx),       Axis::X        },
		{ ShapeType::Circle,  "cy",     BX_OFFSETOF(Shape, m_Circle.cy),       Axis::Y        },
		{ ShapeType::Circle,  "r",      BX_OFFSETOF(Shape, m_Circle.r),        Axis::Diagonal },
		{ ShapeType::Ellipse, "cx",     BX_OFFSETOF(Shape, m_Ellipse.cx),      Axis::X        },
		{ ShapeType::Ellipse, "cy",     BX_OFFSETOF(Shape, m_Ellipse.cy),      Axis::Y        },
		{ ShapeType::Ellipse, "rx",     BX_OFFSETOF(Shape, m_Ellipse.rx),      Axis::X        },
		{ ShapeType::Ellipse, "ry",     BX_OFFSETOF(Shape, m_Ellipse.ry),      Axis::Y        },
		{ ShapeType::Line,    "x1",     BX_OFFSETOF(Shape, m_Line.x1),         Axis::X        },
		{ ShapeType::Line,    "y1",     BX_OFFSETOF(Shape, m_Line.y1),         Axis::Y        },
		{ ShapeType::Line,    "x2",     BX_OFFSETOF(Shape, m_Line.x2),         Axis::X        },
		{ ShapeType::Line,    "y2",     BX_OFFSETOF(Shape, m_Line.y2),         Axis::Y        },
		{ ShapeType::Image,   "x",      BX_OFFSETOF(Shape, m_ImageRef.x),      Axis::X        },
		{ ShapeType::Image,   "y",      BX_OFFSETOF(Shape, m_ImageRef.y),      Axis::Y        },
		{ ShapeType::Image,   "width",  BX_OFFSETOF(Shape, m_ImageRef.width),  Axis::X        },
		{ ShapeType::Image,   "height", BX_OFFSETOF(Shape, m_ImageRef.height), Axis::Y        },
	};

	for (uint32_t i = 0; i < BX_COUNTOF(kFields); ++i) {
		const Field& field = kFields[i];
		if (field.m_Type == shape->m_Type && equals(name, field.m_Name) ) {
			float* dst = (float*)( (uint8_t*)shape + field.m_Offset);
			parseLength(parser, value, field.m_Axis, dst);
			return;
		}
	}

	if (shape->m_Type == ShapeType::Path && equals(name, "d") ) {
		pathFromString(&shape->m_Path, value, parser->m_Flags);
		return;
	}

	if (shape->m_Type == ShapeType::Image) {
		ImageRef* ref = &shape->m_ImageRef;

		// href over xlink:href (SVG 2), whichever comes first.
		const bool href = equals(name, "href");
		if (href || (equals(name, "xlink:href") && nullptr == ref->m_Href) ) {
			const bx::StringView uri = trim(value);
			bx::free(shape->m_Allocator, ref->m_Href);
			ref->m_HrefLength = uint32_t(uri.getLength() );
			ref->m_Href = (char*)bx::alloc(shape->m_Allocator, ref->m_HrefLength + 1);
			bx::memCopy(ref->m_Href, uri.getPtr(), ref->m_HrefLength);
			ref->m_Href[ref->m_HrefLength] = '\0';
		} else if (equals(name, "preserveAspectRatio") ) {
			parsePreserveAspectRatio(value, &ref->m_Align, &ref->m_Slice);
		}
		return;
	}

	if ( (shape->m_Type == ShapeType::Polyline || shape->m_Type == ShapeType::Polygon) && equals(name, "points") ) {
		const bool toPath = shape->m_Type == ShapeType::Polygon
			? (parser->m_Flags & ImageLoadFlags::ConvertPolygonsToPaths) != 0
			: (parser->m_Flags & ImageLoadFlags::ConvertPolylinesToPaths) != 0
			;

		PointList ptList;
		bx::memSet(&ptList, 0, sizeof(PointList) );
		ptList.m_Allocator = shape->m_Allocator;
		pointListFromString(&ptList, value);

		if (toPath && ptList.m_NumPoints >= 2) {
			const ShapeType::Enum type = shape->m_Type;
			pointListFree(&shape->m_PointList);
			bx::memSet(&shape->m_Path, 0, sizeof(Path) );
			shape->m_Path.m_Allocator = shape->m_Allocator;
			shape->m_Type = ShapeType::Path;

			for (uint32_t i = 0; i < ptList.m_NumPoints; ++i) {
				PathCmd* cmd = pathAllocCommand(&shape->m_Path, i == 0 ? PathCmdType::MoveTo : PathCmdType::LineTo);
				cmd->m_Data[0] = ptList.m_Coords[i * 2 + 0];
				cmd->m_Data[1] = ptList.m_Coords[i * 2 + 1];
			}

			if (type == ShapeType::Polygon) {
				pathAllocCommand(&shape->m_Path, PathCmdType::ClosePath);
			}

			pointListFree(&ptList);
		} else {
			pointListFree(&shape->m_PointList);
			bx::memCopy(&shape->m_PointList, &ptList, sizeof(PointList) );
		}
	}
}

static uint32_t cssMatch(const ParserState* parser, const Element* element, uint32_t* matches, uint32_t maxMatches);

// Its attributes: the presentation ones, its own (the shape's), the stylesheet's rules over them,
// then its style's.
static void parseAttributes(ParserState* parser, const Element* element, Shape* shape, ShapeAttributes* attrs)
{
	const bx::StringView* style = nullptr;
	for (uint32_t i = 0; i < element->m_NumAttrs; ++i) {
		const Attribute& attr = element->m_Attrs[i];
		if (equals(attr.m_Name, "style") ) {
			style = &attr.m_Value;
			continue;
		}

		if (ParseAttr::Unknown == parseGenericShapeAttribute(parser, attr.m_Name, attr.m_Value, attrs) && nullptr != shape) {
			parseShapeAttribute(parser, shape, attr.m_Name, attr.m_Value);
		}
	}

	uint32_t matches[32];
	const uint32_t numMatches = cssMatch(parser, element, matches, BX_COUNTOF(matches) );
	for (uint32_t i = 0; i < numMatches; ++i) {
		parseStyle(parser, parser->m_Rules[matches[i]].m_Declarations, attrs);
	}

	if (nullptr != style) {
		parseStyle(parser, *style, attrs);
	}
}

// A stop's offset, its color, its opacity.
static void cssAddRule(ParserState* parser, const bx::StringView& selector, const bx::StringView& declarations)
{
	const char* ptr = selector.getPtr();
	const char* end = selector.getTerm();
	if (ptr == end) {
		return;
	}

	CssRule rule;
	bx::memSet(&rule, 0, sizeof(CssRule) );
	rule.m_Declarations = declarations;
	rule.m_Order = parser->m_NumRules;

	// A compound selector only: a combinator (a space, '>', '+', '~') or an attribute or pseudo
	// selector, the rule isn't used.
	const char* type = ptr;
	while (ptr != end && (bx::isAlphaNum(*ptr) || *ptr == '-' || *ptr == '_' || *ptr == '*') ) {
		++ptr;
	}

	if (ptr != type && !(ptr - type == 1 && *type == '*') ) {
		rule.m_Type.set(type, ptr);
		rule.m_Specificity += 1;
	}

	while (ptr != end) {
		const char kind = *ptr;
		if (kind != '.' && kind != '#') {
			return;
		}

		const char* name = ++ptr;
		while (ptr != end && (bx::isAlphaNum(*ptr) || *ptr == '-' || *ptr == '_') ) {
			++ptr;
		}

		if (name == ptr) {
			return;
		}

		if (kind == '#') {
			rule.m_ID.set(name, ptr);
			rule.m_Specificity += 100;
		} else if (rule.m_NumClasses < BX_COUNTOF(rule.m_Classes) ) {
			rule.m_Classes[rule.m_NumClasses++].set(name, ptr);
			rule.m_Specificity += 10;
		} else {
			return;
		}
	}

	if (parser->m_NumRules == parser->m_RuleCapacity) {
		parser->m_RuleCapacity = bx::max<uint32_t>(16, parser->m_RuleCapacity * 2);
		parser->m_Rules = (CssRule*)bx::realloc(parser->m_Allocator, parser->m_Rules, sizeof(CssRule) * parser->m_RuleCapacity);
	}

	parser->m_Rules[parser->m_NumRules++] = rule;
}

// A stylesheet: its rules (selectors and their declarations); comments and at-rules (@media's
// blocks too) skipped.
static void cssParse(ParserState* parser, const char* ptr, const char* end)
{
	while (ptr != end) {
		ptr = skipWhitespace(ptr, end);
		if (ptr == end) {
			break;
		}

		if (startsWith(ptr, end, "/*") ) {
			ptr += 2;
			while (ptr != end && !startsWith(ptr, end, "*/") ) {
				++ptr;
			}
			ptr = ptr != end ? ptr + 2 : end;
			continue;
		}

		if (startsWith(ptr, end, "<!--") || startsWith(ptr, end, "-->") ) {
			ptr += *ptr == '<' ? 4 : 3;
			continue;
		}

		const bool atRule = *ptr == '@';
		const char* selector = ptr;
		while (ptr != end && *ptr != '{' && *ptr != ';') {
			++ptr;
		}

		if (ptr == end) {
			break;
		}

		if (*ptr == ';') {
			++ptr; // @import, @charset
			continue;
		}

		const bx::StringView selectors(selector, ptr);
		const char* body = ++ptr;
		uint32_t depth = 1;
		while (ptr != end && depth != 0) {
			depth += *ptr == '{' ? 1 : 0;
			depth -= *ptr == '}' ? 1 : 0;
			++ptr;
		}

		if (atRule) {
			continue;
		}

		const bx::StringView declarations(body, depth == 0 ? ptr - 1 : ptr);
		const char* sel = selectors.getPtr();
		const char* selEnd = selectors.getTerm();
		while (sel != selEnd) {
			const char* start = sel;
			while (sel != selEnd && *sel != ',') {
				++sel;
			}

			cssAddRule(parser, trim(bx::StringView(start, sel) ), declarations);
			sel = sel != selEnd ? sel + 1 : sel;
		}
	}
}

static int32_t idCompare(const void* lhs, const void* rhs)
{
	const IdEntry* a = (const IdEntry*)lhs;
	const IdEntry* b = (const IdEntry*)rhs;
	const int32_t result = bx::strCmp(a->m_ID, b->m_ID);
	if (result != 0) {
		return result;
	}

	const uintptr_t aStart = uintptr_t(a->m_Start);
	const uintptr_t bStart = uintptr_t(b->m_Start);
	return aStart < bStart ? -1 : aStart > bStart ? 1 : 0;
}

static void idAdd(ParserState* parser, const bx::StringView& id, const char* start)
{
	if (parser->m_NumIds == parser->m_IdCapacity) {
		parser->m_IdCapacity = parser->m_IdCapacity != 0 ? parser->m_IdCapacity * 2 : 64;
		parser->m_Ids = (IdEntry*)bx::realloc(parser->m_Allocator, parser->m_Ids, sizeof(IdEntry) * parser->m_IdCapacity);
	}

	IdEntry* entry = &parser->m_Ids[parser->m_NumIds++];
	entry->m_ID = id;
	entry->m_Start = start;
}

// Where the (first) element with the id starts, nullptr if there's none.
static const char* idFind(const ParserState* parser, const bx::StringView& id)
{
	const IdEntry key = { id, nullptr };
	const uint32_t index = bx::lowerBound(key, parser->m_Ids, parser->m_NumIds, idCompare);
	return index < parser->m_NumIds && bx::strCmp(parser->m_Ids[index].m_ID, id) == 0
		? parser->m_Ids[index].m_Start
		: nullptr
		;
}

// Every <style>'s rules, wherever it is, and every element's id, before the shapes.
static void parserCollect(ParserState* parser)
{
	const char* start = parser->m_Ptr;
	Element element;
	for (;;) {
		const char* elementStart = parser->m_Ptr;
		const NodeType::Enum type = parserNext(parser, &element);
		if (type == NodeType::End) {
			break;
		}

		if (type != NodeType::Open) {
			continue;
		}

		const bx::StringView* id = findAttribute(&element, "id");
		if (nullptr != id && !trim(*id).isEmpty() ) {
			idAdd(parser, trim(*id), elementStart);
		}

		if (element.m_Empty || !equals(element.m_Name, "style") ) {
			continue;
		}

		const char* end = parser->m_End;
		const char* text = parser->m_Ptr;
		const char* close = text;
		while (close != end && !startsWith(close, end, "</style") ) {
			++close;
		}

		// Its text, a CDATA section's markers left out.
		const char* ptr = text;
		while (ptr != close) {
			if (startsWith(ptr, close, "<![CDATA[") ) {
				const char* cdata = ptr + 9;
				const char* cdataEnd = cdata;
				while (cdataEnd != close && !startsWith(cdataEnd, close, "]]>") ) {
					++cdataEnd;
				}
				cssParse(parser, cdata, cdataEnd);
				ptr = cdataEnd != close ? cdataEnd + 3 : close;
			} else {
				const char* run = ptr;
				while (ptr != close && !startsWith(ptr, close, "<![CDATA[") ) {
					++ptr;
				}
				cssParse(parser, run, ptr);
			}
		}

		parser->m_Ptr = close;
	}

	bx::quickSort(parser->m_Ids, parser->m_NumIds, idCompare);
	parser->m_Ptr = start;
}

static bool cssHasClass(const bx::StringView& classes, const bx::StringView& name)
{
	const char* ptr = classes.getPtr();
	const char* end = classes.getTerm();
	while (ptr != end) {
		ptr = skipWhitespace(ptr, end);
		const char* word = ptr;
		while (ptr != end && !bx::isSpace(*ptr) ) {
			++ptr;
		}

		if (word != ptr && 0 == bx::strCmp(bx::StringView(word, ptr), name) ) {
			return true;
		}
	}

	return false;
}

static bool cssMatches(const CssRule& rule, const Element* element)
{
	if (!rule.m_Type.isEmpty() && 0 != bx::strCmp(rule.m_Type, element->m_Name) ) {
		return false;
	}

	if (!rule.m_ID.isEmpty() ) {
		const bx::StringView* id = findAttribute(element, "id");
		if (nullptr == id || 0 != bx::strCmp(trim(*id), rule.m_ID) ) {
			return false;
		}
	}

	if (rule.m_NumClasses != 0) {
		const bx::StringView* classes = findAttribute(element, "class");
		if (nullptr == classes) {
			return false;
		}

		for (uint32_t i = 0; i < rule.m_NumClasses; ++i) {
			if (!cssHasClass(*classes, rule.m_Classes[i]) ) {
				return false;
			}
		}
	}

	return true;
}

// The rules matching element, in the cascade's order (specificity, then the stylesheet's).
static uint32_t cssMatch(const ParserState* parser, const Element* element, uint32_t* matches, uint32_t maxMatches)
{
	uint32_t num = 0;
	for (uint32_t i = 0; i < parser->m_NumRules && num < maxMatches; ++i) {
		if (cssMatches(parser->m_Rules[i], element) ) {
			uint32_t at = num++;
			const CssRule& rule = parser->m_Rules[i];
			while (at > 0 && parser->m_Rules[matches[at - 1]].m_Specificity > rule.m_Specificity) {
				matches[at] = matches[at - 1];
				--at;
			}
			matches[at] = i;
		}
	}

	return num;
}

static void parseStopProperty(const bx::StringView& name, const bx::StringView& value, float* offset, uint32_t* color, float* opacity)
{
	if (equals(name, "offset") ) {
		parseFraction(value, offset);
	} else if (equals(name, "stop-color") ) {
		parseColor(value, color);
	} else if (equals(name, "stop-opacity") ) {
		parseFraction(value, opacity);
	}
}

static void parseStop(ParserState* parser, const Element* element, Gradient* gradient)
{
	float offset = 0.0f;
	uint32_t color = 0xFF000000;
	float opacity = 1.0f;

	const bx::StringView* style = nullptr;
	for (uint32_t i = 0; i < element->m_NumAttrs; ++i) {
		const Attribute& attr = element->m_Attrs[i];
		if (equals(attr.m_Name, "style") ) {
			style = &attr.m_Value;
		} else {
			parseStopProperty(attr.m_Name, attr.m_Value, &offset, &color, &opacity);
		}
	}

	// The stylesheet's declarations over its attributes, its style's over them.
	uint32_t matches[16];
	const uint32_t numMatches = cssMatch(parser, element, matches, BX_COUNTOF(matches) );
	for (uint32_t i = 0; i <= numMatches; ++i) {
	const bx::StringView* declarations = i < numMatches ? &parser->m_Rules[matches[i]].m_Declarations : style;
	const char* ptr = nullptr != declarations ? declarations->getPtr() : nullptr;
	const char* end = nullptr != declarations ? declarations->getTerm() : nullptr;
	while (ptr != end) {
		const char* declaration = ptr;
		while (ptr != end && *ptr != ';') {
			++ptr;
		}

		const bx::StringView text(declaration, ptr);
		ptr = ptr != end ? ptr + 1 : ptr;

		const char* colon = text.getPtr();
		while (colon != text.getTerm() && *colon != ':') {
			++colon;
		}

		if (colon != text.getTerm() ) {
			parseStopProperty(trim(bx::StringView(text.getPtr(), colon) ), trim(bx::StringView(colon + 1, text.getTerm() ) ), &offset, &color, &opacity);
		}
	}
	}

	gradient->m_Stops = (GradientStop*)bx::realloc(parser->m_Allocator, gradient->m_Stops, sizeof(GradientStop) * (gradient->m_NumStops + 1) );

	// Offsets don't go back: one under the one before is that one's.
	const float previous = gradient->m_NumStops ? gradient->m_Stops[gradient->m_NumStops - 1].m_Offset : 0.0f;
	GradientStop* stop = &gradient->m_Stops[gradient->m_NumStops++];
	stop->m_Offset = bx::max(bx::clamp(offset, 0.0f, 1.0f), previous);

	const uint32_t alpha = toByte(float(color >> 24) * bx::clamp(opacity, 0.0f, 1.0f) );
	stop->m_ColorABGR = (color & 0x00FFFFFF) | (alpha << 24);
}

static void parseGradient(ParserState* parser, const Element* element, GradientType::Enum type)
{
	const bx::StringView* id = findAttribute(element, "id");
	const uint32_t index = gradientFindOrAdd(parser, nullptr != id ? trim(*id) : bx::StringView() );
	Gradient* gradient = &parser->m_Image->m_Gradients[index];
	GradientInfo* info = &parser->m_GradientInfos[index];

	if (gradient->m_Defined) {
		// The same id again: the first's kept.
		if (!element->m_Empty) {
			parserSkipChildren(parser);
		}
		return;
	}

	gradient->m_Defined = true;
	gradient->m_Type = type;
	info->m_Set = GradientSet::Type;

	static const char* kLinear[] = { "x1", "y1", "x2", "y2" };
	static const char* kRadial[] = { "cx", "cy", "r", "fx", "fy" };
	const char* const* coords = type == GradientType::Linear ? kLinear : kRadial;
	const uint32_t numCoords = type == GradientType::Linear ? 4 : 5;

	for (uint32_t i = 0; i < element->m_NumAttrs; ++i) {
		const bx::StringView& name = element->m_Attrs[i].m_Name;
		const bx::StringView value = trim(element->m_Attrs[i].m_Value);

		if (equals(name, "gradientUnits") ) {
			gradient->m_Units = equals(value, "userSpaceOnUse") ? GradientUnits::UserSpaceOnUse : GradientUnits::ObjectBoundingBox;
			info->m_Set |= GradientSet::Units;
		} else if (equals(name, "spreadMethod") ) {
			gradient->m_Spread = equals(value, "reflect") ? GradientSpread::Reflect
				: equals(value, "repeat") ? GradientSpread::Repeat
				: GradientSpread::Pad
				;
			info->m_Set |= GradientSet::Spread;
		} else if (equals(name, "gradientTransform") ) {
			if (parseTransform(value, gradient->m_Transform) ) {
				info->m_Set |= GradientSet::Transform;
			}
		} else if (equals(name, "href") || equals(name, "xlink:href") ) {
			copyID(info->m_Href, value.getLength() && *value.getPtr() == '#' ? bx::StringView(value.getPtr() + 1, value.getTerm() ) : value);
		} else {
			for (uint32_t c = 0; c < numCoords; ++c) {
				if (!equals(name, coords[c]) ) {
					continue;
				}

				const char* end = value.getTerm();
				float number;
				const char* ptr = parseFloat(value.getPtr(), end, &number);
				if (nullptr == ptr) {
					break;
				}

				if (ptr != end && *ptr == '%') {
					gradient->m_Coords[c] = number / 100.0f;
					info->m_Percent |= 1u << c;
				} else {
					float len;
					gradient->m_Coords[c] = parseLength(parser, value, Axis::Diagonal, &len) ? len : number;
					info->m_Percent &= ~(1u << c);
				}

				info->m_Set |= GradientSet::Coord0 << c;
			}
		}
	}

	if (element->m_Empty) {
		return;
	}

	Element child;
	uint32_t depth = 1;
	while (depth != 0) {
		switch (parserNext(parser, &child) ) {
		case NodeType::End:
			return;
		case NodeType::Close:
			--depth;
			break;
		case NodeType::Open:
			if (depth == 1 && equals(child.m_Name, "stop") ) {
				gradient = &parser->m_Image->m_Gradients[index]; // A url() in a stop's style could have grown them.
				parseStop(parser, &child, gradient);
				info = &parser->m_GradientInfos[index];
				info->m_Set |= GradientSet::Stops;
			}
			depth += child.m_Empty ? 0 : 1;
			break;
		}
	}
}

// xlink:href's: what a gradient didn't say, the one it names did (and that one's).
static void resolveGradient(ParserState* parser, uint32_t index, uint32_t depth)
{
	GradientInfo* info = &parser->m_GradientInfos[index];
	if (info->m_Resolved || depth > 16) {
		return;
	}

	info->m_Resolved = true;
	if (info->m_Href[0] == '\0') {
		return;
	}

	uint32_t other = UINT32_MAX;
	for (uint32_t i = 0; i < parser->m_Image->m_NumGradients; ++i) {
		if (i != index && 0 == bx::strCmp(parser->m_GradientInfos[i].m_ID, info->m_Href) ) {
			other = i;
			break;
		}
	}

	if (other == UINT32_MAX || !parser->m_Image->m_Gradients[other].m_Defined) {
		return;
	}

	resolveGradient(parser, other, depth + 1);

	Gradient* dst = &parser->m_Image->m_Gradients[index];
	const Gradient* src = &parser->m_Image->m_Gradients[other];
	const GradientInfo* srcInfo = &parser->m_GradientInfos[other];
	info = &parser->m_GradientInfos[index];

	if ( (info->m_Set & GradientSet::Units) == 0 && (srcInfo->m_Set & GradientSet::Units) != 0) {
		dst->m_Units = src->m_Units;
		info->m_Set |= GradientSet::Units;
	}

	if ( (info->m_Set & GradientSet::Spread) == 0 && (srcInfo->m_Set & GradientSet::Spread) != 0) {
		dst->m_Spread = src->m_Spread;
		info->m_Set |= GradientSet::Spread;
	}

	if ( (info->m_Set & GradientSet::Transform) == 0 && (srcInfo->m_Set & GradientSet::Transform) != 0) {
		bx::memCopy(dst->m_Transform, src->m_Transform, sizeof(dst->m_Transform) );
		info->m_Set |= GradientSet::Transform;
	}

	// Coordinates of the same kind of gradient only.
	if (dst->m_Type == src->m_Type) {
		for (uint32_t c = 0; c < 5; ++c) {
			const uint32_t bit = GradientSet::Coord0 << c;
			if ( (info->m_Set & bit) == 0 && (srcInfo->m_Set & bit) != 0) {
				dst->m_Coords[c] = src->m_Coords[c];
				info->m_Percent = (info->m_Percent & ~(1u << c) ) | (srcInfo->m_Percent & (1u << c) );
				info->m_Set |= bit;
			}
		}
	}

	if (dst->m_NumStops == 0 && src->m_NumStops != 0) {
		dst->m_Stops = (GradientStop*)bx::alloc(parser->m_Allocator, sizeof(GradientStop) * src->m_NumStops);
		bx::memCopy(dst->m_Stops, src->m_Stops, sizeof(GradientStop) * src->m_NumStops);
		dst->m_NumStops = src->m_NumStops;
		info->m_Set |= GradientSet::Stops;
	}
}

// Defaults where nothing said, percentages of the viewport in user space.
static void finalizeGradient(ParserState* parser, uint32_t index)
{
	Gradient* gradient = &parser->m_Image->m_Gradients[index];
	GradientInfo* info = &parser->m_GradientInfos[index];

	static const float kLinear[] = { 0.0f, 0.0f, 1.0f, 0.0f, 0.0f };
	static const float kRadial[] = { 0.5f, 0.5f, 0.5f, 0.5f, 0.5f };
	const float* defaults = gradient->m_Type == GradientType::Linear ? kLinear : kRadial;
	for (uint32_t c = 0; c < 5; ++c) {
		if ( (info->m_Set & (GradientSet::Coord0 << c) ) == 0) {
			gradient->m_Coords[c] = defaults[c];
			info->m_Percent |= 1u << c;
		}
	}

	// The focus at the center where it isn't said.
	if (gradient->m_Type == GradientType::Radial) {
		for (uint32_t c = 3; c < 5; ++c) {
			if ( (info->m_Set & (GradientSet::Coord0 << c) ) == 0) {
				gradient->m_Coords[c] = gradient->m_Coords[c - 3];
				info->m_Percent = (info->m_Percent & ~(1u << c) ) | ( (info->m_Percent >> (c - 3) & 1u) << c);
			}
		}
	}

	if (gradient->m_Units == GradientUnits::UserSpaceOnUse) {
		static const Axis::Enum kLinearAxes[] = { Axis::X, Axis::Y, Axis::X, Axis::Y, Axis::X };
		static const Axis::Enum kRadialAxes[] = { Axis::X, Axis::Y, Axis::Diagonal, Axis::X, Axis::Y };
		const Axis::Enum* axes = gradient->m_Type == GradientType::Linear ? kLinearAxes : kRadialAxes;
		for (uint32_t c = 0; c < 5; ++c) {
			if ( (info->m_Percent & (1u << c) ) != 0) {
				gradient->m_Coords[c] *= viewportLength(parser, axes[c]);
			}
		}
	}
}

static void parseChildren(ParserState* parser, ShapeList* shapeList, const ShapeAttributes* parentAttrs);
static void parseElement(ParserState* parser, const Element* element, ShapeList* shapeList, const ShapeAttributes* parentAttrs);

static Shape* parserAllocShape(ParserState* parser, ShapeList* shapeList, ShapeType::Enum type, const ShapeAttributes* parentAttrs)
{
	++parser->m_NumShapes;
	return shapeListAllocShape(shapeList, type, parentAttrs);
}

// Its x, y, width and height into rect, those it says.
static void parseRect(ParserState* parser, const Element* element, float* rect)
{
	static const char* kRect[] = { "x", "y", "width", "height" };
	for (uint32_t r = 0; r < 4; ++r) {
		const bx::StringView* value = findAttribute(element, kRect[r]);
		if (nullptr != value) {
			parseLength(parser, *value, (r & 1) ? Axis::Y : Axis::X, &rect[r]);
		}
	}
}

// A viewport at rect {x, y, width, height}: the transform onto it of the element's viewBox (if it
// has one), as its preserveAspectRatio says; the viewport of percentages in it.
static void parseViewport(ParserState* parser, const Element* element, const float* rect, float* transform)
{
	float viewBox[4];
	const bx::StringView* viewBoxValue = findAttribute(element, "viewBox");
	const bool hasViewBox = nullptr != viewBoxValue && parseViewBox(*viewBoxValue, viewBox);

	transformTranslation(transform, rect[0], rect[1]);
	if (hasViewBox) {
		PreserveAspectRatio::Enum align = PreserveAspectRatio::XMidYMid;
		bool slice = false;
		const bx::StringView* aspect = findAttribute(element, "preserveAspectRatio");
		if (nullptr != aspect) {
			parsePreserveAspectRatio(*aspect, &align, &slice);
		}

		float mapping[6];
		transformViewBox(mapping, viewBox, rect[2], rect[3], align, slice);
		transformMultiply(transform, mapping);
	}

	parser->m_ViewportWidth = hasViewBox ? viewBox[2] : rect[2];
	parser->m_ViewportHeight = hasViewBox ? viewBox[3] : rect[3];
}

// A <use>: a group (its attributes, moved by its x and y) with the element its href names in it; a
// <symbol> or an <svg> a viewport as wide and high as the <use> says (else as it says, else 100%).
static void parseUse(ParserState* parser, const Element* element, ShapeList* shapeList, const ShapeAttributes* parentAttrs)
{
	if (nullptr == shapeList || parser->m_UseDepth >= kMaxUseDepth || parser->m_NumShapes >= kMaxUseShapes) {
		return;
	}

	const bx::StringView* href = findAttribute(element, "href");
	href = nullptr != href ? href : findAttribute(element, "xlink:href");
	if (nullptr == href) {
		return;
	}

	const bx::StringView ref = trim(*href);
	const char* start = ref.getLength() > 1 && ref.getPtr()[0] == '#'
		? idFind(parser, bx::StringView(ref.getPtr() + 1, ref.getTerm() ) )
		: nullptr
		;
	if (nullptr == start) {
		return;
	}

	const float viewportWidth = parser->m_ViewportWidth;
	const float viewportHeight = parser->m_ViewportHeight;
	const float kUnset = -1.0f;
	float useRect[4] = { 0.0f, 0.0f, kUnset, kUnset };
	parseRect(parser, element, useRect);

	Shape* group = parserAllocShape(parser, shapeList, ShapeType::Group, parentAttrs);
	parseAttributes(parser, element, nullptr, group->m_Attrs);

	float translation[6];
	transformTranslation(translation, useRect[0], useRect[1]);
	transformMultiply(group->m_Attrs->m_Transform, translation);

	const char* ptr = parser->m_Ptr;
	parser->m_Ptr = start;
	++parser->m_UseDepth;

	Element used;
	if (parserNext(parser, &used) == NodeType::Open) {
		const bool isSvg = equals(used.m_Name, "svg");
		if (isSvg || equals(used.m_Name, "symbol") ) {
			float rect[4] = { 0.0f, 0.0f, viewportWidth, viewportHeight };
			if (isSvg) {
				parseRect(parser, &used, rect);
			}

			rect[2] = useRect[2] != kUnset ? useRect[2] : rect[2];
			rect[3] = useRect[3] != kUnset ? useRect[3] : rect[3];

			Shape* viewport = parserAllocShape(parser, &group->m_ShapeList, ShapeType::Group, group->m_Attrs);
			parseAttributes(parser, &used, nullptr, viewport->m_Attrs);

			float transform[6];
			parseViewport(parser, &used, rect, transform);
			transformMultiply(viewport->m_Attrs->m_Transform, transform);

			if (!used.m_Empty) {
				parseChildren(parser, &viewport->m_ShapeList, viewport->m_Attrs);
			}

			parser->m_ViewportWidth = viewportWidth;
			parser->m_ViewportHeight = viewportHeight;
		} else {
			parseElement(parser, &used, &group->m_ShapeList, group->m_Attrs);
		}
	}

	shapeListShrinkToFit(&group->m_ShapeList);
	--parser->m_UseDepth;
	parser->m_Ptr = ptr;
}

// A <clipPath>: its shapes, in a group with its attributes, for what names it (the first of an id
// kept); gradients in it kept either way.
static void parseClipPath(ParserState* parser, const Element* element, const ShapeAttributes* parentAttrs)
{
	const bx::StringView* id = findAttribute(element, "id");
	const bx::StringView name = nullptr != id ? trim(*id) : bx::StringView();
	const uint32_t index = name.isEmpty() ? UINT32_MAX : clipFindOrAdd(parser, name);
	ClipPath* clip = index != UINT32_MAX ? &parser->m_Image->m_ClipPaths[index] : nullptr;

	if (nullptr == clip || clip->m_Defined) {
		if (!element->m_Empty) {
			parseChildren(parser, nullptr, parentAttrs);
		}
		return;
	}

	clip->m_Defined = true;
	const bx::StringView* units = findAttribute(element, "clipPathUnits");
	clip->m_Units = nullptr != units && equals(trim(*units), "objectBoundingBox")
		? ClipPathUnits::ObjectBoundingBox
		: ClipPathUnits::UserSpaceOnUse
		;

	// Its shapes' array doesn't move with Image::m_ClipPaths (a clip-path in it can add one).
	Shape* group = parserAllocShape(parser, &clip->m_ShapeList, ShapeType::Group, parentAttrs);
	parseAttributes(parser, element, nullptr, group->m_Attrs);
	if (!element->m_Empty) {
		parseChildren(parser, &group->m_ShapeList, group->m_Attrs);
	}
}

static void parseElement(ParserState* parser, const Element* element, ShapeList* shapeList, const ShapeAttributes* parentAttrs)
{
	struct ShapeTag
	{
		const char* m_Name;
		ShapeType::Enum m_Type;
	};

	static const ShapeTag kShapes[] = {
		{ "rect",     ShapeType::Rect     },
		{ "circle",   ShapeType::Circle   },
		{ "ellipse",  ShapeType::Ellipse  },
		{ "line",     ShapeType::Line     },
		{ "polyline", ShapeType::Polyline },
		{ "polygon",  ShapeType::Polygon  },
		{ "path",     ShapeType::Path     },
	};

	static const char* kGroups[] = { "g", "a", "switch", "svg" };

	const bx::StringView& name = element->m_Name;

	for (uint32_t i = 0; i < BX_COUNTOF(kGroups); ++i) {
		if (!equals(name, kGroups[i]) ) {
			continue;
		}

		Shape* group = nullptr != shapeList ? parserAllocShape(parser, shapeList, ShapeType::Group, parentAttrs) : nullptr;
		if (nullptr != group) {
			parseAttributes(parser, element, nullptr, group->m_Attrs);
		}

		// A nested <svg>: a viewport at x, y (width and height, 100% each where not said).
		const float viewportWidth = parser->m_ViewportWidth;
		const float viewportHeight = parser->m_ViewportHeight;
		if (equals(name, "svg") ) {
			float rect[4] = { 0.0f, 0.0f, viewportWidth, viewportHeight };
			parseRect(parser, element, rect);

			float transform[6];
			parseViewport(parser, element, rect, transform);
			if (nullptr != group) {
				transformMultiply(group->m_Attrs->m_Transform, transform);
			}
		}

		if (!element->m_Empty) {
			parseChildren(parser, nullptr != group ? &group->m_ShapeList : nullptr, nullptr != group ? group->m_Attrs : parentAttrs);
		}

		parser->m_ViewportWidth = viewportWidth;
		parser->m_ViewportHeight = viewportHeight;
		return;
	}

	for (uint32_t i = 0; i < BX_COUNTOF(kShapes); ++i) {
		if (!equals(name, kShapes[i].m_Name) ) {
			continue;
		}

		if (nullptr != shapeList) {
			Shape* shape = parserAllocShape(parser, shapeList, kShapes[i].m_Type, parentAttrs);
			parseAttributes(parser, element, shape, shape->m_Attrs);
		}

		if (!element->m_Empty) {
			parserSkipChildren(parser);
		}
		return;
	}

	if (equals(name, "image") ) {
		if (nullptr != shapeList) {
			Shape* shape = parserAllocShape(parser, shapeList, ShapeType::Image, parentAttrs);
			parseAttributes(parser, element, shape, shape->m_Attrs);
		}

		if (!element->m_Empty) {
			parserSkipChildren(parser);
		}
		return;
	}

	if (equals(name, "clipPath") ) {
		parseClipPath(parser, element, parentAttrs);
		return;
	}

	if (equals(name, "use") ) {
		parseUse(parser, element, shapeList, parentAttrs);
		if (!element->m_Empty) {
			parserSkipChildren(parser);
		}
		return;
	}

	if (equals(name, "linearGradient") || equals(name, "radialGradient") ) {
		parseGradient(parser, element, equals(name, "linearGradient") ? GradientType::Linear : GradientType::Radial);
		return;
	}

	// Definitions: not drawn, their gradients kept.
	if (equals(name, "defs") ) {
		if (!element->m_Empty) {
			parseChildren(parser, nullptr, parentAttrs);
		}
		return;
	}

	// Not drawn (text, symbols, masks, styles, metadata; symbols where a <use> names them):
	// skipped, gradients in them too.
	if (!element->m_Empty) {
		parseChildren(parser, nullptr, parentAttrs);
	}
}

// Its children till its closing tag (or the end).
static void parseChildren(ParserState* parser, ShapeList* shapeList, const ShapeAttributes* parentAttrs)
{
	Element element;
	for (;;) {
		switch (parserNext(parser, &element) ) {
		case NodeType::End:
		case NodeType::Close:
			if (nullptr != shapeList) {
				shapeListShrinkToFit(shapeList);
			}
			return;
		case NodeType::Open:
			parseElement(parser, &element, shapeList, parentAttrs);
			break;
		}
	}
}

// False: the document's in error (a negative width or height).
static bool parseRoot(ParserState* parser, const Element* element, Image* img)
{
	for (uint32_t i = 0; i < element->m_NumAttrs; ++i) {
		const bx::StringView& name = element->m_Attrs[i].m_Name;
		const bx::StringView& value = element->m_Attrs[i].m_Value;

		if (equals(name, "viewBox") ) {
			float viewBox[4];
			if (parseViewBox(value, viewBox) ) {
				bx::memCopy(img->m_ViewBox, viewBox, sizeof(viewBox) );
			}
		} else if (equals(name, "preserveAspectRatio") ) {
			parsePreserveAspectRatio(value, &img->m_PreserveAspectRatio, &img->m_Slice);
		} else if (equals(name, "version") ) {
			float version = 0.0f;
			parseFraction(value, &version);
			img->m_VerMajor = uint16_t(version);
			img->m_VerMinor = uint16_t( (version - float(img->m_VerMajor) ) * 10.0f + 0.5f);
		} else if (equals(name, "baseProfile") ) {
			img->m_BaseProfile = equals(value, "full") ? BaseProfile::Full
				: equals(value, "basic") ? BaseProfile::Basic
				: equals(value, "tiny") ? BaseProfile::Tiny
				: BaseProfile::None
				;
		}
	}

	// Width and height (a percentage: none, the viewBox's), the viewport's for percentages.
	const bool hasViewBox = img->m_ViewBox[2] > 0.0f && img->m_ViewBox[3] > 0.0f;
	parser->m_ViewportWidth = hasViewBox ? img->m_ViewBox[2] : 100.0f;
	parser->m_ViewportHeight = hasViewBox ? img->m_ViewBox[3] : 100.0f;

	const char* kSizes[] = { "width", "height" };
	float* sizes[] = { &img->m_Width, &img->m_Height };
	for (uint32_t s = 0; s < 2; ++s) {
		const bx::StringView* value = findAttribute(element, kSizes[s]);
		if (nullptr != value && trim(*value).getLength() && trim(*value).getTerm()[-1] != '%') {
			parseLength(parser, *value, s == 0 ? Axis::X : Axis::Y, sizes[s]);
		}
	}

	if (img->m_Width < 0.0f || img->m_Height < 0.0f) {
		return false;
	}

	if (!hasViewBox) {
		parser->m_ViewportWidth = img->m_Width > 0.0f ? img->m_Width : 100.0f;
		parser->m_ViewportHeight = img->m_Height > 0.0f ? img->m_Height : 100.0f;
	}

	// Presentation attributes on <svg>, the stylesheet's rules for it over them, then its style:
	// everything's. Its background (CSS's) too.
	parser->m_Background = &img->m_BackgroundABGR;

	const bx::StringView* style = nullptr;
	for (uint32_t i = 0; i < element->m_NumAttrs; ++i) {
		const bx::StringView& name = element->m_Attrs[i].m_Name;
		if (equals(name, "style") ) {
			style = &element->m_Attrs[i].m_Value;
		} else if (!equals(name, "transform") && !equals(name, "id") ) {
			parseGenericShapeAttribute(parser, name, element->m_Attrs[i].m_Value, &img->m_BaseAttrs);
		}
	}

	uint32_t matches[32];
	const uint32_t numMatches = cssMatch(parser, element, matches, BX_COUNTOF(matches) );
	for (uint32_t i = 0; i < numMatches; ++i) {
		parseStyle(parser, parser->m_Rules[matches[i]].m_Declarations, &img->m_BaseAttrs);
	}

	if (nullptr != style) {
		parseStyle(parser, *style, &img->m_BaseAttrs);
	}

	parser->m_Background = nullptr;
	return true;
}

Image* imageLoad(bx::AllocatorI* allocator, const char* xmlStr, uint32_t flags, const ShapeAttributes* baseAttrs)
{
	if (!xmlStr || *xmlStr == 0) {
		return nullptr;
	}

	Image* img = imageCreate(allocator, baseAttrs);
	img->m_PreserveAspectRatio = PreserveAspectRatio::XMidYMid;

	ParserState parser;
	bx::memSet(&parser, 0, sizeof(ParserState) );
	parser.m_Allocator = allocator;
	parser.m_Ptr = xmlStr;
	parser.m_End = xmlStr + bx::strLen(xmlStr);
	parser.m_Flags = flags;
	parser.m_Image = img;
	parser.m_ViewportWidth = 100.0f;
	parser.m_ViewportHeight = 100.0f;

	parserCollect(&parser);

	bool found = false;
	Element element;
	while (!found) {
		const NodeType::Enum type = parserNext(&parser, &element);
		if (type == NodeType::End) {
			break;
		}

		if (type == NodeType::Open && equals(element.m_Name, "svg") ) {
			found = parseRoot(&parser, &element, img);
			if (!found) {
				break;
			}

			if (!element.m_Empty) {
				parseChildren(&parser, &img->m_ShapeList, &img->m_BaseAttrs);
			}
		}
	}

	for (uint32_t i = 0; i < img->m_NumGradients; ++i) {
		resolveGradient(&parser, i, 0);
	}

	for (uint32_t i = 0; i < img->m_NumGradients; ++i) {
		finalizeGradient(&parser, i);
	}

	bx::free(allocator, parser.m_GradientInfos);
	bx::free(allocator, parser.m_Rules);
	bx::free(allocator, parser.m_Ids);
	bx::free(allocator, parser.m_ClipInfos);

	if (!found) {
		imageDestroy(img);
		return nullptr;
	}

	if ( (flags & ImageLoadFlags::CalcShapeBounds) != 0) {
		shapeListCalcBounds(&img->m_ShapeList, &img->m_BoundingRect[0]);
	}

	return img;
}

} // namespace ssvg
