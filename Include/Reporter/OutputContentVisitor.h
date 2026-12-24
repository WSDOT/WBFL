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

#include <ostream>
#include <Reporter\ReporterExp.h>
#include <Reporter\ReportingUtils.h>
#include <Reporter\ContentVisitor.h>
#include <Reporter\Symbol.h>

namespace WBFL::Reporter
{

/// An abstract report content visitor specialized to render content to an output stream
class REPORTERCLASS OutputContentVisitor : public ContentVisitor
{
public:
   /// Constructor
   OutputContentVisitor(
      std::_tostream* pMyOstream ///< output stream to receive the paragraph data
   );


protected:
   std::_tostream* m_pOstream; ///< The output stream

   /// get a roman symbol equivalent for a greek symbol
   virtual Uint8 GetRomanForGreek(Symbol::SymbolType sym);

private:
   OutputContentVisitor() = delete;
   OutputContentVisitor(const OutputContentVisitor&) = delete;
   OutputContentVisitor& operator=(const OutputContentVisitor&) = delete;
};

} // namespace WBFL::Reporter

