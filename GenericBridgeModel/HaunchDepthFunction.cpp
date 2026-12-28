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

#include <GenericBridgeModel/GenericBridgeModelLib.h>
#include <GenericBridgeModel/HaunchDepthFunction.h>
#include <algorithm>

using namespace WBFL::GenericBridge;

namespace
{
   // These functions are called very often. x is measured from the start of the layout.

   Float64 GetParabolicDepth(Float64 x, Float64 length, const std::vector<Float64>& depths)
   {
      const Float64 start = depths[0];
      const Float64 mid = depths[1];
      const Float64 end = depths[2];

      // a straight line between the ends, plus a parabola that is zero at the ends
      const Float64 line = ::LinInterp(x, start, end, length);
      const Float64 bulge = mid - (start + end) / 2.0;
      const Float64 half = length / 2.0;
      const Float64 A = -bulge / (half * half);
      const Float64 B = 2 * bulge / half;
      const Float64 parabola = A * x * x + B * x;
      return line + parabola;
   }

   Float64 GetPiecewiseLinearDepth(Float64 x, Float64 length, const std::vector<Float64>& depths)
   {
      if (x <= 0.0)
         return depths.front();

      if (length <= x)
         return depths.back();

      const Float64 position = (x / length) * (depths.size() - 1);
      const auto before = static_cast<size_t>(floor(position));
      const auto after = static_cast<size_t>(ceil(position));
      if (before == after)
         return depths[before];

      return ::LinInterp(position - before, depths[before], depths[after], 1.0);
   }
}

SimpleHaunchDepthFunction::SimpleHaunchDepthFunction(Float64 startOffset, Float64 length, std::vector<Float64> depths) :
   m_Start(startOffset), m_Length(length), m_Depths(std::move(depths))
{
   PRECONDITION(0.0 < length);
}

Float64 SimpleHaunchDepthFunction::GetHaunchDepth(Float64 location) const
{
   const Float64 x = location - m_Start;
   switch (m_Depths.size())
   {
   case 0: return 0.0;
   case 1: return m_Depths.front();
   case 3: return GetParabolicDepth(x, m_Length, m_Depths);
   default: return GetPiecewiseLinearDepth(x, m_Length, m_Depths);
   } // coverage: every path above returns
}

Float64 SimpleHaunchDepthFunction::GetEnd() const
{
   return m_Start + m_Length;
}

CompositeHaunchDepthFunction::CompositeHaunchDepthFunction(Float64 startOffset, Float64 length, std::vector<Float64> depths)
{
   m_Layouts.emplace_back(startOffset, length, std::move(depths));
}

void CompositeHaunchDepthFunction::AddLayout(Float64 length, std::vector<Float64> depths)
{
   m_Layouts.emplace_back(m_Layouts.back().GetEnd(), length, std::move(depths));
}

Float64 CompositeHaunchDepthFunction::GetHaunchDepth(Float64 location) const
{
   // the first layout also covers what is before it, and the last one what is after it
   const auto layout = std::find_if(m_Layouts.begin(), std::prev(m_Layouts.end()), [=](const auto& candidate) { return location <= candidate.GetEnd(); });
   return layout->GetHaunchDepth(location);
}
