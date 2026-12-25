///////////////////////////////////////////////////////////////////////
// LRFD - Utility library to support equations, methods, and procedures
//        from the AASHTO LRFD Bridge Design Specification
// Copyright © 1999-2026  Washington State Department of Transportation
//                        Bridge and Structures Office
//
// This library is a part of the Washington Bridge Foundation Libraries
// and was developed as part of the Alternate Route Project
//
// This library is free software; you can redistribute it and/or modify it under
// the terms of the Alternate Route Library Open Source License as published by 
// the Washington State Department of Transportation, Bridge and Structures Office.
//
// This program is distributed in the hope that it will be useful, but is distributed 
// AS IS, WITHOUT ANY WARRANTY; without even the implied warranty of MERCHANTABILITY 
// or FITNESS FOR A PARTICULAR PURPOSE. See the Alternate Route Library Open Source 
// License for more details.
//
// You should have received a copy of the Alternate Route Library Open Source License 
// along with this program; if not, write to the Washington State Department of 
// Transportation, Bridge and Structures Office, P.O. Box  47340, 
// Olympia, WA 98503, USA or e-mail Bridge_Support@wsdot.wa.gov
///////////////////////////////////////////////////////////////////////

#include "StdAfx.h"

#include <WBFLGenericBridgeTools\AlternativeTensileStressCalculator.h>

#include <Lrfd\Details.h>
#include <Lrfd\RebarPool.h>
#include <Lrfd\Rebar.h>

#include <WBFLGenericBridge.h>
#include <WBFLGeometry/GeomHelpers.h>

#include <GeomModel/Line2d.h>
#include <GeomModel/Plane3d.h>
#include <RCSection/GeneralSection.h>
#include <RCSection/GeneralSectionSolver.h>

#include <MathEx.h>

#include "TensionStressModel.h"

gbtAlternativeTensileStressRequirements::gbtAlternativeTensileStressRequirements()
{
   fy = 0;
   bLimitBarStress = true;
   fsMax = 0;
   concreteType = WBFL::Materials::ConcreteType::Normal;
   fc = 0;
   bHasFct = false;
   Fct = 0;
   density = 0;
   MaxCoverToUseHigherTensionStressLimit = 0.0; // zero cover means don't automatically use bars to resist tensile force
   bAdjustForDevelopmentLength = true;
   Ytg = 0;

   Yna = 0;
   NAslope = 0;
   AreaTension = 0;
   T = 0;
   AsProvided = 0;
   AsRequired = 0;
   bIsAdequateRebar = false;
}


Float64 gbtAlternativeTensileStressRequirements::GetAllowableBarStress() const
{
   // Determine maximum bar stress for computing higher allowable temporary tensile (5.9.4.1.2)
   Float64 allowable_bar_stress = 0.5 * fy;
   if (bLimitBarStress && fsMax < allowable_bar_stress)
   {
      allowable_bar_stress = fsMax;
   }
   ATLASSERT(!IsZero(allowable_bar_stress));
   return allowable_bar_stress;
}

void gbtComputeAlternativeStressRequirements(gbtAlternativeTensileStressRequirements* pRequirements)
{
   // Determine neutral axis location and mild steel requirement for alternative tensile stress

   // Shape must be in Centroidal/Stress Point coordinates

   typedef enum { slAllTens, slAllComp, slTensTop, slTensBot } StressLocation;
   StressLocation stressLoc;
   pRequirements->Yna = -1;
   pRequirements->NAslope = 0;
   pRequirements->tensionArea.Release();
   pRequirements->tensionForceSolution.reset();

   // Get stress in the stress at the four control points
   Float64 fTopLeft = pRequirements->pntTopLeft.Z();
   Float64 fTopRight = pRequirements->pntTopRight.Z();
   Float64 fBotLeft = pRequirements->pntBottomLeft.Z();
   Float64 fBotRight = pRequirements->pntBottomRight.Z();

   Float64 Hg = pRequirements->pntTopLeft.Y() - pRequirements->pntBottomLeft.Y();

   Float64 allowable_bar_stress = pRequirements->GetAllowableBarStress();

   // Evaluate the state of stress
   if (::IsLE(fTopLeft, 0.0) && ::IsLE(fTopRight, 0.0) && ::IsLE(fBotLeft, 0.0) && ::IsLE(fBotRight, 0.0))
   {
      // compression over entire cross section
      stressLoc = slAllComp;
   }
   else if (::IsLT(0.0, fTopLeft) && ::IsLT(0.0, fTopRight) && ::IsLT(0.0, fBotLeft) && ::IsLT(0.0, fBotRight))
   {
      // tension over entire cross section
      stressLoc = slAllTens;
   }
   else
   {
      if (::IsLT(0.0, fTopLeft) || ::IsLT(0.0, fTopRight))
      {
         stressLoc = slTensTop;
      }
      else
      {
         ASSERT(::IsLT(0.0, fBotLeft) || ::IsLT(0.0, fBotRight));
         stressLoc = slTensBot;
      }
   }

   // use a 3d plane to determine the neutral axis
   const WBFL::Geometry::Plane3d stressPlane(pRequirements->pntTopLeft, pRequirements->pntTopRight, pRequirements->pntBottomLeft);

   // two points on the neutral axis line
   WBFL::Geometry::Point2d p1, p2;
   if (IsZero(fTopLeft) && IsZero(fTopRight) && IsZero(fBotLeft) && IsZero(fBotRight))
   {
      // no stress anywhere
      pRequirements->Yna = 0;
   }
   else
   {
      const auto [A, B, C, D] = stressPlane.GetConstants(); // Ax + By + Cz + D = 0
      const bool bVertical = IsZero(B) && !IsZero(A); // stress varies across the width only
      if (bVertical)
      {
         const Float64 x = stressPlane.GetX(0.0, 0.0);
         p1.Move(x, pRequirements->pntTopLeft.Y());
         p2.Move(x, pRequirements->pntBottomLeft.Y());
      }
      else
      {
         // evaluate at the left and right side with a stress (z) of 0.0. there isn't a neutral axis if the stress is uniform
         const Float64 x1 = pRequirements->pntTopLeft.X();
         const Float64 x2 = pRequirements->pntTopRight.X();
         p1.Move(x1, IsZero(B) ? 0.0 : stressPlane.GetY(x1, 0.0));
         p2.Move(x2, IsZero(B) ? 0.0 : stressPlane.GetY(x2, 0.0));
      }

      // compute slope of neutral axis
      const Float64 slope = bVertical ? Float64_Max : (p2.Y() - p1.Y()) / (p2.X() - p1.X());
      pRequirements->NAslope = IsZero(slope) ? 0 : slope;

      // depth of neutral axis from top of girder
      // neutral axis line in y=m*x+b form
      // y1 = m*x1 + b, rearranging b = y1 - m*x1
      // (a vertical neutral axis doesn't cross the center line, so the centroid is used)
      Float64 b = bVertical ? 0.0 : p1.Y() - (pRequirements->NAslope)*p1.X();
      pRequirements->Yna = b; // this is Y at vertical line passing through center of bounding box in CG coordinates
      pRequirements->Yna -= pRequirements->Ytg; // convert to girder section coordinates (now measured from 0,0 at top center of bounding box)
   }
                              
   // Compute area of concrete in tension and total tension
   Float64 AreaTens = 0.0; // area of concrete in tension
   Float64 T = 0.0;        // tension force in concrete
   if (stressLoc != slAllComp)
   {
      if (stressLoc == slAllTens)
      {
         // Tension over entire cross section
         CComPtr<IShapeProperties> shapeProps;
         pRequirements->shape->get_ShapeProperties(&shapeProps);
         shapeProps->get_Area(&AreaTens);
         pRequirements->tensionArea = pRequirements->shape;
      }
      else
      {
         // Portion of section in tension
         // Clip shape with neutral axis line to determine concrete tension area
         WBFL::Geometry::Line2d neutral_axis(p1, p2);

         // the side of the line on the right is retained, so tension must be on the right. evaluate the stress at a point on the left
         constexpr Float64 offset = 10;
         const auto normal = neutral_axis.GetImplicit().second; // points to the left hand side of the line
         if (0 < stressPlane.GetZ(p1.X() + offset * normal.X(), p1.Y() + offset * normal.Y()))
         {
            neutral_axis.Reverse();
         }

         CComPtr<ILine2d> line;
         geomUtil::CreateLine(neutral_axis, &line);

         CComPtr<IShape> clipped_shape;
         pRequirements->shape->ClipWithLine(line, &clipped_shape); // retains the shape on the right side of the clipping line
         pRequirements->tensionArea = clipped_shape;

         if (clipped_shape)
         {
            CComPtr<IShapeProperties> clippedShapeProps;
            clipped_shape->get_ShapeProperties(&clippedShapeProps);
            clippedShapeProps->get_Area(&AreaTens);
         }
         else
         {
            // clipping should leave a shape since there is tension on at least one corner of the section.
            // however, the corner stresses are computed assuming no chamfers in the flanges.
            // there are extremely rare cases when the clipping line could pass through a chamfer and leave no shape, 
            // even though there is tension in the section.
         }
      }

      if (pRequirements->tensionArea)
      {
         // because the cross section is not a simple rectangle, as suggested in LRFD C5.9.2.3.1b, we have to numerically
         // integrate the stress over the cross section. The general section solver of WBFL::RCSection has this capability,
         // however it uses a strain plane and a stress-strain model. Use the stress plane as the strain plane with a
         // material that has a stress equal to its strain. See TensionStressModel for more details.
         auto section = std::make_shared<WBFL::RCSection::GeneralSection>();
         section->AddShape(_T("Tension Area"), geomUtil::GetNativeShape(pRequirements->tensionArea), std::make_shared<TensionStressModel>(), nullptr, nullptr, 1.0, true);

         WBFL::RCSection::GeneralSectionSolver solver;
         solver.SetSlices(5); // we are using the tension side shape, so we don't need too many slices
         solver.SetSliceGrowthFactor(0.25); // start with small slices on the tension side and then grow as they move to the compression side (tension is going to zero so it has a smaller contribution per slice)
         solver.SetSection(section);

         pRequirements->tensionForceSolution = solver.Solve(stressPlane);
         T = pRequirements->tensionForceSolution->GetTensionResultant();

#if defined _DEBUG
         // validate the sum of the slice areas in tension are equal to the
         // total area on the tension side of the neutral axis
         Float64 At = 0;
         const IndexType nSlices = pRequirements->tensionForceSolution->GetSliceCount();
         for (IndexType sliceIdx = 0; sliceIdx < nSlices; sliceIdx++)
         {
            const auto* slice = pRequirements->tensionForceSolution->GetSlice(sliceIdx);
            if (0 < slice->GetForegroundStress())
            {
               At += slice->GetArea();
            }
         }
         ATLASSERT(IsEqual(At, AreaTens));
#endif // _DEBUG
      }
   }

   // Area of steel required to meet higher tensile stress requirement
   Float64 AsReqd = T / allowable_bar_stress;
   ATLASSERT(0 <= AsReqd);

   // Compute area of rebar actually provided in tension zone. Reduce values for development
   Float64 AsProvd = 0.0; // As provided
   if (stressLoc == slAllComp)
   {
      AsReqd = -1;
   }
   else
   {
      CComPtr<IEnumRebarSectionItem> enumItems;
      pRequirements->rebarSection->get__EnumRebarSectionItem(&enumItems);

      Float64 maxCover = pRequirements->MaxCoverToUseHigherTensionStressLimit;

      CComPtr<IRebarSectionItem> rebarSectionItem;
      while (enumItems->Next(1, &rebarSectionItem, nullptr) != S_FALSE)
      {
         CComPtr<IRebar> rebar;
         rebarSectionItem->get_Rebar(&rebar);

         Float64 Ab, db, fy;
         rebar->get_NominalArea(&Ab);
         rebar->get_NominalDiameter(&db);
         rebar->get_YieldStrength(&fy);

         ATLASSERT(IsEqual(fy, pRequirements->fy));

         CComBSTR name;
         rebar->get_Name(&name);
         WBFL::Materials::Rebar::Size size = WBFL::LRFD::RebarPool::GetBarSize(OLE2CT(name));

         Float64 dev_length_factor = 1.0;
         if (pRequirements->bAdjustForDevelopmentLength)
         {
            // Adjust bar area for development
            auto devLengthDetails = WBFL::LRFD::Rebar::GetRebarDevelopmentLengthDetails(size, Ab, db, pRequirements->fy, pRequirements->concreteType, pRequirements->fc, pRequirements->bHasFct, pRequirements->Fct, pRequirements->density,0.0,false,true);

            // Get distances from section cut to ends of bar
            Float64 start, end;
            rebarSectionItem->get_LeftExtension(&start);
            rebarSectionItem->get_RightExtension(&end);

            Float64 cut_length = Min(start, end);
            Float64 fra = cut_length / devLengthDetails.ld;
            fra = Min(fra, 1.0);
            dev_length_factor = fra;
         }

         Ab *= dev_length_factor;

         if (stressLoc == slAllTens)
         {
            // all bars in tension - just add
            AsProvd += Ab;
         }
         else
         {
            CComPtr<IPoint2d> location;
            rebarSectionItem->get_Location(&location);

            Float64 x, y;
            location->Location(&x, &y); // in girder section coordinates (0,0 at top center)

            Float64 barCover = Float64_Max;
            if (fabs(y) < Hg/2.0 && stressLoc == slTensTop)
            {
               // bar is closer to top of beam
               barCover = -1.0 * y - db / 2.0;
            }
            else if (Hg/2.0 <= fabs(y) && stressLoc == slTensBot)
            {
               // bar is closer to bottom of beam
               barCover = Hg + y - db / 2.0;
            }

            // Determine if rebar is within max cover requirement
            if (barCover <= maxCover)
            {
               AsProvd += Ab;
            }
            else
            {
               y += pRequirements->Ytg;// put the bar into centroid coordinates

               const Float64 z = stressPlane.GetZ(x, y);

               if (::IsLE(0.0, z))
               {
                  // if z is > 0 bar is on the tension side of neutral axis
                  AsProvd += Ab;
               }
            }
         }

         rebarSectionItem.Release();
      }
   }

   if (stressLoc == slAllComp)
   {
      pRequirements->bIsAdequateRebar = true;
   }
   else
   {
      pRequirements->bIsAdequateRebar = (::IsLE(AsReqd, AsProvd, 0.000001) ? true : false);
   }

   pRequirements->AreaTension = AreaTens;
   pRequirements->T = T;
   pRequirements->AsProvided = AsProvd;
   pRequirements->AsRequired = AsReqd;

#if defined _DEBUG
   if (stressLoc != slAllTens && stressLoc != slAllComp && IsEqual(fTopLeft, fTopRight) && IsEqual(fBotLeft, fBotRight))
   {
      // if left/right stresses are the same, we have uniaxial bending
      // therefore, the slope of the neutral axis must be zero
      ATLASSERT(IsZero(pRequirements->NAslope));
   }
#endif // _DEBUG
}