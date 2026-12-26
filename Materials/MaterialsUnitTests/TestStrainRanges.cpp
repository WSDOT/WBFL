#include "pch.h"
#include "CppUnitTest.h"
#include <optional>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using namespace WBFL::Materials;

namespace MaterialsUnitTests
{
   // The section solvers rely on GetStrainRanges() agreeing with ComputeStress()
   TEST_CLASS(TestStrainRanges)
   {
      std::optional<WBFL::Units::AutoSystem> m_Units;

      static void Check(const StressStrainModel& model, size_t nRanges)
      {
         const auto ranges = model.GetStrainRanges();
         Assert::AreEqual(nRanges, ranges.size(), model.GetName().c_str());
         Assert::AreEqual(-Float64_Max, ranges.front().Min);
         Assert::AreEqual(Float64_Max, ranges.back().Max);

         for (size_t i = 0; i < ranges.size(); i++)
         {
            const auto& range = ranges[i];
            Assert::IsTrue(range.Min < range.Max);
            if (0 < i) Assert::AreEqual(ranges[i - 1].Max, range.Min);

            // from just inside one end of the range to just inside the other
            constexpr Float64 greatest_strain = 0.2;
            const Float64 margin = 1.0e-9;
            const Float64 start = Max(range.Min, -greatest_strain) + margin;
            const Float64 end = Min(range.Max, greatest_strain) - margin;
            const Float64 first = model.ComputeStress(start).first;
            const Float64 last = model.ComputeStress(end).first;
            constexpr int n = 200;
            for (int j = 0; j <= n; j++)
            {
               const Float64 t = (Float64)j / (Float64)n;
               const Float64 stress = model.ComputeStress(start + t * (end - start)).first;
               const Float64 tolerance = 1.0e-3;
               switch (range.Variation)
               {
               case StressVariation::None: Assert::AreEqual(0.0, stress); break;
               case StressVariation::Constant: Assert::AreEqual(first, stress, tolerance); break;
               case StressVariation::Linear: Assert::AreEqual(first + t * (last - first), stress, tolerance); break;
               default: break; // any stress
               }
            }
         }
      }

   public:
      TEST_METHOD_INITIALIZE(SetUp)
      {
         m_Units.emplace();
         WBFL::Units::System::SetSystemUnits(WBFL::Units::Measure::_12KSlug, WBFL::Units::Measure::Inch, WBFL::Units::Measure::Second, WBFL::Units::Measure::Fahrenheit, WBFL::Units::Measure::Degree);
      }

      TEST_METHOD_CLEANUP(TearDown)
      {
         m_Units.reset();
      }

      TEST_METHOD(UnconfinedConcrete)
      {
         Check(UnconfinedConcreteModel(_T("Concrete"), 4.0), 3);
         Check(UnconfinedConcreteModel(_T("High strength concrete"), 12.0), 3);
      }

      TEST_METHOD(ConfinedConcrete)
      {
         auto section = std::make_shared<CircularManderSection>();
         section->SetAs(1.56 * 28);
         section->SetAsp(0.44);
         section->SetCover(1.5);
         section->SetDiameter(72);
         section->SetS(3);
         section->SetTransvReinforcementRuptureStrian(0.06);
         section->SetTransvReinforcemenType(TransvReinforcementType::Spiral);
         section->SetTransvYieldStrength(60);
         section->Set_db(0.75);
         ConfinedConcreteModel model;
         model.SetSection(section);
         model.SetR(5);
         model.Set_eco(0.003);
         model.Set_fco(5);
         Check(model, 2);
      }

      TEST_METHOD(Rebar)
      {
         Check(RebarModel(_T("Elastic, perfectly plastic"), 60.0, 29000.0, 0.09), 3);
         Check(RebarModel(_T("Strain hardening"), 60.0, 90.0, 29000.0, 0.0085, 0.09), 7);
      }

      TEST_METHOD(UHPC)
      {
         UHPCModel model(_T("UHPC"));
         model.SetFc(22.0);
         model.SetCompressiveStrainLimit(-0.0035);
         model.SetK1(1.0);
         model.SetAlpha(0.85);
         model.SetFtcr(1.2);
         model.Set_etloc(0.0045);
         model.SetGamma(0.85);

         model.SetFtloc(1.2); // constant stress after cracking
         Check(model, 5);
         Assert::IsTrue(StressVariation::Constant == model.GetStrainRanges()[3].Variation);

         model.SetFtloc(1.8); // strain hardening after cracking
         Check(model, 5);
         Assert::IsTrue(StressVariation::Linear == model.GetStrainRanges()[3].Variation);
      }

      TEST_METHOD(PCIUHPC)
      {
         PCIUHPCModel model(_T("PCI-UHPC"));
         model.SetFc(18.0);
         Check(model, 5);
      }

      TEST_METHOD(DefaultRangesAreForAnyCurve)
      {
         PSPowerFormulaModel model(_T("Strand"));
         Check(model, 2);
         for (const auto& range : model.GetStrainRanges()) Assert::IsTrue(StressVariation::Nonlinear == range.Variation);
      }
   };
}
