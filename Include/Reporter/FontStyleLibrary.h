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


#pragma once

#include <array>
#include <map>
#include <vector>
#include <Reporter\ReporterExp.h>
#include <Reporter\Style.h>

namespace WBFL::Reporter
{

/// Report style name
using StyleName = std::_tstring;


/// A library of font styles for an application
///
/// Contains all font information for styles used in Reporter reports. Reports use the library from Instance() unless they
/// are given another one.
/// This library has a built-in default style that uses the reserved name "Default". 
/// This style is meant to be used as the "body text" style for your documents and should be used that way.

class REPORTERCLASS FontStyleLibrary
{
public:
   FontStyleLibrary() = default;

   /// Get the library that reports use by default
   static FontStyleLibrary* Instance();

   /// Add a new style to the library. Returns true if successful.
   /// Will not overwrite an existing style of the same name if one exists.
   /// Do not add a style named "Default" here - change default style by
   /// calling GetDefaultStyle and changing it directly.
   bool AddNamedStyle(
      const StyleName& rmyName,  ///< name of style
      const Style& rmyStyle ///< style definition
   );

   /// Sets thes heading style
   void SetHeadingStyle(IndexType hLevel, const Style& rmyStyle);

   /// Fills a vector with the names of all styles in the library
   /// The first name in this list will always be "Default".
   void GetStyleNames( std::vector<StyleName, std::allocator<StyleName> >& myNames ) const;

   /// Returns a named style definition. "Default" or a style added with AddNamedStyle must be named (precondition).
   const Style& GetNamedStyle(const StyleName& rmyStyleName) const;

   /// Returns a named style definition. "Default" or a style added with AddNamedStyle must be named (precondition).
   Style& GetNamedStyle(const StyleName& myStyle);

   /// Returns the heading style definition
   const Style& GetHeadingStyle(IndexType hLevel) const;

   /// Returns the default style definition
   const Style& GetDefaultStyle() const;

   /// Returns the default style definition
   Style& GetDefaultStyle();

private:
   // map of custom styles
   using StyleMap = std::map<StyleName, Style, std::less<StyleName>>;
   StyleMap m_StyleMap;

   // array of html headings
   using HeadingStyleArray = std::array<Style, 6>;
   HeadingStyleArray m_headingStyleArray;

   // a default style
   Style m_DefaultStyle;

   FontStyleLibrary(const FontStyleLibrary&) = delete;
   FontStyleLibrary& operator=(const FontStyleLibrary&) = delete;

   // GROUP: OPERATORS
   // GROUP: OPERATIONS
   // GROUP: ACCESS
   // GROUP: INQUIRY
};

// INLINE METHODS
//

// EXTERNAL REFERENCES
//

} // namespace WBFL::Reporter

