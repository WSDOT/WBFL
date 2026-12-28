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
#include <GenericBridgeModel/DeckSurface.h>

using namespace WBFL::GenericBridgeTools;
using WBFL::COGO::Station;
using WBFL::Geometry::Point2d;

DeckSurface::DeckSurface(const WBFL::GenericBridge::Bridge& bridge) :
   m_Bridge(&bridge),
   m_Alignment(bridge.GetGeometry().GetBridgeAlignment()),
   m_Profile(m_Alignment->FindProfile(bridge.GetGeometry().GetProfileID())),
   m_SurfaceID(bridge.GetGeometry().GetSurfaceID())
{
   PRECONDITIONX(m_Profile != nullptr, _T("the alignment doesn't have the profile of the bridge"));
}

Float64 DeckSurface::GetElevation(const Station& station, Float64 offset) const
{
   return m_Profile->Elevation(m_SurfaceID, station, offset);
}

Float64 DeckSurface::GetElevation(const Point2d& point) const
{
   const auto [station, offset] = m_Alignment->StationAndOffset(point);
   return GetElevation(station, offset);
}

Float64 DeckSurface::GetCrossSlope(const Station& station, Float64 offset) const
{
   return m_Profile->CrossSlope(m_SurfaceID, station, offset);
}

Float64 DeckSurface::GetCrossSlope(const Point2d& point) const
{
   const auto [station, offset] = m_Alignment->StationAndOffset(point);
   return GetCrossSlope(station, offset);
}

Point2d DeckSurface::LocateTopOfGirder(GirderIDType memberID, const WBFL::GenericBridge::SuperstructureMember::SegmentLocation& location) const
{
   const auto [station, offset] = m_Alignment->StationAndOffset(m_Bridge->LocatePoint(memberID, location.Segment, location.Xs));
   Float64 elevation = GetElevation(station, offset) - m_Bridge->GetInitialOverlayDepth();
   if (const auto& deck = m_Bridge->GetDeck()) elevation -= deck->GetGrossDepth() + m_Bridge->GetMember(memberID).GetSegment(location.Segment).GetHaunchDepth(location.Xs);
   return { offset, elevation };
}

const WBFL::COGO::Profile& DeckSurface::GetProfile() const
{
   return *m_Profile;
}

IDType DeckSurface::GetSurfaceID() const
{
   return m_SurfaceID;
}
