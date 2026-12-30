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
#include "TestHelpers.h"

namespace GenericBridgeToolsUnitTests
{
   // Joints between three parallel PCI decked bulb tees. Dimensions in inches. The areas are calculated by hand from the outline of
   // the flange: the space between the edge of the beam and the middle of the joint, from the top of the beam to the bottom of its lip.
   TEST_CLASS(TestLongitudinalJoints)
   {
      struct Keyway { Float64 W2, W3, W4, W5, D2, D3, D4, D5; };
      static constexpr Keyway DIB108{ 38.0, 3.0, 1.0, 0.5, 2.5, 0.5, 0.5, 2.5 }; // the top of the flange is 0.5 wider than the lip
      static constexpr Keyway Default{ 38.375, 7.5, 1.0, 5.5, 1.0, 0.5, 0.5, 1.0 };
      static constexpr Float64 H = 108.0;
      static constexpr Float64 D1 = 8.0;
      static constexpr Float64 W1 = 26.0;

      static CComPtr<IShape> CreateSection(const Keyway& keyway)
      {
         CComPtr<IPCIDeckedBulbTeeSection> section;
         Assert::AreEqual(S_OK, section.CoCreateInstance(CLSID_PCIDeckedBulbTeeSection));
         CComPtr<IPCIDeckedIBeam> beam;
         section->get_Beam(&beam);
         beam->put_W1(W1);
         beam->put_W2(keyway.W2);
         beam->put_W3(keyway.W3);
         beam->put_W4(keyway.W4);
         beam->put_W5(keyway.W5);
         beam->put_W6(38.0);
         beam->put_D1(D1);
         beam->put_D2(keyway.D2);
         beam->put_D3(keyway.D3);
         beam->put_D4(keyway.D4);
         beam->put_D5(keyway.D5);
         beam->put_D6(8.0);
         beam->put_D7(2.5);
         beam->put_D8(11.0);
         beam->put_D9(5.25);
         beam->put_H(H);
         beam->put_T(4.0);
         beam->put_R1(9.0);
         beam->put_R2(13.0);
         beam->put_R3(2.0);
         beam->put_C1(1.0);
         return CComQIPtr<IShape>(section).p;
      }

      static CComPtr<IGenericBridge> CreateBridge(const Keyway& keyway, Float64 jointWidth, JointSectionType type = jstFromAdjacentBeams)
      {
         const Float64 spacing = W1 + 2 * keyway.W2 + jointWidth;
         CComPtr<IGenericBridge> bridge;
         CreateBasicBridge(&bridge);
         CComPtr<IBridgeGeometry> geometry;
         bridge->get_BridgeGeometry(&geometry);
         for (PierIDType pierID = 0; pierID < 2; pierID++)
         {
            CComPtr<ISinglePierLineFactory> factory;
            factory.CoCreateInstance(CLSID_SinglePierLineFactory);
            factory->put_PierLineID(pierID);
            factory->put_AlignmentID(0);
            factory->put_Station(CComVariant(1000.0 * pierID));
            factory->put_Direction(CComBSTR(_T("N 0 E")));
            factory->put_Length(800);
            factory->put_Offset(400);
            geometry->AddPierLineFactory(factory);
         }
         CComPtr<IUniformSpacingLayoutLineFactory> layout;
         layout.CoCreateInstance(CLSID_UniformSpacingLayoutLineFactory);
         layout->put_AlignmentID(0);
         layout->put_LayoutLineID(10);
         layout->put_LayoutLineIDInc(1);
         layout->put_StartPierID(0);
         layout->put_EndPierID(1);
         layout->put_StartSpacingOffset(-spacing);
         layout->put_EndSpacingOffset(-spacing);
         CComPtr<IDblArray> spacings;
         spacings.CoCreateInstance(CLSID_DblArray);
         spacings->Add(spacing);
         spacings->Add(spacing);
         layout->put_StartSpacing(spacings);
         layout->put_EndSpacing(spacings);
         geometry->AddLayoutLineFactory(layout);
         for (IDType id = 0; id < 3; id++)
         {
            CComPtr<ISingleGirderLineFactory> factory;
            factory.CoCreateInstance(CLSID_SingleGirderLineFactory);
            factory->put_GirderLineID(id);
            factory->put_LayoutLineID(10 + id);
            factory->put_Type(glChord);
            factory->put_StartPierID(0);
            factory->put_EndPierID(1);
            geometry->AddGirderLineFactory(factory);
         }
         for (IDType id = 0; id < 3; id++)
         {
            CComPtr<ISuperstructureMember> member;
            bridge->CreateSuperstructureMember(id, id == 0 ? INVALID_ID : id - 1, id == 2 ? INVALID_ID : id + 1, &member);
            CComPtr<IThickenedFlangeSegment> segment;
            Assert::AreEqual(S_OK, segment.CoCreateInstance(CLSID_ThickenedFlangeBulbTeeSegment));
            CComPtr<IGirderLine> girderLine;
            geometry->FindGirderLine(id, &girderLine);
            segment->putref_GirderLine(girderLine);
            segment->AddShape(CreateSection(keyway), nullptr, nullptr);
            CComQIPtr<ILongitudinalJoints>(segment)->put_CrossSection(type);
            member->AddSegment(segment);
         }
         return bridge;
      }

      static CComPtr<ISuperstructureMemberSegment> GetSegment(IGenericBridge* bridge, GirderIDType id)
      {
         CComPtr<ISuperstructureMember> member;
         bridge->get_SuperstructureMember(id, &member);
         CComPtr<ISuperstructureMemberSegment> segment;
         member->get_Segment(0, &segment);
         return segment;
      }

      static std::pair<CComPtr<IShape>, CComPtr<IShape>> GetJoints(IGenericBridge* bridge, GirderIDType id)
      {
         CComPtr<IShape> left, right;
         Assert::AreEqual(S_OK, CComQIPtr<ILongitudinalJoints>(GetSegment(bridge, id))->get_JointShapes(500.0, cstGirder, &left, &right));
         return { left, right };
      }

      static Float64 Area(IShape* shape)
      {
         Assert::IsNotNull(shape);
         CComPtr<IShapeProperties> properties;
         shape->get_ShapeProperties(&properties);
         Float64 area;
         properties->get_Area(&area);
         return area;
      }

   public:
      // Half of the joint is 3 x 8 = 24. The upper part of the flange takes 0.5 x 2.5 of it, the slope below it nothing on balance,
      // and the keyway adds 0.5 x 2 and the slope onto the lip 0.5 x 0.5 / 2.
      TEST_METHOD(JointFillsTheKeyway)
      {
         const auto bridge = CreateBridge(DIB108, 6.0);
         const auto [left, right] = GetJoints(bridge, 1);
         Assert::AreEqual(23.875, Area(left), 0.0001);
         Assert::AreEqual(23.875, Area(right), 0.0001);
      }

      // Half of the joint is 1 x 8 = 8. The keyway adds 4.5 x 1, 5 x 0.5, 5.5 x 5 and 2.75 x 0.5.
      TEST_METHOD(JointFillsADeepKeyway)
      {
         const auto bridge = CreateBridge(Default, 2.0);
         const auto [left, right] = GetJoints(bridge, 1);
         Assert::AreEqual(43.875, Area(left), 0.0001);
         Assert::AreEqual(43.875, Area(right), 0.0001);
      }

      TEST_METHOD(JointIsAsDeepAsTheFlange)
      {
         const auto bridge = CreateBridge(DIB108, 6.0);
         const auto [left, right] = GetJoints(bridge, 1);
         for (IShape* joint : { left.p, right.p })
         {
            CComPtr<IRect2d> box;
            joint->get_BoundingBox(&box);
            Float64 top, height;
            box->get_Top(&top);
            box->get_Height(&height);
            Assert::AreEqual(0.0, top, 0.0001); // the origin is the top center of the girder
            Assert::AreEqual(D1, height, 0.0001);
         }
      }

      TEST_METHOD(ExteriorGirdersHaveOneJoint)
      {
         const auto bridge = CreateBridge(DIB108, 6.0);
         const auto first = GetJoints(bridge, 0);
         Assert::IsNull(first.first.p);
         Assert::AreEqual(23.875, Area(first.second), 0.0001);
         const auto last = GetJoints(bridge, 2);
         Assert::AreEqual(23.875, Area(last.first), 0.0001);
         Assert::IsNull(last.second.p);
      }

      // The areas of JointFillsADeepKeyway without the 1 x 8 between the lips
      TEST_METHOD(KeywayOfBeamsThatTouch)
      {
         const auto bridge = CreateBridge(Default, 0.0, jstFromAdjacentBeamsWithKeyway);
         const auto [left, right] = GetJoints(bridge, 1);
         Assert::AreEqual(35.875, Area(left), 0.0001);
         Assert::AreEqual(35.875, Area(right), 0.0001);
      }

      // The top of this flange is wider than its lip, so the tops would be 1.0 over each other
      TEST_METHOD(NoJointWithoutAnOpenKeyway)
      {
         const auto bridge = CreateBridge(DIB108, 0.0, jstFromAdjacentBeamsWithKeyway);
         const auto [left, right] = GetJoints(bridge, 1);
         Assert::IsNull(left.p);
         Assert::IsNull(right.p);
      }

      TEST_METHOD(GroutKeyOfBeamsThatTouchIsNotAJoint)
      {
         const auto bridge = CreateBridge(Default, 0.0);
         const auto [left, right] = GetJoints(bridge, 1);
         Assert::IsNull(left.p);
         Assert::IsNull(right.p);
      }

      // The joint of a constant depth starts at the top corners: 2.5 wide and 7 deep
      TEST_METHOD(JointWithAConstantDepth)
      {
         const auto bridge = CreateBridge(DIB108, 6.0);
         CComQIPtr<ILongitudinalJoints> joints(GetSegment(bridge, 1));
         joints->put_CrossSection(jstConstantDepth);
         joints->put_JointThickness(7.0);
         const auto [left, right] = GetJoints(bridge, 1);
         Assert::AreEqual(17.5, Area(left), 0.0001);
         Assert::AreEqual(17.5, Area(right), 0.0001);
      }

      // The top of the girder is 103 wide and each half of a joint 2.5
      TEST_METHOD(MatingSurfaceReachesTheMiddleOfTheJoints)
      {
         const auto bridge = CreateBridge(DIB108, 6.0);
         CComPtr<IShape> shape;
         GetSegment(bridge, 1)->get_GirderShape(500.0, sbRight, cstGirder, &shape);
         CComQIPtr<IGirderSection> section(shape);
         Float64 width;
         Assert::AreEqual(S_OK, section->get_MatingSurfaceWidth(0, VARIANT_FALSE, &width));
         Assert::AreEqual(108.0, width, 0.0001);
         section->get_MatingSurfaceWidth(0, VARIANT_TRUE, &width);
         Assert::AreEqual(103.0, width, 0.0001);
      }
   };
}
