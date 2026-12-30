#include "pch.h"
#include "CppUnitTest.h"

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using namespace WBFL::Geometry;

namespace GeomModelUnitTests
{
	TEST_CLASS(TestSection)
	{
	public:
		TEST_METHOD(Test)
		{
         // Test to verify non-structural components are not included in elastic properties,
         // but are included in mass properties
         WBFL::Geometry::Rectangle rect1(Point2d(0, 0), 20, 10);
         WBFL::Geometry::Rectangle rect2(Point2d(0, 0), 20, 10);
         rect2.Move(Shape::LocatorPoint::BottomCenter, rect1.GetLocatorPoint(Shape::LocatorPoint::TopCenter));
         Section section;
         section.AddComponent(rect1, 1, 1, 0, 0, SectionComponent::ComponentType::Structural);
         section.AddComponent(rect2, 1, 2, 0, 0, SectionComponent::ComponentType::Nonstructural);
         MassProperties mProp = section.GetMassProperties();
         Assert::IsTrue(IsEqual(mProp.GetMassPerLength(), 600.));

         ElasticProperties eProp = section.GetElasticProperties();
         Assert::IsTrue(IsEqual(eProp.GetEA(), 200.));


         // Create a hollow box and check the properties
         //             10
         //   +------------------------+
         //   |           8            |
         //   |  +------------------+  |       EA   = 40.0
         //   |  |                  |  |       EIxx = 343.33333
         //   |  |                  |  |       EIyy = 453.33333
         //   |  |                  |5 | 8     EIxy = 0.0
         //   |  |                  |  |       cg   = (5,4)
         //   |  |                  |  |
         //   |  +------------------+  |
         //   |                        |
         //   +------------------------+
         //
         section.Clear();

         WBFL::Geometry::Rectangle outerRect(Point2d(5, 4), 10, 8);;
         WBFL::Geometry::Rectangle innerRect(Point2d(5, 4), 8, 5);

         section.AddComponent(outerRect, 1.0, 1.0, 0.0, 0.0, SectionComponent::ComponentType::Structural);
         section.AddComponent(innerRect, 0.0, 0.0, 1.0, 1.0, SectionComponent::ComponentType::Structural);

         Assert::AreEqual(IndexType(2), section.GetComponentCount());

         ElasticProperties props = section.GetElasticProperties();
         Assert::IsTrue(IsEqual(props.GetEA(), 40.0));
         Assert::IsTrue(IsEqual(props.GetEIxx(), 343.33333));
         Assert::IsTrue(IsEqual(props.GetEIxy(), 0.00000));
         Assert::IsTrue(IsEqual(props.GetEIyy(), 453.33333));
         Assert::IsTrue(IsEqual(props.GetCentroid().X(), 5.0));
         Assert::IsTrue(IsEqual(props.GetCentroid().Y(), 4.0));

         MassProperties mprops = section.GetMassProperties();
         Assert::IsTrue(IsEqual(mprops.GetMassPerLength(), 40.0));

         Rect2d box = section.GetBoundingBox();
         Assert::IsTrue(IsEqual(box.Left(), 0.0));
         Assert::IsTrue(IsEqual(box.Right(), 10.0));
         Assert::IsTrue(IsEqual(box.Bottom(), 0.0));
         Assert::IsTrue(IsEqual(box.Top(), 8.0));

         // tweak the bounding box and use it for a clipping rectangle
         // Cover the top portion just above the void and clip.
         // Area should be 10x1.5 = 15
         box.Left() = -100;
         box.Right() = 100;
         box.Bottom() = 6.5;
         box.Top() = 100;

         auto clip = section.CreateClippedSection(box);
         props = clip->GetElasticProperties();
         Assert::IsTrue(IsEqual(props.GetEA(), 15.0));

         // Clip with line... Use the bottom of the clipping rect.
         Line2d clipLine(box.BottomRight(), box.BottomLeft());
         clip = section.CreateClippedSection(clipLine, Line2d::Side::Left);
         props = clip->GetElasticProperties();
         Assert::IsTrue(IsEqual(props.GetEA(), 15.0));
      }

      TEST_METHOD(CopyIsIndependent)
      {
         Section section;
         section.AddComponent(WBFL::Geometry::Rectangle(Point2d(0, 0), 10, 20), 1.0, 1.0, 0.0, 0.0, SectionComponent::ComponentType::Structural);
         section.AddComponent(WBFL::Geometry::Rectangle(Point2d(0, 15), 30, 10), 1.0, 1.0, 0.0, 0.0, SectionComponent::ComponentType::Structural);
         Float64 EA = section.GetElasticProperties().GetEA();
         auto box = section.GetBoundingBox(false);

         // copies, assigned sections and clones have their own shapes (they used to share them)
         Section copy(section);
         copy.Offset(5, 5);
         Section assigned;
         assigned = section;
         assigned.Offset(-5, -5);
         auto clone = section.CreateClone();
         clone->Offset(1, 1);
         Assert::IsTrue(section.GetBoundingBox(false) == box);
         Assert::IsTrue(copy.GetBoundingBox(false) == box.OffsetBy(5, 5));
         Assert::IsTrue(assigned.GetBoundingBox(false) == box.OffsetBy(-5, -5));
         Assert::IsTrue(clone->GetBoundingBox(false) == box.OffsetBy(1, 1));
         Assert::IsTrue(IsEqual(copy.GetElasticProperties().GetEA(), EA));

         assigned = assigned;
         Assert::IsTrue(assigned.GetBoundingBox(false) == box.OffsetBy(-5, -5));

         // a shape added by pointer is still shared with the caller
         auto shared = std::make_shared<WBFL::Geometry::Rectangle>(Point2d(0, 0), 1, 1);
         Section s2;
         s2.AddComponent(shared, 1.0, 1.0, 0.0, 0.0, SectionComponent::ComponentType::Structural);
         shared->SetWidth(2);
         Assert::IsTrue(IsEqual(s2.GetElasticProperties().GetEA(), 2.0));
      }

      TEST_METHOD(HookPoint)
      {
         Section section;
         Assert::IsNull(section.GetHookPoint().get());
         section.SetHookPoint(Point2d(1, 1)); // nothing to move
         section.AddComponent(WBFL::Geometry::Rectangle(Point2d(0, 0), 10, 20), 1.0, 1.0, 0.0, 0.0, SectionComponent::ComponentType::Structural);
         section.AddComponent(WBFL::Geometry::Rectangle(Point2d(0, 15), 30, 10), 1.0, 1.0, 0.0, 0.0, SectionComponent::ComponentType::Structural);
         auto box = section.GetBoundingBox(false);

         // the whole section moves with the first component's hook point (the others used to stay behind)
         section.SetHookPoint(Point2d(10, 20));
         Assert::IsTrue(*section.GetHookPoint() == Point2d(10, 20));
         Assert::IsTrue(section.GetBoundingBox(false) == box.OffsetBy(10, 20));

         auto hook = std::make_shared<Point2d>(0, 0);
         section.SetHookPoint(hook);
         Assert::IsTrue(section.GetHookPoint() == hook);
         Assert::IsTrue(section.GetBoundingBox(false) == box);
      }

      TEST_METHOD(EdgeDistancesAwayFromTheOrigin)
      {
         // The distances from the centroid to the edges don't depend on where the section is.
         // They used to include the origin (0,0), as if it were part of the section.
         for (auto [x, y] : { std::pair(0.0, 0.0), std::pair(100.0, 200.0), std::pair(-100.0, -200.0) })
         {
            Section section;
            section.AddComponent(WBFL::Geometry::Rectangle(Point2d(x, y + 30), 40, 10), 5, 1, 0, 0, SectionComponent::ComponentType::Nonstructural);
            section.AddComponent(WBFL::Geometry::Rectangle(Point2d(x, y), 10, 20), 1, 1, 0, 0, SectionComponent::ComponentType::Structural);
            section.AddComponent(WBFL::Geometry::Rectangle(Point2d(x, y + 15), 20, 10), 1, 1, 0, 0, SectionComponent::ComponentType::Structural);
            auto props = section.GetElasticProperties();
            Assert::AreEqual(400.0, props.GetEA(), 1.0e-6);
            Assert::AreEqual(y + 7.5, props.GetCentroid().Y(), 1.0e-6);
            Assert::AreEqual(12.5, props.GetYtop(), 1.0e-6);
            Assert::AreEqual(17.5, props.GetYbottom(), 1.0e-6);
            Assert::AreEqual(10.0, props.GetXleft(), 1.0e-6);
            Assert::AreEqual(10.0, props.GetXright(), 1.0e-6);
         }

         Assert::AreEqual(0.0, Section().GetElasticProperties().GetEA());
      }

      TEST_METHOD(BoundingBoxWithANonstructuralFirstComponent)
      {
         // the box used to include the origin (0,0) when the first component was left out
         Section section;
         section.AddComponent(WBFL::Geometry::Rectangle(Point2d(100, 230), 40, 10), 1, 1, 0, 0, SectionComponent::ComponentType::Nonstructural);
         section.AddComponent(WBFL::Geometry::Rectangle(Point2d(100, 200), 10, 20), 1, 1, 0, 0, SectionComponent::ComponentType::Structural);
         Assert::IsTrue(section.GetBoundingBox(true) == Rect2d(95, 190, 105, 210));
         Assert::IsTrue(section.GetBoundingBox(false) == Rect2d(80, 190, 120, 235));
         Assert::IsTrue(Section().GetBoundingBox() == Rect2d());
      }

      // A girder, a slab on top of it, and a transformed bar in the girder, in bridge coordinates: far from the origin and not symmetrical.
      // The expected values are the sums of the rectangles, with the bar as E = 28500 - 5000.
      static Section GirderSlabAndBar(SectionComponent::ComponentType girderType)
      {
         using Rect = WBFL::Geometry::Rectangle;
         Section section;
         section.AddComponent(Rect(Point2d(40.0, 300.0), 2.0, 6.0), 5000.0, 0.16, 0.0, 0.0, girderType);
         section.AddComponent(Rect(Point2d(40.5, 303.4), 8.0, 0.8), 4000.0, 0.15, 0.0, 0.0, SectionComponent::ComponentType::Structural);
         section.AddComponent(Rect(Point2d(40.3, 299.0), 0.5, 0.5), 28500.0, 0.49, 5000.0, 0.16, SectionComponent::ComponentType::Structural);
         return section;
      }

      static void Check(const Section& section, Float64 EA, Float64 x, Float64 y, Float64 EIxx, Float64 EIyy, Float64 EIxy)
      {
         const auto props = section.GetElasticProperties();
         Assert::AreEqual(EA, props.GetEA(), 1.0e-4);
         Assert::AreEqual(x, props.GetCentroid().X(), 1.0e-5);
         Assert::AreEqual(y, props.GetCentroid().Y(), 1.0e-5);
         // the parallel axis terms are about 1e10 here, so they round off
         Assert::AreEqual(EIxx, props.GetEIxx(), 0.01);
         Assert::AreEqual(EIyy, props.GetEIyy(), 0.01);
         Assert::AreEqual(EIxy, props.GetEIxy(), 0.01);
      }

      TEST_METHOD(CompositeSectionAwayFromTheOrigin)
      {
         const auto section = GirderSlabAndBar(SectionComponent::ComponentType::Structural);
         Check(section, 91475.0, 40.159197, 300.887292, 411281.705663, 161266.18011, 28836.315933);
         Assert::AreEqual(12 * 0.16 + 6.4 * 0.15 + 0.25 * (0.49 - 0.16), section.GetMassProperties().GetMassPerLength(), 1.0e-6);
      }

      // Before the girder's concrete is cured, only the slab and the bar count
      TEST_METHOD(CompositeSectionWithAnUncuredFirstPart)
      {
         const auto section = GirderSlabAndBar(SectionComponent::ComponentType::Nonstructural);
         Check(section, 31475.0, 40.462669, 302.578713, 93997.467054, 136846.864989, 4204.988086);
         const auto box = section.GetBoundingBox(true);
         Assert::AreEqual(36.5, box.Left(), 1.0e-6);
         Assert::AreEqual(298.75, box.Bottom(), 1.0e-6);
      }

      // The line rises to the right. It crosses the girder at 301 on average, below the slab and above the bar.
      TEST_METHOD(CompositeSectionClippedByASlopedLine)
      {
         const auto section = GirderSlabAndBar(SectionComponent::ComponentType::Structural);
         const auto top = section.CreateClippedSection(Line2d(Point2d(30.0, 300.5), Point2d(50.0, 301.5)), Line2d::Side::Right); // clips away what is on the right, below the line
         Assert::AreEqual(4.0 * 5000 + 6.4 * 4000, top->GetElasticProperties().GetEA(), 1.0e-4);
         const auto box = top->GetBoundingBox(true);
         Assert::AreEqual(300.95, box.Bottom(), 1.0e-6); // at the left side of the girder
         Assert::AreEqual(303.8, box.Top(), 1.0e-6);
      }

      TEST_METHOD(LocatorPointsAndMoves)
      {
         Section section;
         Assert::IsTrue(section.GetLocatorPoint(Shape::LocatorPoint::TopCenter) == Point2d(0, 0));
         section.AddComponent(WBFL::Geometry::Rectangle(Point2d(5, 5), 10, 10), 1.0, 1.0, 0.0, 0.0, SectionComponent::ComponentType::Structural); // 0..10 x 0..10
         section.AddComponent(WBFL::Geometry::Rectangle(Point2d(5, 15), 30, 10), 1.0, 1.0, 0.0, 0.0, SectionComponent::ComponentType::Nonstructural); // -10..20 x 10..20

         // the locator points are on the whole section (they used to be the first component's)
         Assert::IsTrue(section.GetLocatorPoint(Shape::LocatorPoint::HookPoint) == Point2d(5, 5));
         Assert::IsTrue(section.GetLocatorPoint(Shape::LocatorPoint::TopCenter) == Point2d(5, 20));
         Assert::IsTrue(section.GetLocatorPoint(Shape::LocatorPoint::BottomLeft) == Point2d(-10, 0));

         section.SetLocatorPoint(Shape::LocatorPoint::BottomLeft, Point2d(0, 0));
         Assert::IsTrue(section.GetBoundingBox(false) == Rect2d(0, 0, 30, 20));
         section.Move(Point2d(0, 0), Point2d(1, 2));
         Assert::IsTrue(section.GetBoundingBox(false) == Rect2d(1, 2, 31, 22));
         section.Rotate(1, 2, M_PI);
         Assert::IsTrue(section.GetBoundingBox(false) == Rect2d(-29, -18, 1, 2));

         // moving a section
         Section moved(std::move(section));
         Assert::IsTrue(moved.GetBoundingBox(false) == Rect2d(-29, -18, 1, 2));
         Section other;
         other = std::move(moved);
         Assert::IsTrue(other.GetBoundingBox(false) == Rect2d(-29, -18, 1, 2));
      }
	};
}
