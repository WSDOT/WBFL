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

#include <Reporter\ReporterExp.h>
#include <Reporter\ReportContent.h>
#include <Reporter\ContentVisitor.h>
#include <string>

namespace WBFL::Reporter
{

class REPORTERCLASS ContentVisitor;

/// Report content for a literal text string.
class REPORTERCLASS TextLiteral : public ReportContent
{
public:
   /// Constructor
   TextLiteral(
      LPCTSTR YourStr, ///< The text string
      bool bNoWrap = false ///< If true, word wrapping is prevented
   );

   /// Constructor
   TextLiteral(
      const std::_tstring& YourString, ///< The text string
      bool bNoWrap = false ///< If true, word wrapping is prevented
   );

   /// Constructor
   TextLiteral(
      LPCTSTR YourStr, ///< The text string
      LPCTSTR HyperTarget, ///< Name of hyperlink target. A pointer, so that a string literal is not taken for bNoWrap
      bool bNoWrap = false ///< If true, word wrapping is prevented
   );

   /// Constructor
   TextLiteral(
      const std::_tstring& YourString, ///< The text string
      const std::_tstring& HyperTarget, ///< Name of hyperlink target
      bool bNoWrap = false ///< If true, word wrapping is prevented
   );

   /// Sets word wrapping mode
   void NoWrap(bool bNoWrap /**! If true, word wrapping is prevented*/);

   /// Returns the word wrapping mode
   bool NoWrap() const;

   /// Creates a clone
   ReportContent* CreateClone() const;

   /// Accepts a visitor and calls VisitText(this)
   void Accept(ContentVisitor& MyVisitor);

   /// Sets the value of this content and returns a reference to this
   virtual ReportContent&  SetValue(LPCTSTR str);

   /// Returns the text string
   const std::_tstring& GetString() const { return m_TheString; }

private:
   TextLiteral() = delete;
   std::_tstring m_TheString;
   bool m_bNoWrap;
};

} // namespace WBFL::Reporter

