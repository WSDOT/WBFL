#include "pch.h"
#include "CppUnitTest.h"

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using namespace WBFL::EngTools;
using namespace WBFL::Geometry;

namespace EngToolsUnitTests
{
	TEST_CLASS(TestBiaxialBeamStrain)
	{
	public:
		
		TEST_METHOD(Test)
		{
         Point2d p1(1, 2), p2(3, 1), p3(3, 4);
         Line2d naline(p1, p2);
         BiaxialBeamStrain bs(naline, p3, .2);

         Point2d tp1(4, 4), tp2(-4, -4);
         Assert::AreEqual(.2333, bs.GetAxialStrain(tp1), 0.001);
         Assert::AreEqual(-.56667, bs.GetAxialStrain(tp2), 0.001);
         
         Float64 x, y;
         bool bSuccess;
         std::tie(x,bSuccess) = bs.GetXStrainLocation(-.56667, -4.);
         Assert::IsTrue(bSuccess);
         Assert::AreEqual(-4., x, 0.001);
         std::tie(y, bSuccess) = bs.GetYStrainLocation(0.23333, 4.);
         Assert::IsTrue(bSuccess);
         Assert::AreEqual(4., y, 0.001);
         // flip line around and test again
         naline.ThroughPoints(p2, p1);
         bs.SetStrainPlane(naline, p3, .2);
         Assert::AreEqual(.2333, bs.GetAxialStrain(tp1), 0.001);
         Assert::AreEqual(-.56667, bs.GetAxialStrain(tp2), 0.001);

         std::tie(x,bSuccess) = bs.GetXStrainLocation(-.56667, -4.);
         Assert::IsTrue(bSuccess);
         Assert::AreEqual(-4., x, 0.001);
         std::tie(y,bSuccess) = bs.GetYStrainLocation(0.23333, 4.);
         Assert::IsTrue(bSuccess);
         Assert::AreEqual(4., y, 0.001);
      }

      TEST_METHOD(Constructors_SameStrainPlane)
      {
         // strain varies with y only: 0 at y = 0 and 0.002 at y = 10
         const Point2d p1(0, 0), p2(1, 0), p3(0, 10);
         const Line2d na(p1, p2);
         const BiaxialBeamStrain a(p1, 0., p2, 0., p3, 0.002);
         const BiaxialBeamStrain b(na, p3, 0.002);
         const BiaxialBeamStrain c(na, 10., 0.002); // positive offset is to the left of the line
         for (const auto* strain : { &a, &b, &c })
         {
            Assert::AreEqual(0.001, strain->GetAxialStrain(3., 5.), 1e-12);
            auto [y, bY] = strain->GetYStrainLocation(0.001, 3.);
            Assert::IsTrue(bY);
            Assert::AreEqual(5., y, 1e-8);
            Assert::IsFalse(strain->GetXStrainLocation(0.001, 5.).second); // the strain doesn't vary with x
         }
      }

      TEST_METHOD(UniformStrain)
      {
         const BiaxialBeamStrain strain(0.001);
         Assert::AreEqual(0.001, strain.GetAxialStrain(3., 5.), 1e-12);
         Assert::IsFalse(strain.GetXStrainLocation(0.002, 5.).second);
         Assert::IsFalse(strain.GetYStrainLocation(0.002, 3.).second);
      }

      TEST_METHOD(CopyAndAssign)
      {
         const BiaxialBeamStrain strain(0.001);
         const BiaxialBeamStrain copy(strain);
         Assert::AreEqual(0.001, copy.GetAxialStrain(3., 5.), 1e-12);
         BiaxialBeamStrain assigned(0.);
         assigned = strain;
         Assert::AreEqual(0.001, assigned.GetAxialStrain(3., 5.), 1e-12);
      }
	};
}
