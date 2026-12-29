#include "pch.h"
#include "CppUnitTest.h"
#include "BondedReinforcement.h"
#include <GenericBridgeModel/AlternativeTensileStress.h>
#include <Reporter/Reporter.h>
#include <Stability/TensionAreaTable.h>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;

namespace StabilityUnitTests
{
   TEST_CLASS(TestTensionAreaTable)
   {
   public:
      TEST_METHOD(TableOfSlices)
      {
         constexpr Float64 W = 1.0;
         constexpr Float64 H = 1.8;
         constexpr Float64 S = 6.0e6;
         WBFL::GenericBridgeTools::AlternativeTensileStressInput input;
         input.shape = BondedReinforcement(W, H, 0).GetGirderShape(0.0);
         input.fy = 420.0e6;
         input.fsMax = 200.0e6;
         input.Ytg = H / 2;
         input.pntTopLeft.Move(-W / 2, H / 2, S); // the slices are inclined
         input.pntTopRight.Move(W / 2, H / 2, -S / 2);
         input.pntBottomLeft.Move(-W / 2, -H / 2, S / 2);
         input.pntBottomRight.Move(W / 2, -H / 2, -S);
         const auto r = WBFL::GenericBridgeTools::CalculateAlternativeTensileStressRequirements(input);
         const auto nSlices = r.tensionForceSolution->GetSliceCount();
         WBFL::Units::IndirectMeasure units;

         std::unique_ptr<WBFL::Reporter::Table> simple(WBFL::Stability::CreateTensionAreaTable(*r.tensionForceSolution, r.Ytg, true, units));
         Assert::AreEqual(ColumnIndexType(7), simple->GetNumberOfColumns());
         Assert::AreEqual(RowIndexType(nSlices), simple->GetNumberOfRows() - simple->GetNumberOfHeaderRows());

         // a row for each point
         RowIndexType nPoints = 0;
         for (IndexType i = 0; i < nSlices; i++) nPoints += (RowIndexType)r.tensionForceSolution->GetSlice(i)->GetShape()->GetPolyPoints().size();
         std::unique_ptr<WBFL::Reporter::Table> detailed(WBFL::Stability::CreateTensionAreaTable(*r.tensionForceSolution, r.Ytg, false, units));
         Assert::AreEqual(ColumnIndexType(8), detailed->GetNumberOfColumns());
         Assert::AreEqual(nPoints, detailed->GetNumberOfRows() - detailed->GetNumberOfHeaderRows());
      }
   };
}
