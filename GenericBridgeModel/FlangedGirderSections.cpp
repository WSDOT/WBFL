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
#include <GenericBridgeModel/FlangedGirderSections.h>
#include <GenericBridgeModel/XGenericBridge.h>
#include <MathEx.h>
#include <algorithm>

using namespace WBFL::GenericBridge;
using namespace WBFL::Geometry;

namespace
{
   // Puts the sections in order from top to bottom, without repeating any
   std::vector<WebSection> Arrange(std::vector<WebSection> sections)
   {
      std::sort(sections.begin(), sections.end(), [](const auto& a, const auto& b)
         { return std::tie(b.Elevation, b.Width, b.Description) < std::tie(a.Elevation, a.Width, a.Description); });
      sections.erase(std::unique(sections.begin(), sections.end(), [](const auto& a, const auto& b)
         { return IsEqual(a.Elevation, b.Elevation) && IsEqual(a.Width, b.Width); }), sections.end());
      return sections;
   }

   // The dimensions that define the web sections of a beam with straight fillets
   struct WebAndFillets
   {
      Float64 H; // height
      Float64 Tt, Tb; // web thickness at the top and bottom
      Float64 TopFlange, TopTaper, TopFillet; // depths, from the top down
      Float64 BottomFlange, BottomTaper, BottomFillet; // depths, from the bottom up
      Float64 TopFlangeWidth, BottomFlangeWidth; // width of the flanges without their fillets, on one side of the web
      Float64 TopFilletWidth, BottomFilletWidth; // on one side of the web
   };

   std::vector<WebSection> CreateWebSections(const WebAndFillets& d)
   {
      std::vector<WebSection> sections;
      if (IsZero(d.TopFillet) && IsZero(d.TopFilletWidth))
         sections.push_back({ -d.TopFlange, d.Tt + 2 * (d.TopFlangeWidth + d.TopFilletWidth), _T("Top Flange") });

      if (!IsZero(d.TopFillet))
         sections.push_back({ -(d.TopFlange + d.TopTaper), d.Tt + 2 * d.TopFilletWidth, _T("Top Flange - Fillet") });

      sections.push_back({ -(d.TopFlange + d.TopTaper + d.TopFillet), d.Tt, IsZero(d.TopFillet) ? _T("Top Flange - Web") : _T("Top Fillet - Web") });

      sections.push_back({ -d.H + d.BottomFlange + d.BottomTaper + d.BottomFillet, d.Tb, IsZero(d.BottomFillet) ? _T("Bottom Flange - Web") : _T("Bottom Fillet - Web") });

      if (!IsZero(d.BottomFillet))
         sections.push_back({ -d.H + d.BottomFlange + d.BottomTaper, d.Tb + 2 * d.BottomFilletWidth, _T("Bottom Flange - Fillet") });

      if (IsZero(d.BottomFillet) && IsZero(d.BottomFilletWidth))
         sections.push_back({ -d.H + d.BottomFlange, d.Tb + 2 * (d.BottomFlangeWidth + d.BottomFilletWidth), _T("Bottom Flange") });

      return Arrange(std::move(sections));
   }

   // Height of a flange with a curved fillet of radius R, up to where the curve touches the web
   Float64 GetCurveHeight(Float64 flangeWidth, Float64 webWidth, Float64 taper, Float64 R)
   {
      const auto delta = atan2(flangeWidth - webWidth, 2 * taper);
      return R * tan(delta / 2);
   }

   // The beams of the three decked sections have the same way to get the points of their flanges
   template <class Beam>
   FlangePoints::TopFlange GetTopPoints(const Beam& beam)
   {
      FlangePoints::TopFlange points;
      beam.GetTopFlangePoints(&points.LeftTop, &points.LeftBottom, &points.Centerline, &points.Center, &points.RightTop, &points.RightBottom);
      return points;
   }

   template <class Beam>
   FlangePoints::BottomFlange GetBottomPoints(const Beam& beam)
   {
      FlangePoints::BottomFlange points;
      beam.GetBottomFlangePoints(&points.LeftTop, &points.LeftBottom, &points.RightTop, &points.RightBottom);
      return points;
   }
}

//////////////////////////////////////////////////////////////////////

SingleWebSection::SingleWebSection(std::shared_ptr<FlangedBeam> beam) :
   GirderSection(std::move(beam))
{
}

const FlangedBeam& SingleWebSection::GetFlangedBeam() const
{
   return static_cast<const FlangedBeam&>(GetShape());
}

Float64 SingleWebSection::GetNominalHeight() const
{
   return GetFlangedBeam().GetHeight();
}

LeftRight SingleWebSection::GetTopWidth() const
{
   const auto width = GetFlangedBeam().GetTopFlangeWidth(0) / 2;
   return { width, width };
}

LeftRight SingleWebSection::GetBottomWidth() const
{
   const auto width = GetFlangedBeam().GetBottomFlangeWidth(0) / 2;
   return { width, width };
}

Float64 SingleWebSection::GetMinTopFlangeThickness() const
{
   return GetFlangedBeam().GetMinTopFlangeThickness();
}

Float64 SingleWebSection::GetMinBottomFlangeThickness() const
{
   return GetFlangedBeam().GetMinBottomFlangeThickness();
}

WebIndexType SingleWebSection::GetWebCount() const
{
   return 1;
}

Float64 SingleWebSection::GetWebLocation(WebIndexType webIdx) const
{
   PRECONDITION_INDEX(webIdx, 1);
   return 0.0;
}

Float64 SingleWebSection::GetWebThickness(WebIndexType webIdx) const
{
   PRECONDITION_INDEX(webIdx, 1);
   return GetFlangedBeam().GetAvgWebWidth();
}

Float64 SingleWebSection::GetWebSpacing(SpacingIndexType spaceIdx) const
{
   PRECONDITION_INDEX(spaceIdx, 1);
   return 0.0;
}

Float64 SingleWebSection::GetMinWebThickness() const
{
   return GetFlangedBeam().GetMinWebWidth();
}

Float64 SingleWebSection::GetExteriorWebDistance() const
{
   return 0.0;
}

FlangeIndexType SingleWebSection::GetTopFlangeCount() const
{
   return 1;
}

Float64 SingleWebSection::GetTopFlangeLocation(FlangeIndexType flangeIdx) const
{
   PRECONDITION_INDEX(flangeIdx, 1);
   return 0.0;
}

Float64 SingleWebSection::GetTopFlangeWidth(FlangeIndexType flangeIdx) const
{
   return GetFlangedBeam().GetTopFlangeWidth(flangeIdx);
}

Float64 SingleWebSection::GetTopFlangeThickness(FlangeIndexType flangeIdx) const
{
   PRECONDITION_INDEX(flangeIdx, 1);
   return GetFlangedBeam().GetMinTopFlangeThickness();
}

Float64 SingleWebSection::GetTopFlangeSpacing(SpacingIndexType spaceIdx) const
{
   PRECONDITION_INDEX(spaceIdx, 1);
   return 0.0;
}

FlangeIndexType SingleWebSection::GetBottomFlangeCount() const
{
   return 1;
}

Float64 SingleWebSection::GetBottomFlangeLocation(FlangeIndexType flangeIdx) const
{
   PRECONDITION_INDEX(flangeIdx, 1);
   return 0.0;
}

Float64 SingleWebSection::GetBottomFlangeWidth(FlangeIndexType flangeIdx) const
{
   return GetFlangedBeam().GetBottomFlangeWidth(flangeIdx);
}

SplittingZone SingleWebSection::GetSplittingZone() const
{
   return { GetNominalHeight(), SplittingDirection::Vertical };
}

//////////////////////////////////////////////////////////////////////

FlangedGirderSection::FlangedGirderSection(const PrecastBeam& beam) :
   GirderSectionOf(beam)
{
}

Float64 FlangedGirderSection::GetBottomFlangeThickness(FlangeIndexType flangeIdx) const
{
   PRECONDITION_INDEX(flangeIdx, 1);
   return GetBeam().GetD5() + GetBeam().GetD6();
}

std::vector<WebSection> FlangedGirderSection::GetWebSections() const
{
   const auto& beam = GetBeam();
   return CreateWebSections({ beam.GetHeight(), beam.GetT1(), beam.GetT2(), beam.GetD1(), beam.GetD2(), beam.GetD3(), beam.GetD6(), beam.GetD5(), beam.GetD4(),
      beam.GetW1() + beam.GetW2(), beam.GetW5(), beam.GetW3(), beam.GetW4() });
}

std::vector<Rect2d> FlangedGirderSection::GetWebWidthProjectionsForDebonding() const
{
   const auto& beam = GetBeam();
   const auto H = beam.GetHeight();
   return { Rect2d(-beam.GetT2() / 2, -H, beam.GetT2() / 2, -H + beam.GetD4() + beam.GetD5() + beam.GetD6()) };
}

//////////////////////////////////////////////////////////////////////

WebWidth FlangedGirderSection::GetWebWidth() const
{
   return { GetBeam().GetT1(), GetBeam().GetT2() };
}

void FlangedGirderSection::WidenWeb(const WebWidth& width)
{
   auto& beam = ModifyBeam();

   // Going outward from the web, the top has a fillet (W3 x D3), a sloped part (W2 x D2) and a flat part (W1).
   // The web covers them one after the other. A fillet or slope that is partly covered keeps its angle.
   // The web still starts at the same depth. That matters when its top and bottom widths are different.
   if (const Float64 extra = (width.Top - beam.GetT1()) / 2; 0.0 < extra)
   {
      const Float64 w1 = beam.GetW1(), w2 = beam.GetW2(), w3 = beam.GetW3();
      if (extra <= w3)
      {
         beam.SetD3(beam.GetD3() * (w3 - extra) / w3);
         beam.SetW3(w3 - extra);
      }
      else
      {
         beam.SetW3(0.0);
         const Float64 slope = (std::max)(0.0, w2 + w3 - extra); // what is left of it
         if (0.0 < slope)
         {
            const Float64 depth = beam.GetD2();
            beam.SetD2(depth * slope / w2);
            beam.SetD3(beam.GetD3() + depth - beam.GetD2());
         }
         beam.SetW2(slope);
         if (w2 + w3 < extra) beam.SetW1((std::max)(0.0, w1 + w2 + w3 - extra));
      }
      beam.SetT1(width.Top);
   }

   // The bottom has a fillet (W4 x D4) and a sloped part (W5 x D5)
   if (const Float64 extra = (width.Bottom - beam.GetT2()) / 2; 0.0 < extra)
   {
      const Float64 w4 = beam.GetW4(), w5 = beam.GetW5();
      if (extra <= w4)
      {
         beam.SetD4(beam.GetD4() * (w4 - extra) / w4);
         beam.SetW4(w4 - extra);
      }
      else
      {
         beam.SetW4(0.0);
         const Float64 slope = (std::max)(0.0, w4 + w5 - extra);
         if (0.0 < slope)
         {
            const Float64 depth = beam.GetD5();
            beam.SetD5(depth * slope / w5);
            beam.SetD4(beam.GetD4() + depth - beam.GetD5());
         }
         beam.SetW5(slope);
      }
      beam.SetT2(width.Bottom);
   }
}

void FlangedGirderSection::SetDepths(Float64 height, Float64 bottomFlangeDepth)
{
   PRECONDITION(0.0 <= bottomFlangeDepth);
   auto& beam = ModifyBeam();
   if (0.0 < bottomFlangeDepth) beam.SetD6(bottomFlangeDepth);
   if (IsLT(height, beam.GetD1() + beam.GetD2() + beam.GetD3() + beam.GetD4() + beam.GetD5() + beam.GetD6())) THROW_GENERICBRIDGE(GirderDepth);
   beam.SetHeight(height);
}

NUGirderSection::NUGirderSection(const NUBeam& beam) :
   GirderSectionOf(beam)
{
}

Float64 NUGirderSection::GetBottomFlangeThickness(FlangeIndexType flangeIdx) const
{
   PRECONDITION_INDEX(flangeIdx, 1);
   return GetBeam().GetD4() + GetBeam().GetD5();
}

WebWidth NUGirderSection::GetWebWidth() const
{
   return { GetBeam().GetT(), GetBeam().GetT() };
}

void NUGirderSection::WidenWeb(const WebWidth& width)
{
   if (GetBeam().GetT() < width.Top) ModifyBeam().SetEndBlockWidth(width.Top);
}

void NUGirderSection::SetDepths(Float64 height, Float64 bottomFlangeDepth)
{
   PRECONDITION(0.0 <= bottomFlangeDepth);
   auto& beam = ModifyBeam();
   if (0.0 < bottomFlangeDepth) beam.SetD5(bottomFlangeDepth);
   const Float64 webDepth = height - (beam.GetD1() + beam.GetD2() + beam.GetD4() + beam.GetD5());
   if (IsLT(webDepth, 0.0)) THROW_GENERICBRIDGE(GirderDepth);
   beam.SetD3((std::max)(0.0, webDepth));
}

std::vector<WebSection> NUGirderSection::GetWebSections() const
{
   const auto& beam = GetBeam();
   const auto T = beam.GetT();
   return { { -(beam.GetD1() + beam.GetD2() + GetCurveHeight(beam.GetW1(), T, beam.GetD2(), beam.GetR1())), T, _T("Top Flange - Web") },
      { -beam.GetHeight() + beam.GetD4() + beam.GetD5() + GetCurveHeight(beam.GetW2(), T, beam.GetD4(), beam.GetR2()), T, _T("Bottom Flange - Web") } };
}

std::vector<Rect2d> NUGirderSection::GetWebWidthProjectionsForDebonding() const
{
   const auto& beam = GetBeam();
   const auto H = beam.GetHeight();
   const auto T = beam.GetT();
   return { Rect2d(-T / 2, -H, T / 2, -H + beam.GetD4() + beam.GetD5() + GetCurveHeight(beam.GetW2(), T, beam.GetD4(), beam.GetR2())) };
}

//////////////////////////////////////////////////////////////////////

namespace
{
   constexpr IndexType JointTopLeft = 0;

   IndexType GetJointTopRight(const std::vector<Point2d>& points)
   {
      const bool closed = points.back() == points.front();
      return points.size() - (closed ? 2 : 1);
   }

   bool HasJointCorners(const std::shared_ptr<const WBFL::Geometry::Polygon>& joint)
   {
      return joint == nullptr || 4 <= joint->GetPolyPoints().size();
   }

   std::shared_ptr<const WBFL::Geometry::Polygon> CreateOffsetJoint(const std::shared_ptr<const WBFL::Geometry::Polygon>& joint, Float64 dx, Float64 dy)
   {
      if (joint == nullptr) return nullptr;
      auto offsetJoint = std::make_shared<WBFL::Geometry::Polygon>(*joint);
      offsetJoint->Offset(dx, dy);
      return offsetJoint;
   }

   std::shared_ptr<const WBFL::Geometry::Polygon> CreateRotatedJoint(const std::shared_ptr<const WBFL::Geometry::Polygon>& joint, const Point2d& center, Float64 angle)
   {
      if (joint == nullptr) return nullptr;
      auto rotatedJoint = std::make_shared<WBFL::Geometry::Polygon>(*joint);
      rotatedJoint->Rotate(center, angle);
      return rotatedJoint;
   }

   std::shared_ptr<const WBFL::Geometry::Polygon> CreateLoweredJoint(const std::shared_ptr<const WBFL::Geometry::Polygon>& joint, Float64 depth)
   {
      if (joint == nullptr) return nullptr;
      auto points = joint->GetPolyPoints();
      auto loweredJoint = std::make_shared<WBFL::Geometry::Polygon>();
      for (IndexType i = 0; i < points.size(); i++)
      {
         const bool top = i == JointTopLeft || GetJointTopRight(points) <= i; // and the point that closes the polygon, if there is one
         loweredJoint->AddPoint(points[i].X(), points[i].Y() - (top ? depth : 0.0));
      }
      return loweredJoint;
   }
}

void DeckedBulbTeeSectionBase::Offset(Float64 dx, Float64 dy)
{
   __super::Offset(dx, dy);
   m_LeftJoint = CreateOffsetJoint(m_LeftJoint, dx, dy);
   m_RightJoint = CreateOffsetJoint(m_RightJoint, dx, dy);
}

void DeckedBulbTeeSectionBase::Rotate(const Point2d& center, Float64 angle)
{
   __super::Rotate(center, angle);
   m_LeftJoint = CreateRotatedJoint(m_LeftJoint, center, angle);
   m_RightJoint = CreateRotatedJoint(m_RightJoint, center, angle);
}

void DeckedBulbTeeSectionBase::SetJoints(std::shared_ptr<const WBFL::Geometry::Polygon> left, std::shared_ptr<const WBFL::Geometry::Polygon> right)
{
   PRECONDITION(HasJointCorners(left));
   PRECONDITION(HasJointCorners(right));
   m_LeftJoint = std::move(left);
   m_RightJoint = std::move(right);
}

std::shared_ptr<const WBFL::Geometry::Polygon> DeckedBulbTeeSectionBase::GetLeftJoint() const
{
   return m_LeftJoint;
}

std::shared_ptr<const WBFL::Geometry::Polygon> DeckedBulbTeeSectionBase::GetRightJoint() const
{
   return m_RightJoint;
}

std::vector<Point2d> DeckedBulbTeeSectionBase::GetMatingSurfaceProfile(MatingSurfaceIndexType surfaceIdx, bool girderOnly) const
{
   PRECONDITION_INDEX(surfaceIdx, 1);
   const auto points = GetTopFlangePoints();
   return { !girderOnly && m_LeftJoint ? m_LeftJoint->GetPoint(JointTopLeft) : points.LeftTop,
      points.Center,
      !girderOnly && m_RightJoint ? m_RightJoint->GetPoint(GetJointTopRight(m_RightJoint->GetPolyPoints())) : points.RightTop };
}

Float64 DeckedBulbTeeSectionBase::GetMatingSurfaceWidth(MatingSurfaceIndexType surfaceIdx, bool girderOnly) const
{
   const auto profile = GetMatingSurfaceProfile(surfaceIdx, girderOnly);
   return profile.back().X() - profile.front().X();
}

bool DeckedBulbTeeSectionBase::RemoveSacrificialDepth(Float64 depth)
{
   PRECONDITION(0.0 <= depth);
   AddTopFlangeThickening(-depth);
   m_LeftJoint = CreateLoweredJoint(m_LeftJoint, depth);
   m_RightJoint = CreateLoweredJoint(m_RightJoint, depth);
   return true;
}

LeftRight DeckedBulbTeeSectionBase::GetOverhangs() const
{
   return GetTopWidth();
}

Float64 DeckedBulbTeeSectionBase::GetCrownLocation() const
{
   return GetOverhangs().Left;
}

LeftRight DeckedBulbTeeSectionBase::GetCrownSlopes() const
{
   return { 0.0, 0.0 };
}

Float64 DeckedBulbTeeSectionBase::GetMaxHeight() const
{
   return GetOverallHeight();
}

Float64 DeckedBulbTeeSectionBase::GetCenterlineHeight() const
{
   return GetNominalHeight();
}

Point2d DeckedBulbTeeSectionBase::GetBottomCenterPoint() const
{
   return *GetShape().GetHookPoint();
}

//////////////////////////////////////////////////////////////////////

BulbTeeSection::BulbTeeSection(const BulbTee& beam) :
   GirderSectionOf(beam)
{
}

Point2d BulbTeeSection::GetWorkPoint() const
{
   return GetTopCenter(GetNominalHeight());
}

Float64 BulbTeeSection::GetNominalHeight() const
{
   return GetBeam().GetCLHeight();
}

Float64 BulbTeeSection::GetOverallHeight() const
{
   return GetBeam().GetMaxHeight();
}

LeftRight BulbTeeSection::GetTopWidth() const
{
   return { GetBeam().GetW5(), GetBeam().GetW6() };
}

Float64 BulbTeeSection::GetTopFlangeLocation(FlangeIndexType flangeIdx) const
{
   PRECONDITION_INDEX(flangeIdx, 1);
   return 0.5 * (GetBeam().GetW5() - GetBeam().GetW6());
}

Float64 BulbTeeSection::GetBottomFlangeLocation(FlangeIndexType flangeIdx) const
{
   return GetTopFlangeLocation(flangeIdx);
}

Float64 BulbTeeSection::GetBottomFlangeThickness(FlangeIndexType flangeIdx) const
{
   PRECONDITION_INDEX(flangeIdx, 1);
   return GetBeam().GetD4() + GetBeam().GetD5();
}

Float64 BulbTeeSection::GetMatingSurfaceLocation(MatingSurfaceIndexType surfaceIdx, bool girderOnly) const
{
   const auto profile = GetMatingSurfaceProfile(surfaceIdx, girderOnly);
   return (profile.front().X() + profile.back().X()) / 2 - GetShape().GetLocatorPoint(Shape::LocatorPoint::TopCenter).X();
}

std::vector<WebSection> BulbTeeSection::GetWebSections() const
{
   const auto& beam = GetBeam();
   const auto H = beam.GetD1() + beam.GetD2() + beam.GetD3() + beam.GetD4() + beam.GetD5() + beam.GetD6() + beam.GetD7();
   return CreateWebSections({ H, beam.GetT1(), beam.GetT2(), beam.GetD1(), beam.GetD2(), beam.GetD3(), beam.GetD4(), beam.GetD5(), beam.GetD6(),
      beam.GetW1(), beam.GetW3(), beam.GetW2(), beam.GetW4() });
}

std::vector<Rect2d> BulbTeeSection::GetWebWidthProjectionsForDebonding() const
{
   const auto& beam = GetBeam();
   const auto H = beam.GetD1() + beam.GetD2() + beam.GetD3() + beam.GetD4() + beam.GetD5() + beam.GetD6() + beam.GetD7();
   return { Rect2d(-beam.GetT2() / 2, -H, beam.GetT2() / 2, -H + beam.GetD4() + beam.GetD5() + beam.GetD6()) };
}

AsymmetricSection::Heights BulbTeeSection::GetHeights() const
{
   return { GetBeam().GetMinHeight(), GetBeam().GetCLHeight(), GetBeam().GetMaxHeight() };
}

std::vector<Point2d> BulbTeeSection::GetTopStressPoints() const
{
   const auto points = GetTopFlangePoints();
   return { points.LeftTop, points.Center, points.RightTop };
}

std::vector<Point2d> BulbTeeSection::GetBottomStressPoints() const
{
   // the corners as they would be without the chamfers
   const auto points = GetBottomFlangePoints();
   return { Point2d(points.LeftTop.X(), points.LeftBottom.Y()), Point2d(points.RightTop.X(), points.RightBottom.Y()) };
}

FlangePoints::TopFlange BulbTeeSection::GetTopFlangePoints() const
{
   return GetTopPoints(GetBeam());
}

FlangePoints::BottomFlange BulbTeeSection::GetBottomFlangePoints() const
{
   return GetBottomPoints(GetBeam());
}

LeftRight BulbTeeSection::GetOverhangs() const
{
   return GetTopWidth();
}

Float64 BulbTeeSection::GetCrownLocation() const
{
   return GetBeam().GetC2();
}

LeftRight BulbTeeSection::GetCrownSlopes() const
{
   return { GetBeam().GetN1(), GetBeam().GetN2() };
}

void BulbTeeSection::AddTopFlangeThickening(Float64 thickening)
{
   ModifyBeam().SetD1(GetBeam().GetD1() + thickening);
}

//////////////////////////////////////////////////////////////////////

NUDeckedBulbTeeSection::NUDeckedBulbTeeSection(const NUDeckedIBeam& beam) :
   GirderSectionOf(beam)
{
}

Point2d NUDeckedBulbTeeSection::GetWorkPoint() const
{
   return GetTopFlangePoints().Center;
}

Float64 NUDeckedBulbTeeSection::GetBottomFlangeThickness(FlangeIndexType flangeIdx) const
{
   PRECONDITION_INDEX(flangeIdx, 1);
   return GetBeam().GetD5();
}

std::vector<WebSection> NUDeckedBulbTeeSection::GetWebSections() const
{
   const auto& beam = GetBeam();
   const auto T = beam.GetT();
   return Arrange({ { -(beam.GetD3() + beam.GetR1()), T, _T("Top Flange - Web") },
      { -(beam.GetH() - beam.GetD5() - GetCurveHeight(beam.GetW4(), T, beam.GetD5() - beam.GetD6(), beam.GetR2())), T, _T("Bottom Flange - Web") } });
}

std::vector<Rect2d> NUDeckedBulbTeeSection::GetWebWidthProjectionsForDebonding() const
{
   const auto& beam = GetBeam();
   const auto T = beam.GetT();
   return { Rect2d(-T / 2, -beam.GetH(), T / 2, -beam.GetH() + beam.GetD5() + GetCurveHeight(beam.GetW4(), T, beam.GetD5() - beam.GetD6(), beam.GetR2())) };
}

FlangePoints::TopFlange NUDeckedBulbTeeSection::GetTopFlangePoints() const
{
   return GetTopPoints(GetBeam());
}

FlangePoints::BottomFlange NUDeckedBulbTeeSection::GetBottomFlangePoints() const
{
   return GetBottomPoints(GetBeam());
}

void NUDeckedBulbTeeSection::AddTopFlangeThickening(Float64 thickening)
{
   ModifyBeam().SetD1(GetBeam().GetD1() + thickening);
}

//////////////////////////////////////////////////////////////////////

PCIDeckedBulbTeeSection::PCIDeckedBulbTeeSection(const PCIDeckedIBeam& beam) :
   GirderSectionOf(beam)
{
}

Point2d PCIDeckedBulbTeeSection::GetWorkPoint() const
{
   return GetTopFlangePoints().Center;
}

LeftRight PCIDeckedBulbTeeSection::GetTopWidth() const
{
   const auto width = (GetBeam().GetW1() + 2 * GetBeam().GetW2()) / 2;
   return { width, width };
}

Float64 PCIDeckedBulbTeeSection::GetTopFlangeThickness(FlangeIndexType flangeIdx) const
{
   PRECONDITION_INDEX(flangeIdx, 1);
   return GetBeam().GetD7();
}

Float64 PCIDeckedBulbTeeSection::GetBottomFlangeThickness(FlangeIndexType flangeIdx) const
{
   PRECONDITION_INDEX(flangeIdx, 1);
   return GetBeam().GetD8();
}

std::vector<WebSection> PCIDeckedBulbTeeSection::GetWebSections() const
{
   const auto& beam = GetBeam();
   const auto T = beam.GetT();
   return Arrange({ { -(beam.GetD6() + beam.GetR1()), T, _T("Top Flange - Web") },
      { -(beam.GetH() - beam.GetD8() - GetCurveHeight(beam.GetW6(), T, beam.GetD8() - beam.GetD9(), beam.GetR2())), T, _T("Bottom Flange - Web") } });
}

std::vector<Rect2d> PCIDeckedBulbTeeSection::GetWebWidthProjectionsForDebonding() const
{
   const auto& beam = GetBeam();
   const auto T = beam.GetT();
   return { Rect2d(-T / 2, -beam.GetH(), T / 2, -beam.GetH() + beam.GetD8() + GetCurveHeight(beam.GetW6(), T, beam.GetD8() - beam.GetD9(), beam.GetR2())) };
}

FlangePoints::TopFlange PCIDeckedBulbTeeSection::GetTopFlangePoints() const
{
   return GetTopPoints(GetBeam());
}

FlangePoints::BottomFlange PCIDeckedBulbTeeSection::GetBottomFlangePoints() const
{
   return GetBottomPoints(GetBeam());
}

void PCIDeckedBulbTeeSection::AddTopFlangeThickening(Float64 thickening)
{
   ModifyBeam().SetD1(GetBeam().GetD1() + thickening);
   ModifyBeam().SetD2(GetBeam().GetD2() + thickening);
}
