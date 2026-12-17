#include "pch.h"
#include "CppUnitTest.h"

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using namespace WBFL::Geometry;

namespace GeomModelUnitTests
{
	TEST_CLASS(TestCoordinateXform2d)
	{
	public:

		TEST_METHOD(Test)
		{
         const Float64 tolerance = 1.0e-04;

         CoordinateXform2d xform;

         Point2d origin(7, -4);
         xform.SetNewOrigin(origin);

         xform.SetRotationAngle(27 * M_PI / 180);

         Point2d p1(-9, 7);
         Point2d p2 = xform.XformBy(p1, CoordinateXform2d::Type::OldToNew);
         Assert::IsTrue(IsEqual(p1.X(), -9.0, tolerance)); // should not change original point
         Assert::IsTrue(IsEqual(p1.Y(), 7.0, tolerance));
         Assert::IsTrue(IsEqual(p2.X(), -9.2622, tolerance));
         Assert::IsTrue(IsEqual(p2.Y(), 17.0649, tolerance));

         Point2d p3 = xform.Xform(p1, CoordinateXform2d::Type::OldToNew);
         Assert::IsTrue(IsEqual(p1.X(), -9.2622, tolerance)); // changes original point
         Assert::IsTrue(IsEqual(p1.Y(), 17.0649, tolerance));
         Assert::IsTrue(IsEqual(p3.X(), -9.2622, tolerance));
         Assert::IsTrue(IsEqual(p3.Y(), 17.0649, tolerance));

         Point2d p1_ = xform.XformBy(p1, CoordinateXform2d::Type::NewToOld);
         Assert::IsTrue(IsEqual(p1.X(), -9.2622, tolerance));
         Assert::IsTrue(IsEqual(p1.Y(), 17.0649, tolerance));
         Assert::IsTrue(IsEqual(p1_.X(), -9.0, tolerance));
         Assert::IsTrue(IsEqual(p1_.Y(), 7.0, tolerance));

         Point2d p2_ = xform.Xform(p1, CoordinateXform2d::Type::NewToOld);
         Assert::IsTrue(IsEqual(p1.X(), -9.0, tolerance));
         Assert::IsTrue(IsEqual(p1.Y(), 7.0, tolerance));
         Assert::IsTrue(IsEqual(p2_.X(), -9.0, tolerance));
         Assert::IsTrue(IsEqual(p2_.Y(), 7.0, tolerance));
      }

      TEST_METHOD(Accessors)
      {
         CoordinateXform2d xf(Point2d(1, 2), PI_OVER_2);
         Assert::IsTrue(xf.GetNewOrigin() == Point2d(1, 2));
         Assert::IsTrue(IsEqual(xf.GetRotationAngle(), PI_OVER_2));
         const CoordinateXform2d& cxf = xf;
         Assert::IsTrue(cxf.GetNewOrigin() == Point2d(1, 2));
         xf.GetNewOrigin().Move(0, 0);
         Assert::IsTrue(cxf.GetNewOrigin() == Point2d(0, 0));
         xf.SetNewOrigin(Point2d(3, 3));
         Assert::IsTrue(cxf.GetNewOrigin() == Point2d(3, 3));
      }

      TEST_METHOD(CopyAndAssign)
      {
         CoordinateXform2d xform(Point2d(10, 20), PI_OVER_2);
         CoordinateXform2d copy(xform);
         CoordinateXform2d assigned;
         assigned = xform;
         xform.SetNewOrigin(Point2d(0, 0));
         for (const auto* x : { &copy, &assigned })
         {
            Assert::IsTrue(x->GetNewOrigin() == Point2d(10, 20));
            Assert::IsTrue(IsEqual(x->GetRotationAngle(), PI_OVER_2));
         }
      }
	};
}
