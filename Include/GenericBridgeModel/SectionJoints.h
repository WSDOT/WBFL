///////////////////////////////////////////////////////////////////////
// Copyright © 1999-2026  Washington State Department of Transportation
//                        Bridge and Structures Office
//
// This library is a part of the Washington Bridge Foundation Libraries
// and was developed as part of the Alternate Route Project
//
// This program is free software; you can redistribute it and/or modify
// it under the terms of the Alternate Route Open Source License as
// published by the Washington State Department of Transportation,
// Bridge and Structures Office.
//
// This program is distributed in the hope that it will be useful,
// but is distributed AS IS, WITHOUT ANY WARRANTY; without even the
// implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR
// PURPOSE.  See the Alternate Route Library Open Source License for more details.
//
// You should have received a copy of the Alternate Route Open Source License
// along with this program; if not, write to the Washington State
// Department of Transportation, Bridge and Structures Office,
// P.O. Box 47340, Olympia, WA 98503, USA or e-mail
// Bridge_Support@wsdot.wa.gov
///////////////////////////////////////////////////////////////////////

#pragma once

#include <GenericBridgeModel/GenericBridgeModelExp.h>
#include <GeomModel/Polygon.h>
#include <memory>
#include <optional>

namespace WBFL
{
   namespace GenericBridge
   {
      /// @brief The longitudinal joints at the edges of the top flange of a girder section
      ///
      /// Sections that are a JointedSection keep their joints in this class, so the joints move with the section. A joint is a polygon.
      /// Its first point is its top left corner and its last point its top right corner.
      class GENERICBRIDGEMODELCLASS SectionJoints
      {
      public:
         using Joint = std::shared_ptr<const WBFL::Geometry::Polygon>;

         SectionJoints() = default;

         /// @param left the joint at the left edge, or null
         /// @param right the joint at the right edge, or null
         SectionJoints(Joint left, Joint right);

         const Joint& GetLeft() const;
         const Joint& GetRight() const;

         /// @brief The top left corner of the left joint, if there is one
         std::optional<WBFL::Geometry::Point2d> GetLeftEdge() const;

         /// @brief The top right corner of the right joint, if there is one
         std::optional<WBFL::Geometry::Point2d> GetRightEdge() const;

         void Offset(Float64 dx, Float64 dy);
         void Rotate(const WBFL::Geometry::Point2d& center, Float64 angle);

         /// @brief Takes a depth off the top of the joints. Their bottom stays in place.
         void LowerTop(Float64 depth);

      private:
         Joint m_Left, m_Right;
      };
   }; // GenericBridge
}; // WBFL
