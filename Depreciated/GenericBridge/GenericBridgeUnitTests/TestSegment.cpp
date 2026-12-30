///////////////////////////////////////////////////////////////////////
// GenericBridgeTools - Tools for manipulating the Generic Bridge Modeling library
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
#include "pch.h"
#include "FakeGirderLine.h"

namespace GenericBridgeUnitTests
{
   // Segments 100 long. The I shape is 50 deep: flanges 26 x 5 and a web 6 x 40, without fillets.
   // Its area is 500. With a web of w it is 260 + 40w, so 1300 for a solid end block 26 wide.
   TEST_CLASS(TestSegment)
   {
      CComPtr<IGirderLine> m_GirderLine = CFakeGirderLine::Create(100.0);

      static CComPtr<IShape> IShaped(Float64 webDepth = 40.0)
      {
         CComPtr<IFlangedGirderSection> section;
         Assert::AreEqual(S_OK, section.CoCreateInstance(CLSID_FlangedGirderSection));
         CComPtr<IPrecastBeam> beam;
         section->get_Beam(&beam);
         beam->put_W1(10.0);
         beam->put_W2(0.0);
         beam->put_W3(10.0);
         beam->put_W4(0.0);
         beam->put_D1(5.0);
         beam->put_D2(0.0);
         beam->put_D3(0.0);
         beam->put_D4(5.0);
         beam->put_D5(0.0);
         beam->put_D6(0.0);
         beam->put_D7(webDepth);
         beam->put_T1(6.0);
         beam->put_T2(6.0);
         beam->put_C1(0.0);
         return CComQIPtr<IShape>(section).p;
      }

      CComPtr<IFlangedGirderEndBlockSegment> EndBlocks(Float64 length, Float64 transition)
      {
         CComPtr<IFlangedGirderEndBlockSegment> segment;
         Assert::AreEqual(S_OK, segment.CoCreateInstance(CLSID_FlangedGirderEndBlockSegment));
         segment->putref_GirderLine(m_GirderLine);
         for (auto end : { etStart, etEnd })
         {
            segment->put_EndBlockWidth(end, 26.0);
            segment->put_EndBlockLength(end, length);
            segment->put_EndBlockTransitionLength(end, transition);
         }
         segment->AddShape(IShaped(), nullptr, nullptr);
         return segment;
      }

      static Float64 Area(ISuperstructureMemberSegment* segment, Float64 Xs, SectionBias bias)
      {
         CComPtr<IShape> shape;
         Assert::AreEqual(S_OK, segment->get_GirderShape(Xs, bias, cstGirder, &shape));
         CComPtr<IShapeProperties> properties;
         shape->get_ShapeProperties(&properties);
         Float64 area;
         properties->get_Area(&area);
         return area;
      }

      static Float64 Height(IShape* shape)
      {
         CComPtr<IRect2d> box;
         shape->get_BoundingBox(&box);
         Float64 height;
         box->get_Height(&height);
         return height;
      }

      static Float64 Volume(ISuperstructureMemberSegment* segment)
      {
         Float64 volume, surface;
         Assert::AreEqual(S_OK, segment->GetVolumeAndSurfaceArea(&volume, &surface));
         return volume;
      }

   public:
      TEST_METHOD(EndBlocksWithATransition)
      {
         auto segment = EndBlocks(5.0, 10.0);
         Assert::AreEqual(1300.0, Area(segment, 0.0, sbRight), TOLERANCE);
         Assert::AreEqual(900.0, Area(segment, 10.0, sbLeft), TOLERANCE); // web 16, half way through the transition
         Assert::AreEqual(500.0, Area(segment, 50.0, sbLeft), TOLERANCE);
         Assert::AreEqual(900.0, Area(segment, 90.0, sbLeft), TOLERANCE);
         Assert::AreEqual(1300.0, Area(segment, 98.0, sbLeft), TOLERANCE);
         Assert::AreEqual(2 * (5 * 1300.0 + 10 * 900.0) + 70 * 500.0, Volume(segment), TOLERANCE);
      }

      TEST_METHOD(EndBlocksWithoutATransitionChangeAtTheirFace)
      {
         auto segment = EndBlocks(5.0, 0.0);
         Assert::AreEqual(1300.0, Area(segment, 5.0, sbLeft), TOLERANCE);
         Assert::AreEqual(500.0, Area(segment, 5.0, sbRight), TOLERANCE);
         Assert::AreEqual(500.0, Area(segment, 95.0, sbLeft), TOLERANCE);
         Assert::AreEqual(1300.0, Area(segment, 95.0, sbRight), TOLERANCE);
      }

      // The right end block used to be averaged into the length before it, which gave a volume of 92000
      TEST_METHOD(VolumeAndSurfaceAreaOfEndBlocksWithoutATransition)
      {
         Float64 volume, surface;
         Assert::AreEqual(S_OK, EndBlocks(5.0, 0.0)->GetVolumeAndSurfaceArea(&volume, &surface));
         Assert::AreEqual(10 * 1300.0 + 90 * 500.0, volume, TOLERANCE);
         // the perimeters are 2 * (26 + 50) = 152 and 152 + 4 * 10 = 192; the ends are 1300 each
         Assert::AreEqual(10 * 152.0 + 90 * 192.0 + 2 * 1300.0, surface, TOLERANCE);
      }

      TEST_METHOD(VolumeWithAnEndBlockAtOneEnd)
      {
         for (auto end : { etStart, etEnd })
         {
            auto segment = EndBlocks(0.0, 0.0);
            segment->put_EndBlockLength(end, 5.0);
            Assert::AreEqual(5 * 1300.0 + 95 * 500.0, Volume(segment), TOLERANCE);
         }
      }

      TEST_METHOD(TaperedSegmentIsHalfWayBetweenItsEnds)
      {
         CComPtr<ITaperedGirderSegment> segment;
         Assert::AreEqual(S_OK, segment.CoCreateInstance(CLSID_TaperedGirderSegment));
         segment->putref_GirderLine(m_GirderLine);
         segment->AddShape(IShaped(40.0), IShaped(60.0), nullptr, nullptr);
         CComPtr<IShape> shape;
         segment->get_GirderShape(50.0, sbLeft, cstGirder, &shape);
         Assert::AreEqual(60.0, Height(shape), TOLERANCE);
         Assert::AreEqual(560.0, Area(segment, 50.0, sbLeft), TOLERANCE);
         Assert::AreEqual(100 * (500.0 + 620.0) / 2, Volume(segment), TOLERANCE);
      }

      TEST_METHOD(VoidedSlabIsSolidInItsEndBlocks)
      {
         CComPtr<IVoidedSlabSection2> section;
         section.CoCreateInstance(CLSID_VoidedSlabSection2);
         CComPtr<IVoidedSlab2> slab;
         section->get_Beam(&slab);
         slab->put_Height(36);
         slab->put_Width(54);
         slab->put_ExteriorVoidDiameter(10);
         slab->put_ExteriorVoidSpacing(16);
         slab->put_ExteriorVoidElevation(18);
         slab->put_InteriorVoidDiameter(10);
         slab->put_InteriorVoidSpacing(16);
         slab->put_InteriorVoidElevation(18);
         slab->put_VoidCount(3);

         CComPtr<IVoidedSlabEndBlockSegment> segment;
         Assert::AreEqual(S_OK, segment.CoCreateInstance(CLSID_VoidedSlabEndBlockSegment));
         segment->putref_GirderLine(m_GirderLine);
         segment->put_EndBlockLength(etStart, 5.0);
         segment->put_EndBlockLength(etEnd, 8.0);
         segment->AddShape(CComQIPtr<IShape>(section), nullptr, nullptr);

         const Float64 solid = 36.0 * 54.0;
         const Float64 voids = 3 * M_PI * 25.0;
         Assert::AreEqual(solid, Area(segment, 5.0, sbLeft), TOLERANCE);
         Assert::AreEqual(solid - voids, Area(segment, 5.0, sbRight), TOLERANCE);
         Assert::AreEqual(solid - voids, Area(segment, 92.0, sbLeft), TOLERANCE);
         Assert::AreEqual(solid, Area(segment, 92.0, sbRight), TOLERANCE);
         Assert::AreEqual(100 * solid - 87 * voids, Volume(segment), 0.001);
         Float64 surface;
         segment->get_InternalSurfaceAreaOfVoids(&surface);
         Assert::AreEqual(87 * 3 * M_PI * 10.0, surface, 0.001);
      }

      TEST_METHOD(ThickenedFlangeIsAParabola)
      {
         CComPtr<IBulbTeeSection> section;
         section.CoCreateInstance(CLSID_BulbTeeSection);
         CComPtr<IThickenedFlangeSegment> segment;
         Assert::AreEqual(S_OK, segment.CoCreateInstance(CLSID_ThickenedFlangeBulbTeeSegment));
         segment->putref_GirderLine(m_GirderLine);
         segment->put_FlangeThickening(2.0);
         segment->put_FlangeThickeningType(ttEnds);
         segment->AddShape(CComQIPtr<IShape>(section), nullptr, nullptr);
         for (const auto& [Xs, expected] : { std::pair(0.0, 2.0), std::pair(25.0, 0.5), std::pair(50.0, 0.0), std::pair(100.0, 2.0) })
         {
            Float64 thickening;
            segment->get_TopFlangeThickening(Xs, &thickening);
            Assert::AreEqual(expected, thickening, TOLERANCE);
         }
         CComPtr<IShape> end, middle;
         segment->get_BeamShape(0.0, cstGirder, &end);
         segment->get_BeamShape(50.0, cstGirder, &middle);
         Assert::AreEqual(2.0, Height(end) - Height(middle), TOLERANCE);
      }

      TEST_METHOD(PrecamberIsAParabola)
      {
         auto segment = EndBlocks(5.0, 10.0);
         segment->put_Precamber(4.0);
         for (const auto& [Xs, expected] : { std::pair(0.0, 0.0), std::pair(25.0, 3.0), std::pair(50.0, 4.0), std::pair(100.0, 0.0) })
         {
            Float64 precamber;
            segment->ComputePrecamber(Xs, &precamber);
            Assert::AreEqual(expected, precamber, TOLERANCE);
         }
      }

      TEST_METHOD(RebarRowsFollowTheFacesOfTheSegment)
      {
         auto segment = EndBlocks(5.0, 10.0);
         CComPtr<IFixedLengthRebarLayoutItem> item;
         item.CoCreateInstance(CLSID_FixedLengthRebarLayoutItem);
         item->put_Start(10.0);
         item->put_End(90.0);
         CComPtr<IRebarRowFacePattern> row;
         Assert::AreEqual(S_OK, row.CoCreateInstance(CLSID_RebarRowFacePattern));
         row->putref_RebarLayoutItem(item);
         row->putref_Segment(segment);
         row->put_Count(3);
         row->put_Spacing(6.0);
         row->put_Offset(2.0);
         row->put_Orientation(rroHCenter);
         for (const auto& [face, y] : { std::pair(ftTopFace, -2.0), std::pair(ftBottomFace, -48.0) })
         {
            row->put_Face(face);
            for (IndexType i = 0; i < 3; i++)
            {
               CComPtr<IPoint2d> point;
               row->get_Location(40.0, i, &point);
               Float64 X, Y;
               point->Location(&X, &Y);
               Assert::AreEqual(6.0 * i - 6.0, X, TOLERANCE);
               Assert::AreEqual(y, Y, TOLERANCE);
            }
         }
         CComPtr<IPoint2d> point;
         Assert::AreEqual(E_INVALIDARG, row->get_Location(40.0, 3, &point)); // there are bars 0 to 2
      }
   };
}
