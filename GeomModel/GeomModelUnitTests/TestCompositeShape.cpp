#include "pch.h"
#include "CppUnitTest.h"

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using namespace WBFL::Geometry;

class TestShape : public ShapeImpl
{
public:
   TestShape(const ShapeProperties& prop) :m_Props(prop) {}
   virtual ShapeProperties GetProperties() const override { return m_Props; }
   virtual std::unique_ptr<Shape> CreateClone() const override { return std::make_unique<TestShape>(*this); }
   virtual std::unique_ptr<Shape> CreateClippedShape(const Line2d& line, Line2d::Side side) const override { return std::make_unique<TestShape>(*this); }
   virtual std::unique_ptr<Shape> CreateClippedShape(const Rect2d& r) const override { return std::make_unique<TestShape>(*this); }
   virtual Float64 GetFurthestDistance(const Line2d& line, Line2d::Side side) const override { return 0; }
   virtual std::pair<Point2d, Float64> GetFurthestPoint(const Line2d& line, Line2d::Side side) const override { return std::make_pair(Point2d(0, 0), 0); }
   virtual Rect2d GetBoundingBox() const override { return Rect2d(); }
   virtual bool PointInShape(const Point2d& p) const override { return true; }
   virtual Float64 GetPerimeter() const override { return 0.0; }
   virtual std::vector<Point2d> GetPolyPoints() const override { return m_DummyPoints; }
   virtual void Reflect(const Line2d& line) override {};
   virtual std::unique_ptr<Shape> CreateReflectedShape(const Line2d& line) const override { auto clone = CreateClone(); clone->Reflect(line); return clone; }
   bool operator==(const TestShape& rhs) const { return m_Props == rhs.m_Props; }
protected:
   virtual void DoOffset(const Size2d& delta) override {}
   virtual void DoRotate(const Point2d& center, Float64 angle) override {}
private:
   ShapeProperties m_Props;
   std::vector<Point2d> m_DummyPoints;
};

namespace GeomModelUnitTests
{
	TEST_CLASS(TestCompositeShape)
	{
	public:

		TEST_METHOD(Test)
		{
         // create an angle shape. by composing two rectangles
         // Taken from "Statics" 1st Ed. by J.L. Merriam, page 373
         TestShape outer(ShapeProperties(2000, Point2d(20, 25), 416666., 266666., 0, 20, 25, 20, 25));
         TestShape inner(ShapeProperties(-1200, Point2d(25, 30), -160000., -90000., 0, 15, 20, 15, 20));
         CompositeShape anglec;
         anglec.AddShape(outer);
         anglec.AddShape(inner);

         Assert::IsTrue(TestHookPoint(anglec));

         ShapeProperties aprops = anglec.GetProperties();
         Assert::IsTrue(IsEqual(aprops.GetArea(), 800.));
         Assert::IsTrue(IsEqual(aprops.GetIxx(), 181666., 10.));
         Assert::IsTrue(IsEqual(aprops.GetIyy(), 101666., 10.));
         Assert::IsTrue(IsEqual(aprops.GetIxy(), -75000., 10.));
         Assert::IsTrue(anglec.GetBoundingBox() == Rect2d(0, 0, 40, 50));

         // delete inner rectangle
         Assert::IsTrue(anglec.GetShapeCount() == 2);
         Assert::ExpectException<WBFL::System::XProgrammingError>([&]() { anglec.RemoveShape(100); }); // index out of range
         anglec.RemoveShape(1); // should not throw

         Assert::IsTrue(anglec.GetShapeCount() == 1);
         aprops = anglec.GetProperties();
         Assert::IsTrue(IsEqual(aprops.GetArea(), 2000.));
         Assert::IsTrue(IsEqual(aprops.GetIxx(), 416666., 10.));
         Assert::IsTrue(IsEqual(aprops.GetIyy(), 266666., 10.));
         Assert::IsTrue(IsEqual(aprops.GetIxy(), 0., 10.));
         Assert::IsTrue(anglec.GetBoundingBox() == Rect2d(0, 0, 40, 50));
      }

      // a 10x10 box centred at (0,0) with a 4x4 void centred at (2,0): area 84, centroid x = (0 - 16(2))/84
      static CompositeShape GetBoxWithVoid()
      {
         CompositeShape composite;
         composite.AddShape(WBFL::Geometry::Rectangle(Point2d(0, 0), 10, 10));
         composite.AddShape(WBFL::Geometry::Rectangle(Point2d(2, 0), 4, 4), CompositeShape::ShapeType::Void);
         return composite;
      }

      TEST_METHOD(Empty)
      {
         CompositeShape composite;
         const CompositeShape& constComposite = composite;
         Assert::IsNull(composite.GetHookPoint().get());
         Assert::IsNull(constComposite.GetHookPoint().get());
         Assert::IsTrue(composite.GetLocatorPoint(Shape::LocatorPoint::TopLeft) == Point2d(0, 0));
         Assert::IsTrue(IsZero(composite.GetPerimeter()));
         Assert::IsTrue(composite.GetPolyPoints().empty());
         composite.SetHookPoint(Point2d(1, 1)); // nothing to move
         composite.SetHookPoint(std::make_shared<Point2d>(1, 1));
         Assert::AreEqual((IndexType)0, composite.GetShapeCount());
         Assert::IsTrue(composite.GetFurthestDistance(Line2d(), Line2d::Side::Right) == -Float64_Max);
         Assert::IsFalse(composite.PointInShape(Point2d(0, 0)));
      }

      TEST_METHOD(BoxWithVoid)
      {
         auto composite = GetBoxWithVoid();
         Assert::AreEqual((IndexType)2, composite.GetShapeCount());
         Assert::IsTrue(composite.IsSolid(0) && !composite.IsVoid(0));
         Assert::IsTrue(composite.IsVoid(1) && composite.GetShapeType(1) == CompositeShape::ShapeType::Void);
         const CompositeShape& constComposite = composite;
         Assert::IsTrue(IsEqual(constComposite.GetShape(1)->GetProperties().GetArea(), 16.0));
         Assert::IsTrue(IsEqual(composite.GetProperties().GetArea(), 84.0));
         Assert::IsTrue(IsEqual(composite.GetProperties().GetCentroid().X(), -32.0 / 84));
         Assert::IsTrue(IsEqual(composite.GetPerimeter(), 40.0)); // the first shape's
         Assert::AreEqual((size_t)4, composite.GetPolyPoints().size());

         // a point in the void isn't in the shape (it used to be, the void was ignored; the COM CompositeShape had it right)
         Assert::IsTrue(composite.PointInShape(Point2d(-4, 4)));
         Assert::IsFalse(composite.PointInShape(Point2d(2, 0)));
         Assert::IsFalse(composite.PointInShape(Point2d(20, 0)));

         // the furthest point of all the shapes; the box's bottom is 15 above a line at y = -20
         Line2d line(Point2d(-100, -20), Point2d(100, -20));
         Assert::IsTrue(IsEqual(composite.GetFurthestDistance(line, Line2d::Side::Right), -15.0));
         auto [p, d] = composite.GetFurthestPoint(line, Line2d::Side::Left);
         Assert::IsTrue(IsEqual(d, 25.0));
         Assert::IsTrue(IsEqual(p.Y(), 5.0));

         CompositeShape copy(composite);
         CompositeShape assigned;
         assigned = composite;
         Assert::IsTrue(IsEqual(copy.GetProperties().GetArea(), 84.0));
         Assert::IsTrue(IsEqual(assigned.GetProperties().GetArea(), 84.0));
         Assert::AreEqual((IndexType)2, assigned.GetShapeCount());
      }

      TEST_METHOD(MoveAndRotate)
      {
         auto composite = GetBoxWithVoid();
         composite.Offset(1, 2);
         Assert::IsTrue(composite.GetBoundingBox() == Rect2d(-4, -3, 6, 7));
         composite.Move(Point2d(1, 2), Point2d(0, 0));
         Assert::IsTrue(composite.GetBoundingBox() == Rect2d(-5, -5, 5, 5));
         composite.Move(Shape::LocatorPoint::BottomLeft, Point2d(0, 0)); // the first shape's locator points
         Assert::IsTrue(composite.GetBoundingBox() == Rect2d(0, 0, 10, 10));
         composite.SetLocatorPoint(Shape::LocatorPoint::CenterCenter, Point2d(0, 0));
         Assert::IsTrue(composite.GetBoundingBox() == Rect2d(-5, -5, 5, 5));
         composite.Rotate(0, 0, PI_OVER_2);
         Assert::IsTrue(IsEqual(composite.GetProperties().GetCentroid().Y(), -32.0 / 84)); // the void is now above the centre
         Assert::IsTrue(IsZero(composite.GetProperties().GetCentroid().X()));

         // the hook point moves the whole composite, voids too (it used to move only the first shape)
         composite = GetBoxWithVoid();
         composite.SetHookPoint(Point2d(10, 0));
         Assert::IsTrue(*composite.GetHookPoint() == Point2d(10, 0));
         Assert::IsTrue(IsEqual(composite.GetProperties().GetArea(), 84.0));
         Assert::IsTrue(IsEqual(composite.GetProperties().GetCentroid().X(), 10 - 32.0 / 84));
         composite.SetHookPoint(std::make_shared<Point2d>(0, 10));
         Assert::IsTrue(IsEqual(composite.GetProperties().GetArea(), 84.0));
         Assert::IsTrue(IsEqual(composite.GetProperties().GetCentroid().X(), -32.0 / 84));
         Assert::IsTrue(IsEqual(composite.GetProperties().GetCentroid().Y(), 10.0));
      }

      TEST_METHOD(Reflect)
      {
         // reflected across x = 10, the centroid goes to x = 20 + 32/84 (the properties used to stay the old ones)
         auto composite = GetBoxWithVoid();
         Line2d line(Point2d(10, 0), Point2d(10, 10));
         Assert::IsTrue(IsEqual(composite.GetProperties().GetCentroid().X(), -32.0 / 84));
         auto reflected = composite.CreateReflectedShape(line);
         Assert::IsTrue(IsEqual(reflected->GetProperties().GetCentroid().X(), 20 + 32.0 / 84));
         composite.Reflect(line);
         Assert::IsTrue(IsEqual(composite.GetProperties().GetCentroid().X(), 20 + 32.0 / 84));
         Assert::IsTrue(IsEqual(composite.GetProperties().GetArea(), 84.0));
      }

      TEST_METHOD(LocatorPoints)
      {
         // two solids side by side: the locator points are on the whole composite (they used to be the first shape's)
         CompositeShape composite;
         Assert::IsTrue(composite.GetLocatorPoint(Shape::LocatorPoint::TopRight) == Point2d(0, 0));
         composite.AddShape(WBFL::Geometry::Rectangle(Point2d(5, 5), 10, 10)); // 0..10 x 0..10
         composite.AddShape(WBFL::Geometry::Rectangle(Point2d(20, 10), 20, 20)); // 10..30 x 0..20
         Assert::IsTrue(composite.GetLocatorPoint(Shape::LocatorPoint::HookPoint) == Point2d(5, 5));
         Assert::IsTrue(composite.GetLocatorPoint(Shape::LocatorPoint::TopRight) == Point2d(30, 20));
         Assert::IsTrue(composite.GetLocatorPoint(Shape::LocatorPoint::BottomCenter) == Point2d(15, 0));
         Assert::IsTrue(composite.GetLocatorPoint(Shape::LocatorPoint::CenterCenter) == Point2d(15, 10));

         composite.SetLocatorPoint(Shape::LocatorPoint::BottomLeft, Point2d(100, 100));
         Assert::IsTrue(composite.GetBoundingBox() == Rect2d(100, 100, 130, 120));
         Assert::IsTrue(composite.GetLocatorPoint(Shape::LocatorPoint::HookPoint) == Point2d(105, 105));
      }

      TEST_METHOD(PropertiesRebuiltWhenNeeded)
      {
         struct TestShape : public CompositeShape { using CompositeShape::GetDirtyFlag; };
         TestShape shape;
         shape.AddShape(WBFL::Geometry::Rectangle(Point2d(0, 0), 10, 20));
         Assert::IsTrue(shape.GetDirtyFlag());
         Assert::IsTrue(IsEqual(shape.GetProperties().GetArea(), 200.0));
         Assert::IsFalse(shape.GetDirtyFlag());
         shape.AddShape(WBFL::Geometry::Rectangle(Point2d(0, 0), 5, 10), CompositeShape::ShapeType::Void);
         Assert::IsTrue(shape.GetDirtyFlag());
         Assert::IsTrue(IsEqual(shape.GetProperties().GetArea(), 150.0));
      }
	};
}
