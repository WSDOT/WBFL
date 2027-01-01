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
#include <GenericBridgeModel/SplicedGirderSegment.h>
#include <algorithm>

using namespace WBFL::GenericBridge;
using WBFL::Geometry::Section;
using WBFL::Geometry::SectionComponent;
using WBFL::Geometry::Shape;

namespace
{
   const SegmentLayout& GetSegmentLayout(const std::shared_ptr<const SplicedGirderProfile>& profile, SegmentIndexType segIdx)
   {
      PRECONDITION_NOT_NULL(profile);
      return profile->GetSegment(segIdx).Layout;
   }
}

WebWidth WebThickening::GetWebWidth(Float64 Xs, SectionBias bias, const WebWidth& web) const
{
   const Float64 distance = fabs(Xs - PierLocation);
   const bool isTowardPier = bias == (Xs < PierLocation ? SectionBias::Right : SectionBias::Left);
   if (IsLT(distance, Length) || (IsEqual(distance, Length) && (isTowardPier || !IsZero(TransitionLength)))) return { Width, Width };
   if (IsZero(TransitionLength) || Length + TransitionLength < distance) return web;
   const Float64 intoTransition = distance - Length;
   return { ::LinInterp(intoTransition, Width, web.Top, TransitionLength), ::LinInterp(intoTransition, Width, web.Bottom, TransitionLength) };
}

SplicedGirderSegment::SplicedGirderSegment(const GirderSection& section, std::shared_ptr<const Material> material, std::shared_ptr<const SplicedGirderProfile> profile, SegmentIndexType segIdx, const EndBlocks& endBlocks) :
   GirderSegment(GetSegmentLayout(profile, segIdx), section, std::move(material)), m_Profile(std::move(profile)), m_SegmentIndex(segIdx), m_EndBlocks(endBlocks)
{
   m_EndBlocks.CheckFit(GetLength());
   PRECONDITIONX((IsZero(endBlocks.Start.Width) && IsZero(endBlocks.End.Width)) || dynamic_cast<const WidenableWebSection*>(&section) != nullptr, _T("the web of this section can't be made wider"));
   PRECONDITIONX(m_Profile->GetSegment(segIdx).Depth.Variation == DepthVariation::Type::None || dynamic_cast<const VariableDepthSection*>(&section) != nullptr, _T("the depth of this section can't change"));
}

const std::shared_ptr<const SplicedGirderProfile>& SplicedGirderSegment::GetProfile() const
{
   return m_Profile;
}

const EndBlocks& SplicedGirderSegment::GetEndBlocks() const
{
   return m_EndBlocks;
}

void SplicedGirderSegment::SetWebThickening(const std::optional<WebThickening>& thickening)
{
   if (thickening)
   {
      PRECONDITION(0.0 <= thickening->Width);
      PRECONDITION(0.0 <= thickening->Length);
      PRECONDITION(0.0 <= thickening->TransitionLength);
      PRECONDITIONX(dynamic_cast<const WidenableWebSection*>(&GetBaseSection()) != nullptr, _T("the web of this section can't be made wider"));
   }
   m_WebThickening = thickening;
}

const std::optional<WebThickening>& SplicedGirderSegment::GetWebThickening() const
{
   return m_WebThickening;
}

Float64 SplicedGirderSegment::GetAddedWebWidthPerFace(Float64 Xs, SectionBias bias) const
{
   if (!m_WebThickening) return 0.0;
   const auto web = dynamic_cast<const WidenableWebSection&>(GetBaseSection()).GetWebWidth();
   const auto thickened = m_WebThickening->GetWebWidth(Xs, bias, web);
   auto added = [](Float64 thickened, Float64 web) { return (std::max)(thickened - web, 0.0) / 2; }; // a narrower web has no effect
   return (added(thickened.Top, web.Top) + added(thickened.Bottom, web.Bottom)) / 2;
}

Float64 SplicedGirderSegment::GetHeight(Float64 Xs) const
{
   return m_Profile->GetHeight(m_Profile->GetSegmentLocation(m_SegmentIndex) + Xs);
}

Float64 SplicedGirderSegment::GetBottomFlangeDepth(Float64 Xs) const
{
   return m_Profile->GetBottomFlangeDepth(m_Profile->GetSegmentLocation(m_SegmentIndex) + Xs);
}

Float64 SplicedGirderSegment::GetProfileDepth(Float64 Xs) const
{
   return GetHeight(Xs);
}

void SplicedGirderSegment::SetClosureJointMaterials(std::shared_ptr<const Material> start, std::shared_ptr<const Material> end)
{
   m_StartClosureMaterial = std::move(start);
   m_EndClosureMaterial = std::move(end);
}

Section SplicedGirderSegment::CreateSection(StageIndexType stageIdx, Float64 Xs, const GirderSection& girderSection) const
{
   const auto& closure = IsLT(Xs, 0.0) ? m_StartClosureMaterial : m_EndClosureMaterial;
   const bool isInClosure = IsLT(Xs, 0.0) || IsLT(GetLength(), Xs);
   if (!isInClosure || closure == nullptr) return GirderSegment::CreateSection(stageIdx, Xs, girderSection);

   Section section;
   section.AddComponent(girderSection.GetShape(), closure->GetE(stageIdx), closure->GetDensity(stageIdx), 0.0, 0.0, SectionComponent::ComponentType::Structural);
   return section;
}

std::unique_ptr<GirderSection> SplicedGirderSegment::OnCreateGirderSection(Float64 Xs, SectionBias bias) const
{
   auto section = GetBaseSection().CreateClone();
   if (auto* depth = dynamic_cast<VariableDepthSection*>(section.get())) depth->SetDepths(GetHeight(Xs), GetBottomFlangeDepth(Xs));
   if (auto* web = dynamic_cast<WidenableWebSection*>(section.get()))
   {
      web->WidenWeb(m_EndBlocks.GetWebWidth(Xs, bias, GetLength(), web->GetWebWidth()));
      if (m_WebThickening)
      {
         const auto& baseWeb = dynamic_cast<const WidenableWebSection&>(GetBaseSection());
         web->WidenWeb(m_WebThickening->GetWebWidth(Xs, bias, baseWeb.GetWebWidth()));
      }
   }
   section->Move(Shape::LocatorPoint::TopCenter, { 0, 0 });
   return section;
}

std::vector<Float64> SplicedGirderSegment::GetChangePoints() const
{
   auto points = m_Profile->GetChangePoints(m_SegmentIndex);
   const auto endBlocks = m_EndBlocks.GetChangePoints(GetLength());
   points.insert(points.end(), endBlocks.begin(), endBlocks.end());
   if (m_WebThickening)
   {
      const auto& [pier, width, length, transitionLength] = *m_WebThickening;
      for (Float64 distance : { length, length + transitionLength })
      {
         points.push_back(pier - distance);
         points.push_back(pier + distance);
      }
   }
   return points;
}

GirderSegment::VolumeAndSurfaceArea WBFL::GenericBridge::GetClosureJointVolumeAndSurfaceArea(const GirderSegment& left, const GirderSegment& right)
{
   const Float64 length = left.GetLayout().EndOffset + right.GetLayout().StartOffset;
   const auto start = left.CreateGirderSection(left.GetLength(), SectionBias::Left);
   const auto end = right.CreateGirderSection(0.0, SectionBias::Right);
   return { length * (start->GetShape().GetProperties().GetArea() + end->GetShape().GetProperties().GetArea()) / 2, length * (start->GetShape().GetPerimeter() + end->GetShape().GetPerimeter()) / 2 };
}
