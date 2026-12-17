#include "pch.h"
#include "CppUnitTest.h"

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using namespace WBFL::Geometry;

namespace GeomModelUnitTests
{
	TEST_CLASS(TestSectionComponent)
	{
	public:
		
		TEST_METHOD(Test)
		{
			std::unique_ptr<Shape> shape;
			SectionComponent sc(std::move(shape), 100, 101, 200, 201, SectionComponent::ComponentType::Structural);
			Assert::AreEqual(sc.GetForegroundModE(), 100.0);
			Assert::AreEqual(sc.GetForegroundDensity(), 101.0);
			Assert::AreEqual(sc.GetBackgroundModE(), 200.0);
			Assert::AreEqual(sc.GetBackgroundDensity(), 201.0);
			Assert::IsTrue(sc.GetComponentType() == SectionComponent::ComponentType::Structural);
		}

      TEST_METHOD(ComponentAccessors)
      {
         SectionComponent c(std::make_shared<WBFL::Geometry::Rectangle>(Point2d(0, 0), 1, 1), 1.0, 2.0, 3.0, 4.0, SectionComponent::ComponentType::Structural);
         Assert::IsTrue(c.GetBackgroundModE() == 3.0 && c.GetBackgroundDensity() == 4.0);
         c.SetBackgroundModE(5);
         c.SetBackgroundDensity(6);
         c.SetComponentType(SectionComponent::ComponentType::Nonstructural);
         Assert::IsTrue(c.GetBackgroundModE() == 5 && c.GetBackgroundDensity() == 6);
         Assert::IsTrue(c.GetComponentType() == SectionComponent::ComponentType::Nonstructural);
      }
	};
}
