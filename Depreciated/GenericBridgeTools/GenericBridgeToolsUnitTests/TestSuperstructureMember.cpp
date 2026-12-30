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
#include "TestHelpers.h"

namespace GenericBridgeToolsUnitTests
{
   // GenericBridge's superstructure members, here because they need the spliced girder bridge of these tests:
   // three girders of five segments, each 100 long.
   TEST_CLASS(TestSuperstructureMember)
   {
      CComPtr<IGenericBridge> m_Bridge;
      CComPtr<ISuperstructureMember> m_Girder;

   public:
      TEST_METHOD_INITIALIZE(CreateBridge)
      {
         CreateSplicedGirderBridge(&m_Bridge);
         Assert::AreEqual(S_OK, m_Bridge->get_SuperstructureMember(1, &m_Girder));
      }

      TEST_METHOD(NeighborsDecideTheLocationType)
      {
         const LocationType expected[] = { ltLeftExteriorGirder, ltInteriorGirder, ltRightExteriorGirder };
         for (GirderIDType id = 0; id < 3; id++)
         {
            CComPtr<ISuperstructureMember> girder;
            m_Bridge->get_SuperstructureMember(id, &girder);
            GirderIDType girderID;
            girder->get_ID(&girderID);
            Assert::IsTrue(girderID == id);
            LocationType type;
            girder->get_LocationType(&type);
            Assert::IsTrue(type == expected[id]);
         }
      }

      TEST_METHOD(LocationsInTheGirderAndItsSegments)
      {
         SegmentIndexType count;
         m_Girder->get_SegmentCount(&count);
         Assert::IsTrue(count == 5);
         CheckSegment(S_OK, 0.0, 0, 0.0);
         CheckSegment(S_OK, 100.0, 0, 100.0); // a joint is the end of the segment before it
         CheckSegment(S_OK, 250.0, 2, 50.0);
         CheckSegment(S_OK, 500.0, 4, 100.0);
         CheckSegment(S_FALSE, -1.0, 0, -1.0); // before the girder

         Float64 Xg;
         m_Girder->GetDistanceFromStart(3, 25.0, &Xg);
         Assert::AreEqual(325.0, Xg, TOLERANCE);

         Float64 Xs;
         SegmentIndexType index;
         CComPtr<ISuperstructureMemberSegment> segment;
         Assert::AreEqual(E_FAIL, m_Girder->GetDistanceFromStartOfSegment(501.0, &Xs, &index, &segment)); // past the girder
         segment.Release();
         Assert::AreEqual(E_INVALIDARG, m_Girder->get_Segment(5, &segment));
      }

      TEST_METHOD(AStraightGirderHasNoPlanAngle)
      {
         CComPtr<IAngle> angle;
         m_Girder->GetPlanAngle(450.0, &angle);
         Float64 value;
         angle->get_Value(&value);
         Assert::AreEqual(0.0, value, TOLERANCE);
      }

      TEST_METHOD(EndReleasesAreKeptByEnd)
      {
         m_Girder->SetEndRelease(etStart, 3, rtHinged);
         m_Girder->SetEndRelease(etEnd, 4, rtNone);
         StageIndexType stage;
         ReleaseType release;
         m_Girder->GetEndRelease(etStart, &stage, &release);
         Assert::IsTrue(stage == 3 && release == rtHinged);
         m_Girder->GetEndRelease(etEnd, &stage, &release);
         Assert::IsTrue(stage == 4 && release == rtNone);
      }

   private:
      void CheckSegment(HRESULT result, Float64 Xg, SegmentIndexType expectedIndex, Float64 expectedXs)
      {
         Float64 Xs;
         SegmentIndexType index;
         CComPtr<ISuperstructureMemberSegment> segment;
         Assert::AreEqual(result, m_Girder->GetDistanceFromStartOfSegment(Xg, &Xs, &index, &segment));
         Assert::IsTrue(index == expectedIndex);
         Assert::AreEqual(expectedXs, Xs, TOLERANCE);
         Assert::IsTrue(segment != nullptr);
      }
   };
}
