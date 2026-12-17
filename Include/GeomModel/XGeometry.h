///////////////////////////////////////////////////////////////////////
// Geometry - Modeling of geometric primitives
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

#include <GeomModel/GeomModelExp.h>
#include <GeomModel/Primitives.h>
#include <System/Exception.h>

namespace WBFL
{
   namespace Geometry
   {
      /// Reasons for XGeometry
      enum class XGeometryReason
      {
         InvalidArgument,    ///< An argument is out of range, such as a zero rotation vector or fewer than one space
         InvalidIndex,       ///< An index is out of range
         CoincidentPoints,   ///< Points that must be apart are at the same place
         ColinearLines,      ///< Lines that must cross are colinear
         InvalidRadius,      ///< A radius is negative
         InvalidMidOrdinate, ///< A circular segment's mid-ordinate isn't between 0 and twice the radius
         InvalidShape,       ///< A shape can't be used as given, such as a void as the first shape of a composite
         InvalidDimension,   ///< A dimension of a shape is out of range, such as a negative width
         ZeroMagnitude,      ///< A vector that must have a direction has zero length
         NoSolutions,        ///< The geometric problem has no solution
         NotNormalized       ///< A rectangle isn't normalized (its left is right of its right, or its bottom above its top)
      };

      /// A geometric modeling error has occurred
      class GEOMMODELCLASS XGeometry : public WBFL::System::XBaseT<XGeometry, XGeometryReason>
      {
      public:
         using Reason = XGeometryReason;
         using XBaseT::XBaseT;

         std::_tstring GetReasonText() const override;
      };
   }; // Geometry
}; // WBFL

/// Throws XGeometry, e.g. THROW_GEOMETRY(InvalidIndex);
#define THROW_GEOMETRY(reason, ...) WBFL_THROW(WBFL::Geometry::XGeometry, reason, __VA_ARGS__)
