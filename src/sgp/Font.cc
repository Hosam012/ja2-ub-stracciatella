#include <stdarg.h>
#include <algorithm>
#include <vector>
#include "HImage.h"
#include "Types.h"
#include "Font.h"
#include "Debug.h"
#include "VSurface.h"
#include "VObject.h"
#include "VObject_Blitters.h"
#include "UILayout.h"
#include "GameInstance.h"
#include "ContentManager.h"
#include "Logger.h"

typedef UINT16 GlyphIdx;


// Destination printing parameters
SGPFont             FontDefault      = 0;
static SGPVSurface* FontDestBuffer;
static SGPRect      FontDestRegion   = { 0, 0, SCREEN_WIDTH, SCREEN_HEIGHT };
static UINT16       FontForeground16 = 0;
static UINT16       FontBackground16 = 0;
static UINT16       FontShadow16     = DEFAULT_SHADOW;

// Temp, for saving printing parameters
static SGPFont      SaveFontDefault      = 0;
static SGPVSurface* SaveFontDestBuffer   = NULL;
static SGPRect      SaveFontDestRegion   = { 0, 0, SCREEN_WIDTH, SCREEN_HEIGHT };
static UINT16       SaveFontForeground16 = 0;
static UINT16       SaveFontShadow16     = 0;
static UINT16       SaveFontBackground16 = 0;

/* Sets both the foreground and the background colors of the current font. The
 * top byte of the parameter word is the background color, and the bottom byte
 * is the foreground. */
void SetFontColors(UINT16 usColors)
{
	UINT8 ubForeground = usColors & 0xFF;
	UINT8 ubBackground = (usColors >> 8) & 0xFF;

	SetFontForeground(ubForeground);
	SetFontBackground(ubBackground);
}


/* Sets the foreground color of the currently selected font. The parameter is
 * the index into the 8-bit palette. In 16BPP mode, the RGB values from the
 * palette are used to create the pixel color. Note that if you change fonts,
 * the selected foreground/background colors will stay at what they are
 * currently set to. */
void SetFontForeground(UINT8 ubForeground)
{
	if (!FontDefault) return;
	const SGPPaletteEntry* const c = &FontDefault->Palette()[ubForeground];
	FontForeground16 = Get16BPPColor(FROMRGB(c->r, c->g, c->b));
}


void SetFontShadow(UINT8 ubShadow)
{
	if (!FontDefault) return;
	const SGPPaletteEntry* const c = &FontDefault->Palette()[ubShadow];
	FontShadow16 = Get16BPPColor(FROMRGB(c->r, c->g, c->b));

	if (ubShadow != 0 && FontShadow16 == 0) FontShadow16 = 1;
}


/* Sets the Background color of the currently selected font. The parameter is
 * the index into the 8-bit palette. In 16BPP mode, the RGB values from the
 * palette are used to create the pixel color. If the background value is zero,
 * the background of the font will be transparent.  Note that if you change
 * fonts, the selected foreground/background colors will stay at what they are
 * currently set to. */
void SetFontBackground(UINT8 ubBackground)
{
	if (!FontDefault) return;
	const SGPPaletteEntry* const c = &FontDefault->Palette()[ubBackground];
	FontBackground16 = Get16BPPColor(FROMRGB(c->r, c->g, c->b));
}


/* Loads a font from an ETRLE file */
SGPFont LoadFontFile(const char *filename)
{
	SGPFont const font = AddVideoObjectFromFile(filename);
	if (!FontDefault) FontDefault = font;
	return font;
}


/* Returns the width of a given character in the font. */
static UINT32 GetWidth(SGPFont const hSrcVObject, GlyphIdx const ssIndex)
{
	// Get Offsets from Index into structure
	ETRLEObject const& pTrav = hSrcVObject->SubregionProperties(ssIndex);
	return pTrav.usWidth + pTrav.sOffsetX;
}


/* Returns the length of a string in pixels, depending on the font given. */
INT16 StringPixLength(const ST::utf32_buffer& codepoints, SGPFont font)
{
	UINT32 w = 0;
	for (char32_t c : codepoints)
	{
		w += GetCharWidth(font, c);
	}
	return w;
}


/* Saves the current font printing settings into temporary locations. */
void SaveFontSettings(void)
{
	SaveFontDefault      = FontDefault;
	SaveFontDestBuffer   = FontDestBuffer;
	SaveFontDestRegion   = FontDestRegion;
	SaveFontForeground16 = FontForeground16;
	SaveFontShadow16     = FontShadow16;
	SaveFontBackground16 = FontBackground16;
}


/* Restores the last saved font printing settings from the temporary lactions */
void RestoreFontSettings(void)
{
	FontDefault      = SaveFontDefault;
	FontDestBuffer   = SaveFontDestBuffer;
	FontDestRegion   = SaveFontDestRegion;
	FontForeground16 = SaveFontForeground16;
	FontShadow16     = SaveFontShadow16;
	FontBackground16 = SaveFontBackground16;
}


/* Returns the height of a given character in the font. */
static UINT32 GetHeight(SGPFont hSrcVObject, INT16 ssIndex)
{
	// Get Offsets from Index into structure
	ETRLEObject const& pTrav = hSrcVObject->SubregionProperties(ssIndex);
	return pTrav.usHeight + pTrav.sOffsetY;
}


/* Returns the height of the first character in a font. */
UINT16 GetFontHeight(SGPFont const font)
{
	return GetHeight(font, 0);
}


static constexpr GlyphIdx ARABIC_SLOT_BASE = 93;
static constexpr GlyphIdx INVALID_GLYPH    = 0xFFFF;

static bool IsArabicBidiChar(char32_t c)
{
	if (c >= 0xFE80 && c <= 0xFEFC) return true;
	if (c >= 0x0660 && c <= 0x0669) return true;
	return c == 0xFDF2 || c == 0x061F || c == 0x060C || c == 0x061B || c == 0x0640;
}

static GlyphIdx MapArabicGlyph(char32_t c)
{
	if (c >= 0xFE80 && c <= 0xFEFC)
	{
		return static_cast<GlyphIdx>(ARABIC_SLOT_BASE + (c - 0xFE80));
	}
	if (c >= 0x0660 && c <= 0x0669)
	{
		return static_cast<GlyphIdx>(ARABIC_SLOT_BASE + 129 + (c - 0x0660));
	}
	switch (c)
	{
		case 0xFDF2: return static_cast<GlyphIdx>(ARABIC_SLOT_BASE + 125);
		case 0x061F: return static_cast<GlyphIdx>(ARABIC_SLOT_BASE + 126);
		case 0x060C: return static_cast<GlyphIdx>(ARABIC_SLOT_BASE + 127);
		case 0x061B: return static_cast<GlyphIdx>(ARABIC_SLOT_BASE + 128);
		case 0x0640: return static_cast<GlyphIdx>(ARABIC_SLOT_BASE + 139);
		default:     return INVALID_GLYPH;
	}
}

static bool IsBidiDigit(char32_t c)
{
	return (c >= U'0' && c <= U'9') || (c >= 0x0660 && c <= 0x0669);
}

static bool IsLtrStrong(char32_t c)
{
	return (c >= U'A' && c <= U'Z') || (c >= U'a' && c <= U'z') || IsBidiDigit(c);
}

static bool IsLtrBridge(char32_t c)
{
	switch (c)
	{
		case U' ': case U'.': case U',': case U':': case U'/':
		case U'-': case U'+': case U'_': case U'\'': case U'&':
		case U'%': case U'$': case U'#': case U'@': case U'*':
			return true;
		default:
			return false;
	}
}

std::vector<char32_t> ApplyArabicBidiForLine(const char32_t* data, size_t n)
{
	std::vector<char32_t> buf(data, data + n);
	if (n <= 1) return buf;

	bool hasArabic = false;
	for (char32_t c : buf)
	{
		if (IsArabicBidiChar(c))
		{
			hasArabic = true;
			break;
		}
	}
	if (!hasArabic) return buf;

	// Pass 2: mirror paired brackets (skipping JA2 color-escape pairs)
	for (size_t i = 0; i < n; ++i)
	{
		if (buf[i] == 0x00B4)
		{
			++i;
			continue;
		}
		switch (buf[i])
		{
			case U'(': buf[i] = U')'; break;
			case U')': buf[i] = U'('; break;
			case U'[': buf[i] = U']'; break;
			case U']': buf[i] = U'['; break;
			case U'{': buf[i] = U'}'; break;
			case U'}': buf[i] = U'{'; break;
			case U'<': buf[i] = U'>'; break;
			case U'>': buf[i] = U'<'; break;
			default: break;
		}
	}

	// Pass 3: full reverse
	std::reverse(buf.begin(), buf.end());

	// Pass 4: scan and re-reverse embedded LTR runs (Latin/digits/acronyms/numbers)
	size_t i = 0;
	while (i < n)
	{
		bool startLtr = IsLtrStrong(buf[i]);
		if (!startLtr && buf[i] == U'%' && i + 1 < n && IsBidiDigit(buf[i + 1]))
		{
			startLtr = true;
		}
		else if (!startLtr && buf[i] == U'.' && i + 2 < n && buf[i + 2] == U'.' && IsLtrStrong(buf[i + 1]))
		{
			startLtr = true;
		}

		if (!startLtr)
		{
			++i;
			continue;
		}

		size_t end = i;
		size_t j = i;
		while (j < n)
		{
			if (IsLtrStrong(buf[j]))
			{
				end = j;
				++j;
			}
			else if (IsLtrBridge(buf[j]))
			{
				++j;
			}
			else
			{
				break;
			}
		}

		if (end + 1 < n && IsBidiDigit(buf[end]))
		{
			char32_t const sym = buf[end + 1];
			if (sym == U'$' || sym == U'+' || sym == U'-' || sym == U'.')
			{
				if (end + 2 >= n || !(buf[end + 2] >= 0xFE80 && buf[end + 2] <= 0xFEFC))
				{
					++end;
				}
			}
		}

		std::reverse(buf.begin() + i, buf.begin() + end + 1);
		i = end + 1;
	}

	return buf;
}


bool IsPrintableChar(char32_t c)
{
	if (FontDefault && FontDefault->SubregionCount() >= ARABIC_SLOT_BASE + 140)
	{
		GlyphIdx const ar = MapArabicGlyph(c);
		if (ar != INVALID_GLYPH && ar < FontDefault->SubregionCount()) return true;
	}
	auto translationTable = GCM->getTranslationTable();
	auto result = translationTable->find(c);
	return result != translationTable->end();
}


/* Given a unicode codepoint, this function returns the index of the glyph. If no glyph
 * exists for the requested codepoint, the glyph index of '?' is returned. */
static GlyphIdx GetGlyphIndex(char32_t c, SGPFont font = nullptr)
{
	SGPFont const activeFont = font ? font : FontDefault;
	GlyphIdx const ar = MapArabicGlyph(c);
	if (ar != INVALID_GLYPH && activeFont && ar < activeFont->SubregionCount())
	{
		return ar;
	}
	auto translationTable = GCM->getTranslationTable();
	auto result = translationTable->find(c);
	if (result != translationTable->end()) {
		return result->second;
	}
	SLOGE("Invalid character given U+{04x}", c);
	auto questionMark = translationTable->find(L'?')->second;
	return questionMark;
}


UINT32 GetCharWidth(SGPFont SGPFont, char32_t c)
{
	return GetWidth(SGPFont, GetGlyphIndex(c, SGPFont));
}


/* Sets the current font number. */
void SetFont(SGPFont const font)
{
	Assert(font);
	FontDefault = font;
}


void SetFontAttributes(SGPFont const font, UINT8 const foreground, UINT8 const shadow, UINT8 const background)
{
	SetFont(font);
	SetFontForeground(foreground);
	SetFontShadow(shadow);
	SetFontBackground(background);
}


void SetFontDestBuffer(SGPVSurface* const dst, const INT32 x1, const INT32 y1, const INT32 x2, const INT32 y2)
{
	Assert(x2 > x1);
	Assert(y2 > y1);

	FontDestBuffer         = dst;
	FontDestRegion.iLeft   = x1;
	FontDestRegion.iTop    = y1;
	FontDestRegion.iRight  = x2;
	FontDestRegion.iBottom = y2;
}


void SetFontDestBuffer(SGPVSurface* const dst)
{
	SetFontDestBuffer(dst, 0, 0, dst->Width(), dst->Height());
}


void FindFontRightCoordinates(INT16 sLeft, INT16 sTop, INT16 sWidth, INT16 sHeight, const ST::utf32_buffer& codepoints, SGPFont font, INT16* psNewX, INT16* psNewY)
{
	// Compute the coordinates to center the text
	auto const pt{ HRightVCenterAlign{ sWidth, sHeight }(sLeft, sTop, codepoints, font) };
	*psNewX = static_cast<INT16>(pt.x);
	*psNewY = static_cast<INT16>(pt.y);
}


void FindFontCenterCoordinates(INT16 sLeft, INT16 sTop, INT16 sWidth, INT16 sHeight, const ST::utf32_buffer& codepoints, SGPFont font, INT16* psNewX, INT16* psNewY)
{
	// Compute the coordinates to center the text
	auto const pt{ HCenterVCenterAlign{ sWidth, sHeight }(sLeft, sTop, codepoints, font) };
	*psNewX = static_cast<INT16>(pt.x);
	*psNewY = static_cast<INT16>(pt.y);
}


void GPrint(INT32 x, INT32 y, const ST::utf32_buffer& codepoints)
{
	auto const visual = ApplyArabicBidiForLine(codepoints.c_str(), codepoints.size());
	SGPVSurface::Lock l(FontDestBuffer);
	UINT16* const buf   = l.Buffer<UINT16>();
	UINT32  const pitch = l.Pitch();
	SGPFont const font  = FontDefault;
	for (char32_t c : visual)
	{
		GlyphIdx const glyph = GetGlyphIndex(c, font);
		Blt8BPPDataTo16BPPBufferTransparentClip(buf, pitch, font, x, y, glyph, &FontDestRegion);
		x += GetWidth(font, glyph);
	}
}


UINT32 MPrintChar(INT32 x, INT32 y, char32_t c)
{
	SGPFont  const font  = FontDefault;
	GlyphIdx const glyph = GetGlyphIndex(c, font);
	{ SGPVSurface::Lock l(FontDestBuffer);
		Blt8BPPDataTo16BPPBufferMonoShadowClip(l.Buffer<UINT16>(), l.Pitch(), font, x, y, glyph, &FontDestRegion, FontForeground16, FontBackground16, FontShadow16);
	}
	return GetWidth(font, glyph);
}


void MPrintBuffer(UINT16* pDestBuf, UINT32 uiDestPitchBYTES, INT32 x, INT32 y, const ST::utf32_buffer& codepoints)
{
	auto const visual = ApplyArabicBidiForLine(codepoints.c_str(), codepoints.size());
	SGPFont const font = FontDefault;
	for (char32_t c : visual)
	{
		GlyphIdx const glyph = GetGlyphIndex(c, font);
		Blt8BPPDataTo16BPPBufferMonoShadowClip(pDestBuf, uiDestPitchBYTES, font, x, y, glyph, &FontDestRegion, FontForeground16, FontBackground16, FontShadow16);
		x += GetWidth(font, glyph);
	}
}


void MPrint(INT32 x, INT32 y, const ST::utf32_buffer& codepoints)
{
	SGPVSurface::Lock l(FontDestBuffer);
	MPrintBuffer(l.Buffer<UINT16>(), l.Pitch(), x, y, codepoints);
}


void MPrint(int const x, int const y, ST::string const& text, IAlignment const& alignment)
{
	auto const codepoints{ text.to_utf32() };
	auto const alignedPosition{ alignment(x, y, codepoints, FontDefault) };
	MPrint(alignedPosition.x, alignedPosition.y, codepoints);
}


void MPrint(int x, int y, int64_t value, IAlignment const& alignment)
{
	MPrint(x, y, ST::string::from_int(value), alignment);
}


SDL_Point CenterAlign::operator()(int x, int y,
	ST::utf32_buffer const& codepoints, SGPFont const font) const
{
	return { (width - StringPixLength(codepoints, font) + 1) / 2 + x, y };
}


SDL_Point RightAlign::operator()(int x, int y,
	ST::utf32_buffer const& codepoints, SGPFont const font) const
{
	return { width - StringPixLength(codepoints, font) + x, y };
}


SDL_Point HCenterVCenterAlign::operator()(int x, int y,
	ST::utf32_buffer const& codepoints, SGPFont const font) const
{
	return { (width - StringPixLength(codepoints, font) + 1) / 2 + x,
		(height - GetFontHeight(font)) / 2 + y };
}


SDL_Point HRightVCenterAlign::operator()(int x, int y,
	ST::utf32_buffer const& codepoints, SGPFont const font) const
{
	return { width - StringPixLength(codepoints, font) + x,
		(height - GetFontHeight(font)) / 2 + y };
}
