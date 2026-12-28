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
#include <GenericBridgeModel/GirderStrands.h>
#include <algorithm>
#include <numeric>

using namespace WBFL::GenericBridge;
using WBFL::Geometry::Point2d;

std::pair<Float64, Float64> HarpingPoints::GetLocations(Float64 girderLength, Float64 startEndDistance, Float64 endEndDistance) const
{
   PRECONDITION(0.0 <= Start);
   PRECONDITION(0.0 <= End);
   PRECONDITION(0.0 < girderLength);

   auto distance = [&](Float64 value)
   {
      if (As == Measure::FractionOfGirderLength) value *= girderLength;
      if (As == Measure::FractionOfSpanLength) value *= girderLength - startEndDistance - endEndDistance;
      return MinDistance ? (std::max)(value, *MinDistance) : value;
   };
   Float64 start = distance(Start);
   Float64 end = girderLength - distance(End);
   if (From == Reference::CenterOfGirder)
   {
      start = girderLength / 2 - distance(Start);
      end = girderLength / 2 + distance(End);
   }
   else if (From == Reference::Bearing)
   {
      start += startEndDistance;
      end -= endEndDistance;
   }
   return { std::clamp(start, 0.0, girderLength), std::clamp(end, 0.0, girderLength) };
}

StrandFill WBFL::GenericBridge::CreateHarpingPointFill(const StrandFill& endFill, bool sameGrid)
{
   const auto nStrands = std::accumulate(endFill.begin(), endFill.end(), StrandIndexType(0));
   if (nStrands < 2 || nStrands % 2 == 0) return endFill;
   PRECONDITIONX(endFill.front() == 1, _T("the odd strand is at the first grid point"));

   StrandFill fill{ StrandIndexType(sameGrid ? 1 : 2) };
   StrandIndexType count = fill.front();
   for (size_t i = 1; i < endFill.size(); i++)
   {
      if (nStrands <= count)
      {
         fill.push_back(0);
         continue;
      }
      count += endFill[i];
      if (count <= nStrands)
      {
         fill.push_back(endFill[i]);
      }
      else
      {
         fill.push_back(endFill[i] - 1); // its other strand is already at the first grid point
         count--;
      }
   }
   return fill;
}

StrandPath::StrandPath(std::vector<Section> sections, Alignment alignment) :
   m_Sections(std::move(sections)), m_Alignment(alignment)
{
   PRECONDITIONX(!m_Sections.empty(), _T("the strands aren't given at any section"));
   for (size_t i = 1; i < m_Sections.size(); i++)
   {
      PRECONDITIONX(m_Sections[i - 1].Xs <= m_Sections[i].Xs, _T("the sections aren't in order"));
      PRECONDITIONX(m_Sections[i].Strands.size() == m_Sections[0].Strands.size(), _T("the number of strands changes"));
   }
}

StrandIndexType StrandPath::GetStrandCount() const
{
   return m_Sections.empty() ? 0 : m_Sections.front().Strands.size();
}

const std::vector<StrandPath::Section>& StrandPath::GetSections() const
{
   return m_Sections;
}

StrandPath::Alignment StrandPath::GetAlignment() const
{
   return m_Alignment;
}

Float64 StrandPath::GetTopElevation(const GirderSegment& segment, Float64 Xs) const
{
   const Float64 elevation = segment.GetTopElevation(Xs);
   return m_Alignment == Alignment::Straight ? elevation : elevation - segment.GetPrecamber(Xs);
}

std::vector<Point2d> StrandPath::GetStrands(const GirderSegment& segment, Float64 Xs) const
{
   if (m_Sections.empty()) return {};
   const auto after = std::find_if(m_Sections.begin(), m_Sections.end(), [Xs](const auto& section) { return Xs <= section.Xs; });
   const auto& s1 = after == m_Sections.begin() ? m_Sections.front() : *(after - 1);
   const auto& s2 = after == m_Sections.end() ? m_Sections.back() : *after;

   const Float64 top = GetTopElevation(segment, Xs);
   const Float64 top1 = GetTopElevation(segment, s1.Xs);
   const Float64 top2 = GetTopElevation(segment, s2.Xs);
   const Float64 fraction = s1.Xs < s2.Xs ? (Xs - s1.Xs) / (s2.Xs - s1.Xs) : 0.0;
   std::vector<Point2d> strands;
   strands.reserve(s1.Strands.size());
   for (size_t i = 0; i < s1.Strands.size(); i++)
   {
      const Float64 y1 = s1.Strands[i].Y() + top1;
      const Float64 y2 = s2.Strands[i].Y() + top2;
      strands.emplace_back(s1.Strands[i].X() + fraction * (s2.Strands[i].X() - s1.Strands[i].X()), y1 + fraction * (y2 - y1) - top);
   }
   return strands;
}

std::vector<Float64> StrandPath::GetSlopes(const GirderSegment& segment, Float64 Xs) const
{
   std::vector<Float64> slopes(GetStrandCount(), 0.0);
   const auto after = std::find_if(m_Sections.begin(), m_Sections.end(), [Xs](const auto& section) { return ::IsLE(Xs, section.Xs); });
   if (after == m_Sections.begin() || after == m_Sections.end()) return slopes;
   const auto& s1 = *(after - 1);
   const auto& s2 = *after;
   if (::IsZero(s2.Xs - s1.Xs)) return slopes;
   const Float64 rise = GetTopElevation(segment, s2.Xs) - GetTopElevation(segment, s1.Xs);
   for (size_t i = 0; i < slopes.size(); i++) slopes[i] = (s2.Strands[i].Y() - s1.Strands[i].Y() + rise) / (s2.Xs - s1.Xs);
   return slopes;
}

GirderStrands::GirderStrands(const GirderSegment& segment) :
   m_Segment(&segment)
{
}

const GirderStrands::Group& GirderStrands::GetGroup(StrandType type) const
{
   return m_Groups[static_cast<size_t>(type)];
}

void GirderStrands::SetStrands(StrandType type, StrandPath path, std::vector<Debonded> debonded)
{
   const auto nStrands = path.GetStrandCount();
   if (debonded.empty()) debonded.resize(nStrands);
   PRECONDITIONX(debonded.size() == nStrands, _T("there must be debonded lengths for each strand"));
   for (const auto& lengths : debonded)
   {
      PRECONDITION(0.0 <= lengths.Start);
      PRECONDITION(0.0 <= lengths.End);
   }
   m_Groups[static_cast<size_t>(type)] = Group{ std::move(path), std::move(debonded) };
}

const StrandPath& GirderStrands::GetPath(StrandType type) const
{
   return GetGroup(type).Path;
}

StrandIndexType GirderStrands::GetStrandCount(StrandType type) const
{
   return GetPath(type).GetStrandCount();
}

std::vector<Point2d> GirderStrands::GetStrands(StrandType type, Float64 Xs) const
{
   return GetPath(type).GetStrands(*m_Segment, Xs);
}

const GirderStrands::Debonded& GirderStrands::GetDebonded(StrandType type, StrandIndexType strandIdx) const
{
   PRECONDITION_INDEX(strandIdx, GetGroup(type).Debonding.size());
   return GetGroup(type).Debonding[strandIdx];
}

bool GirderStrands::IsBonded(StrandType type, StrandIndexType strandIdx, Float64 Xs) const
{
   const auto& debonded = GetDebonded(type, strandIdx);
   if (!::IsZero(debonded.Start) && ::IsLE(Xs, debonded.Start)) return false;
   return ::IsZero(debonded.End) || !::IsLE(m_Segment->GetLength() - Xs, debonded.End);
}

std::vector<StrandIndexType> GirderStrands::GetBondedStrands(StrandType type, Float64 Xs) const
{
   std::vector<StrandIndexType> bonded;
   for (StrandIndexType strandIdx = 0; strandIdx < GetStrandCount(type); strandIdx++)
   {
      if (IsBonded(type, strandIdx, Xs)) bonded.push_back(strandIdx);
   }
   return bonded;
}

std::optional<Point2d> GirderStrands::GetCG(StrandType type, Float64 Xs) const
{
   return GetCG(std::vector<StrandType>{ type }, Xs);
}

std::optional<Point2d> GirderStrands::GetCG(const std::vector<StrandType>& types, Float64 Xs) const
{
   Float64 x = 0.0;
   Float64 y = 0.0;
   StrandIndexType count = 0;
   for (const auto type : types)
   {
      const auto strands = GetStrands(type, Xs);
      for (const auto strandIdx : GetBondedStrands(type, Xs))
      {
         x += strands[strandIdx].X();
         y += strands[strandIdx].Y();
         count++;
      }
   }
   if (count == 0) return std::nullopt;
   return Point2d(x / count, y / count);
}

Float64 GirderStrands::GetMaxSlope(StrandType type, Float64 Xs) const
{
   Float64 max = 0.0;
   for (const Float64 slope : GetPath(type).GetSlopes(*m_Segment, Xs))
   {
      if (fabs(max) < fabs(slope)) max = slope;
   }
   return max;
}

Float64 GirderStrands::GetAverageSlope(StrandType type, Float64 Xs) const
{
   const auto slopes = GetPath(type).GetSlopes(*m_Segment, Xs);
   return slopes.empty() ? 0.0 : std::accumulate(slopes.begin(), slopes.end(), 0.0) / slopes.size();
}

std::vector<Float64> GirderStrands::GetProfileLocations(const std::vector<StrandType>& types) const
{
   const Float64 length = m_Segment->GetLength();
   std::vector<Float64> locations{ 0.0, length };
   for (const auto type : types)
   {
      const auto& path = GetPath(type);
      if (path.GetStrandCount() == 0) continue;
      for (const auto& section : path.GetSections()) locations.push_back(std::clamp(section.Xs, 0.0, length));
      if (path.GetAlignment() == StrandPath::Alignment::FollowsGirder && !::IsZero(m_Segment->GetPrecamber()))
      {
         for (int i = 1; i < 20; i++) locations.push_back(length * i / 20); // the strands are a parabola
      }
   }
   std::sort(locations.begin(), locations.end());
   locations.erase(std::unique(locations.begin(), locations.end()), locations.end());
   return locations;
}

std::vector<Point2d> GirderStrands::CreateProfile(StrandType type, StrandIndexType strandIdx) const
{
   const auto& debonded = GetDebonded(type, strandIdx);
   const Float64 start = debonded.Start;
   const Float64 end = m_Segment->GetLength() - debonded.End;
   auto locations = GetProfileLocations({ type });
   std::erase_if(locations, [&](Float64 Xs) { return Xs <= start || end <= Xs; });
   if (start < end)
   {
      locations.insert(locations.begin(), start);
      locations.push_back(end);
   }
   std::vector<Point2d> profile;
   for (const Float64 Xs : locations) profile.emplace_back(Xs, GetStrands(type, Xs)[strandIdx].Y() + m_Segment->GetTopElevation(Xs));
   return profile;
}

std::vector<Point2d> GirderStrands::CreateCGProfile(const std::vector<StrandType>& types) const
{
   const Float64 length = m_Segment->GetLength();
   struct Strand
   {
      StrandType Type;
      StrandIndexType Index;
      Float64 Start;
      Float64 End;
   };
   std::vector<Strand> strands;
   auto locations = GetProfileLocations(types);
   for (const auto type : types)
   {
      for (StrandIndexType strandIdx = 0; strandIdx < GetStrandCount(type); strandIdx++)
      {
         const auto& debonded = GetDebonded(type, strandIdx);
         strands.push_back({ type, strandIdx, debonded.Start, length - debonded.End });
         locations.push_back(std::clamp(strands.back().Start, 0.0, length));
         locations.push_back(std::clamp(strands.back().End, 0.0, length));
      }
   }
   std::sort(locations.begin(), locations.end());
   locations.erase(std::unique(locations.begin(), locations.end()), locations.end());

   std::vector<Point2d> profile;
   auto add = [&](Float64 Xs, Float64 from, Float64 to) // with the strands that are bonded all the way between two locations
   {
      Float64 sum = 0.0;
      size_t count = 0;
      for (const auto type : types)
      {
         const auto positions = GetStrands(type, Xs);
         for (const auto& strand : strands)
         {
            if (strand.Type != type || from < strand.Start || strand.End < to) continue;
            sum += positions[strand.Index].Y();
            count++;
         }
      }
      if (count == 0) return;
      const Point2d point(Xs, sum / count + m_Segment->GetTopElevation(Xs));
      if (profile.empty() || profile.back().X() != Xs || !::IsEqual(profile.back().Y(), point.Y())) profile.push_back(point);
   };
   for (size_t i = 1; i < locations.size(); i++)
   {
      add(locations[i - 1], locations[i - 1], locations[i]);
      add(locations[i], locations[i - 1], locations[i]);
   }
   return profile;
}
