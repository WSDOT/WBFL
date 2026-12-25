#include "pch.h"
#include "CppUnitTest.h"
#include "BondedReinforcement.h"
#include "../../GenericBridgeTools/TensionStressModel.h"
#include <Reporter/Reporter.h>
#include <WBFLGenericBridgeTools/AlternativeTensileStressCalculator.h>
#include <WBFLGenericBridgeTools/GeneralSectionDetailsTable.h>
#include <RCSection/GeneralSectionSolution.h>
#include <vector>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;

// Tests of the tension force and the reinforcement for the higher tension stress limit. Tension forces are compared with closed form solutions.

namespace StabilityUnitTests
{
   namespace
   {
      constexpr Float64 W = 1.0;
      constexpr Float64 H = 1.8;
      constexpr Float64 fs = 200.0e6; // stress limit of the bars
      constexpr Float64 S = 6.0e6;
      constexpr Float64 Ab = 0.0002; // area of each of the 4 bars of the section

      CComPtr<IShape> CreatePolygon(const std::vector<std::pair<Float64, Float64>>& points)
      {
         CComPtr<IPolyShape> polygon;
         Assert::AreEqual(S_OK, polygon.CoCreateInstance(CLSID_PolyShape));
         for (const auto& [x, y] : points) polygon->AddPoint(x, y);
         CComPtr<IShape> shape;
         polygon.QueryInterface(&shape);
         return shape;
      }

      CComPtr<IShape> CreateRectangle(Float64 w, Float64 h) { return CreatePolygon({ { -w / 2, -h / 2 }, { -w / 2, h / 2 }, { w / 2, h / 2 }, { w / 2, -h / 2 } }); }

      // Stresses are given for three corners. The fourth one is on the same plane.
      void Analyze(gbtAlternativeTensileStressRequirements& r, Float64 topLeft, Float64 topRight, Float64 bottomLeft)
      {
         if (!r.shape) r.shape = CreateRectangle(W, H);
         BondedReinforcement bars(W, H, 2 * fs, 4); // near the top
         r.rebarSection.Release();
         bars.CreateRebarSection(0.0, &r.rebarSection);
         r.fy = 2 * fs;
         r.fsMax = fs;
         r.fc = 48.0e6;
         r.density = 2400.0;
         r.Ytg = H / 2;
         r.pntTopLeft.Move(-W / 2, H / 2, topLeft);
         r.pntTopRight.Move(W / 2, H / 2, topRight);
         r.pntBottomLeft.Move(-W / 2, -H / 2, bottomLeft);
         r.pntBottomRight.Move(W / 2, -H / 2, topRight + bottomLeft - topLeft);
         gbtComputeAlternativeStressRequirements(&r);
      }

      void Check(const gbtAlternativeTensileStressRequirements& r, Float64 T, Float64 area)
      {
         Assert::AreEqual(T, r.T, 1.0e-9 * S);
         Assert::AreEqual(area, r.AreaTension, 1.0e-9);
         Assert::AreEqual(T / fs, r.AsRequired, 1.0e-12);
         Assert::IsNotNull(r.tensionArea.p);
         Assert::IsTrue(r.tensionForceSolution != nullptr);

         Float64 slice_area = 0;
         Float64 slice_force = 0;
         for (IndexType i = 0; i < r.tensionForceSolution->GetSliceCount(); i++)
         {
            const auto* slice = r.tensionForceSolution->GetSlice(i);
            slice_area += slice->GetArea();
            slice_force += slice->GetArea() * slice->GetForegroundStress();
         }
         Assert::AreEqual(area, slice_area, 1.0e-9);
         Assert::AreEqual(T, slice_force, 1.0e-9 * S);
      }

      void CheckNoTensionArea(const gbtAlternativeTensileStressRequirements& r)
      {
         Assert::AreEqual(0.0, r.T);
         Assert::AreEqual(0.0, r.AreaTension);
         Assert::IsNull(r.tensionArea.p);
         Assert::IsTrue(r.tensionForceSolution == nullptr);
         Assert::IsTrue(r.bIsAdequateRebar);
      }
   }

   TEST_CLASS(TestAlternativeTensileStress)
   {
   public:
      TEST_METHOD(TensionAtTop)
      {
         gbtAlternativeTensileStressRequirements r;
         Analyze(r, S, S, -2 * S); // the neutral axis is at the third point
         Check(r, S * W * H / 6, W * H / 3);
         Assert::AreEqual(-H / 3, r.Yna, 1.0e-12);
         Assert::AreEqual(0.0, r.NAslope);
         Assert::AreEqual(4 * Ab, r.AsProvided, 1.0e-12);
         Assert::IsFalse(r.bIsAdequateRebar);
      }

      TEST_METHOD(TensionAtBottom)
      {
         gbtAlternativeTensileStressRequirements r;
         Analyze(r, -2 * S, -2 * S, S);
         Check(r, S * W * H / 6, W * H / 3);
         Assert::AreEqual(-2 * H / 3, r.Yna, 1.0e-12);
         Assert::AreEqual(0.0, r.AsProvided); // the bars are in compression
      }

      TEST_METHOD(TensionInTheWholeSection)
      {
         gbtAlternativeTensileStressRequirements r;
         Analyze(r, S, S, S);
         Check(r, S * W * H, W * H);
         Analyze(r, 3 * S, 2 * S, 2 * S); // 3, 2, 2 and 1 at the corners
         Check(r, 2 * S * W * H, W * H);
         Assert::AreEqual(4 * Ab, r.AsProvided, 1.0e-12);
      }

      TEST_METHOD(BiaxialBending)
      {
         gbtAlternativeTensileStressRequirements r;
         Analyze(r, S, 0.0, 0.0); // the neutral axis is a diagonal, and one third of the stress is at the centroid of the triangle
         Check(r, S / 3 * W * H / 2, W * H / 2);
         Assert::AreEqual(H / W, r.NAslope, 1.0e-9);
         Assert::AreEqual(-H / 2, r.Yna, 1.0e-9);
         Analyze(r, 0.0, S, -S);
         Check(r, S / 3 * W * H / 2, W * H / 2);
         Assert::AreEqual(-H / W, r.NAslope, 1.0e-9);
      }

      TEST_METHOD(BendingAboutTheVerticalAxis)
      {
         gbtAlternativeTensileStressRequirements r;
         Analyze(r, S, -S, S);
         Check(r, S / 2 * W * H / 2, W * H / 2);
         Assert::AreEqual(2 * Ab, r.AsProvided, 1.0e-12); // bars on the left side
         Analyze(r, -2 * S, S, -2 * S);
         Check(r, S / 2 * W * H / 3, W * H / 3);
         Assert::AreEqual(Float64_Max, r.NAslope);
      }

      TEST_METHOD(SectionWithVoid)
      {
         CComPtr<ICompositeShape> box;
         Assert::AreEqual(S_OK, box.CoCreateInstance(CLSID_CompositeShape));
         box->AddShape(CreateRectangle(W, H), VARIANT_FALSE);
         box->AddShape(CreateRectangle(W / 2, H / 2), VARIANT_TRUE);
         gbtAlternativeTensileStressRequirements r;
         box.QueryInterface(&r.shape);
         Analyze(r, S, S, 3 * S);
         Check(r, 2 * S * 0.75 * W * H, 0.75 * W * H);
         Analyze(r, S, S, -S); // half of the box, without half of the void
         Check(r, S / 2 * W * H / 2 - S / 4 * W * H / 8, 0.75 * W * H / 2);
      }

      TEST_METHOD(ResultsOfEarlierAnalysisAreCleared)
      {
         gbtAlternativeTensileStressRequirements r;
         Analyze(r, S, S, -S);
         Assert::IsTrue(r.tensionForceSolution != nullptr);
         Analyze(r, -S, -S, -S);
         CheckNoTensionArea(r);
         Assert::AreEqual(-1.0, r.AsRequired);
         Analyze(r, 0.0, 0.0, 0.0);
         CheckNoTensionArea(r);
         Assert::AreEqual(0.0, r.Yna);
      }

      TEST_METHOD(TensionOnlyInACornerThatIsChamfered)
      {
         gbtAlternativeTensileStressRequirements r;
         constexpr Float64 c = 0.2;
         r.shape = CreatePolygon({ { -W / 2, -H / 2 }, { -W / 2, H / 2 - c }, { -W / 2 + c, H / 2 }, { W / 2, H / 2 }, { W / 2, -H / 2 } });
         Analyze(r, S, -9 * S, -17 * S); // zero at 0.1 from the corner
         CheckNoTensionArea(r);
         Assert::AreEqual(0.0, r.AsRequired);
      }

      TEST_METHOD(TableOfSlices)
      {
         gbtAlternativeTensileStressRequirements r;
         Analyze(r, S, -S / 2, S / 2); // the slices are inclined
         const auto nSlices = r.tensionForceSolution->GetSliceCount();
         WBFL::Units::IndirectMeasure units;

         std::unique_ptr<WBFL::Reporter::Table> simple(CreateGeneralSectionDetailsTable(r.tensionForceSolution.get(), r.Ytg, true, &units));
         Assert::AreEqual(ColumnIndexType(7), simple->GetNumberOfColumns());
         Assert::AreEqual(RowIndexType(nSlices), simple->GetNumberOfRows() - simple->GetNumberOfHeaderRows());

         // a row for each point
         RowIndexType nPoints = 0;
         for (IndexType i = 0; i < nSlices; i++) nPoints += (RowIndexType)r.tensionForceSolution->GetSlice(i)->GetShape()->GetPolyPoints().size();
         std::unique_ptr<WBFL::Reporter::Table> detailed(CreateGeneralSectionDetailsTable(r.tensionForceSolution.get(), r.Ytg, false, &units));
         Assert::AreEqual(ColumnIndexType(8), detailed->GetNumberOfColumns());
         Assert::AreEqual(nPoints, detailed->GetNumberOfRows() - detailed->GetNumberOfHeaderRows());
      }

      TEST_METHOD(Material)
      {
         TensionStressModel material;
         Assert::AreEqual(S, material.ComputeStress(S).first);
         Assert::AreEqual(0.0, material.ComputeStress(-S).first);
         Assert::IsTrue(material.ComputeStress(-S).second);
         const auto [min, max] = material.GetStrainLimits();
         Assert::AreEqual(-Float64_Max, min);
         Assert::AreEqual(Float64_Max, max);
         const auto clone = material.Clone();
         Assert::AreEqual(material.GetName(), clone->GetName());
         Assert::AreEqual(1.0, clone->GetModulusOfElasticity());
         Assert::AreEqual(Float64_Max, clone->GetYieldStrain());
         Assert::AreEqual(Float64_Max, clone->GetStrainAtPeakStress());
      }
   };
}
