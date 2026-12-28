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
#include <GenericBridgeModel/SuperstructureMember.h>

using namespace WBFL::GenericBridge;

SuperstructureMember::SuperstructureMember(GirderIDType id, GirderIDType leftID, GirderIDType rightID) :
   m_ID(id), m_LeftID(leftID), m_RightID(rightID)
{
   PRECONDITION(id != INVALID_ID);
   PRECONDITIONX(id != leftID, _T("a girder isn't its own neighbor"));
   PRECONDITIONX(id != rightID, _T("a girder isn't its own neighbor"));
}

GirderIDType SuperstructureMember::GetID() const
{
   return m_ID;
}

GirderIDType SuperstructureMember::GetLeftID() const
{
   return m_LeftID;
}

GirderIDType SuperstructureMember::GetRightID() const
{
   return m_RightID;
}

SuperstructureMember::Position SuperstructureMember::GetPosition() const
{
   if (m_LeftID == INVALID_ID) return Position::LeftExterior;
   return m_RightID == INVALID_ID ? Position::RightExterior : Position::Interior;
}

void SuperstructureMember::AddSegment(std::unique_ptr<GirderSegment> segment)
{
   PRECONDITION_NOT_NULL(segment);
   m_Segments.push_back(std::move(segment));
   m_Reinforcement.emplace_back();
}

void SuperstructureMember::SetReinforcement(SegmentIndexType segIdx, SegmentReinforcement reinforcement)
{
   PRECONDITION_INDEX(segIdx, m_Segments.size());
   for (const auto type : { StrandType::Straight, StrandType::Harped, StrandType::Temporary })
   {
      const bool hasStrands = reinforcement.Strands && 0 < reinforcement.Strands->GetStrandCount(type);
      PRECONDITIONX(!hasStrands || reinforcement.StrandMaterials[static_cast<size_t>(type)] != nullptr, _T("the strands don't have a material"));
   }
   for (const auto& tendon : reinforcement.Tendons) PRECONDITION_NOT_NULL(tendon);
   m_Reinforcement[segIdx] = std::move(reinforcement);
}

const SegmentReinforcement& SuperstructureMember::GetReinforcement(SegmentIndexType segIdx) const
{
   PRECONDITION_INDEX(segIdx, m_Segments.size());
   return m_Reinforcement[segIdx];
}

RebarSection SuperstructureMember::CreateRebarSection(const SegmentLocation& location, StageIndexType stageIdx) const
{
   PRECONDITION_INDEX(location.Segment, m_Segments.size());
   const Float64 length = m_Segments[location.Segment]->GetLength();
   if (::InRange(0.0, location.Xs, length)) return m_Reinforcement[location.Segment].Rebar.CreateSection(location.Xs, stageIdx);
   if (length < location.Xs) return m_Reinforcement[location.Segment].ClosureJointRebar.CreateSection(location.Xs, stageIdx);
   if (location.Segment == 0) return {};
   const Float64 previous = GetLocation(location) - GetLocation({ location.Segment - 1, 0.0 }); // from the start of the previous segment
   return m_Reinforcement[location.Segment - 1].ClosureJointRebar.CreateSection(previous, stageIdx);
}

SegmentIndexType SuperstructureMember::GetSegmentCount() const
{
   return m_Segments.size();
}

const GirderSegment& SuperstructureMember::GetSegment(SegmentIndexType segIdx) const
{
   PRECONDITION_INDEX(segIdx, m_Segments.size());
   return *m_Segments[segIdx];
}

GirderSegment& SuperstructureMember::GetSegment(SegmentIndexType segIdx)
{
   PRECONDITION_INDEX(segIdx, m_Segments.size());
   return *m_Segments[segIdx];
}

SuperstructureMember::SegmentLocation SuperstructureMember::FindSegment(Float64 Xg) const
{
   PRECONDITIONX(!m_Segments.empty(), _T("the girder doesn't have segments"));
   const Float64 fromSupport = Xg + m_Segments.front()->GetLayout().StartOffset; // the first support
   Float64 support = 0.0;
   SegmentIndexType segIdx = 0;
   for (; segIdx < m_Segments.size() - 1; segIdx++)
   {
      const Float64 next = support + m_Segments[segIdx]->GetLayout().Length;
      if (fromSupport <= next) break;
      support = next;
   }
   return { segIdx, fromSupport - support - m_Segments[segIdx]->GetLayout().StartOffset };
}

Float64 SuperstructureMember::GetLocation(const SegmentLocation& location) const
{
   PRECONDITION_INDEX(location.Segment, m_Segments.size());
   Float64 support = 0.0;
   for (SegmentIndexType i = 0; i < location.Segment; i++) support += m_Segments[i]->GetLayout().Length;
   return support + m_Segments[location.Segment]->GetLayout().StartOffset + location.Xs - m_Segments.front()->GetLayout().StartOffset;
}

void SuperstructureMember::AddTendon(std::shared_ptr<const Tendon> tendon)
{
   PRECONDITION_NOT_NULL(tendon);
   m_Tendons.push_back(std::move(tendon));
}

IndexType SuperstructureMember::GetTendonCount() const
{
   return m_Tendons.size();
}

const Tendon& SuperstructureMember::GetTendon(IndexType tendonIdx) const
{
   PRECONDITION_INDEX(tendonIdx, m_Tendons.size());
   return *m_Tendons[tendonIdx];
}

GirderSegment::VolumeAndSurfaceArea SuperstructureMember::GetVolumeAndSurfaceArea(SegmentIndexType segIdx) const
{
   Float64 ducts = 0.0;
   for (const auto& tendon : m_Tendons) ducts += tendon->GetOutsideDuctArea();
   return GetSegment(segIdx).GetVolumeAndSurfaceArea(ducts);
}
