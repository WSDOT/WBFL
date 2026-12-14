///////////////////////////////////////////////////////////////////////
// FEA2D - Two-dimensional Finite Element Analysis Engine
// Copyright © 1999-2026  Washington State Department of Transportation
//                        Bridge and Structures Office
///////////////////////////////////////////////////////////////////////
// TestIndexAccess.cpp
//
// The Get...ByIndex functions of Model and Loading require an index less than the item count (precondition).
#include "pch.h"

using WBFL::System::ExpectThrow;
using WBFL::System::XProgrammingError;

namespace FEA2DUnitTests
{

TEST_CLASS(TestIndexAccess)
{
public:
   TEST_METHOD(GetJointByIndex_Empty_Precondition)
   {
      Model model;

      auto e = ExpectThrow<XProgrammingError>([&] { model.GetJointByIndex(0); });
      ASSERT_TRUE(e.GetReasonCode() == XProgrammingError::Reason::IndexOutOfRange);
   }

   TEST_METHOD(GetMemberByIndex_Empty_Precondition)
   {
      Model model;

      auto e = ExpectThrow<XProgrammingError>([&] { model.GetMemberByIndex(0); });
      ASSERT_TRUE(e.GetReasonCode() == XProgrammingError::Reason::IndexOutOfRange);
   }

   TEST_METHOD(GetLoadingByIndex_Empty_Precondition)
   {
      Model model;

      auto e = ExpectThrow<XProgrammingError>([&] { model.GetLoadingByIndex(0); });
      ASSERT_TRUE(e.GetReasonCode() == XProgrammingError::Reason::IndexOutOfRange);
   }

   TEST_METHOD(GetPOIByIndex_Empty_Precondition)
   {
      Model model;

      auto e = ExpectThrow<XProgrammingError>([&] { model.GetPOIByIndex(0); });
      ASSERT_TRUE(e.GetReasonCode() == XProgrammingError::Reason::IndexOutOfRange);
   }

   TEST_METHOD(GetJointLoadByIndex_Empty_Precondition)
   {
      Model model;
      Loading& loading = model.CreateLoading(0);

      auto e = ExpectThrow<XProgrammingError>([&] { loading.GetJointLoadByIndex(0); });
      ASSERT_TRUE(e.GetReasonCode() == XProgrammingError::Reason::IndexOutOfRange);
   }

   TEST_METHOD(GetJointDisplacementByIndex_Empty_Precondition)
   {
      Model model;
      Loading& loading = model.CreateLoading(0);

      auto e = ExpectThrow<XProgrammingError>([&] { loading.GetJointDisplacementByIndex(0); });
      ASSERT_TRUE(e.GetReasonCode() == XProgrammingError::Reason::IndexOutOfRange);
   }

   TEST_METHOD(GetPointLoadByIndex_Empty_Precondition)
   {
      Model model;
      Loading& loading = model.CreateLoading(0);

      auto e = ExpectThrow<XProgrammingError>([&] { loading.GetPointLoadByIndex(0); });
      ASSERT_TRUE(e.GetReasonCode() == XProgrammingError::Reason::IndexOutOfRange);
   }

   TEST_METHOD(GetDistributedLoadByIndex_Empty_Precondition)
   {
      Model model;
      Loading& loading = model.CreateLoading(0);

      auto e = ExpectThrow<XProgrammingError>([&] { loading.GetDistributedLoadByIndex(0); });
      ASSERT_TRUE(e.GetReasonCode() == XProgrammingError::Reason::IndexOutOfRange);
   }

   TEST_METHOD(GetMemberStrainByIndex_Empty_Precondition)
   {
      Model model;
      Loading& loading = model.CreateLoading(0);

      auto e = ExpectThrow<XProgrammingError>([&] { loading.GetMemberStrainByIndex(0); });
      ASSERT_TRUE(e.GetReasonCode() == XProgrammingError::Reason::IndexOutOfRange);
   }

   TEST_METHOD(GetJointByIndex_PastEnd_Precondition)
   {
      Model model;
      model.CreateJoint(0, 0, 0);
      model.CreateJoint(1, 10, 0);
      ASSERT_EQ(model.GetJointByIndex(1)->GetID(), 1);

      auto e = ExpectThrow<XProgrammingError>([&] { model.GetJointByIndex(2); });
      ASSERT_TRUE(e.GetReasonCode() == XProgrammingError::Reason::IndexOutOfRange);
   }
};

}
