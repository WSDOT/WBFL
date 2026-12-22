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
      /// Reasons for XPsLosses
      enum class XPsLossesReason
      {
         fpjOutOfRange, ///< The jacking stress, fpj, does not exceed 0.5fpu (See 5.9.5.4.4b)
         fcOutOfRange,  ///< f'c is outside of 28 MPa (4 KSI) to 70 MPa (10 KSI)
         Specification, ///< The method isn't in the current edition
         StrandType     ///< The method doesn't support this type of strand
      };

      /// @brief Prestress losses can't be computed
      class LRFDCLASS XPsLosses : public WBFL::System::XBaseT<XPsLosses, XPsLossesReason>
      {
      public:
         using Reason = XPsLossesReason;
         using XBaseT::XBaseT;

         std::_tstring GetReasonText() const override;
      };
   };
};
