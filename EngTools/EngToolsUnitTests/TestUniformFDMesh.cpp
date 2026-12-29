#include "pch.h"
#include <System/XProgrammingError.h>
#include "CppUnitTest.h"
#include <System/LogContext.h>
#include <sstream>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using namespace WBFL::EngTools;

namespace EngToolsUnitTests
{
#if defined _DEBUG
	/// Log context that collects the text in a string
	class StringLogContext : public WBFL::Debug::LogContext
	{
	public:
		std::_tstring text;
		using LC = WBFL::Debug::LogContext;
		LC& operator<<(const std::_tstring& s) override { text += s; return *this; }
		LC& operator<<(LPCTSTR s) override { text += s; return *this; }
		LC& operator<<(TCHAR ch) override { text += ch; return *this; }
		LC& operator<<(DWORD n) override { return Number(n); }
		LC& operator<<(bool n) override { return Number(n); }
		LC& operator<<(Int16 n) override { return Number(n); }
		LC& operator<<(Uint16 n) override { return Number(n); }
		LC& operator<<(Int32 n) override { return Number(n); }
		LC& operator<<(Uint32 n) override { return Number(n); }
		LC& operator<<(Int64 n) override { return Number(n); }
		LC& operator<<(Uint64 n) override { return Number(n); }
		LC& operator<<(Float32 n) override { return Number(n); }
		LC& operator<<(Float64 n) override { return Number(n); }
		LC& operator<<(Float80 n) override { return Number(n); }
		LC& operator<<(void*) override { return *this; }
		LC& operator<<(const WBFL::System::SectionValue&) override { return *this; }
		LC& EndLine() override { text += _T('\n'); return *this; }
	private:
		template <typename T> LC& Number(T n) { std::_tostringstream os; os << n; text += os.str(); return *this; }
	};
#endif

	TEST_CLASS(TestUniformFDMesh)
	{
	public:
		
		TEST_METHOD(Test)
		{
			UniformFDMesh mesh(0.25, 0.25);
			mesh.HasSymmetry(true);
			Assert::IsTrue(mesh.HasSymmetry());
			mesh.AllocateElementRows(5);
			Assert::AreEqual((IndexType)5, mesh.GetElementRowCount());
			Assert::AreEqual(0.25 * 0.25, mesh.GetElementArea());

			mesh.AddElements(0, 1, 3);
			mesh.AddElements(1, 1, 3);
			mesh.AddElements(2, 0, 4);
			mesh.AddElements(3, 2, 3);
			Assert::ExpectException<WBFL::System::XProgrammingError>([&mesh]() {mesh.GetMeshArea(); }); // a row isn't defined
			mesh.AddElements(4, 2, 3);
			Assert::AreEqual(2.0, mesh.GetMeshArea());

			mesh.AddElementRow(0, 4);
			Assert::AreEqual(2.5, mesh.GetMeshArea());

			Assert::AreEqual((IndexType)6, mesh.GetElementRowCount());
			Assert::AreEqual((IndexType)20, mesh.GetElementCount());
			Assert::AreEqual((IndexType)9, mesh.GetInteriorNodeCount());
			Assert::AreEqual((IndexType)3, mesh.GetMaxIntriorNodesPerRow());

			auto [gridRowStartIdx, firstElementIdx, lastElementIdx] = mesh.GetElementRange(0);
			Assert::AreEqual((IndexType)1, gridRowStartIdx);
			Assert::AreEqual((IndexType)0, firstElementIdx);
			Assert::AreEqual((IndexType)2, lastElementIdx);

			std::tie(gridRowStartIdx, firstElementIdx, lastElementIdx) = mesh.GetElementRange(2);
			Assert::AreEqual((IndexType)0, gridRowStartIdx);
			Assert::AreEqual((IndexType)6, firstElementIdx);
			Assert::AreEqual((IndexType)9, lastElementIdx);

			std::tie(gridRowStartIdx, firstElementIdx, lastElementIdx) = mesh.GetElementRange(5);
			Assert::AreEqual((IndexType)0, gridRowStartIdx);
			Assert::AreEqual((IndexType)16, firstElementIdx);
			Assert::AreEqual((IndexType)19, lastElementIdx);

			auto [gridRowIdx,gridRowPositionIdx] = mesh.GetElementPosition(0);
			Assert::AreEqual((IndexType)0, gridRowIdx);
			Assert::AreEqual((IndexType)1, gridRowPositionIdx);

			std::tie(gridRowIdx, gridRowPositionIdx) = mesh.GetElementPosition(10);
			Assert::AreEqual((IndexType)3, gridRowIdx);
			Assert::AreEqual((IndexType)2, gridRowPositionIdx);

			std::tie(gridRowIdx, gridRowPositionIdx) = mesh.GetElementPosition(19);
			Assert::AreEqual((IndexType)5, gridRowIdx);
			Assert::AreEqual((IndexType)3, gridRowPositionIdx);

			Assert::ExpectException<WBFL::System::XProgrammingError>([&]() {auto[a,b] = mesh.GetElementPosition(35); });
			Assert::ExpectException<WBFL::System::XProgrammingError>([&]() {mesh.GetElementRange(mesh.GetElementRowCount()); });

			const auto* element = mesh.GetElement(0);
			Assert::AreEqual((IndexType)INVALID_INDEX, element->Node[+FDMeshElement::Corner::BottomLeft]);
			Assert::AreEqual((IndexType)0, element->Node[+FDMeshElement::Corner::BottomRight]);
			Assert::AreEqual((IndexType)INVALID_INDEX, element->Node[+FDMeshElement::Corner::TopRight]);
			Assert::AreEqual((IndexType)INVALID_INDEX, element->Node[+FDMeshElement::Corner::TopLeft]);

			element = mesh.GetElement(10);
			Assert::AreEqual((IndexType)INVALID_INDEX, element->Node[+FDMeshElement::Corner::BottomLeft]);
			Assert::AreEqual((IndexType)5, element->Node[+FDMeshElement::Corner::BottomRight]);
			Assert::AreEqual((IndexType)4, element->Node[+FDMeshElement::Corner::TopRight]);
			Assert::AreEqual((IndexType)INVALID_INDEX, element->Node[+FDMeshElement::Corner::TopLeft]);

			element = mesh.GetElement(19);
			Assert::AreEqual((IndexType)INVALID_INDEX, element->Node[+FDMeshElement::Corner::BottomLeft]);
			Assert::AreEqual((IndexType)INVALID_INDEX, element->Node[+FDMeshElement::Corner::BottomRight]);
			Assert::AreEqual((IndexType)INVALID_INDEX, element->Node[+FDMeshElement::Corner::TopRight]);
			Assert::AreEqual((IndexType)8, element->Node[+FDMeshElement::Corner::TopLeft]);

			auto [Nx,Ny] = mesh.GetGridSize();
			Assert::AreEqual((IndexType)5, Nx);
			Assert::AreEqual((IndexType)6, Ny);
		}

		TEST_METHOD(Defaults_And_Symmetry)
		{
			UniformFDMesh mesh;
			Assert::IsFalse(mesh.HasSymmetry());
			mesh.SetElementSize(2., 3.);
			Assert::IsTrue(std::pair<Float64, Float64>(2., 3.) == mesh.GetElementSize());
			Assert::AreEqual(6.0, mesh.GetElementArea());

			// 2 rows of 2 elements
			mesh.AddElementRow(0, 2);
			mesh.AddElementRow(0, 2);
			Assert::AreEqual(24.0, mesh.GetMeshArea());
			Assert::AreEqual((IndexType)1, mesh.GetInteriorNodeCount());

			// when the right hand edge is the axis of symmetry its node is an interior node
			mesh.HasSymmetry(true);
			Assert::IsTrue(mesh.HasSymmetry());
			Assert::AreEqual(48.0, mesh.GetMeshArea());
			Assert::AreEqual((IndexType)2, mesh.GetInteriorNodeCount());
			Assert::AreEqual((IndexType)2, mesh.GetMaxIntriorNodesPerRow());

			mesh.HasSymmetry(false);
			Assert::IsFalse(mesh.HasSymmetry());
			Assert::AreEqual(24.0, mesh.GetMeshArea());
			Assert::AreEqual((IndexType)1, mesh.GetInteriorNodeCount());
			Assert::AreEqual((IndexType)1, mesh.GetMaxIntriorNodesPerRow());
		}

		TEST_METHOD(RowsInAnyOrder)
		{
			UniformFDMesh mesh(1., 1.);
			mesh.AllocateElementRows(3);
			mesh.AddElements(2, 0, 4);
			mesh.AddElements(0, 1, 2);
			mesh.AddElements(1, 0, 3);
			using Range = std::tuple<IndexType, IndexType, IndexType>;
			Assert::IsTrue(Range(1, 0, 1) == mesh.GetElementRange(0));
			Assert::IsTrue(Range(0, 2, 4) == mesh.GetElementRange(1));
			Assert::IsTrue(Range(0, 5, 8) == mesh.GetElementRange(2));
			Assert::IsTrue(std::pair<IndexType, IndexType>(4, 3) == mesh.GetGridSize());

			mesh.AddElements(0, 1, 1); // redefining a row renumbers the elements below it
			Assert::IsTrue(Range(0, 1, 3) == mesh.GetElementRange(1));
			Assert::AreEqual((IndexType)8, mesh.GetElementCount());

			Assert::ExpectException<WBFL::System::XProgrammingError>([&]() {mesh.AddElements(3, 0, 1); });
		}

		TEST_METHOD(ElementsAboveAndBelow)
		{
			//   [0][1]
			// [2][3][4]
			//      [5]
			UniformFDMesh mesh(1., 1.);
			mesh.AddElementRow(1, 2);
			mesh.AddElementRow(0, 3);
			mesh.AddElementRow(2, 1);

			Assert::IsTrue(mesh.GetElementAbove(1, 1) == mesh.GetElement(0));
			Assert::IsTrue(mesh.GetElementAbove(1, 2) == mesh.GetElement(1));
			Assert::IsTrue(mesh.GetElementAbove(2, 0) == mesh.GetElement(4));
			Assert::IsNull(mesh.GetElementAbove(1, 0)); // the row above starts farther right
			Assert::IsNull(mesh.GetElementAbove(0, 0)); // first row

			Assert::IsTrue(mesh.GetElementBelow(0, 0) == mesh.GetElement(3));
			Assert::IsTrue(mesh.GetElementBelow(1, 2) == mesh.GetElement(5));
			Assert::IsNull(mesh.GetElementBelow(1, 1));
			Assert::IsNull(mesh.GetElementBelow(2, 0)); // last row
			Assert::IsNull(mesh.GetElementBelow(0, 9)); // the row doesn't have this element

			Assert::IsNull(mesh.GetElement(6));
			Assert::ExpectException<WBFL::System::XProgrammingError>([&]() {mesh.GetElementAbove(3, 0); });
			Assert::ExpectException<WBFL::System::XProgrammingError>([&]() {mesh.GetElementBelow(3, 0); });
		}

		TEST_METHOD(ElementsAboveAndBelow_FirstUseOfTheMesh)
		{
			UniformFDMesh above(1., 1.), below(1., 1.), position(1., 1.);
			UniformFDMesh grid(1., 1.), nodes(1., 1.);
			for (auto* mesh : { &above, &below, &position, &grid, &nodes }) { mesh->AddElementRow(0, 2); mesh->AddElementRow(0, 2); }
			Assert::IsNotNull(above.GetElementAbove(1, 0));
			Assert::IsNotNull(below.GetElementBelow(0, 0));
			Assert::IsTrue(std::pair<IndexType, IndexType>(1, 1) == position.GetElementPosition(3));
			Assert::IsTrue(std::pair<IndexType, IndexType>(2, 2) == grid.GetGridSize());
			Assert::AreEqual((IndexType)1, nodes.GetMaxIntriorNodesPerRow());
		}

		TEST_METHOD(EmptyMesh)
		{
			UniformFDMesh mesh(1., 1.);
			Assert::ExpectException<WBFL::System::XProgrammingError>([&]() {mesh.GetElementCount(); });
		}

#if defined _DEBUG
		TEST_METHOD(DumpMesh)
		{
			UniformFDMesh mesh(1., 1.);
			mesh.AddElementRow(0, 2);
			mesh.AddElementRow(0, 2);
			StringLogContext log;
			mesh.Dump(log);
			Assert::IsTrue(log.text.find(_T("0 (")) != std::_tstring::npos);
			Assert::IsTrue(log.text.find(_T("3 (")) != std::_tstring::npos);
		}
#endif

		// row 0: 0 1 2 3 4 5 6
		// row 1: 7 8 . 9 . 10 11
		// row 2: 12 13 . . . 14 15
		TEST_METHOD(RowsWithGaps)
		{
			using Range = std::tuple<IndexType, IndexType, IndexType>;
			using Position = std::pair<IndexType, IndexType>;
			using Corner = FDMeshElement::Corner;
			UniformFDMesh mesh(1., 1.);
			mesh.AddElementRow(0, 7);
			mesh.AddElementRow({ {0, 2}, {3, 1}, {5, 2} });
			mesh.AddElementRow({ {0, 2}, {5, 2} });

			Assert::AreEqual((IndexType)16, mesh.GetElementCount());
			Assert::AreEqual(16.0, mesh.GetMeshArea());
			Assert::IsTrue(Position(7, 3) == mesh.GetGridSize());
			Assert::AreEqual((IndexType)1, mesh.GetElementRunCount(0));
			Assert::AreEqual((IndexType)3, mesh.GetElementRunCount(1));
			Assert::IsTrue(Range(0, 0, 6) == mesh.GetElementRange(0));
			Assert::IsTrue(Range(0, 7, 8) == mesh.GetElementRange(1, 0));
			Assert::IsTrue(Range(3, 9, 9) == mesh.GetElementRange(1, 1));
			Assert::IsTrue(Range(5, 10, 11) == mesh.GetElementRange(1, 2));
			Assert::IsTrue(Range(5, 14, 15) == mesh.GetElementRange(2, 1));
			Assert::IsTrue(Position(1, 3) == mesh.GetElementPosition(9));
			Assert::IsTrue(Position(2, 6) == mesh.GetElementPosition(15));

			Assert::IsTrue(mesh.GetElementAbove(1, 2) == mesh.GetElement(3));
			Assert::IsTrue(mesh.GetElementAbove(1, 4) == mesh.GetElement(6));
			Assert::IsNull(mesh.GetElementBelow(1, 2));
			Assert::IsTrue(mesh.GetElementBelow(1, 3) == mesh.GetElement(14));
			Assert::IsNull(mesh.GetElementBelow(0, 2)); // the gap

			// only the nodes between the pairs of elements at the left and right are inside the shape
			Assert::AreEqual((IndexType)4, mesh.GetInteriorNodeCount());
			Assert::AreEqual((IndexType)2, mesh.GetMaxIntriorNodesPerRow());
			Assert::AreEqual((IndexType)2, mesh.GetMaxNodeIndexDifference());
			auto node = [&](IndexType elementIdx, Corner corner) { return mesh.GetElement(elementIdx)->Node[+corner]; };
			Assert::AreEqual((IndexType)0, node(0, Corner::BottomRight));
			Assert::AreEqual((IndexType)0, node(8, Corner::TopLeft));
			Assert::AreEqual((IndexType)1, node(5, Corner::BottomRight));
			Assert::AreEqual((IndexType)1, node(11, Corner::TopLeft));
			Assert::AreEqual((IndexType)2, node(12, Corner::TopRight));
			Assert::AreEqual((IndexType)3, node(10, Corner::BottomRight));
			for (auto index : mesh.GetElement(9)->Node) Assert::AreEqual(INVALID_INDEX, index); // one element wide

			Assert::ExpectException<WBFL::System::XProgrammingError>([&]() {mesh.GetElementRange(1); }); // it has gaps
			Assert::ExpectException<WBFL::System::XProgrammingError>([&]() {mesh.GetElementRange(1, 3); });
			Assert::ExpectException<WBFL::System::XProgrammingError>([&]() {mesh.GetElementRunCount(3); });
			Assert::ExpectException<WBFL::System::XProgrammingError>([&]() {mesh.AddElementRow(std::vector<FDMeshRun>()); });
			Assert::ExpectException<WBFL::System::XProgrammingError>([&]() {mesh.AddElementRow({ {0, 2}, {2, 1} }); }); // no gap
			Assert::ExpectException<WBFL::System::XProgrammingError>([&]() {mesh.AddElementRow({ {3, 2}, {0, 1} }); }); // from right to left
		}
	};
}
