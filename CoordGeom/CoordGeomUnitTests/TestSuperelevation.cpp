#include "pch.h"
#include "CppUnitTest.h"


using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using namespace WBFL::COGO;

namespace CoordGeomUnitTests
{
	TEST_CLASS(TestSuperelevation)
	{
	public:
		
		TEST_METHOD(Test)
		{
         auto alignment = Alignment::Create();
         auto profile = Profile::Create();
         alignment->AddProfile(0, profile);
         auto surface = Surface::Create();
         profile->AddSurface(0, surface);

         auto super = Superelevation::Create();
         surface->AddSuperelevation(super);


         // Check default values
         Assert::IsTrue(IsEqual(super->GetBeginTransition().GetValue(), 0.0));
         Assert::IsTrue(super->GetBeginTransition().GetStationZoneIndex() == INVALID_INDEX);

         Assert::IsTrue(IsEqual(super->GetBeginFullSuperelevation().GetValue(), 0.0));
         Assert::IsTrue(super->GetBeginFullSuperelevation().GetStationZoneIndex() == INVALID_INDEX);

         Assert::IsTrue(IsEqual(super->GetEndFullSuperelevation().GetValue(), 0.0));
         Assert::IsTrue(super->GetEndFullSuperelevation().GetStationZoneIndex() == INVALID_INDEX);

         Assert::IsTrue(IsEqual(super->GetEndTransition().GetValue(), 0.0));
         Assert::IsTrue(super->GetEndTransition().GetStationZoneIndex() == INVALID_INDEX);

         Assert::IsTrue(super->GetBeginTransitionType() == Superelevation::TransitionType::Linear);
         Assert::IsTrue(super->GetEndTransitionType() == Superelevation::TransitionType::Linear);

         Float64 l1, l2;
         std::tie(l1, l2) = super->GetBeginTransitionParameters();
         Assert::IsTrue(IsZero(l1) && IsZero(l2));

         std::tie(l1, l2) = super->GetEndTransitionParameters();
         Assert::IsTrue(IsZero(l1) && IsZero(l2));

         // Setup some real parameters
         super->Init(500, 550, 1550, 1600, 0.06, 0);

         Assert::IsTrue(IsEqual(super->GetSlope(400, -0.02), -0.02)); // before super
         Assert::IsTrue(IsEqual(super->GetSlope(525, -0.02), 0.02)); // half-way through begin transition
         Assert::IsTrue(IsEqual(super->GetSlope(1000, -0.02), 0.06)); // in full super
         Assert::IsTrue(IsEqual(super->GetSlope(1575, -0.02), 0.02)); // half-way through end transition
         Assert::IsTrue(IsEqual(super->GetSlope(1800, -0.02), -0.02)); // after super

         super->SetBeginTransitionType(Superelevation::TransitionType::Parabolic);
         super->SetBeginTransitionParameters(25, 25);
         super->SetEndTransitionType(Superelevation::TransitionType::Parabolic);
         super->SetEndTransitionParameters(25, 25);

         Assert::IsTrue(IsEqual(super->GetSlope(400, -0.02), -0.02)); // before super
         Assert::IsTrue(IsEqual(super->GetSlope(520, -0.02), 0.0056)); // 5 before half-way through begin transition
         Assert::IsTrue(IsEqual(super->GetSlope(525, -0.02), 0.02)); // half-way through begin transition
         Assert::IsTrue(IsEqual(super->GetSlope(530, -0.02), 0.0344)); // 5 after half-way through begin transition
         Assert::IsTrue(IsEqual(super->GetSlope(1000, -0.02), 0.06)); // in full super
         Assert::IsTrue(IsEqual(super->GetSlope(1570, -0.02), 0.0344)); // 5 before half-way through end transition
         Assert::IsTrue(IsEqual(super->GetSlope(1575, -0.02), 0.02)); // half-way through end transition
         Assert::IsTrue(IsEqual(super->GetSlope(1580, -0.02), 0.0056)); // 5 after half-way through end transition
         Assert::IsTrue(IsEqual(super->GetSlope(1800, -0.02), -0.02)); // after super
      }

      TEST_METHOD(SettersAndCopy)
      {
         auto super = Superelevation::Create();
         super->SetBeginTransition(10.0);
         super->SetBeginFullSuperelevation(10.0); // no transition at the start
         super->SetEndFullSuperelevation(30.0);
         super->SetEndTransition(50.0);
         super->SetRate(0.06);
         auto copy = Superelevation::Create(*super);
         super->SetRate(0.08);
         Assert::AreEqual(0.06, copy->GetRate());
         Assert::IsNull(copy->GetSurface().get());
         Assert::AreEqual(0.06, copy->GetSlope(10.0, 0.02), 1e-9);
         Assert::AreEqual(0.06, copy->GetSlope(20.0, 0.02), 1e-9);
         Assert::AreEqual(0.04, copy->GetSlope(40.0, 0.02), 1e-9);
         Assert::AreEqual(0.02, copy->GetSlope(60.0, 0.02), 1e-9);
      }

      TEST_METHOD(ParabolicTransitionWithoutOneOfTheParabolas)
      {
         // the slope goes from 0 to 0.06 in 100 ft
         auto super = Superelevation::Create(0.0, 100.0, 200.0, 300.0, 0.06, 0, Superelevation::TransitionType::Parabolic, 0.0, 50.0);
         Float64 m = 2 * 0.06 / (2 * 50 + 50);
         Assert::AreEqual(m * 25, super->GetSlope(25.0, 0.0), 1e-9);
         Assert::AreEqual(m * 50, super->GetSlope(50.0, 0.0), 1e-9);
         Assert::AreEqual(0.06 - m * 25 * 25 / 100, super->GetSlope(75.0, 0.0), 1e-9);
         Assert::AreEqual(0.06, super->GetSlope(100.0, 0.0), 1e-9);

         super->SetBeginTransitionParameters(50.0, 0.0);
         Assert::AreEqual(m * 25 * 25 / 100, super->GetSlope(25.0, 0.0), 1e-9);
         Assert::AreEqual(m * 50, super->GetSlope(75.0, 0.0), 1e-9);
         Assert::AreEqual(0.06, super->GetSlope(100.0, 0.0), 1e-9);
      }
	};
}
