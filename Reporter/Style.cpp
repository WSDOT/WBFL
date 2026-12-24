///////////////////////////////////////////////////////////////////////
// Reporter - Report Creation and Representation Library
// Copyright © 1999-2026  Washington State Department of Transportation
//                        Bridge and Structures Office
//
// This library is a part of the Washington Bridge Foundation Libraries
// and was developed as part of the Alternate Route Project
//
// This library is free software; you can redistribute it and/or modify it under
// the terms of the Alternate Route Library Open Source License as published by 
// the Washington State Department of Transportation, Bridge and Structures Office.
//
// This program is distributed in the hope that it will be useful, but is distributed 
// AS IS, WITHOUT ANY WARRANTY; without even the implied warranty of MERCHANTABILITY 
// or FITNESS FOR A PARTICULAR PURPOSE. See the Alternate Route Library Open Source 
// License for more details.
//
// You should have received a copy of the Alternate Route Library Open Source License 
// along with this program; if not, write to the Washington State Department of 
// Transportation, Bridge and Structures Office, P.O. Box  47340, 
// Olympia, WA 98503, USA or e-mail Bridge_Support@wsdot.wa.gov
///////////////////////////////////////////////////////////////////////

#include <Reporter\ReporterLib.h>
#include <Reporter\Style.h>

using namespace WBFL::Reporter;

Style::Style()
{
   Init();

} // Style

Style::Style(FontType fontType,
                       Uint16 fontSize,
                       bool bBold,
                       bool bItalic, 
                       bool bUnderlined,
                       bool bOverline,
                       bool bLineThrough,
                       FontColor fontColor,
                       AlignmentType alignType,
                       VerticalAlignmentType valignType,
                       bool isHeading)
{
   Init();

   m_Font = fontType;
   m_FontSize = fontSize;
   SetBold( bBold );
   SetItalic( bItalic );
   SetUnderlined( bUnderlined );
   SetOverlined(bOverline);
   SetLineThrough(bLineThrough);
   SetColor( fontColor );
   SetBGColor( White );
   SetAlignment( alignType );
   SetVerticalAlignment(valignType);
   m_IsHeading = isHeading;
}

void Style::SetFontType( FontType fontType )
{
   m_Font = fontType;
}

void Style::SetFontSize( Uint16 fontSize )
{
   m_FontSize = fontSize;
}

void Style::SetAlignment( AlignmentType alignType )
{
   m_Alignment = alignType;
}

void Style::SetVerticalAlignment( VerticalAlignmentType valignType )
{
   m_VAlignment = valignType;
}

void Style::SetUnderlined( bool bUnderline )
{
   m_FontModifiers.set(UNDERLINE, bUnderline);
}

void Style::SetOverlined( bool bOverline )
{
   m_FontModifiers.set(OVERLINE, bOverline);
}

void Style::SetLineThrough( bool bLineThrough )
{
   m_FontModifiers.set(LINETHROUGH, bLineThrough);
}

void Style::SetBold ( bool bBold )
{
   m_FontModifiers.set(BOLD, bBold);
}

void Style::SetItalic( bool bItalic )
{
   m_FontModifiers.set(ITALIC, bItalic );
}

void Style::SetBullet( BulletType bulletType )
{
   m_BulletType = bulletType;
}

void Style::SetColor( FontColor fontColor )
{
   m_Color = fontColor;
}

void Style::SetBGColor( FontColor fontColor )
{
   m_BgColor = fontColor;
}

bool Style::IsBorder() const
{
    return (m_BorderStyles[BTOP]    ||
            m_BorderStyles[BBOTTOM] || 
            m_BorderStyles[BLEFT]   ||
            m_BorderStyles[BRIGHT]);
}

bool Style::IsHeading() const
{
    return m_IsHeading;
}

void Style::SetIsHeading(bool isHead)
{
   m_IsHeading = isHead;
}

Style::FontType Style::GetFontType() const
{
   return m_Font;
}

Uint16 Style::GetFontSize() const
{
   return m_FontSize;
}

Style::AlignmentType Style::GetAlignment() const
{
   return m_Alignment;
}

Style::VerticalAlignmentType Style::GetVerticalAlignment() const
{
   return m_VAlignment;
}

bool Style::GetUnderlined() const
{
   return m_FontModifiers[UNDERLINE];
}

bool Style::GetOverlined() const
{
   return m_FontModifiers[OVERLINE];
}

bool Style::GetLineThrough() const
{
   return m_FontModifiers[LINETHROUGH];
}

bool Style::GetBold () const
{
   return m_FontModifiers[BOLD];
}

bool Style::GetItalic() const
{
   return m_FontModifiers[ITALIC];
}

Style::BulletType Style::GetBullet() const
{
   return m_BulletType;
}

Style::FontColor Style::GetColor() const
{
   return m_Color;
}

Style::FontColor Style::GetBGColor() const
{
   return m_BgColor;
}

void Style::SetMediaType(Style::MediaType mt)
{
   m_MediaType = mt;
}

Style::MediaType Style::GetMediaType() const
{
   return m_MediaType;
}

void Style::Init()
{
   //
   // initialize the style with some reasonable defaults
   //
   m_Font       = NIL;
   m_FontSize   = 10;
   m_Alignment  = LEFT;
   m_VAlignment = MIDDLE;
   m_BulletType = NOBULLET;
   m_Color      = Black;
   m_BgColor    = White;
   m_MediaType  = Both;

   m_BorderStyles[BTOP]    = NOBORDER;
   m_BorderStyles[BBOTTOM] = NOBORDER;
   m_BorderStyles[BLEFT]   = NOBORDER;
   m_BorderStyles[BRIGHT]  = NOBORDER;

   m_IsHeading = false;
}

std::_tstring Style::GetColorCode(FontColor color)
{
   std::_tstring strColor;
   switch(color)
   {
      case Style::Default:   strColor = _T("#ffffff"); CHECK(0)/*probably should not call*/; break; // coverage: only if a caller has a bad value

      // Red colors
      case Style::IndianRed:   strColor = _T("#cd5c5c"); break;
      case Style::LightCoral:  strColor = _T("#f08080"); break;
      case Style::Salmon:      strColor = _T("#fa8072"); break;
      case Style::DarkSalmon:  strColor = _T("#e9967a"); break;
      case Style::LightSalmon: strColor = _T("#ffa07a"); break;
      case Style::Crimson:     strColor = _T("#dc143c"); break;
      case Style::Red:         strColor = _T("#ff0000"); break;
      case Style::FireBrick:   strColor = _T("#b22222"); break;
      case Style::DarkRed:     strColor = _T("#8b0000"); break;
     
      // Pink colors
      case Style::Pink:            strColor = _T("#ffc0cb"); break;
      case Style::LightPink:       strColor = _T("#ffb6c1"); break;
      case Style::HotPink:         strColor = _T("#ff69b4"); break;
      case Style::DeepPink:        strColor = _T("#ff1493"); break;
      case Style::MediumVioletRed: strColor = _T("#c71585"); break;
      case Style::PaleVioletRed:   strColor = _T("#db7093"); break;
     
      // Orange colors
      case Style::Coral:      strColor = _T("#ff7f50"); break;
      case Style::Tomato:     strColor = _T("#ff6347"); break;
      case Style::OrangeRed:  strColor = _T("#ff4500"); break;
      case Style::DarkOrange: strColor = _T("#ff8c00"); break;
      case Style::Orange:     strColor = _T("#ffa500"); break;
     
      // Yellow colors
      case Style::Gold:                 strColor = _T("#ffd700"); break;
      case Style::Yellow:               strColor = _T("#ffff00"); break;
      case Style::LightYellow:          strColor = _T("#ffffe0"); break;
      case Style::LemonChiffon:         strColor = _T("#fffacd"); break;
      case Style::LightGoldenrodYellow: strColor = _T("#fafad2"); break;
      case Style::PapayaWhip:           strColor = _T("#ffefd5"); break;
      case Style::Moccasin:             strColor = _T("#ffe4b5"); break;
      case Style::PeachPuff:            strColor = _T("#ffdab9"); break;
      case Style::PaleGoldenrod:        strColor = _T("#eee8aa"); break;
      case Style::Khaki:                strColor = _T("#f0e68c"); break;
      case Style::DarkKhaki:            strColor = _T("#bdb76b"); break;

      // Purple colors
      case Style::Lavender:        strColor = _T("#e6e6fa"); break;
      case Style::Thistle:         strColor = _T("#d8bfd8"); break;
      case Style::Plum:            strColor = _T("#dda0dd"); break;
      case Style::Violet:          strColor = _T("#ee82ee"); break;
      case Style::Ochrid:          strColor = _T("#da70d6"); break;
      case Style::Fuchsia:         strColor = _T("#ff00ff"); break;
      case Style::Magenta:         strColor = _T("#ff00ff"); break;
      case Style::MediumOrchid:    strColor = _T("#ba55d3"); break;
      case Style::MediumPurple:    strColor = _T("#9370d3"); break;
      case Style::BlueViolet:      strColor = _T("#8a2be2"); break;
      case Style::DarkViolet:      strColor = _T("#9400d3"); break;
      case Style::DarkOrchid:      strColor = _T("#9932cc"); break;
      case Style::DarkMagenta:     strColor = _T("#8b008b"); break;
      case Style::Purple:          strColor = _T("#800080"); break;
      case Style::Indigo:          strColor = _T("#4b0082"); break;
      case Style::SlateBlue:       strColor = _T("#6a5acd"); break;
      case Style::DarkSlateBlue:   strColor = _T("#483d8b"); break;
      case Style::MediumSlateBlue: strColor = _T("#b68ee"); break;

      // Green colors
      case Style::GreenYellow:       strColor = _T("#adff2f"); break;
      case Style::Chartreuse:        strColor = _T("#7fff00"); break;
      case Style::LawnGreen:         strColor = _T("#7cfc00"); break;
      case Style::Lime:              strColor = _T("#00ff00"); break;
      case Style::LimeGreen:         strColor = _T("#32cd32"); break;
      case Style::PaleGreen:         strColor = _T("#98fb98"); break;
      case Style::LightGreen:        strColor = _T("#90ee90"); break;
      case Style::MediumSpringGreen: strColor = _T("#00fa9a"); break;
      case Style::SpringGreen:       strColor = _T("#00ff7f"); break;
      case Style::MediumSeaGreen:    strColor = _T("#3cb371"); break;
      case Style::SeaGreen:          strColor = _T("#2e8b57"); break;
      case Style::ForestGreen:       strColor = _T("#228b22"); break;
      case Style::Green:             strColor = _T("#008000"); break;
      case Style::DarkGreen:         strColor = _T("#006400"); break;
      case Style::YellowGreen:       strColor = _T("#9acd32"); break;
      case Style::OliveDrab:         strColor = _T("#6b8e23"); break;
      case Style::Olive:             strColor = _T("#808000"); break;
      case Style::DarkOliveGreen:    strColor = _T("#556b2f"); break;
      case Style::MediumAquamarine:  strColor = _T("#66cdaa"); break;
      case Style::DarkSeaGreen:      strColor = _T("#8fbc8f"); break;
      case Style::LightSeaGreen:     strColor = _T("#20b2aa"); break;
      case Style::DarkCyan:          strColor = _T("#008b8b"); break;
      case Style::Teal:              strColor = _T("#008080"); break;

      // Blue colors
      case Style::Aqua:            strColor = _T("#00ffff"); break;
      case Style::Cyan:            strColor = _T("#00ffff"); break;
      case Style::LightCyan:       strColor = _T("#e0ffff"); break;
      case Style::PaleTurquoise:   strColor = _T("#afeeee"); break;
      case Style::Aquarmarine:     strColor = _T("#7fffd4"); break;
      case Style::Turquoise:       strColor = _T("#40e0d0"); break;
      case Style::MediumTurquoise: strColor = _T("#48d1cc"); break;
      case Style::DarkTurquoise:   strColor = _T("#00ced1"); break;
      case Style::CadetBlue:       strColor = _T("#5f9ea0"); break;
      case Style::SteelBlue:       strColor = _T("#4682b4"); break;
      case Style::LightSteelBlue:  strColor = _T("#b0c4de"); break;
      case Style::PowderBlue:      strColor = _T("#b0e0de"); break;
      case Style::LightBlue:       strColor = _T("#add8e6"); break;
      case Style::SkyBlue:         strColor = _T("#87ceeb"); break;
      case Style::LightSkyBlue:    strColor = _T("#87cefa"); break;
      case Style::DeepSkyBlue:     strColor = _T("#00bfff"); break;
      case Style::DodgerBlue:      strColor = _T("#1e90ff"); break;
      case Style::CornflowerBlue:  strColor = _T("#6495ed"); break;
      case Style::RoyalBlue:       strColor = _T("#4169ed"); break;
      case Style::Blue:            strColor = _T("#0000ff"); break;
      case Style::MediumBlue:      strColor = _T("#0000cd"); break;
      case Style::DarkBlue:        strColor = _T("#00008b"); break;
      case Style::Navy:            strColor = _T("#000080"); break;
      case Style::MidnightBlue:    strColor = _T("#191970"); break;

      // Brown colors
      case Style::CornSilk:       strColor = _T("#fff8dc"); break;
      case Style::BlanchedAlmond: strColor = _T("#ffebcd"); break;
      case Style::Bisque:         strColor = _T("#ffe4c4"); break;
      case Style::NavajoWhite:    strColor = _T("#ffdead"); break;
      case Style::Wheat:          strColor = _T("#f5deb3"); break;
      case Style::BurlyWood:      strColor = _T("#deb887"); break;
      case Style::Tan:            strColor = _T("#d2b48c"); break;
      case Style::RosyBrown:      strColor = _T("#bc8f8f"); break;
      case Style::SandyBrown:     strColor = _T("#f4a460"); break;
      case Style::Goldenrod:      strColor = _T("#daa520"); break;
      case Style::DarkGoldenrod:  strColor = _T("#b8860b"); break;
      case Style::Peru:           strColor = _T("#cd853f"); break;
      case Style::Chocolate:      strColor = _T("#d2691e"); break;
      case Style::SaddleBrown:    strColor = _T("#8b4513"); break;
      case Style::Sienna:         strColor = _T("#a0522d"); break;
      case Style::Brown:          strColor = _T("#a52a2a"); break;
      case Style::Maroon:         strColor = _T("#800000"); break;

      // White colors
      case Style::White:         strColor = _T("#ffffff"); break;
      case Style::Snow:          strColor = _T("#fffafa"); break;
      case Style::Honeydew:      strColor = _T("#f0fff0"); break;
      case Style::MintCream:     strColor = _T("#f5fffa"); break;
      case Style::Azure:         strColor = _T("#f0ffff"); break;
      case Style::AliceBlue:     strColor = _T("#f0f8ff"); break;
      case Style::GhostWhite:    strColor = _T("#f8f8ff"); break;
      case Style::WhiteSmoke:    strColor = _T("#f5f5f5"); break;
      case Style::Seashell:      strColor = _T("#fff5ee"); break;
      case Style::Beige:         strColor = _T("#f5f5ee"); break;
      case Style::OldLace:       strColor = _T("#f5f5dc"); break;
      case Style::FloralWhite:   strColor = _T("#fffaf0"); break;
      case Style::Ivory:         strColor = _T("#fffff0"); break;
      case Style::AntiqueWhite:  strColor = _T("#faebd7"); break;
      case Style::Linen:         strColor = _T("#faf0e6"); break;
      case Style::LavenderBlush: strColor = _T("#fff0f5"); break;
      case Style::MistyRose:     strColor = _T("#ffe4e1"); break;

      // Gray colors
      case Style::Gainsboro:      strColor = _T("#dcdcdc"); break;
      case Style::LightGray:      strColor = _T("#d3d3d3"); break;
      case Style::Silver:         strColor = _T("#c0c0c0"); break;
      case Style::DarkGray:       strColor = _T("#a9a9a9"); break;
      case Style::Gray:           strColor = _T("#808080"); break;
      case Style::DimGray:        strColor = _T("#696969"); break;
      case Style::LightSlateGray: strColor = _T("#778899"); break;
      case Style::SlateGray:      strColor = _T("#708090"); break;
      case Style::DarkSlateGray:  strColor = _T("#2f4f4f"); break;
      case Style::Black:          strColor = _T("#000000"); break;
   } // coverage: the compiler puts nothing that runs here
   

   return strColor;
}
