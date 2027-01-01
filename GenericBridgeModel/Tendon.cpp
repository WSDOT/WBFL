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
#include <GenericBridgeModel/Tendon.h>
#include <algorithm>
#include <numeric>

using namespace WBFL::GenericBridge;
using WBFL::Geometry::Point3d;
using WBFL::Geometry::Vector3d;

TendonSegment::TendonSegment(const Point3d& start, const Point3d& end) :
   m_Start(start), m_End(end)
{
   PRECONDITIONX(start.Z() < end.Z(), _T("the end must be farther along the girder than the start"));
}

const Point3d& TendonSegment::GetStart() const
{
   return m_Start;
}

const Point3d& TendonSegment::GetEnd() const
{
   return m_End;
}

bool TendonSegment::ContainsLocation(Float64 z) const
{
   return ::InRange(m_Start.Z(), z, m_End.Z());
}

Point3d TendonSegment::GetPosition(Float64 z) const
{
   PRECONDITION(ContainsLocation(z));
   return OnGetPosition(z);
}

Vector3d TendonSegment::GetSlope(Float64 z) const
{
   PRECONDITION(ContainsLocation(z));
   return OnGetSlope(z);
}

Float64 TendonSegment::GetLength() const
{
   const auto points = GetCenterline();
   Float64 length = 0.0;
   for (IndexType i = 1; i < points.size(); i++) length += points[i].Distance(points[i - 1]);
   return length;
}

//////////////////////////////////////////////////////////////////////

LinearTendonSegment::LinearTendonSegment(const Point3d& start, const Point3d& end) :
   TendonSegment(start, end)
{
}

Point3d LinearTendonSegment::OnGetPosition(Float64 z) const
{
   const auto& start = GetStart();
   const Float64 fraction = (z - start.Z()) / (GetEnd().Z() - start.Z());
   return Point3d(start.X() + fraction * (GetEnd().X() - start.X()), start.Y() + fraction * (GetEnd().Y() - start.Y()), z);
}

Vector3d LinearTendonSegment::OnGetSlope(Float64) const
{
   const auto change = GetEnd() - GetStart();
   return Vector3d(change.Dx() / change.Dz(), change.Dy() / change.Dz(), 1.0);
}

std::vector<Point3d> LinearTendonSegment::GetCenterline() const
{
   return { GetStart(), GetEnd() };
}

Float64 LinearTendonSegment::GetMinimumRadiusOfCurvature() const
{
   return Float64_Max;
}

//////////////////////////////////////////////////////////////////////

ParabolicTendonSegment::ParabolicTendonSegment(const Point3d& start, const Point3d& end, FlatEnd flatEnd) :
   TendonSegment(start, end), m_FlatEnd(flatEnd)
{
}

const Point3d& ParabolicTendonSegment::GetFlatPoint() const
{
   return m_FlatEnd == FlatEnd::Start ? GetStart() : GetEnd();
}

const Point3d& ParabolicTendonSegment::GetOtherPoint() const
{
   return m_FlatEnd == FlatEnd::Start ? GetEnd() : GetStart();
}

Point3d ParabolicTendonSegment::OnGetPosition(Float64 z) const
{
   const auto& flat = GetFlatPoint();
   const auto change = GetOtherPoint() - flat;
   const Float64 fraction = (z - flat.Z()) / change.Dz();
   return Point3d(flat.X() + change.Dx() * fraction * fraction, flat.Y() + change.Dy() * fraction * fraction, z);
}

Vector3d ParabolicTendonSegment::OnGetSlope(Float64 z) const
{
   const auto& flat = GetFlatPoint();
   const auto change = GetOtherPoint() - flat;
   const Float64 factor = 2 * (z - flat.Z()) / (change.Dz() * change.Dz());
   return Vector3d(change.Dx() * factor, change.Dy() * factor, 1.0);
}

std::vector<Point3d> ParabolicTendonSegment::GetCenterline() const
{
   const int nParts = 10;
   const Float64 start = GetStart().Z();
   const Float64 length = GetEnd().Z() - start;
   std::vector<Point3d> points;
   for (int i = 0; i <= nParts; i++) points.push_back(OnGetPosition(start + length * i / nParts));
   return points;
}

Float64 ParabolicTendonSegment::GetMinimumRadiusOfCurvature() const
{
   // y = Az^2 has its smallest radius, 1/(2A), at the flat end
   const auto change = GetOtherPoint() - GetFlatPoint();
   const Float64 A = hypot(change.Dx(), change.Dy()) / (change.Dz() * change.Dz());
   return IsZero(A) ? Float64_Max : 1 / (2 * A);
}

//////////////////////////////////////////////////////////////////////

namespace
{
   Float64 GetCircleArea(Float64 diameter)
   {
      return M_PI * diameter * diameter / 4;
   }

   /// Radius of the path at the point where two straight segments meet
   Float64 GetRadiusBetween(const LinearTendonSegment& first, const LinearTendonSegment& second)
   {
      const Float64 length = first.GetEnd().Z() - first.GetStart().Z();
      const auto slope1 = first.GetSlope(first.GetEnd().Z());
      const auto slope2 = second.GetSlope(second.GetStart().Z());
      if (slope1.X() == slope2.X() && slope1.Y() == slope2.Y()) return Float64_Max;

      // radius of a curve in space, |r'|^3 / |r' x r"|, where r' = (x, y, 1) and r" = (dx, dy, 0)
      const Float64 x = (slope1.X() + slope2.X()) / 2;
      const Float64 y = (slope1.Y() + slope2.Y()) / 2;
      const Float64 dx = (slope2.X() - slope1.X()) / length;
      const Float64 dy = (slope2.Y() - slope1.Y()) / length;
      const Float64 twist = x * dy - y * dx;
      return pow(1 + x * x + y * y, 1.5) / sqrt(dx * dx + dy * dy + twist * twist);
   }
}

Tendon::Tendon(const Duct& duct, std::shared_ptr<const PrestressingStrand> strand, StrandIndexType nStrands, JackingEnd jackingEnd) :
   m_Duct(duct), m_Strand(std::move(strand)), m_StrandCount(nStrands), m_JackingEnd(jackingEnd)
{
   PRECONDITION(0.0 <= duct.OutsideDiameter);
   PRECONDITION(0.0 <= duct.InsideDiameter);
   PRECONDITION(0.0 <= duct.NominalDiameter);
   PRECONDITION_NOT_NULL(m_Strand);
}

const Tendon::Duct& Tendon::GetDuct() const
{
   return m_Duct;
}

Float64 Tendon::GetOutsideDuctArea() const
{
   return GetCircleArea(m_Duct.OutsideDiameter);
}

Float64 Tendon::GetInsideDuctArea() const
{
   return GetCircleArea(m_Duct.InsideDiameter);
}

Float64 Tendon::GetNominalDuctArea() const
{
   return GetCircleArea(m_Duct.NominalDiameter);
}

const std::shared_ptr<const PrestressingStrand>& Tendon::GetStrand() const
{
   return m_Strand;
}

StrandIndexType Tendon::GetStrandCount() const
{
   return m_StrandCount;
}

Float64 Tendon::GetArea() const
{
   return m_StrandCount * m_Strand->GetNominalArea();
}

Tendon::JackingEnd Tendon::GetJackingEnd() const
{
   return m_JackingEnd;
}

void Tendon::AddSegment(std::shared_ptr<const TendonSegment> segment)
{
   PRECONDITION_NOT_NULL(segment);
   PRECONDITIONX(m_Segments.empty() || segment->GetStart() == m_Segments.back()->GetEnd(), _T("the segment must start where the last one ends"));
   m_Segments.push_back(std::move(segment));
}

const std::vector<std::shared_ptr<const TendonSegment>>& Tendon::GetSegments() const
{
   return m_Segments;
}

const Point3d& Tendon::GetStart() const
{
   PRECONDITIONX(!m_Segments.empty(), _T("the tendon doesn't have a path yet"));
   return m_Segments.front()->GetStart();
}

const Point3d& Tendon::GetEnd() const
{
   PRECONDITIONX(!m_Segments.empty(), _T("the tendon doesn't have a path yet"));
   return m_Segments.back()->GetEnd();
}

bool Tendon::ContainsLocation(Float64 z) const
{
   return ::InRange(GetStart().Z(), z, GetEnd().Z());
}

const TendonSegment& Tendon::GetSegmentAt(Float64 z) const
{
   const auto segment = std::find_if(m_Segments.begin(), m_Segments.end(), [z](const auto& segment) { return segment->ContainsLocation(z); });
   PRECONDITIONX(segment != m_Segments.end(), _T("the tendon isn't at this location"));
   return **segment;
}

Point3d Tendon::GetPosition(Float64 z) const
{
   return GetSegmentAt(z).GetPosition(z);
}

Vector3d Tendon::GetSlope(Float64 z, Float64 planAngle) const
{
   const auto slope = GetSegmentAt(z).GetSlope(z);
   return Vector3d(tan(atan(slope.X()) + planAngle), slope.Y(), 1.0);
}

Float64 Tendon::GetLength() const
{
   return std::accumulate(m_Segments.begin(), m_Segments.end(), 0.0, [](Float64 length, const auto& segment) { return length + segment->GetLength(); });
}

std::vector<Point3d> Tendon::GetCenterline() const
{
   std::vector<Point3d> centerline;
   for (const auto& segment : m_Segments)
   {
      // the end of a segment is the start of the next one
      const auto points = segment->GetCenterline();
      centerline.insert(centerline.end(), points.begin() + (centerline.empty() ? 0 : 1), points.end());
   }
   return centerline;
}

Float64 Tendon::GetMinimumRadiusOfCurvature() const
{
   Float64 radius = Float64_Max;
   for (IndexType i = 0; i < m_Segments.size(); i++)
   {
      radius = (std::min)(radius, m_Segments[i]->GetMinimumRadiusOfCurvature());
      if (i == 0) continue;

      const auto* previous = dynamic_cast<const LinearTendonSegment*>(m_Segments[i - 1].get());
      const auto* current = dynamic_cast<const LinearTendonSegment*>(m_Segments[i].get());
      if (previous && current) radius = (std::min)(radius, GetRadiusBetween(*previous, *current));
   }
   return radius;
}
