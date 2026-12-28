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
#include <vector>

namespace WBFL
{
   namespace GenericBridge
   {
      /// @brief The depth of the haunch along a girder segment
      class GENERICBRIDGEMODELCLASS HaunchDepthFunction
      {
      public:
         virtual ~HaunchDepthFunction() = default;

         /// @brief Haunch depth at a location measured from the left end of the segment.
         /// Locations before and after the segment are allowed, because closure joints ask for them.
         virtual Float64 GetHaunchDepth(Float64 location) const = 0;
      };

      /// @brief Haunch depths that are laid out once along the whole segment
      ///
      /// The number of depths gives the shape of the haunch:
      ///
      /// Depths | Haunch
      /// -------|-------
      /// 0 | none
      /// 1 | constant depth
      /// 2 | straight line
      /// 3 | parabola through the start, middle and end depths
      /// 4 or more | straight lines between equally spaced depths
      ///
      /// Beyond the ends of the layout the depth stays constant, except that a parabola continues.
      class GENERICBRIDGEMODELCLASS SimpleHaunchDepthFunction : public HaunchDepthFunction
      {
      public:
         /// @param startOffset from the left end of the segment to the start of the layout, positive ahead on station
         /// @param length length of the layout, more than zero
         /// @param depths the haunch depths
         SimpleHaunchDepthFunction(Float64 startOffset, Float64 length, std::vector<Float64> depths);

         Float64 GetHaunchDepth(Float64 location) const override;

         /// @brief Location of the end of the layout, from the left end of the segment
         Float64 GetEnd() const;

      private:
         Float64 m_Start;
         Float64 m_Length;
         std::vector<Float64> m_Depths;
      };

      /// @brief Haunch depths that are laid out span by span, for a segment that crosses piers
      class GENERICBRIDGEMODELCLASS CompositeHaunchDepthFunction : public HaunchDepthFunction
      {
      public:
         /// @brief Starts with the layout of the first (leftmost) span. See SimpleHaunchDepthFunction for the parameters.
         CompositeHaunchDepthFunction(Float64 startOffset, Float64 length, std::vector<Float64> depths);

         /// @brief Adds the layout of the next span, which starts where the last one ends
         void AddLayout(Float64 length, std::vector<Float64> depths);

         Float64 GetHaunchDepth(Float64 location) const override;

      private:
         std::vector<SimpleHaunchDepthFunction> m_Layouts; // from left to right, never empty
      };
   }; // GenericBridge
}; // WBFL
