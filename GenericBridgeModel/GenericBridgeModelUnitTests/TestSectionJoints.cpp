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
#include <System/ExpectThrow.h>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using namespace WBFL::GenericBridge;
using WBFL::Geometry::Point2d;

namespace GenericBridgeModelUnitTests
{
   namespace
   {
      std::shared_ptr<WBFL::Geometry::Polygon> CreateJoint(Float64 left, bool closed = false)
      {
         auto joint = std::make_shared<WBFL::Geometry::Polygon>();
         joint->AddPoint(left, 0);
         joint->AddPoint(left, -8);
         joint->AddPoint(left + 2, -8);
         joint->AddPoint(left + 2, 0);
         if (closed) joint->AddPoint(left, 0);
         return joint;
      }

      void Check(const Point2d& expected, const Point2d& actual)
      {
         Assert::AreEqual(expected.X(), actual.X(), 1e-12);
         Assert::AreEqual(expected.Y(), actual.Y(), 1e-12);
      }
   }

   TEST_CLASS(TestSectionJoints)
   {
   public:
      TEST_METHOD(ASectionWithoutJointsHasNoEdges)
      {
         SectionJoints joints;
         joints.Offset(1, 1);
         joints.Rotate({ 0, 0 }, 1.0);
         joints.LowerTop(1);
         Assert::IsNull(joints.GetLeft().get());
         Assert::IsNull(joints.GetRight().get());
         Assert::IsFalse(joints.GetLeftEdge().has_value());
         Assert::IsFalse(joints.GetRightEdge().has_value());
      }

      TEST_METHOD(EdgesAreTheOutsideTopCorners)
      {
         const SectionJoints joints(CreateJoint(-22), CreateJoint(20));
         Check({ -22, 0 }, *joints.GetLeftEdge());
         Check({ 22, 0 }, *joints.GetRightEdge());
      }

      TEST_METHOD(EdgeOfAClosedPolygon)
      {
         const SectionJoints joints(nullptr, CreateJoint(20, true));
         Check({ 22, 0 }, *joints.GetRightEdge());
      }

      TEST_METHOD(OffsetMovesBothJointsAndNotTheOriginals)
      {
         const auto left = CreateJoint(-22);
         SectionJoints joints(left, CreateJoint(20));
         joints.Offset(3, -5);
         Check({ -19, -5 }, *joints.GetLeftEdge());
         Check({ 25, -5 }, *joints.GetRightEdge());
         Check({ -22, 0 }, left->GetPoint(0));
      }

      TEST_METHOD(RotateTurnsBothJoints)
      {
         SectionJoints joints(CreateJoint(-22), CreateJoint(20));
         joints.Rotate({ 0, 0 }, PI_OVER_2);
         Check({ 0, -22 }, *joints.GetLeftEdge());
         Check({ 0, 22 }, *joints.GetRightEdge());
      }

      TEST_METHOD(LowerTopKeepsTheBottom)
      {
         SectionJoints joints(CreateJoint(-22, true), CreateJoint(20));
         joints.LowerTop(1.5);
         for (const auto& joint : { joints.GetLeft(), joints.GetRight() })
         {
            const auto box = joint->GetBoundingBox();
            Assert::AreEqual(-1.5, box.Top(), 1e-12);
            Assert::AreEqual(-8.0, box.Bottom(), 1e-12);
            Assert::AreEqual(13.0, joint->GetProperties().GetArea(), 1e-12);
         }
      }

      TEST_METHOD(AJointNeedsFourCorners)
      {
         auto triangle = std::make_shared<WBFL::Geometry::Polygon>();
         triangle->AddPoint(0, 0);
         triangle->AddPoint(1, 0);
         triangle->AddPoint(1, 1);
         WBFL::System::ExpectThrow<WBFL::System::XProgrammingError>([&] { SectionJoints(triangle, nullptr); });
         WBFL::System::ExpectThrow<WBFL::System::XProgrammingError>([&] { SectionJoints(nullptr, triangle); });
      }
   };
}
