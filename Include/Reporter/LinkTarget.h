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

/// Report content that defines a target to a hyperlink
class REPORTERCLASS LinkTarget : public ReportContent
{
public:
   LinkTarget
   (
      const std::_tstring& YourTarget ///< The target name
   );

   /// Creates a clone
   ReportContent* CreateClone() const;

   /// Accepts a visitor and calls VisitLinkTarget(this)
   void Accept( ContentVisitor& MyVisitor );

   /// Returns the hyperlink target name
   const std::_tstring& GetTargetName() const {return m_TheTarget; }

private:
   std::_tstring m_TheTarget;

   LinkTarget() = delete;
};

} // namespace WBFL::Reporter

