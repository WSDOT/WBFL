#include "pch.h"
#include "CppUnitTest.h"

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using namespace WBFL::EngTools;

namespace EngToolsUnitTests
{
    TEST_CLASS(TestBearingCalculator)
    {
    public:

		TEST_METHOD(TestAllPass)
		{
			BearingCalculator brg_calc;
			Bearing brg;
			BearingLoads brg_loads;
			BearingDesignCriteria criteria;

			criteria.bMinimumTotalBearingHeight = true;
			criteria.bRequiredBearingEdgeToGirderEdgeDistance = true;
			criteria.bMaximumBearingEdgeToGirderEdgeDistance = true;
			criteria.bMinimumBearingEdgeToGirderEdgeDistance = true;
			criteria.bMinimumTotalBearingHeight = true;
			criteria.bMaximumTotalLoad = true;

			brg.SetShearModulusMinimum(WBFL::Units::ConvertToSysUnits(165, WBFL::Units::Measure::PSI));
			brg.SetShearModulusMaximum(WBFL::Units::ConvertToSysUnits(165, WBFL::Units::Measure::PSI));
			brg.SetYieldStrength(WBFL::Units::ConvertToSysUnits(36, WBFL::Units::Measure::KSI));
			brg.SetFatigueThreshold(WBFL::Units::ConvertToSysUnits(24, WBFL::Units::Measure::KSI));
			brg.SetCoverThickness(WBFL::Units::ConvertToSysUnits(0.25, WBFL::Units::Measure::Inch));
			brg.SetLength(WBFL::Units::ConvertToSysUnits(11, WBFL::Units::Measure::Inch));
			brg.SetWidth(WBFL::Units::ConvertToSysUnits(13, WBFL::Units::Measure::Inch));
			brg.SetIntermediateLayerThickness(WBFL::Units::ConvertToSysUnits(0.5, WBFL::Units::Measure::Inch));
			brg.SetNumIntLayers(4);
			brg.SetSteelShimThickness(WBFL::Units::ConvertToSysUnits(0.0747, WBFL::Units::Measure::Inch));
			brg_loads.SetStaticRotation(0.008);
			brg_loads.SetCyclicRotation(0.006);
			brg_loads.SetRotationX(0.0);
			brg_loads.SetRotationY(0.0);
			brg_loads.SetShearDeformation(WBFL::Units::ConvertToSysUnits(0.8, WBFL::Units::Measure::Inch));
			brg_loads.SetDeadLoad(WBFL::Units::ConvertToSysUnits(100, WBFL::Units::Measure::Kip));
			brg_loads.SetLiveLoad(WBFL::Units::ConvertToSysUnits(10, WBFL::Units::Measure::Kip));
			brg_loads.SetFixedTranslationX(true);
			brg_loads.SetFixedTranslationY(true);

			brg.SetBearingToGirderFlangeDistance(WBFL::Units::ConvertToSysUnits(1.0, WBFL::Units::Measure::Inch));
			criteria.SetBearing(brg, brg_loads);
				criteria.SetSpecification(WBFL::LRFD::BDSManager::Edition::TenthEdition2024);

			const auto& artifact =
				brg_calc.CheckBearing(brg, brg_loads, criteria);

			Assert::IsTrue(artifact.MinimumAreaCheck());
			Assert::IsTrue(artifact.MinimumLengthCheck());
			Assert::IsTrue(artifact.MinimumWidthCheck());
			Assert::IsTrue(artifact.MaximumStressCheck());
			Assert::IsTrue(artifact.MaximumIntermediateLayerThicknessCheck());
			Assert::IsTrue(artifact.MinimumShapeFactorCheck());
			Assert::IsTrue(artifact.MaximumShapeFactorCheck());
			Assert::IsTrue(artifact.MinimumNumLayersShearDeformationCheck());
			Assert::IsTrue(artifact.MinimumNumLayersRotationXCheck());
			Assert::IsTrue(artifact.MinimumNumLayersRotationYCheck());
			Assert::IsTrue(artifact.MaximumNumLayersStabilityXCheck());
			Assert::IsTrue(artifact.MaximumNumLayersStabilityYCheck());
			Assert::IsTrue(artifact.MinimumSteelShimThicknessServiceCheck());
			Assert::IsTrue(artifact.MinimumSteelShimThicknessFatigueCheck());
			Assert::IsTrue(artifact.MinimumElastomerCoverThicknessCheck());
			Assert::IsTrue(artifact.MaximumElastomerCoverThicknessCheck());
			Assert::IsTrue(artifact.MaximumCompressiveStrainCheck());
			Assert::IsTrue(artifact.ShearDeformationCheck());
			Assert::IsTrue(artifact.StaticAxialPrimaryShearStrainCheck());
			Assert::IsTrue(artifact.StaticAxialSecondaryShearStrainCheck());
			Assert::IsTrue(artifact.PrimaryShearStrainComboSumCheck());
			Assert::IsTrue(artifact.SecondaryShearStrainComboSumCheck());
			Assert::IsFalse(criteria.CheckApplicabilityTotalStressStabilityX());
			Assert::IsFalse(criteria.CheckApplicabilityTotalStressStabilityY());
			Assert::IsTrue(artifact.RestraintSystemRequirementCheck());
			Assert::IsFalse(artifact.HydrostaticStressCheck());
			Assert::IsTrue(artifact.HorizontalForceCheck());
			Assert::IsTrue(artifact.MaximumLiveLoadDeflectionMethodBCheck());
			Assert::IsTrue(artifact.RequiredIntermediateElastomerThicknessCheck());
			Assert::IsTrue(artifact.MinimumTotalBearingHeightCheck());
			Assert::IsTrue(artifact.MinimumBearingEdgeToBottomFlangeEdgeDistCheck());
			Assert::IsTrue(artifact.MaximumBearingEdgeToBottomFlangeEdgeDistCheck());
			Assert::IsTrue(artifact.RequiredBearingEdgeToBottomFlangeEdgeDistCheck());
			Assert::IsTrue(artifact.MaximumTotalLoadCheck());

			// Opposing rotations must not cancel with the default absolute sum.
			brg_loads.SetCyclicRotation(-0.006);
			const auto absoluteResults = brg_calc.AnalyzeBearing(brg, brg_loads, criteria);
			Assert::AreEqual(brg_calc.GetPrimaryShearStrainComboSum(brg, brg_loads), absoluteResults.PrimaryShearStrainComboSum, 1e-10);
			criteria.bUseAbsoluteStrainSum = false;
			const auto signedResults = brg_calc.AnalyzeBearing(brg, brg_loads, criteria);
			const Float64 cyclicStrain = brg_calc.GetCyclicRotationalPrimaryShearStrain(brg, brg_loads);
			Assert::AreEqual(2.0 * 1.75 * abs(cyclicStrain), absoluteResults.PrimaryShearStrainComboSum - signedResults.PrimaryShearStrainComboSum, 1e-10);
			Assert::AreEqual(brg_calc.GetSecondaryShearStrainComboSum(brg, brg_loads, false), signedResults.SecondaryShearStrainComboSum, 1e-10);

		}

		TEST_METHOD(TestAllFail)
		{


			Bearing brg;
			BearingLoads brg_loads;
			BearingCalculator brg_calc;
			BearingDesignCriteria criteria;

			criteria.bMinimumTotalBearingHeight = true;
			criteria.bRequiredBearingEdgeToGirderEdgeDistance = true;
			criteria.bMaximumBearingEdgeToGirderEdgeDistance = true;
			criteria.bMinimumBearingEdgeToGirderEdgeDistance = true;
			criteria.bMinimumTotalBearingHeight = true;
			criteria.bMaximumTotalLoad = true;

			brg.SetShearModulusMinimum(WBFL::Units::ConvertToSysUnits(70, WBFL::Units::Measure::PSI));
			brg.SetShearModulusMaximum(WBFL::Units::ConvertToSysUnits(220, WBFL::Units::Measure::PSI));
			brg.SetYieldStrength(WBFL::Units::ConvertToSysUnits(2, WBFL::Units::Measure::KSI));
			brg.SetFatigueThreshold(WBFL::Units::ConvertToSysUnits(2, WBFL::Units::Measure::KSI));
			brg.SetCoverThickness(WBFL::Units::ConvertToSysUnits(0.01, WBFL::Units::Measure::Inch));
			brg.SetLength(WBFL::Units::ConvertToSysUnits(6, WBFL::Units::Measure::Inch));
			brg.SetWidth(WBFL::Units::ConvertToSysUnits(6, WBFL::Units::Measure::Inch));
			brg.SetIntermediateLayerThickness(WBFL::Units::ConvertToSysUnits(0.25, WBFL::Units::Measure::Inch));
			brg.SetNumIntLayers(1);
			brg.SetSteelShimThickness(WBFL::Units::ConvertToSysUnits(0.0005, WBFL::Units::Measure::Inch));
			brg_loads.SetStaticRotation(0.0001);
			brg_loads.SetCyclicRotation(0.0001);
			brg_loads.SetRotationX(0.000);
			brg_loads.SetRotationY(0.000);
			brg_loads.SetShearDeformation(WBFL::Units::ConvertToSysUnits(0.8, WBFL::Units::Measure::Inch));
			brg_loads.SetDeadLoad(WBFL::Units::ConvertToSysUnits(2000, WBFL::Units::Measure::Kip));
			brg_loads.SetLiveLoad(WBFL::Units::ConvertToSysUnits(100, WBFL::Units::Measure::Kip));
			brg_loads.SetFixedTranslationX(false);
			brg_loads.SetFixedTranslationY(false);

			brg.SetBearingToGirderFlangeDistance(WBFL::Units::ConvertToSysUnits(100.0, WBFL::Units::Measure::Inch));
			criteria.SetBearing(brg, brg_loads);
			criteria.SetSpecification(WBFL::LRFD::BDSManager::Edition::TenthEdition2024);

			const auto& artifact =
				brg_calc.CheckBearing(brg, brg_loads, criteria);

			Assert::IsFalse(artifact.MinimumAreaCheck());
			Assert::IsFalse(artifact.MinimumLengthCheck());
			Assert::IsFalse(artifact.MinimumWidthCheck());
			Assert::IsFalse(artifact.MaximumStressCheck());
			Assert::IsFalse(artifact.MaximumIntermediateLayerThicknessCheck());
			Assert::IsFalse(artifact.MinimumShapeFactorCheck());
			Assert::IsFalse(artifact.MaximumShapeFactorCheck());
			Assert::IsFalse(artifact.MinimumNumLayersShearDeformationCheck());
			Assert::IsTrue(artifact.MinimumNumLayersRotationXCheck());
			Assert::IsTrue(artifact.MinimumNumLayersRotationYCheck());
			Assert::IsTrue(artifact.MaximumNumLayersStabilityXCheck());
			Assert::IsTrue(artifact.MaximumNumLayersStabilityYCheck());
			Assert::IsFalse(artifact.MinimumSteelShimThicknessServiceCheck());
			Assert::IsFalse(artifact.MinimumSteelShimThicknessFatigueCheck());
			Assert::IsFalse(artifact.MinimumSteelShimThicknessAbsoluteCheck());
			Assert::IsFalse(artifact.MinimumElastomerCoverThicknessCheck());
			Assert::IsTrue(artifact.MaximumElastomerCoverThicknessCheck());
			Assert::IsFalse(artifact.MaximumCompressiveStrainCheck());
			Assert::IsFalse(artifact.ShearDeformationCheck());
			Assert::IsFalse(artifact.StaticAxialPrimaryShearStrainCheck());
			Assert::IsFalse(artifact.StaticAxialSecondaryShearStrainCheck());
			Assert::IsFalse(artifact.PrimaryShearStrainComboSumCheck());
			Assert::IsFalse(artifact.SecondaryShearStrainComboSumCheck());
			Assert::IsFalse(criteria.CheckApplicabilityTotalStressStabilityX());
			Assert::IsFalse(criteria.CheckApplicabilityTotalStressStabilityY());
			Assert::IsTrue(artifact.RestraintSystemRequirementCheck());
			Assert::IsFalse(artifact.HydrostaticStressCheck());
			Assert::IsTrue(artifact.HorizontalForceCheck());
			Assert::IsTrue(artifact.MaximumLiveLoadDeflectionMethodBCheck());
			Assert::IsFalse(artifact.RequiredIntermediateElastomerThicknessCheck());
			Assert::IsFalse(artifact.MinimumTotalBearingHeightCheck());
			Assert::IsTrue(artifact.MinimumBearingEdgeToBottomFlangeEdgeDistCheck());
			Assert::IsFalse(artifact.MaximumBearingEdgeToBottomFlangeEdgeDistCheck());
			Assert::IsFalse(artifact.RequiredBearingEdgeToBottomFlangeEdgeDistCheck());
			Assert::IsFalse(artifact.MaximumTotalLoadCheck());
		}


		TEST_METHOD(TestPGExampleFail)
		{
			Bearing brg;
			BearingLoads brg_loads;
			BearingCalculator brg_calc;
			BearingDesignCriteria criteria;

			criteria.bMinimumTotalBearingHeight = true;
			criteria.bRequiredBearingEdgeToGirderEdgeDistance = true;
			criteria.bMaximumBearingEdgeToGirderEdgeDistance = true;
			criteria.bMinimumBearingEdgeToGirderEdgeDistance = true;
			criteria.bMinimumTotalBearingHeight = true;
			criteria.bMaximumTotalLoad = true;


			brg.SetShearModulusMinimum(WBFL::Units::ConvertToSysUnits(140, WBFL::Units::Measure::PSI));
			brg.SetShearModulusMaximum(WBFL::Units::ConvertToSysUnits(190, WBFL::Units::Measure::PSI));
			brg.SetYieldStrength(WBFL::Units::ConvertToSysUnits(36, WBFL::Units::Measure::KSI));
			brg.SetFatigueThreshold(WBFL::Units::ConvertToSysUnits(24, WBFL::Units::Measure::KSI));
			brg.SetCoverThickness(WBFL::Units::ConvertToSysUnits(0.25, WBFL::Units::Measure::Inch));
			brg.SetLength(WBFL::Units::ConvertToSysUnits(14, WBFL::Units::Measure::Inch));
			brg.SetWidth(WBFL::Units::ConvertToSysUnits(16, WBFL::Units::Measure::Inch));
			brg.SetIntermediateLayerThickness(WBFL::Units::ConvertToSysUnits(0.5, WBFL::Units::Measure::Inch));
			brg.SetNumIntLayers(9);
			brg.SetSteelShimThickness(WBFL::Units::ConvertToSysUnits(0.075, WBFL::Units::Measure::Inch));
			brg_loads.SetStaticRotation(0.01174);
			brg_loads.SetCyclicRotation(0.00303);
			brg_loads.SetRotationX(0.015);
			brg_loads.SetRotationY(0.000);
			brg_loads.SetShearDeformation(WBFL::Units::ConvertToSysUnits(2.38, WBFL::Units::Measure::Inch));
			brg_loads.SetDeadLoad(WBFL::Units::ConvertToSysUnits(216, WBFL::Units::Measure::Kip));
			brg_loads.SetLiveLoad(WBFL::Units::ConvertToSysUnits(51, WBFL::Units::Measure::Kip));
			brg_loads.SetFixedTranslationX(false);
			brg_loads.SetFixedTranslationY(true);

			brg.SetBearingToGirderFlangeDistance(WBFL::Units::ConvertToSysUnits(1.0, WBFL::Units::Measure::Inch));
			criteria.SetBearing(brg, brg_loads);
			criteria.SetSpecification(WBFL::LRFD::BDSManager::Edition::TenthEdition2024);

			const auto& artifact =
				brg_calc.CheckBearing(brg, brg_loads, criteria);

			Assert::IsTrue(artifact.MinimumAreaCheck());
			Assert::IsTrue(artifact.MinimumLengthCheck());
			Assert::IsTrue(artifact.MinimumWidthCheck());
			Assert::IsTrue(artifact.MaximumStressCheck());
			Assert::IsTrue(artifact.MaximumIntermediateLayerThicknessCheck());
			Assert::IsTrue(artifact.MinimumShapeFactorCheck());
			Assert::IsTrue(artifact.MaximumShapeFactorCheck());
			Assert::IsTrue(artifact.MinimumNumLayersShearDeformationCheck());
			Assert::IsTrue(artifact.MinimumNumLayersRotationXCheck());
			Assert::IsTrue(artifact.MinimumNumLayersRotationYCheck());
			Assert::IsFalse(artifact.MaximumNumLayersStabilityXCheck());
			Assert::IsFalse(artifact.MaximumNumLayersStabilityYCheck());
			Assert::IsTrue(artifact.MinimumSteelShimThicknessServiceCheck());
			Assert::IsTrue(artifact.MinimumSteelShimThicknessFatigueCheck());
			Assert::IsTrue(artifact.MinimumSteelShimThicknessAbsoluteCheck());
			Assert::IsTrue(artifact.MaximumCompressiveStrainCheck());
			Assert::IsTrue(artifact.ShearDeformationCheck());
			Assert::IsTrue(artifact.StaticAxialPrimaryShearStrainCheck());
			Assert::IsTrue(artifact.StaticAxialSecondaryShearStrainCheck());
			Assert::IsTrue(artifact.PrimaryShearStrainComboSumCheck());
			Assert::IsTrue(artifact.SecondaryShearStrainComboSumCheck());
			Assert::IsTrue(criteria.CheckApplicabilityTotalStressStabilityX());
			Assert::IsTrue(criteria.CheckApplicabilityTotalStressStabilityY());
			Assert::IsTrue(artifact.StabilityXDirectionCheck());
			Assert::IsTrue(artifact.StabilityYDirectionCheck());
			Assert::IsTrue(artifact.RestraintSystemRequirementCheck());
			Assert::IsFalse(artifact.HydrostaticStressCheck());
			Assert::IsTrue(artifact.HorizontalForceCheck());


		}

		TEST_METHOD(TestEtc)
		{
			Bearing brg;
			BearingLoads brg_loads;
			BearingCalculator brg_calc;
			BearingDesignCriteria criteria;

			criteria.bMinimumTotalBearingHeight = true;
			criteria.bRequiredBearingEdgeToGirderEdgeDistance = true;
			criteria.bMaximumBearingEdgeToGirderEdgeDistance = true;
			criteria.bMinimumBearingEdgeToGirderEdgeDistance = true;
			criteria.bMinimumTotalBearingHeight = true;
			criteria.bMaximumTotalLoad = true;
		
			brg.SetShearModulusMinimum(WBFL::Units::ConvertToSysUnits(200, WBFL::Units::Measure::PSI));
			brg.SetShearModulusMaximum(WBFL::Units::ConvertToSysUnits(220, WBFL::Units::Measure::PSI));
			brg.SetYieldStrength(WBFL::Units::ConvertToSysUnits(2, WBFL::Units::Measure::KSI));
			brg.SetFatigueThreshold(WBFL::Units::ConvertToSysUnits(2, WBFL::Units::Measure::KSI));
			brg.SetCoverThickness(WBFL::Units::ConvertToSysUnits(0.25, WBFL::Units::Measure::Inch));
			brg.SetLength(WBFL::Units::ConvertToSysUnits(6, WBFL::Units::Measure::Inch));
			brg.SetWidth(WBFL::Units::ConvertToSysUnits(6, WBFL::Units::Measure::Inch));
			brg.SetIntermediateLayerThickness(WBFL::Units::ConvertToSysUnits(0.01, WBFL::Units::Measure::Inch));
			brg.SetNumIntLayers(12);
			brg.SetSteelShimThickness(WBFL::Units::ConvertToSysUnits(0.0001, WBFL::Units::Measure::Inch));
			brg_loads.SetStaticRotation(0.5);
			brg_loads.SetCyclicRotation(0.5);
			brg_loads.SetRotationX(0.5);
			brg_loads.SetRotationY(0.5);
			brg_loads.SetShearDeformation(WBFL::Units::ConvertToSysUnits(0.8, WBFL::Units::Measure::Inch));
			brg_loads.SetDeadLoad(WBFL::Units::ConvertToSysUnits(2, WBFL::Units::Measure::Kip));
			brg_loads.SetLiveLoad(WBFL::Units::ConvertToSysUnits(1, WBFL::Units::Measure::Kip));
			brg_loads.SetFixedTranslationX(true);
			brg_loads.SetFixedTranslationY(true);

			brg.SetBearingToGirderFlangeDistance(WBFL::Units::ConvertToSysUnits(1.0, WBFL::Units::Measure::Inch));
			criteria.SetBearing(brg, brg_loads);
			criteria.SetSpecification(WBFL::LRFD::BDSManager::Edition::TenthEdition2024);

			const auto& artifact =
				brg_calc.CheckBearing(brg, brg_loads, criteria);

			Assert::IsTrue(artifact.MinimumAreaCheck() == true);
			Assert::IsTrue(artifact.MinimumLengthCheck() == true);
			Assert::IsTrue(artifact.MinimumWidthCheck() == true);
			Assert::IsTrue(artifact.MaximumStressCheck() == true);
			Assert::IsTrue(artifact.MaximumIntermediateLayerThicknessCheck() == true);
			Assert::IsTrue(artifact.MinimumShapeFactorCheck() == true);
			Assert::IsTrue(artifact.MaximumShapeFactorCheck() == false);
			Assert::IsTrue(artifact.MinimumNumLayersShearDeformationCheck() == false);
			Assert::IsTrue(artifact.MinimumNumLayersRotationXCheck() == false);
			Assert::IsTrue(artifact.MinimumNumLayersRotationYCheck() == false);
			Assert::IsTrue(artifact.MaximumNumLayersStabilityXCheck() == true);
			Assert::IsTrue(artifact.MaximumNumLayersStabilityYCheck() == true);
			Assert::IsTrue(artifact.MinimumSteelShimThicknessServiceCheck() == false);
			Assert::IsTrue(artifact.MinimumSteelShimThicknessFatigueCheck() == false);
			Assert::IsTrue(artifact.MinimumSteelShimThicknessAbsoluteCheck() == false);
			Assert::IsTrue(artifact.MaximumCompressiveStrainCheck() == true);
			Assert::IsTrue(artifact.ShearDeformationCheck() == false);
			Assert::IsTrue(artifact.StaticAxialPrimaryShearStrainCheck() == true);
			Assert::IsTrue(artifact.StaticAxialSecondaryShearStrainCheck() == true);
			Assert::IsTrue(artifact.PrimaryShearStrainComboSumCheck() == false);
			Assert::IsTrue(artifact.SecondaryShearStrainComboSumCheck() == false);
			Assert::IsTrue(criteria.CheckApplicabilityTotalStressStabilityX() == true);
			Assert::IsTrue(criteria.CheckApplicabilityTotalStressStabilityY() == true);
			Assert::IsTrue(artifact.StabilityXDirectionCheck() == true);
			Assert::IsTrue(artifact.StabilityYDirectionCheck() == true);
			Assert::IsTrue(artifact.RestraintSystemRequirementCheck() == false);
			Assert::IsTrue(artifact.HydrostaticStressCheck() == false);
			Assert::IsTrue(artifact.HorizontalForceCheck() == false);

		}


		TEST_METHOD(TestAssymNLayRotation)
		{
			Bearing brg;
			BearingLoads brg_loads;
			BearingCalculator brg_calc;
			BearingDesignCriteria criteria;

			criteria.bMinimumTotalBearingHeight = true;
			criteria.bRequiredBearingEdgeToGirderEdgeDistance = true;
			criteria.bMaximumBearingEdgeToGirderEdgeDistance = true;
			criteria.bMinimumBearingEdgeToGirderEdgeDistance = true;
			criteria.bMinimumTotalBearingHeight = true;
			criteria.bMaximumTotalLoad = true;

			brg.SetShearModulusMinimum(WBFL::Units::ConvertToSysUnits(140, WBFL::Units::Measure::PSI));
			brg.SetShearModulusMaximum(WBFL::Units::ConvertToSysUnits(190, WBFL::Units::Measure::PSI));
			brg.SetYieldStrength(WBFL::Units::ConvertToSysUnits(36, WBFL::Units::Measure::KSI));
			brg.SetFatigueThreshold(WBFL::Units::ConvertToSysUnits(24, WBFL::Units::Measure::KSI));
			brg.SetCoverThickness(WBFL::Units::ConvertToSysUnits(0.25, WBFL::Units::Measure::Inch));
			brg.SetLength(WBFL::Units::ConvertToSysUnits(11, WBFL::Units::Measure::Inch));
			brg.SetWidth(WBFL::Units::ConvertToSysUnits(27, WBFL::Units::Measure::Inch));
			brg.SetIntermediateLayerThickness(WBFL::Units::ConvertToSysUnits(0.5, WBFL::Units::Measure::Inch));
			brg.SetNumIntLayers(4);
			brg.SetSteelShimThickness(WBFL::Units::ConvertToSysUnits(0.0005, WBFL::Units::Measure::Inch));
			brg_loads.SetStaticRotation(0.014);
			brg_loads.SetCyclicRotation(0.005);
			brg_loads.SetRotationX(0.014);
			brg_loads.SetRotationY(0.005);
			brg_loads.SetShearDeformation(WBFL::Units::ConvertToSysUnits(0.47, WBFL::Units::Measure::Inch));
			brg_loads.SetDeadLoad(WBFL::Units::ConvertToSysUnits(86, WBFL::Units::Measure::Kip));
			brg_loads.SetLiveLoad(WBFL::Units::ConvertToSysUnits(47, WBFL::Units::Measure::Kip));
			brg_loads.SetFixedTranslationX(true);
			brg_loads.SetFixedTranslationY(false);

			brg.SetBearingToGirderFlangeDistance(WBFL::Units::ConvertToSysUnits(1.0, WBFL::Units::Measure::Inch));
			criteria.SetBearing(brg, brg_loads);
			criteria.SetSpecification(WBFL::LRFD::BDSManager::Edition::TenthEdition2024);

			const auto& artifact =
				brg_calc.CheckBearing(brg, brg_loads, criteria);


			Assert::IsTrue(IsEqual(criteria.GetMinimumAllowableNumLayersRotationX(), 10.2, 0.1));
			Assert::IsTrue(IsEqual(criteria.GetMinimumAllowableNumLayersRotationY(), 23.2, 0.1));
			Assert::IsFalse(artifact.MinimumNumLayersRotationXCheck());
			Assert::IsFalse(artifact.MinimumNumLayersRotationYCheck());

		};

      // A 9 x 24 in bearing with 5 in of elastomer. Method A uses the average shear modulus and Method B the minimum one,
      // so with the usual range of 0.080 to 0.175 ksi they are on different sides of the suggested limit of 0.125 in (LRFD 14.7.5.3.6).
      static void CreateFlexibleBearing(Bearing& brg, BearingLoads& loads)
      {
         using namespace WBFL::Units;
         brg.SetLength(ConvertToSysUnits(9, Measure::Inch));
         brg.SetWidth(ConvertToSysUnits(24, Measure::Inch));
         brg.SetIntermediateLayerThickness(ConvertToSysUnits(0.5, Measure::Inch));
         brg.SetNumIntLayers(9);
         brg.SetCoverThickness(ConvertToSysUnits(0.25, Measure::Inch));
         brg.SetSteelShimThickness(ConvertToSysUnits(0.0747, Measure::Inch));
         brg.SetShearModulusMinimum(ConvertToSysUnits(0.080, Measure::KSI));
         brg.SetShearModulusMaximum(ConvertToSysUnits(0.175, Measure::KSI));
         brg.SetYieldStrength(ConvertToSysUnits(36, Measure::KSI));
         brg.SetFatigueThreshold(ConvertToSysUnits(24, Measure::KSI));
         loads.SetDeadLoad(ConvertToSysUnits(100, Measure::Kip));
         loads.SetLiveLoad(ConvertToSysUnits(100, Measure::Kip));
      }

      // The checks used 0.125 in, whatever the limit of the project was
      TEST_METHOD(LiveLoadDeflection_LimitOfTheProject)
      {
         Bearing brg;
         BearingLoads loads;
         CreateFlexibleBearing(brg, loads);
         const auto spec = WBFL::LRFD::BDSManager::Edition::TenthEdition2024;

         // the deflections are 0.088 in and 0.141 in
         auto check = [&](Float64 limit, bool bMethodA, bool bMethodB)
         {
            BearingProjectCriteria project;
            project.MaximumLiveLoadDeflection = WBFL::Units::ConvertToSysUnits(limit, WBFL::Units::Measure::Inch);
            const auto artifact = BearingCalculator().CheckBearing(brg, loads, BearingDesignCriteria(brg, loads, spec, project));
            Assert::AreEqual(bMethodA, artifact.MaximumLiveLoadDeflectionMethodACheck());
            Assert::AreEqual(bMethodB, artifact.MaximumLiveLoadDeflectionMethodBCheck());
         };
         check(0.0625, false, false);
         check(0.125, true, false);
         check(0.1875, true, true);
      }

      TEST_METHOD(LiveLoadDeflection_SelectedMethod)
      {
         Bearing brg;
         BearingLoads loads;
         CreateFlexibleBearing(brg, loads);
         const auto spec = WBFL::LRFD::BDSManager::Edition::TenthEdition2024;

         // S = 216/(2*0.5*(9 + 24)) = 6.545, d = P*hrt/(A*4.8*G*S^2)
         const Float64 inch = WBFL::Units::ConvertToSysUnits(1.0, WBFL::Units::Measure::Inch);
         const Float64 a = BearingCalculator().GetInstantaneousLiveLoadDeflection(brg, loads, spec, BearingAnalysisMethod::MethodA);
         const Float64 b = BearingCalculator().GetInstantaneousLiveLoadDeflection(brg, loads, spec, BearingAnalysisMethod::MethodB);
         Assert::AreEqual(0.08828, a / inch, 0.00001);
         Assert::AreEqual(0.14070, b / inch, 0.00001);

         const BearingProjectCriteria project;
         Assert::IsFalse(project.IsLiveLoadDeflectionExceeded(a));
         Assert::IsTrue(project.IsLiveLoadDeflectionExceeded(b));
         Assert::IsFalse(project.IsLiveLoadDeflectionExceeded(project.MaximumLiveLoadDeflection));
      }

      TEST_METHOD(TotalLoad_LimitIsOptional)
      {
         BearingProjectCriteria project;
         project.MaximumTotalLoad = 1000;
         project.bMaximumTotalLoad = false;
         Assert::IsFalse(project.IsTotalLoadExceeded(1001));
         project.bMaximumTotalLoad = true;
         Assert::IsTrue(project.IsTotalLoadExceeded(1001));
         Assert::IsFalse(project.IsTotalLoadExceeded(1000));
      }

		//TO DO: add stability failure when applicable

        
    };
}
