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
#include <LRFD/StrandPool.h>

using namespace WBFL::GenericBridge;
using WBFL::System::ExpectThrow;
using WBFL::System::XProgrammingError;

namespace GenericBridgeModelUnitTests
{
   TEST_CLASS(TestSuperstructureMember)
   {
      static std::unique_ptr<GirderSegment> Segment(const SegmentLayout& layout)
      {
         auto material = std::make_shared<StagedMaterial>();
         material->SetE(0, 1.0);
         material->SetDensity(0, 1.0);
         WBFL::Geometry::VoidedSlab slab;
         slab.SetHeight(20); slab.SetWidth(50); slab.SetVoidDiameter(0); slab.SetVoidSpacing(0); slab.SetVoidCount(0);
         return std::make_unique<PrismaticSegment>(layout, VoidedSlabSection(slab), material);
      }

      // Supports at 0, 100, 220 and 300. The segments start and end 2 from the ends of the girder, and 1 from the closure joints.
      static void AddSegments(SuperstructureMember& girder)
      {
         girder.AddSegment(Segment({ 100.0, 2.0, 1.0 }));
         girder.AddSegment(Segment({ 120.0, 1.0, 1.0 }));
         girder.AddSegment(Segment({ 80.0, 1.0, 2.0 }));
      }

      static void Check(const SuperstructureMember& girder, Float64 Xg, SegmentIndexType segIdx, Float64 Xs)
      {
         const auto location = girder.FindSegment(Xg);
         Assert::IsTrue(segIdx == location.Segment, std::to_wstring(Xg).c_str());
         Assert::AreEqual(Xs, location.Xs, 1.0e-12, std::to_wstring(Xg).c_str());
         Assert::AreEqual(Xg, girder.GetLocation(location), 1.0e-12);
      }

   public:
      TEST_METHOD(PositionInTheCrossSection)
      {
         using Position = SuperstructureMember::Position;
         Assert::IsTrue(SuperstructureMember(1, INVALID_ID, 2).GetPosition() == Position::LeftExterior);
         Assert::IsTrue(SuperstructureMember(2, 1, 3).GetPosition() == Position::Interior);
         Assert::IsTrue(SuperstructureMember(3, 2, INVALID_ID).GetPosition() == Position::RightExterior);
         Assert::IsTrue(SuperstructureMember(1).GetPosition() == Position::LeftExterior);
      }

      TEST_METHOD(LocationsInTheSegments)
      {
         SuperstructureMember girder(1);
         AddSegments(girder);
         Assert::IsTrue(girder.GetSegmentCount() == 3);
         Check(girder, 0.0, 0, 0.0);
         Check(girder, 97.0, 0, 97.0); // the end of the first segment
         Check(girder, 97.5, 0, 97.5); // in the closure joint
         Check(girder, 98.0, 0, 98.0); // at the support
         Check(girder, 98.5, 1, -0.5); // in the other half of the closure joint
         Check(girder, 99.0, 1, 0.0);
         Check(girder, 219.0, 2, 0.0);
         Check(girder, 296.0, 2, 77.0); // the end of the girder
      }

      TEST_METHOD(LocationsPastTheEnds)
      {
         SuperstructureMember girder(1);
         AddSegments(girder);
         Check(girder, -5.0, 0, -5.0);
         Check(girder, 306.0, 2, 87.0);
      }

      TEST_METHOD(DuctsAreNotPartOfTheVolume)
      {
         using PsStrand = WBFL::Materials::PsStrand;
         auto strand = std::make_shared<PrestressingStrand>(*WBFL::LRFD::StrandPool::GetInstance()->GetStrand(PsStrand::Grade::Gr1860, PsStrand::Type::LowRelaxation, PsStrand::Coating::None, PsStrand::Size::D1524), 0);
         auto tendon = std::make_shared<Tendon>(Tendon::Duct{ 4.0, 3.0, 3.5 }, strand, 19, Tendon::JackingEnd::Both);

         SuperstructureMember girder(1);
         AddSegments(girder);
         girder.AddTendon(tendon);
         girder.AddTendon(tendon);
         Assert::IsTrue(girder.GetTendonCount() == 2);
         Assert::IsTrue(&girder.GetTendon(1) == tendon.get());

         const Float64 ducts = 2 * M_PI * 4.0; // two ducts with a diameter of 4
         const auto [volume, surfaceArea] = girder.GetVolumeAndSurfaceArea(1);
         Assert::AreEqual(118 * (1000.0 - ducts), volume, 1.0e-8);
         Assert::AreEqual(girder.GetSegment(1).GetVolumeAndSurfaceArea().SurfaceArea - 2 * ducts, surfaceArea, 1.0e-8);
      }

      TEST_METHOD(BadInputIsRefused)
      {
         ExpectThrow<XProgrammingError>([] { SuperstructureMember girder(INVALID_ID); });
         ExpectThrow<XProgrammingError>([] { SuperstructureMember girder(1, 1); });
         SuperstructureMember girder(1);
         ExpectThrow<XProgrammingError>([&] { girder.AddSegment(nullptr); });
         ExpectThrow<XProgrammingError>([&] { girder.AddTendon(nullptr); });
         ExpectThrow<XProgrammingError>([&] { girder.FindSegment(0.0); });
         ExpectThrow<XProgrammingError>([&] { girder.GetSegment(0); });
         ExpectThrow<XProgrammingError>([&] { girder.GetLocation({ 0, 0.0 }); });
         ExpectThrow<XProgrammingError>([&] { girder.GetTendon(0); });
      }
   };
}
