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

#include "pch.h"
#include <LRFD/RebarPool.h>

using namespace WBFL::GenericBridge;

namespace GenericBridgeModelUnitTests
{
   TEST_CLASS(TestGirderRebarRow)
   {
      using Face = GirderRebarRow::Face;

      static RebarRow::Bars Bars()
      {
         using WBFL::Materials::Rebar;
         const auto* bar = WBFL::LRFD::RebarPool::GetInstance()->GetRebar(Rebar::Type::A615, Rebar::Grade::Grade60, Rebar::Size::bs5);
         return { std::make_shared<WBFL::GenericBridge::Rebar>(*bar, 0), 3, 6.0 };
      }

      static std::shared_ptr<const Material> Concrete()
      {
         auto material = std::make_shared<StagedMaterial>();
         material->SetE(0, 1.0);
         material->SetDensity(0, 1.0);
         return material;
      }

      // 100 long, and from 50 to 60 deep
      static TaperedSegment Tapered()
      {
         WBFL::Geometry::PrecastBeam beam;
         beam.SetW1(10); beam.SetW2(0); beam.SetW3(0); beam.SetW4(0); beam.SetW5(10);
         beam.SetD1(5); beam.SetD2(0); beam.SetD3(0); beam.SetD4(0); beam.SetD5(0); beam.SetD6(5);
         beam.SetHeight(50); beam.SetT1(6); beam.SetT2(6); beam.SetC1(0);
         auto end = beam;
         end.SetHeight(60);
         return TaperedSegment({ 102.0, 1.0, 1.0 }, FlangedGirderSection(beam), FlangedGirderSection(end), Concrete());
      }

   public:
      TEST_METHOD(RowsFollowTheFaces)
      {
         const auto segment = Tapered();
         const GirderRebarRow top(segment, 10.0, 90.0, Face::Top, 2.0, Bars()), bottom(segment, 10.0, 90.0, Face::Bottom, 2.0, Bars());
         for (Float64 Xs : { 10.0, 40.0, 90.0 })
         {
            Assert::AreEqual(-2.0, top.GetBarLocation(Xs, 0).Y(), 1.0e-12);
            Assert::AreEqual(-48.0 - Xs / 10, bottom.GetBarLocation(Xs, 0).Y(), 1.0e-12);
         }
         Assert::AreEqual(-6.0, top.GetBarLocation(40.0, 0).X(), 1.0e-12);
         Assert::AreEqual(6.0, bottom.GetBarLocation(40.0, 2).X(), 1.0e-12);
      }

      TEST_METHOD(ProfileFollowsThePrecamber)
      {
         auto segment = Tapered();
         segment.SetPrecamber(4.0);
         const auto points = GirderRebarRow(segment, 0.0, 100.0, Face::Bottom, 2.0, Bars()).GetProfile();
         Assert::AreEqual((size_t)21, points.size());
         Assert::AreEqual(-48.0, points.front().Y(), 1.0e-12);
         Assert::AreEqual(50.0, points[10].X(), 1.0e-12);
         Assert::AreEqual(-53.0 + 4.0, points[10].Y(), 1.0e-12);
         Assert::AreEqual(-58.0, points.back().Y(), 1.0e-12);
      }
   };
}
