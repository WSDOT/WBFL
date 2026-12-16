#include "pch.h"
#include "CppUnitTest.h"
#include <System\Threads.h>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using namespace WBFL::Math;

#include <iostream>

namespace MathUnitTests
{
	TEST_CLASS(TestUnsymmetricBandedMatrix)
	{
	public:
		
		/// [A] = [5|2|0|0]
		///       [3|4|2|0]
		///       [0|7|6|3]
		///       [0|0|4|9]
		TEST_METHOD(ColumnStorage)
		{
			UnsymmetricBandedMatrix m(4, 3, UnsymmetricBandedMatrix::Storage::Column);
			m.SetCoefficient(0, 0, 5);
			m.SetCoefficient(0, 1, 2);
			m.SetCoefficient(1, 0, 3);
			m.SetCoefficient(1, 1, 4);
			m.SetCoefficient(1, 2, 2);
			m.SetCoefficient(2, 1, 7);
			m.SetCoefficient(2, 2, 6);
			m.SetCoefficient(2, 3, 3);
			m.SetCoefficient(3, 2, 4);
			m.SetCoefficient(3, 3, 9);

			m.SetC(0, 5);
			m.SetC(1, 1);
			m.SetC(2, -5);
			m.SetC(3, 1);

			auto solution = m.Solve();

			auto b1 = solution[0];
			auto b2 = solution[1];
			auto b3 = solution[2];
			auto b4 = solution[3];

			Assert::AreEqual(1.5714285714285716, b1);
			Assert::AreEqual(-1.4285714285714286, b2);
			Assert::AreEqual(1.0, b3);
			Assert::AreEqual(-0.33333333333333331, b4);

		}

		TEST_METHOD(RowStorage)
		{
			UnsymmetricBandedMatrix m(4, 3, UnsymmetricBandedMatrix::Storage::Row);
			m.SetCoefficient(0, 0, 5);
			m.SetCoefficient(0, 1, 2);
			m.SetCoefficient(1, 0, 3);
			m.SetCoefficient(1, 1, 4);
			m.SetCoefficient(1, 2, 2);
			m.SetCoefficient(2, 1, 7);
			m.SetCoefficient(2, 2, 6);
			m.SetCoefficient(2, 3, 3);
			m.SetCoefficient(3, 2, 4);
			m.SetCoefficient(3, 3, 9);

			m.SetC(0, 5);
			m.SetC(1, 1);
			m.SetC(2, -5);
			m.SetC(3, 1);

			auto solution = m.Solve();

			auto b1 = solution[0];
			auto b2 = solution[1];
			auto b3 = solution[2];
			auto b4 = solution[3];

			Assert::AreEqual(1.5714285714285716, b1);
			Assert::AreEqual(-1.4285714285714286, b2);
			Assert::AreEqual(1.0, b3);
			Assert::AreEqual(-0.33333333333333331, b4);
		}

      TEST_METHOD(SizeAccessorsAndWorkerThreads)
      {
         // a tridiagonal system with a known solution x[i] = i + 1, solved with worker threads
         // (the row reduction splits a band across threads when it has enough items per thread)
         auto minItems = WBFL::System::Threads::GetMinItemsPerThread();
         WBFL::System::Threads::SetMinItemsPerThread(1);

         UnsymmetricBandedMatrix m;
         const IndexType N = 6;
         m.Initialize(N, 3);
         Assert::AreEqual(N, m.GetSize());
         Assert::AreEqual((IndexType)3, m.GetBandwidth());
         for (IndexType i = 0; i < N; i++)
         {
            m.SetCoefficient(i, i, 4.0);
            if (0 < i) m.SetCoefficient(i, i - 1, 1.0);
            if (i < N - 1) m.SetCoefficient(i, i + 1, 1.0);
         }
         for (IndexType i = 0; i < N; i++)
         {
            Float64 b = 4.0 * (i + 1) + (0 < i ? i : 0.0) + (i < N - 1 ? i + 2.0 : 0.0);
            m.SetC(i, b);
         }
         Assert::AreEqual(4.0, m(2, 2));
         Assert::AreEqual(m.GetC(2), m[2]);

         auto x = m.Solve();
         WBFL::System::Threads::SetMinItemsPerThread(minItems);
         for (IndexType i = 0; i < N; i++)
         {
            Assert::AreEqual(i + 1.0, x[i], 1.0e-9);
         }
      }
	};
}
