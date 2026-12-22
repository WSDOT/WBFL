///////////////////////////////////////////////////////////////////////
// LRFD - Utility library to support equations, methods, and procedures
//        from the AASHTO LRFD Bridge Design Specification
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

#include <Lrfd\LrfdExp.h>
#include <System\Exception.h>

namespace WBFL
{
   namespace LRFD
   {
      /// Reasons for XShear
      enum class XShearReason
      {
         vfcOutOfRange,    ///< v/f'c > 0.25. A bigger section is needed
         MaxIterExceeded,  ///< A solution was not found in the maximum number of iterations
         StrainOutOfRange  ///< The strain from Eq. 5.8.3.4.2-2, adjusted by Eq. 5.8.3.4.2-3, is out of the range of Figure 5.8.3.4.2-1 and Table 5.8.3.4.2-1
      };

      /// @brief The shear parameters can't be computed
      class LRFDCLASS XShear : public WBFL::System::XBaseT<XShear, XShearReason>
      {
      public:
         using Reason = XShearReason;
         using XBaseT::XBaseT;

         std::_tstring GetReasonText() const override;
      };
   };
};
