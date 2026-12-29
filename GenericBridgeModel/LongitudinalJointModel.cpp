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
#include <GenericBridgeModel/LongitudinalJointModel.h>
#include <GenericBridgeModel/BridgePlanGeometry.h>
#include <GenericBridgeModel/DeckSurface.h>
#include <GenericBridgeModel/VaryingSegments.h>
#include <GenericBridgeModel/XGenericBridge.h>

using namespace WBFL::GenericBridge;
using namespace WBFL::GenericBridgeTools;
using WBFL::Geometry::Point2d;

namespace
{
   Point2d GetMidPoint(const Point2d& a, const Point2d& b)
   {
      return { (a.X() + b.X()) / 2, (a.Y() + b.Y()) / 2 };
   }

   const LongitudinalJoint* FindJoint(const GirderSegment& segment)
   {
      const auto* decked = dynamic_cast<const ThickenedFlangeSegment*>(&segment);
      return decked && decked->GetLongitudinalJoint() ? &*decked->GetLongitudinalJoint() : nullptr;
   }
}

LongitudinalJointModel::LongitudinalJointModel(const Bridge& bridge) :
   m_Bridge(&bridge)
{
}

bool LongitudinalJointModel::HasJoints(GirderIDType memberID, SegmentIndexType segIdx) const
{
   return FindJoint(m_Bridge->GetMember(memberID).GetSegment(segIdx)) != nullptr;
}

void LongitudinalJointModel::AddJoints(GirderIDType memberID, const Location& location, GirderSection& girder) const
{
   if (!HasJoints(memberID, location.Segment)) return;
   auto left = CreateJoint(BridgeSide::Left, memberID, location, girder);
   auto right = CreateJoint(BridgeSide::Right, memberID, location, girder);
   dynamic_cast<JointedSection&>(girder).SetJoints(std::move(left), std::move(right));
}

std::shared_ptr<const WBFL::Geometry::Polygon> LongitudinalJointModel::CreateJoint(BridgeSide side, GirderIDType memberID, const Location& location, const GirderSection& girder) const
{
   const bool isLeft = side == BridgeSide::Left;
   const auto& member = m_Bridge->GetMember(memberID);
   const auto neighborID = isLeft ? member.GetLeftID() : member.GetRightID();
   if (neighborID == INVALID_ID) return nullptr;
   const auto beside = BridgePlanGeometry(*m_Bridge).FindGirderBeside(memberID, location, neighborID);
   if (!beside) THROW_GENERICBRIDGE(Neighbor, { { _T("girder ID"), memberID }, { _T("neighbor ID"), neighborID } });

   const auto& segment = member.GetSegment(location.Segment);
   const auto& neighborSegment = m_Bridge->GetMember(neighborID).GetSegment(beside->At.Segment);
   const auto neighbor = neighborSegment.CreateGirderSection(beside->At.Xs, SectionBias::Left);
   const auto* neighborJoints = dynamic_cast<const JointedSection*>(neighbor.get());
   const auto* neighborDeck = dynamic_cast<const DeckedSection*>(neighbor.get());
   if (neighborJoints == nullptr || neighborDeck == nullptr) return nullptr;
   const auto to = DeckSurface(*m_Bridge).LocateTopOfGirder(neighborID, beside->At);
   const auto from = neighbor->GetWorkPoint();
   neighbor->Offset(to.X() - from.X(), to.Y() - from.Y());

   const auto& joints = dynamic_cast<const JointedSection&>(girder);
   const auto overhangs = dynamic_cast<const DeckedSection&>(girder).GetOverhangs();
   const auto neighborOverhangs = neighborDeck->GetOverhangs();
   const Float64 width = beside->Distance - (isLeft ? overhangs.Left + neighborOverhangs.Right : overhangs.Right + neighborOverhangs.Left);
   const auto& joint = *FindJoint(segment);
   const bool hasKeywayJoint = joint.Type == LongitudinalJoint::CrossSection::FromAdjacentGirdersWithKeyway && joints.IsKeywayOpen();
   if (IsZero(width) && !hasKeywayJoint) return nullptr;

   auto edge = joints.GetJointEdge(side);
   const auto neighborEdge = neighborJoints->GetJointEdge(isLeft ? BridgeSide::Right : BridgeSide::Left);
   auto top = GetMidPoint(edge.front(), neighborEdge.front());
   auto bottom = GetMidPoint(edge.back(), neighborEdge.back());
   if (joint.Type == LongitudinalJoint::CrossSection::ConstantDepth)
   {
      edge = { edge.front(), { edge.front().X(), edge.front().Y() - joint.Depth } };
      bottom = { top.X(), top.Y() - joint.Depth };
   }

   // The sections are plumb here and are rotated later. The joint is in line with the flange of a rotated girder.
   if (!IsZero(segment.GetOrientation()) || !IsZero(neighborSegment.GetOrientation()))
   {
      const Float64 dy = edge.front().Y() - top.Y();
      top.Offset(0, dy);
      bottom.Offset(0, dy);
   }

   // the first point is the top left corner and the last one the top right corner
   std::vector<Point2d> points{ top, bottom };
   points.insert(points.end(), edge.rbegin(), edge.rend());
   if (!isLeft) std::reverse(points.begin(), points.end());
   auto polygon = std::make_shared<WBFL::Geometry::Polygon>();
   for (const auto& point : points) polygon->AddPoint(point.X(), point.Y());
   return polygon;
}
