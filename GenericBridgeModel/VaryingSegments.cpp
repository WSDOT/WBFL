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
#include <GenericBridgeModel/VaryingSegments.h>
#include <GenericBridgeModel/XGenericBridge.h>
#include <algorithm>

using namespace WBFL::GenericBridge;
using WBFL::Geometry::Point2d;
using WBFL::Geometry::PrecastBeam;
using WBFL::Geometry::Section;
using WBFL::Geometry::SectionComponent;
using WBFL::Geometry::Shape;

namespace
{
   void MoveToGirderCoordinates(GirderSection& section)
   {
      section.Move(Shape::LocatorPoint::TopCenter, Point2d(0, 0));
   }
}

void EndBlocks::CheckFit(Float64 segmentLength) const
{
   for (const auto* block : { &Start, &End })
   {
      PRECONDITION(0.0 <= block->Length);
      PRECONDITION(0.0 <= block->TransitionLength);
      PRECONDITION(0.0 <= block->Width);
   }
   if (IsLT(segmentLength, Start.Length + Start.TransitionLength + End.Length + End.TransitionLength)) THROW_GENERICBRIDGE(EndBlocks);
}

WebWidth EndBlocks::GetWebWidth(Float64 Xs, SectionBias bias, Float64 segmentLength, const WebWidth& web) const
{
   const bool isStart = Xs < segmentLength / 2;
   const auto& block = isStart ? Start : End;
   const Float64 distance = isStart ? Xs : segmentLength - Xs; // from the end of the segment
   const bool isTowardEnd = bias == (isStart ? SectionBias::Left : SectionBias::Right);

   if (IsZero(block.Length) && IsZero(block.TransitionLength)) return web;

   if (IsLT(distance, block.Length) || (IsEqual(distance, block.Length) && (isTowardEnd || !IsZero(block.TransitionLength))))
      return { block.Width, block.Width };

   const Float64 intoTransition = distance - block.Length;
   if (!IsZero(block.TransitionLength) && intoTransition <= block.TransitionLength)
      return { ::LinInterp(intoTransition, block.Width, web.Top, block.TransitionLength), ::LinInterp(intoTransition, block.Width, web.Bottom, block.TransitionLength) };

   return web;
}

std::vector<Float64> EndBlocks::GetChangePoints(Float64 segmentLength) const
{
   return { Start.Length, Start.Length + Start.TransitionLength, segmentLength - End.Length - End.TransitionLength, segmentLength - End.Length };
}

//////////////////////////////////////////////////////////////////////

WideWebEndBlockSegment::WideWebEndBlockSegment(const SegmentLayout& layout, const GirderSection& section, std::shared_ptr<const Material> material, const EndBlocks& endBlocks) :
   GirderSegment(layout, section, std::move(material)), m_EndBlocks(endBlocks)
{
   PRECONDITIONX(dynamic_cast<const WidenableWebSection*>(&section) != nullptr, _T("the web of this section can't be made wider"));
   m_EndBlocks.CheckFit(GetLength());
}

const EndBlocks& WideWebEndBlockSegment::GetEndBlocks() const
{
   return m_EndBlocks;
}

std::unique_ptr<GirderSection> WideWebEndBlockSegment::OnCreateGirderSection(Float64 Xs, SectionBias bias) const
{
   auto section = GetBaseSection().CreateClone();
   auto& web = dynamic_cast<WidenableWebSection&>(*section);
   web.WidenWeb(m_EndBlocks.GetWebWidth(Xs, bias, GetLength(), web.GetWebWidth()));
   MoveToGirderCoordinates(*section);
   return section;
}

std::vector<Float64> WideWebEndBlockSegment::GetChangePoints() const
{
   return m_EndBlocks.GetChangePoints(GetLength());
}

//////////////////////////////////////////////////////////////////////

SolidEndBlockSegment::SolidEndBlockSegment(const SegmentLayout& layout, const GirderSection& section, std::shared_ptr<const Material> material, Float64 startLength, Float64 endLength) :
   GirderSegment(layout, section, std::move(material)), m_StartLength(startLength), m_EndLength(endLength)
{
   PRECONDITIONX(dynamic_cast<const FillableSection*>(&section) != nullptr, _T("this section can't be made solid"));
   PRECONDITION(0.0 <= startLength);
   PRECONDITION(0.0 <= endLength);
   if (IsLT(GetLength(), startLength + endLength)) THROW_GENERICBRIDGE(EndBlocks);
}

Float64 SolidEndBlockSegment::GetStartLength() const
{
   return m_StartLength;
}

Float64 SolidEndBlockSegment::GetEndLength() const
{
   return m_EndLength;
}

std::unique_ptr<GirderSection> SolidEndBlockSegment::OnCreateGirderSection(Float64 Xs, SectionBias bias) const
{
   const Float64 toEnd = GetLength() - Xs;
   const bool isInStart = 0.0 < m_StartLength && (bias == SectionBias::Left ? IsLE(Xs, m_StartLength) : IsLT(Xs, m_StartLength));
   const bool isInEnd = 0.0 < m_EndLength && (bias == SectionBias::Right ? IsLE(toEnd, m_EndLength) : IsLT(toEnd, m_EndLength));

   auto section = GetBaseSection().CreateClone();
   if (isInStart || isInEnd) dynamic_cast<FillableSection&>(*section).Fill();
   MoveToGirderCoordinates(*section);
   return section;
}

std::vector<Float64> SolidEndBlockSegment::GetChangePoints() const
{
   return { m_StartLength, GetLength() - m_EndLength };
}

Float64 SolidEndBlockSegment::GetVoidLength() const
{
   return GetLength() - m_StartLength - m_EndLength;
}

//////////////////////////////////////////////////////////////////////

TaperedSegment::TaperedSegment(const SegmentLayout& layout, const FlangedGirderSection& start, const FlangedGirderSection& end, std::shared_ptr<const Material> material) :
   GirderSegment(layout, start, std::move(material)), m_Start(start), m_End(end)
{
}

std::unique_ptr<GirderSection> TaperedSegment::OnCreateGirderSection(Float64 Xs, SectionBias) const
{
   const auto& start = m_Start.GetBeam();
   const auto& end = m_End.GetBeam();
   const auto at = [&](Float64 (PrecastBeam::*dimension)() const) { return ::LinInterp(Xs, (start.*dimension)(), (end.*dimension)(), GetLength()); };

   PrecastBeam beam;
   beam.SetW1(at(&PrecastBeam::GetW1));
   beam.SetW2(at(&PrecastBeam::GetW2));
   beam.SetW3(at(&PrecastBeam::GetW3));
   beam.SetW4(at(&PrecastBeam::GetW4));
   beam.SetW5(at(&PrecastBeam::GetW5));
   beam.SetD1(at(&PrecastBeam::GetD1));
   beam.SetD2(at(&PrecastBeam::GetD2));
   beam.SetD3(at(&PrecastBeam::GetD3));
   beam.SetD4(at(&PrecastBeam::GetD4));
   beam.SetD5(at(&PrecastBeam::GetD5));
   beam.SetD6(at(&PrecastBeam::GetD6));
   beam.SetHeight(at(&PrecastBeam::GetHeight));
   beam.SetT1(at(&PrecastBeam::GetT1));
   beam.SetT2(at(&PrecastBeam::GetT2));
   beam.SetC1(at(&PrecastBeam::GetC1));

   auto section = std::make_unique<FlangedGirderSection>(beam);
   MoveToGirderCoordinates(*section);
   return section;
}

Float64 TaperedSegment::GetProfileDepth(Float64 Xs) const
{
   return ::LinInterp(Xs, m_Start.GetNominalHeight(), m_End.GetNominalHeight(), GetLength());
}

//////////////////////////////////////////////////////////////////////

ThickenedFlangeSegment::ThickenedFlangeSegment(const SegmentLayout& layout, const GirderSection& section, std::shared_ptr<const Material> material, Thickening type, Float64 thickening) :
   GirderSegment(layout, section, std::move(material)), m_Type(type), m_Thickening(thickening)
{
   PRECONDITIONX(dynamic_cast<const DeckedSection*>(&section) != nullptr, _T("the section must have a top flange that is the deck"));
   PRECONDITION(0.0 <= thickening);
}

const DeckedSection& ThickenedFlangeSegment::GetDeckedSection() const
{
   return dynamic_cast<const DeckedSection&>(GetBaseSection());
}

ThickenedFlangeSegment::Thickening ThickenedFlangeSegment::GetThickeningType() const
{
   return m_Type;
}

Float64 ThickenedFlangeSegment::GetThickening() const
{
   return m_Thickening;
}

Float64 ThickenedFlangeSegment::GetThickening(Float64 Xs) const
{
   const Float64 fraction = Xs / GetLength();
   const Float64 center = 4 * m_Thickening * fraction * (1 - fraction);
   return m_Type == Thickening::Center ? center : m_Thickening - center;
}

Float64 ThickenedFlangeSegment::GetTopFlangeSlope() const
{
   const auto& section = GetDeckedSection();
   const Float64 crown = section.GetCrownLocation();
   const auto slopes = section.GetCrownSlopes();
   if (IsZero(crown)) return slopes.Right;
   if (IsEqual(crown, section.GetOverhangs().Total())) return slopes.Left;
   return slopes.Total() / 2;
}

void ThickenedFlangeSegment::SetLongitudinalJoint(const LongitudinalJoint& joint)
{
   PRECONDITION(0.0 <= joint.Depth);
   PRECONDITION_NOT_NULL(joint.JointMaterial);
   m_Joint = joint;
}

const std::optional<LongitudinalJoint>& ThickenedFlangeSegment::GetLongitudinalJoint() const
{
   return m_Joint;
}

Section ThickenedFlangeSegment::CreateSection(StageIndexType stageIdx, Float64 Xs, const GirderSection& girderSection) const
{
   auto section = GirderSegment::CreateSection(stageIdx, Xs, girderSection);
   const auto* jointed = dynamic_cast<const JointedSection*>(&girderSection);
   const Float64 E = m_Joint ? m_Joint->JointMaterial->GetE(stageIdx) : 0.0;
   if (jointed == nullptr || IsZero(E)) return section; // the joints aren't there yet

   for (const auto& joint : { jointed->GetLeftJoint(), jointed->GetRightJoint() })
      if (joint) section.AddComponent(*joint, E, m_Joint->JointMaterial->GetDensity(stageIdx), 0.0, 0.0, SectionComponent::ComponentType::Structural);
   return section;
}

std::unique_ptr<GirderSection> ThickenedFlangeSegment::OnCreateGirderSection(Float64 Xs, SectionBias) const
{
   auto section = GetBaseSection().CreateClone();
   dynamic_cast<DeckedSection&>(*section).AddTopFlangeThickening(GetThickening(Xs));
   return section;
}

std::vector<Float64> ThickenedFlangeSegment::GetChangePoints() const
{
   std::vector<Float64> points;
   if (!IsZero(m_Thickening)) // straight parts for the parabola
      for (int i = 1; i < 10; i++) points.push_back(GetLength() * i / 10);
   return points;
}

Float64 ThickenedFlangeSegment::GetProfileDepth(Float64 Xs) const
{
   return GetDeckedSection().GetMaxHeight() + GetThickening(Xs);
}

Float64 ThickenedFlangeSegment::GetTopRise(Float64 Xs) const
{
   return GetThickening(Xs) - GetThickening(0.0);
}
