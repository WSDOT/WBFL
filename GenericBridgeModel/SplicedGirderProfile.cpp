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
#include <GenericBridgeModel/SplicedGirderProfile.h>
#include <GenericBridgeModel/XGenericBridge.h>
#include <algorithm>

using namespace WBFL::GenericBridge;
using Zone = DepthVariation::Zone;
using Variation = DepthVariation::Type;

struct SplicedGirderProfile::Part
{
   enum class Shape { Line, Parabola };
   Shape Type;
   Float64 Start;
   Float64 End;
   Zone StartDepth;
   Zone EndDepth;
   bool ContinuesNextLine; // a parabola that goes down continues the line after it, instead of being level at its end
};

namespace
{
   bool IsParabolic(Variation variation)
   {
      return variation == Variation::Parabolic || variation == Variation::DoubleParabolic;
   }

   bool HasTapers(Variation variation)
   {
      return variation == Variation::DoubleLinear || variation == Variation::DoubleParabolic;
   }

   Float64 GetTotalLength(const DepthVariation& depth)
   {
      if (depth.Variation == Variation::None) return 0.0;
      const Float64 constant = depth.LeftConstant.Length + depth.RightConstant.Length;
      return HasTapers(depth.Variation) ? constant + depth.LeftTapered.Length + depth.RightTapered.Length : constant;
   }
}

SplicedGirderProfile::SplicedGirderProfile(std::vector<Segment> segments) :
   m_Segments(std::move(segments))
{
   PRECONDITION(!m_Segments.empty());
   for (const auto& segment : m_Segments)
      for (const auto* zone : { &segment.Depth.LeftConstant, &segment.Depth.LeftTapered, &segment.Depth.RightTapered, &segment.Depth.RightConstant })
         PRECONDITION(0.0 <= zone->Length);

   m_Start = m_Segments.front().Layout.StartOffset;
   m_End = -m_Segments.back().Layout.EndOffset;
   for (const auto& segment : m_Segments) m_End += segment.Layout.Length;

   const auto parts = CreateParts();
   m_Heights = CreateCurves(parts, &Zone::Height);
   m_BottomFlangeDepths = CreateCurves(parts, &Zone::BottomFlangeDepth);
}

std::vector<SplicedGirderProfile::Part> SplicedGirderProfile::CreateParts() const
{
   std::vector<Part> parts;
   const auto add = [&parts](Part::Shape shape, Float64 length, const Zone& start, const Zone& end, bool continuesNextLine = false)
   {
      if (IsZero(length)) return;
      const Float64 location = parts.back().End;
      parts.push_back({ shape, location, location + length, start, end, continuesNextLine });
   };

   // so there is always a last part. It is removed below.
   parts.push_back({ Part::Shape::Line, m_Start, m_Start, {}, {}, false });

   Float64 support = 0.0;
   for (SegmentIndexType i = 0; i < m_Segments.size(); i++)
   {
      const auto& [layout, depth] = m_Segments[i];
      const Float64 start = i == 0 ? m_Start : support;
      support += layout.Length;
      const Float64 length = (i == m_Segments.size() - 1 ? m_End : support) - start;
      const auto& [variation, left, leftTaper, rightTaper, right] = depth;
      const Float64 middle = length - GetTotalLength(depth);
      if (IsLT(middle, 0.0)) THROW_GENERICBRIDGE(DepthVariation, { { _T("segment"), i } });

      if (variation == Variation::None)
      {
         add(Part::Shape::Line, length, left, left);
         continue;
      }

      const auto shape = IsParabolic(variation) ? Part::Shape::Parabola : Part::Shape::Line;
      add(Part::Shape::Line, left.Length, left, left);
      if (HasTapers(variation))
      {
         add(shape, leftTaper.Length, left, leftTaper);
         add(Part::Shape::Line, middle, leftTaper, rightTaper);
         add(shape, rightTaper.Length, rightTaper, right, true);
      }
      else
      {
         add(shape, middle, left, right);
      }
      add(Part::Shape::Line, right.Length, right, right);
   }
   parts.erase(parts.begin());

   // A parabola that reaches the end of a segment continues in the next one if that starts with a parabola.
   // Within a segment, two parabolas that meet stay separate.
   std::vector<Part> joined;
   support = 0.0;
   auto segment = m_Segments.begin();
   for (const auto& part : parts)
   {
      while (segment != m_Segments.end() && IsLE(support + segment->Layout.Length, part.Start)) support += (segment++)->Layout.Length;
      const bool isAtSupport = segment != m_Segments.begin() && IsEqual(part.Start, support);
      if (isAtSupport && part.Type == Part::Shape::Parabola && joined.back().Type == Part::Shape::Parabola)
      {
         joined.back().End = part.End;
         joined.back().EndDepth = part.EndDepth;
         joined.back().ContinuesNextLine = part.ContinuesNextLine;
      }
      else
      {
         joined.push_back(part);
      }
   }
   return joined;
}

std::vector<SplicedGirderProfile::Curve> SplicedGirderProfile::CreateCurves(const std::vector<Part>& parts, Float64 Zone::* depth)
{
   const auto getSlope = [depth](const Part& line) { return (line.EndDepth.*depth - line.StartDepth.*depth) / (line.End - line.Start); };

   std::vector<Curve> curves;
   for (auto part = parts.begin(); part != parts.end(); part++)
   {
      const Float64 length = part->End - part->Start;
      const Float64 start = part->StartDepth.*depth;
      const Float64 end = part->EndDepth.*depth;
      if (part->Type == Part::Shape::Line)
      {
         curves.push_back({ part->End, part->Start, start, getSlope(*part), 0.0 });
      }
      else if (end < start)
      {
         const auto next = std::next(part);
         const bool continues = part->ContinuesNextLine && next != parts.end() && next->Type == Part::Shape::Line;
         const Float64 slope = continues ? getSlope(*next) : 0.0;
         curves.push_back({ part->End, part->End, end, slope, (start - end + slope * length) / (length * length) });
      }
      else
      {
         const bool continues = part != parts.begin() && std::prev(part)->Type == Part::Shape::Line;
         const Float64 slope = continues ? getSlope(*std::prev(part)) : 0.0;
         curves.push_back({ part->End, part->Start, start, slope, (end - start - slope * length) / (length * length) });
      }
   }
   return curves;
}

Float64 SplicedGirderProfile::Evaluate(const std::vector<Curve>& curves, Float64 Xgp) const
{
   const Float64 x = std::clamp(Xgp, m_Start, m_End);
   auto curve = std::find_if(curves.begin(), curves.end(), [x](const Curve& curve) { return x <= curve.End; });
   if (curve == curves.end()) curve = std::prev(curves.end()); // the sum of the lengths can be less than the end by a rounding error
   const Float64 distance = x - curve->X;
   return curve->Y + curve->Slope * distance + curve->Curvature * distance * distance;
}

SegmentIndexType SplicedGirderProfile::GetSegmentCount() const
{
   return m_Segments.size();
}

const SplicedGirderProfile::Segment& SplicedGirderProfile::GetSegment(SegmentIndexType segIdx) const
{
   PRECONDITION_INDEX(segIdx, m_Segments.size());
   return m_Segments[segIdx];
}

Float64 SplicedGirderProfile::GetSegmentLocation(SegmentIndexType segIdx) const
{
   PRECONDITION_INDEX(segIdx, m_Segments.size());
   Float64 location = m_Segments[segIdx].Layout.StartOffset;
   for (SegmentIndexType i = 0; i < segIdx; i++) location += m_Segments[i].Layout.Length;
   return location;
}

Float64 SplicedGirderProfile::GetHeight(Float64 Xgp) const
{
   return Evaluate(m_Heights, Xgp);
}

Float64 SplicedGirderProfile::GetBottomFlangeDepth(Float64 Xgp) const
{
   return Evaluate(m_BottomFlangeDepths, Xgp);
}

std::vector<Float64> SplicedGirderProfile::GetChangePoints(SegmentIndexType segIdx) const
{
   PRECONDITION_INDEX(segIdx, m_Segments.size());
   const auto& [layout, depth] = m_Segments[segIdx];
   if (depth.Variation == Variation::None) return {};

   // from the start of the segment to the ends of the constant parts, which are measured from the supports of the segment
   const Float64 length = layout.Length - layout.StartOffset - layout.EndOffset;
   const Float64 startSupport = segIdx == 0 ? 0.0 : -layout.StartOffset;
   const Float64 endSupport = segIdx == m_Segments.size() - 1 ? length : length + layout.EndOffset;
   const Float64 start = (std::max)(0.0, startSupport + depth.LeftConstant.Length);
   const Float64 end = (std::min)(length, endSupport - depth.RightConstant.Length);

   std::vector<Float64> points;
   const auto add = [&](Float64 from, Float64 to)
   {
      const int nParts = IsParabolic(depth.Variation) ? 10 : 1;
      for (int i = 0; i <= nParts; i++) points.push_back(from + (to - from) * i / nParts);
   };

   if (HasTapers(depth.Variation))
   {
      add(start, startSupport + depth.LeftConstant.Length + depth.LeftTapered.Length);
      add(endSupport - depth.RightConstant.Length - depth.RightTapered.Length, end);
   }
   else
   {
      add(start, end);
   }
   std::erase_if(points, [length](Float64 x) { return x < 0.0 || length < x; });
   std::sort(points.begin(), points.end());
   points.erase(std::unique(points.begin(), points.end()), points.end());
   return points;
}
