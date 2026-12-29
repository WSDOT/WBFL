#include "pch.h"
#include "CppUnitTest.h"
#include <GeomModel/Circle.h>
#include <GeomModel/CompositeShape.h>
#include <GeomModel/ShapeProperties.h>
#include <GeomModel/Rectangle.h>
#include <GeomModel/Polygon.h>
#include <GeomModel/Vector2d.h>
#include <System/Threads.h>
#include <GeomModel/PrecastBeam.h>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using namespace WBFL::EngTools;

namespace EngToolsUnitTests
{
	TEST_CLASS(TestPrandtlMembraneSolver)
	{
	public:
		
		TEST_METHOD(Test)
		{
         WBFL::Geometry::PrecastBeam beam;
         beam.SetC1(1);
         beam.SetD1(3);
         beam.SetD2(3);
         beam.SetD3(3);
         beam.SetD4(3);
         beam.SetD5(4.5);
         beam.SetD6(5.125);
         beam.SetHeight(100);
         beam.SetT1(6.125);
         beam.SetT2(6.125);
         beam.SetW1(6);
         beam.SetW2(18.4375);
         beam.SetW3(3);
         beam.SetW4(3);
         beam.SetW5(13.125);

         // use symmetry
         PrandtlMembraneSolution solution = PrandtlMembraneSolver::Solve(&beam, 0.25, 0.25);
         Assert::IsTrue(IsEqual(solution.GetJ(), 18506.51360));
         Assert::IsTrue(IsEqual(solution.GetFiniteDifferenceMesh()->GetMeshArea(), 1109.25));
         auto [maxSlope,maxSlopeElementIdx] = solution.GetMaxSlope();
         Assert::IsTrue(IsEqual(maxSlope, 31.320506783765548));
         Assert::IsTrue(maxSlopeElementIdx == 6412);
         Assert::IsTrue(IsEqual(solution.GetTmaxPerUnitTorque(), 0.00084620224738361023));

         // ignore symmetry
         solution = PrandtlMembraneSolver::Solve(&beam, 0.25, 0.25, false);
         Assert::IsTrue(IsEqual(solution.GetJ(), 18506.51360));
         Assert::IsTrue(IsEqual(solution.GetFiniteDifferenceMesh()->GetMeshArea(), 1109.25));
         std::tie(maxSlope,maxSlopeElementIdx) = solution.GetMaxSlope();
         Assert::IsTrue(IsEqual(maxSlope, 31.320506783765548));
         Assert::IsTrue(maxSlopeElementIdx == 6412);
         Assert::IsTrue(IsEqual(solution.GetTmaxPerUnitTorque(), 0.00084620224738361023));

         // use a solver object
         PrandtlMembraneSolver solver;
         solver.Initialize(0.25, 0.25);
         solution = solver.Solve(&beam);
         Assert::IsTrue(IsEqual(solution.GetJ(), 18506.51360));
         Assert::IsTrue(IsEqual(solution.GetFiniteDifferenceMesh()->GetMeshArea(), 1109.25));
         std::tie(maxSlope, maxSlopeElementIdx) = solution.GetMaxSlope();
         Assert::IsTrue(IsEqual(maxSlope, 31.320506783765548));
         Assert::IsTrue(maxSlopeElementIdx == 6412);
         Assert::IsTrue(IsEqual(solution.GetTmaxPerUnitTorque(), 0.00084620224738361023));
		}

		TEST_METHOD(Rectangle_KnownSolution)
		{
			// Timoshenko and Goodier, Theory of Elasticity: J = k1*a*b^3, Tmax/T = 1/(k2*a*b^2)
			// a/b = 1: k1 = 0.1406, k2 = 0.208;  a/b = 2: k1 = 0.229, k2 = 0.246
			struct { Float64 a, k1, k2; } cases[]{ {10., 0.1406, 0.208}, {20., 0.229, 0.246} };
			for (const auto& c : cases)
			{
				WBFL::Geometry::Rectangle rect(WBFL::Geometry::Point2d(0, 0), 10., c.a);
				for (bool bIgnoreSymmetry : { false, true })
				{
					auto solution = PrandtlMembraneSolver::Solve(&rect, 0.1, 0.1, bIgnoreSymmetry);
					Assert::AreEqual(1.0, solution.GetJ()/(c.k1*c.a*1000.), 0.01);
					Assert::AreEqual(1.0, solution.GetTmaxPerUnitTorque()*c.k2*c.a*100., 0.03);
				}
			}
		}

		TEST_METHOD(IgnoreSymmetry_FullMesh)
		{
			WBFL::Geometry::Rectangle rect(WBFL::Geometry::Point2d(0, 0), 10., 20.);
			auto half = PrandtlMembraneSolver::Solve(&rect, 0.5, 0.5);
			Assert::IsTrue(half.GetFiniteDifferenceMesh()->HasSymmetry());
			Assert::AreEqual((IndexType)400, half.GetFiniteDifferenceMesh()->GetElementCount());

			PrandtlMembraneSolver solver;
			solver.Initialize(0.5, 0.5, true);
			auto full = solver.Solve(&rect);
			Assert::IsFalse(full.GetFiniteDifferenceMesh()->HasSymmetry());
			Assert::AreEqual((IndexType)800, full.GetFiniteDifferenceMesh()->GetElementCount());

			Assert::AreEqual(200., half.GetFiniteDifferenceMesh()->GetMeshArea(), 1e-6);
			Assert::AreEqual(200., full.GetFiniteDifferenceMesh()->GetMeshArea(), 1e-6);
			Assert::AreEqual(half.GetJ(), full.GetJ(), 1e-6);
			Assert::AreEqual(half.GetMaxSlope().first, full.GetMaxSlope().first, 1e-6);
		}

		TEST_METHOD(UnsymmetricShape_FullMesh)
		{
			// right triangle, Ixy isn't zero. Reflecting the shape doesn't change J
			WBFL::Geometry::Polygon left, right;
			for (const auto& [x, y] : { std::pair(0.,0.), std::pair(0.,20.), std::pair(10.,0.) })
			{
				left.AddPoint(x, y);
				right.AddPoint(-x, y);
			}
			auto l = PrandtlMembraneSolver::Solve(&left, 0.25, 0.25);
			auto r = PrandtlMembraneSolver::Solve(&right, 0.25, 0.25);
			Assert::IsFalse(l.GetFiniteDifferenceMesh()->HasSymmetry());
			Assert::AreEqual(1.0, l.GetFiniteDifferenceMesh()->GetMeshArea()/100., 0.02);
			Assert::AreEqual(1.0, l.GetJ()/r.GetJ(), 1e-6);
		}

		TEST_METHOD(HorizontalAxisOfSymmetry_FullMesh)
		{
			// Ixy is zero for all of these shapes. Rotating the shape doesn't change J
			WBFL::Geometry::Polygon upright, left, right;
			for (const auto& [x, y] : { std::pair(-6.,12.), std::pair(6.,12.), std::pair(6.,9.), std::pair(1.5,9.), std::pair(1.5,0.), std::pair(-1.5,0.), std::pair(-1.5,9.), std::pair(-6.,9.) })
			{
				upright.AddPoint(x, y);
				left.AddPoint(-y, x);
				right.AddPoint(y, -x);
			}

			auto u = PrandtlMembraneSolver::Solve(&upright, 0.25, 0.25);
			Assert::IsTrue(u.GetFiniteDifferenceMesh()->HasSymmetry());
			for (const auto* shape : { &left, &right })
			{
				auto solution = PrandtlMembraneSolver::Solve(shape, 0.25, 0.25);
				Assert::IsFalse(solution.GetFiniteDifferenceMesh()->HasSymmetry());
				Assert::AreEqual(63., solution.GetFiniteDifferenceMesh()->GetMeshArea(), 1e-6);
				Assert::AreEqual(1.0, solution.GetJ()/u.GetJ(), 1e-6);
				Assert::AreEqual(1.0, solution.GetTmaxPerUnitTorque()/u.GetTmaxPerUnitTorque(), 1e-6);
			}
		}

		TEST_METHOD(EdgesAtElementCenters_HalfMesh)
		{
			// The horizontal and vertical edges are at the centers of the elements. The shape is still symmetric
			WBFL::Geometry::Polygon shape;
			for (const auto& [x, y] : { std::pair(-5.,0.), std::pair(-5.,2.25), std::pair(-1.75,2.25), std::pair(-1.75,10.), std::pair(1.75,10.), std::pair(1.75,2.25), std::pair(5.,2.25), std::pair(5.,0.) })
			{
				shape.AddPoint(x, y);
			}
			auto solution = PrandtlMembraneSolver::Solve(&shape, 0.5, 0.5);
			Assert::IsTrue(solution.GetFiniteDifferenceMesh()->HasSymmetry());
		}

		static WBFL::Geometry::Polygon MakePolygon(const std::vector<std::pair<Float64, Float64>>& points, bool bTurn = false)
		{
			WBFL::Geometry::Polygon shape;
			for (const auto& [x, y] : points)
			{
				if (bTurn) shape.AddPoint(-y, x); else shape.AddPoint(x, y);
			}
			return shape;
		}

		// A slab with three legs has gaps between the legs. Turned a quarter it is an E, and every row of its mesh is in one piece. Turning doesn't change J.
		TEST_METHOD(GapsBetweenLegs)
		{
			const std::vector<std::pair<Float64, Float64>> points{ {-10,6}, {10,6}, {10,-6}, {7,-6}, {7,3}, {1.5,3}, {1.5,-6}, {-1.5,-6}, {-1.5,3}, {-7,3}, {-7,-6}, {-10,-6} };
			const auto comb = MakePolygon(points), E = MakePolygon(points, true);
			const Float64 area = 20*3 + 3*3*9;

			const auto expected = PrandtlMembraneSolver::Solve(&E, 0.25, 0.25);
			Assert::AreEqual(area, expected.GetFiniteDifferenceMesh()->GetMeshArea(), 1e-6);
			for (bool bIgnoreSymmetry : { false, true })
			{
				const auto solution = PrandtlMembraneSolver::Solve(&comb, 0.25, 0.25, bIgnoreSymmetry);
				Assert::AreEqual(!bIgnoreSymmetry, solution.GetFiniteDifferenceMesh()->HasSymmetry());
				Assert::AreEqual(area, solution.GetFiniteDifferenceMesh()->GetMeshArea(), 1e-6);
				Assert::AreEqual(1.0, solution.GetJ()/expected.GetJ(), 1e-6);
				Assert::AreEqual(1.0, solution.GetTmaxPerUnitTorque()/expected.GetTmaxPerUnitTorque(), 1e-6);
			}

			// thin rectangles: 3 legs and the slab, each with J = b*t^3/3 less the ends. The legs and the slab make each other stiffer where they meet.
			Assert::AreEqual(1.0, expected.GetJ() / ((20 + 3*9) * 27 / 3.), 0.1);
		}

		// The gaps are only on one side of the axis, so half of the shape isn't enough
		TEST_METHOD(GapOnOneSide_FullMesh)
		{
			const std::vector<std::pair<Float64, Float64>> points{ {-10,6}, {10,6}, {10,-6}, {-10,-6}, {-10,-3}, {-4,-3}, {-4,3}, {-10,3} };
			const std::vector<std::pair<Float64, Float64>> slot{ {-10,6}, {10,6}, {10,-6}, {4,-6}, {4,3}, {2,3}, {2,-6}, {-10,-6} };
			for (const auto& p : { points, slot })
			{
				const auto shape = MakePolygon(p), turned = MakePolygon(p, true);
				const auto a = PrandtlMembraneSolver::Solve(&shape, 0.25, 0.25), b = PrandtlMembraneSolver::Solve(&turned, 0.25, 0.25, true);
				Assert::IsFalse(a.GetFiniteDifferenceMesh()->HasSymmetry());
				Assert::AreEqual(shape.GetProperties().GetArea(), a.GetFiniteDifferenceMesh()->GetMeshArea(), 1e-6);
				Assert::AreEqual(1.0, a.GetJ()/b.GetJ(), 1e-6);
			}
		}

		// The membrane isn't zero around an enclosed void, so the void can't be left out like a gap. It is part of the shape.
		TEST_METHOD(EnclosedVoid_IsFilled)
		{
			WBFL::Geometry::CompositeShape tube;
			tube.AddShape(WBFL::Geometry::Rectangle(WBFL::Geometry::Point2d(0, 0), 10., 20.));
			tube.AddShape(WBFL::Geometry::Rectangle(WBFL::Geometry::Point2d(0, 0), 4., 12.), WBFL::Geometry::CompositeShape::ShapeType::Void);
			WBFL::Geometry::Rectangle solid(WBFL::Geometry::Point2d(0, 0), 10., 20.);
			for (bool bIgnoreSymmetry : { false, true })
			{
				const auto a = PrandtlMembraneSolver::Solve(&tube, 0.25, 0.25, bIgnoreSymmetry), b = PrandtlMembraneSolver::Solve(&solid, 0.25, 0.25, bIgnoreSymmetry);
				Assert::AreEqual(200., a.GetFiniteDifferenceMesh()->GetMeshArea(), 1e-6);
				Assert::AreEqual(b.GetJ(), a.GetJ());
			}
		}

		// The rows of the flanges are on different sides of the web. The equations of a node next to the web are farther apart than the nodes in the longest row.
		TEST_METHOD(ZShape)
		{
			const std::vector<std::pair<Float64, Float64>> points{ {-10,6}, {1.5,6}, {1.5,-3}, {10,-3}, {10,-6}, {-1.5,-6}, {-1.5,3}, {-10,3} };
			const std::vector<std::pair<Float64, Float64>> step{ {-10,3}, {1,3}, {1,0}, {10,0}, {10,-3}, {-1,-3}, {-1,0}, {-10,0} };
			// One row of elements joins the two parts. The matrix of the equations was too narrow for this shape.
			const std::vector<std::pair<Float64, Float64>> strip{ {-1,3}, {10,3}, {10,-0.25}, {1,-0.25}, {1,-3}, {-10,-3}, {-10,0}, {-1,0} };
			auto mirror = [](auto p) { for (auto& [x, y] : p) x = -x; return p; };
			for (const auto& p : { points, step, strip, mirror(points), mirror(step), mirror(strip) })
			{
				const auto Z = MakePolygon(p), N = MakePolygon(p, true);
				const auto a = PrandtlMembraneSolver::Solve(&Z, 0.25, 0.25), b = PrandtlMembraneSolver::Solve(&N, 0.25, 0.25);
				Assert::AreEqual(Z.GetProperties().GetArea(), a.GetFiniteDifferenceMesh()->GetMeshArea(), 1e-6);
				Assert::AreEqual(1.0, a.GetJ()/b.GetJ(), 1e-6);
			}
		}

		TEST_METHOD(Threads_SameSolution)
		{
			WBFL::Geometry::Rectangle rect(WBFL::Geometry::Point2d(0, 0), 10., 20.);
			auto one = PrandtlMembraneSolver::Solve(&rect, 0.25, 0.25);

			const auto nMin = WBFL::System::Threads::GetMinItemsPerThread();
			WBFL::System::Threads::SetMinItemsPerThread(10); // the mesh rows, equations and elements are processed in several threads
			auto many = PrandtlMembraneSolver::Solve(&rect, 0.25, 0.25);
			WBFL::System::Threads::SetMinItemsPerThread(nMin);

			Assert::AreEqual(one.GetFiniteDifferenceMesh()->GetElementCount(), many.GetFiniteDifferenceMesh()->GetElementCount());
			Assert::AreEqual(one.GetJ(), many.GetJ(), 1e-8);
			Assert::AreEqual(one.GetMaxSlope().first, many.GetMaxSlope().first, 1e-10);
		}

		TEST_METHOD(MeshTooCoarse)
		{
			WBFL::Geometry::Rectangle rect(WBFL::Geometry::Point2d(0, 0), 10., 20.);
			Assert::ExpectException<WBFL::System::XProgrammingError>([&]() {PrandtlMembraneSolver::Solve(&rect, 50., 50.); });
		}

		TEST_METHOD(ElementWithoutInteriorNodes)
		{
			UniformFDMesh mesh(1., 1.);
			mesh.AddElementRow(0, 1);
			mesh.AddElementRow(0, 1);
			const auto [volume, slope, direction] = PrandtlMembraneSolver::GetElementVolumeAndMaxSlope(0, &mesh, {});
			Assert::AreEqual(0.0, volume);
			Assert::AreEqual(0.0, slope);
		}

		TEST_METHOD(PCIJournal_ValidationShapes)
		{
			// Brice and Pickings, "Saint-Venant Torsion Constant of Modern Precast Concrete Bridge Girders",
			// PCI Journal, May-June 2021, Table 1. 1/8 in square elements
			WBFL::Geometry::Rectangle square(WBFL::Geometry::Point2d(0, 0), 10., 10.);
			WBFL::Geometry::Rectangle rect10(WBFL::Geometry::Point2d(0, 0), 5., 50.);
			WBFL::Geometry::Rectangle rect20(WBFL::Geometry::Point2d(0, 0), 5., 100.);
			WBFL::Geometry::Circle circle(WBFL::Geometry::Point2d(0, 0), 5.);
			WBFL::Geometry::Polygon triangle;
			triangle.AddPoint(0, 0);
			triangle.AddPoint(-5, -5*sqrt(3.));
			triangle.AddPoint(5, -5*sqrt(3.));

			struct { const WBFL::Geometry::Shape* shape; Float64 Jpaper, Jexact, tolerance; } cases[]
			{
				{&square,   1405., 1405.77, 0.001},
				{&rect10,   1951., 1952.05, 0.001}, // the paper has 1950, its text rounds 1950.66 down
				{&rect20,   4033., 4035.38, 0.001},
				{&circle,    954., M_PI*10000./32., 0.03},      // curved and sloped edges are modeled in a stairstep fashion
				{&triangle,  208., sqrt(3.)*10000./80., 0.045},
			};
			for (const auto& c : cases)
			{
				Float64 J = PrandtlMembraneSolver::Solve(c.shape, 0.125, 0.125).GetJ();
				Assert::AreEqual(c.Jpaper, J, 0.5);
				Assert::AreEqual(1.0, J/c.Jexact, c.tolerance);
			}
		}

		TEST_METHOD(PCIJournal_AASHTOTypeII)
		{
			// same paper, appendix Table A.1
			WBFL::Geometry::Polygon girder;
			for (const auto& [x, y] : { std::pair(-9.,0.), std::pair(-9.,6.), std::pair(-3.,12.), std::pair(-3.,27.), std::pair(-6.,30.), std::pair(-6.,36.),
				std::pair(6.,36.), std::pair(6.,30.), std::pair(3.,27.), std::pair(3.,12.), std::pair(9.,6.), std::pair(9.,0.) })
			{
				girder.AddPoint(x, y);
			}
			Assert::AreEqual(369., girder.GetProperties().GetArea(), 1e-6);
			auto solution = PrandtlMembraneSolver::Solve(&girder, 0.125, 0.125);
			Assert::AreEqual(7621., solution.GetJ(), 0.5);
			Assert::AreEqual((IndexType)11676, solution.GetFiniteDifferenceMesh()->GetInteriorNodeCount());
			Assert::AreEqual(solution.GetFiniteDifferenceSolution().size(), (size_t)solution.GetFiniteDifferenceMesh()->GetInteriorNodeCount());

			PrandtlMembraneSolution moved(std::move(solution));
			Assert::AreEqual(7621., moved.GetJ(), 0.5);
			Assert::IsNotNull(moved.GetFiniteDifferenceMesh().get());
		}

		TEST_METHOD(AssignSolverAndSolution)
		{
			WBFL::Geometry::Rectangle rect(WBFL::Geometry::Point2d(0, 0), 10., 10.);
			PrandtlMembraneSolver a, b;
			a.Initialize(1., 1.);
			b = a;
			PrandtlMembraneSolution solution;
			solution = b.Solve(&rect);
			Assert::AreEqual(a.Solve(&rect).GetJ(), solution.GetJ(), 1e-10);
		}
	};
}
