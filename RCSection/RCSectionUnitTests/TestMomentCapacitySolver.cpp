#include "pch.h"
#include "CppUnitTest.h"
#include <GeomModel/GeomModel.h>
#include <algorithm>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using namespace WBFL::RCSection;

namespace RCSectionUnitTests
{
	TEST_CLASS(TestMomentCapacitySolver)
	{
	public:
		
      TEST_METHOD(Test1)
      {
         // base units of kip and ksi
         WBFL::Units::AutoSystem au;
         WBFL::Units::System::SetSystemUnits(WBFL::Units::Measure::_12KSlug, WBFL::Units::Measure::Inch, WBFL::Units::Measure::Second, WBFL::Units::Measure::Fahrenheit, WBFL::Units::Measure::Degree);

         std::shared_ptr<GeneralSection> section(std::make_shared<GeneralSection>());

         //
         // materials
         //

         // concrete
         std::shared_ptr<WBFL::Materials::UnconfinedConcreteModel> concrete(std::make_shared<WBFL::Materials::UnconfinedConcreteModel>(_T("Concrete"), 4.0));

         // rebar
         std::shared_ptr<WBFL::Materials::RebarModel> rebar(std::make_shared<WBFL::Materials::RebarModel>(_T("Rebar"), 60.0, 29000.0, 0.11));

         //
         // shapes
         //

         // main beam
         Float64 H = WBFL::Units::ConvertToSysUnits(4, WBFL::Units::Measure::Feet);
         Float64 W = WBFL::Units::ConvertToSysUnits(2, WBFL::Units::Measure::Feet);
         WBFL::Geometry::Rectangle beam;
         beam.SetHeight(H);
         beam.SetWidth(W);

         // #10 rebar
         Float64 Ab = 1.27;
         WBFL::Geometry::GenericShape bar1(Ab, WBFL::Geometry::Point2d((W / 2 - 2), (H / 2 - 2)));
         WBFL::Geometry::GenericShape bar2(Ab, WBFL::Geometry::Point2d(-(W / 2 - 2), (H / 2 - 2)));
         WBFL::Geometry::GenericShape bar3(Ab, WBFL::Geometry::Point2d(-(W / 2 - 2), -(H / 2 - 2)));
         WBFL::Geometry::GenericShape bar4(Ab, WBFL::Geometry::Point2d((W / 2 - 2), -(H / 2 - 2)));

         section->AddShape(_T("Beam"), beam, concrete, nullptr, nullptr, 1.0, true);
         section->AddShape(_T("Bar 1"), bar1, rebar, nullptr, nullptr, 1.0);
         section->AddShape(_T("Bar 2"), bar2, rebar, nullptr, nullptr, 1.0);
         section->AddShape(_T("Bar 3"), bar3, rebar, nullptr, nullptr, 1.0);
         section->AddShape(_T("Bar 4"), bar4, rebar, nullptr, nullptr, 1.0);

         MomentCapacitySolver solver;
         solver.SetSlices(10);
         solver.SetTolerance(0.001);
         solver.SetSection(section);

         auto solution = solver.Solve(0.00, 0.00, -0.003, 0.0, MomentCapacitySolver::SolutionMethod::FixedCompressionStrain);

         Float64 Fz = solution->GetFz();
         Float64 Mx = solution->GetMx();
         Float64 My = solution->GetMy();

         Assert::IsTrue(IsZero(Fz, 0.001));
         Assert::IsTrue(IsClose(Mx, -6875.3302));
         Assert::IsTrue(IsZero(My));

         Float64 c = solution->GetDepthToNeutralAxis();
         Assert::IsTrue(IsClose(c, 2.0431232));

         Float64 dc = solution->GetDepthToCompressionResultant();
         Assert::IsTrue(IsClose(dc, 0.88628979));

         Float64 de = solution->GetDepthToTensionResultant();
         Assert::IsTrue(IsClose(de, 46));

         Float64 moment_arm = solution->GetMomentArm();
         Assert::IsTrue(IsEqual(moment_arm, de - dc));

         Float64 k = solution->GetCurvature();
         Assert::IsTrue(IsClose(k, 0.0014683402));

         auto incrementalStrainPlane = solution->GetIncrementalStrainPlane();

         Float64 ec = incrementalStrainPlane.GetZ(0.00, H / 2);
         Assert::IsTrue(IsEqual(ec, -0.003));

         solution = solver.Solve(0.00, M_PI, -0.003, 0.0, MomentCapacitySolver::SolutionMethod::FixedCompressionStrain); //compression bottom, use angle = M_PI

         Fz = solution->GetFz();
         Mx = solution->GetMx();
         My = solution->GetMy();
         incrementalStrainPlane = solution->GetIncrementalStrainPlane();

         Assert::IsTrue(IsZero(Fz, 0.001));
         Assert::IsTrue(IsClose(Mx, 6875.3302));
         Assert::IsTrue(IsZero(My));

         c = solution->GetDepthToNeutralAxis();
         Assert::IsTrue(IsClose(c, 2.0431232));

         dc = solution->GetDepthToCompressionResultant();
         Assert::IsTrue(IsClose(dc, 0.88628979));

         de = solution->GetDepthToTensionResultant();
         Assert::IsTrue(IsClose(de, 46));

         moment_arm = solution->GetMomentArm();
         Assert::IsTrue(IsEqual(moment_arm, de - dc));

         k = solution->GetCurvature();
         Assert::IsTrue(IsClose(k, -0.0014683402));

         ec = incrementalStrainPlane.GetZ(0.00, -H / 2);
         Assert::IsTrue(IsEqual(ec, -0.003));

         solution = solver.Solve(0.00, PI_OVER_2, -0.003, 0.0, MomentCapacitySolver::SolutionMethod::FixedCompressionStrain); //compression left, use angle = PI_OVER_2

         Fz = solution->GetFz();
         Mx = solution->GetMx();
         My = solution->GetMy();
         incrementalStrainPlane = solution->GetIncrementalStrainPlane();

         Assert::IsTrue(IsZero(Fz, 0.001));
         Assert::IsTrue(IsZero(Mx));
         Assert::IsTrue(IsClose(My, -3349.1948));

         c = solution->GetDepthToNeutralAxis();
         Assert::IsTrue(IsClose(c, 1.5270661));

         dc = solution->GetDepthToCompressionResultant();
         Assert::IsTrue(IsClose(dc, 0.63613558));

         de = solution->GetDepthToTensionResultant();
         Assert::IsTrue(IsClose(de, 15.801989));

         moment_arm = solution->GetMomentArm();
         Assert::IsTrue(IsEqual(moment_arm, de - dc));

         k = solution->GetCurvature();
         Assert::IsTrue(IsClose(k, 0.0019645515));

         ec = incrementalStrainPlane.GetZ(-W / 2, 0.00);
         Assert::IsTrue(IsEqual(ec, -0.003));

         solution = solver.Solve(0.00, 3 * PI_OVER_2, -0.003, 0.0, MomentCapacitySolver::SolutionMethod::FixedCompressionStrain); //compression left, use angle = 3*PI_OVER_2

         Fz = solution->GetFz();
         Mx = solution->GetMx();
         My = solution->GetMy();
         incrementalStrainPlane = solution->GetIncrementalStrainPlane();

         Assert::IsTrue(IsZero(Fz, 0.001));
         Assert::IsTrue(IsZero(Mx));
         Assert::IsTrue(IsClose(My, 3349.1948));

         c = solution->GetDepthToNeutralAxis();
         Assert::IsTrue(IsClose(c, 1.5270661));

         dc = solution->GetDepthToCompressionResultant();
         Assert::IsTrue(IsClose(dc, 0.63613558));

         de = solution->GetDepthToTensionResultant();
         Assert::IsTrue(IsClose(de, 15.801989));

         moment_arm = solution->GetMomentArm();
         Assert::IsTrue(IsEqual(moment_arm, de - dc));

         k = solution->GetCurvature();
         Assert::IsTrue(IsClose(k, -0.0019645515));

         ec = incrementalStrainPlane.GetZ(W / 2, 0.00);
         Assert::IsTrue(IsEqual(ec, -0.003));

         // make bar3 and bar4 be unbonded for 5 ft
         Float64 Le = WBFL::Units::ConvertToSysUnits(5.0, WBFL::Units::Measure::Feet);

         section->SetElongationLength(3, Le);
         section->SetElongationLength(4, Le);

         solution = solver.Solve(0.00, M_PI, -0.003, 0.0, MomentCapacitySolver::SolutionMethod::FixedCompressionStrain); // compression bottom, use angle = M_PI

         Fz = solution->GetFz();
         Mx = solution->GetMx();
         My = solution->GetMy();
         incrementalStrainPlane = solution->GetIncrementalStrainPlane();

         Assert::IsTrue(IsZero(Fz, 0.001));
         Assert::IsTrue(IsClose(Mx, 6876.5496));
         Assert::IsTrue(IsZero(My));

         c = solution->GetDepthToNeutralAxis();
         Assert::IsTrue(IsClose(c, 2.1050865));

         dc = solution->GetDepthToCompressionResultant();
         Assert::IsTrue(IsClose(dc, 0.8782948));

         de = solution->GetDepthToTensionResultant();
         Assert::IsTrue(IsClose(de, 46));

         moment_arm = solution->GetMomentArm();
         Assert::IsTrue(IsEqual(moment_arm, de - dc));

         k = solution->GetCurvature();
         Assert::IsTrue(IsClose(k, -0.0014251196));

         ec = incrementalStrainPlane.GetZ(0.00, -H / 2);
         Assert::IsTrue(IsEqual(ec, -0.003));
      }

      TEST_METHOD(Test2)
      {
         // base units of kip and ksi
         WBFL::Units::AutoSystem au;
         WBFL::Units::System::SetSystemUnits(WBFL::Units::Measure::_12KSlug, WBFL::Units::Measure::Inch, WBFL::Units::Measure::Second, WBFL::Units::Measure::Fahrenheit, WBFL::Units::Measure::Degree);

         std::shared_ptr<GeneralSection> section(std::make_shared<GeneralSection>());

         //
         // materials
         //

         // concrete
         std::shared_ptr<WBFL::Materials::UHPCModel> concrete(std::make_shared<WBFL::Materials::UHPCModel>(_T("UHPC")));
         concrete->SetFc(22.0);
         concrete->SetCompressiveStrainLimit(-0.0035);
         concrete->SetFtcr(1.2);
         concrete->SetFtloc(1.2);
         concrete->Set_etloc(0.0045);

         // rebar
         std::shared_ptr<WBFL::Materials::RebarModel> rebar(std::make_shared<WBFL::Materials::RebarModel>(_T("Rebar"), 60.0, 29000.0, 0.11));

         //
         // shapes
         //

         // main beam
         Float64 H = WBFL::Units::ConvertToSysUnits(4, WBFL::Units::Measure::Feet);
         Float64 W = WBFL::Units::ConvertToSysUnits(2, WBFL::Units::Measure::Feet);
         WBFL::Geometry::Rectangle beam;
         beam.SetHeight(H);
         beam.SetWidth(W);

         // #10 rebar
         Float64 Ab = 1.27;
         WBFL::Geometry::GenericShape bar1(Ab, WBFL::Geometry::Point2d((W / 2 - 2), (H / 2 - 2)));
         WBFL::Geometry::GenericShape bar2(Ab, WBFL::Geometry::Point2d(-(W / 2 - 2), (H / 2 - 2)));
         WBFL::Geometry::GenericShape bar3(Ab, WBFL::Geometry::Point2d(-(W / 2 - 2), -(H / 2 - 2)));
         WBFL::Geometry::GenericShape bar4(Ab, WBFL::Geometry::Point2d((W / 2 - 2), -(H / 2 - 2)));

         section->AddShape(_T("Beam"), beam, concrete, nullptr, nullptr, 1.0, true);
         section->AddShape(_T("Bar 1"), bar1, rebar, nullptr, nullptr, 1.0);
         section->AddShape(_T("Bar 2"), bar2, rebar, nullptr, nullptr, 1.0);
         section->AddShape(_T("Bar 3"), bar3, rebar, nullptr, nullptr, 1.0);
         section->AddShape(_T("Bar 4"), bar4, rebar, nullptr, nullptr, 1.0);

         MomentCapacitySolver solver;
         solver.SetSlices(10);
         solver.SetTolerance(0.001);
         solver.SetSection(section);

         // Use strain compatibility analysis to determine moment capacity at the onset of the crack localization strain
         auto solution = solver.Solve(0.00, 0.00, 0.0045, 0.0, MomentCapacitySolver::SolutionMethod::FixedTensionStrain); // compression top, use angle = 0
         Assert::IsTrue(solution->GetGeneralSectionSolution()->ExceededStrainLimits() == false);

         Float64 Fz = solution->GetFz();
         Float64 Mx = solution->GetMx();
         Float64 My = solution->GetMy();

         Assert::IsTrue(IsZero(Fz, 0.001));
         Assert::IsTrue(IsClose(Mx, -34170.219));
         Assert::IsTrue(IsZero(My));

         auto incrementalStrainPlane = solution->GetIncrementalStrainPlane();

         Float64 ec = incrementalStrainPlane.GetZ(0.00, -H / 2);
         Assert::IsTrue(IsEqual(ec, 0.0045));

         // compute curvature
         Float64 k = ec / (H / 2);
         Assert::IsTrue(IsEqual(k, 0.0045 / (H / 2)));


         // Solve again but this time set the strain at the bottom
         solution = solver.Solve(0.00, 0.00, 0.0045, -H / 2, MomentCapacitySolver::SolutionMethod::FixedStrain); // compression top, use angle = 0
         Assert::IsTrue(solution->GetGeneralSectionSolution()->ExceededStrainLimits() == false);

         Fz = solution->GetFz();
         Mx = solution->GetMx();
         My = solution->GetMy();
         incrementalStrainPlane = solution->GetIncrementalStrainPlane();

         Assert::IsTrue(IsZero(Fz, 0.001));
         Assert::IsTrue(IsClose(Mx, -34170.219));
         Assert::IsTrue(IsZero(My));

         ec = incrementalStrainPlane.GetZ(0.00, -H / 2);
         Assert::IsTrue(IsEqual(ec, 0.0045));

         // compute curvature
         k = ec / (H / 2);
         Assert::IsTrue(IsEqual(k, 0.0045 / (H / 2)));

         // Solve for concrete crushing
         // this example will have tension strains the rebar that exceed the fracture limit)
         solution = solver.Solve(0.00, 0.0, -0.0035, 0.0, MomentCapacitySolver::SolutionMethod::FixedCompressionStrain); // compression top, use angle = 0
         Assert::IsTrue(solution->GetGeneralSectionSolution()->ExceededStrainLimits() == true);

         Fz = solution->GetFz();
         Mx = solution->GetMx();
         My = solution->GetMy();
         incrementalStrainPlane = solution->GetIncrementalStrainPlane();

         Assert::IsTrue(IsZero(Fz, 0.001));
         Assert::IsTrue(IsClose(Mx, -7254.4659));
         Assert::IsTrue(IsZero(My));

         ec = incrementalStrainPlane.GetZ(0.00, H / 2);
         Assert::IsTrue(IsEqual(ec, -0.0035));

         // compute curvature
         k = ec / (H / 2);
         Assert::IsTrue(IsEqual(k, -0.0035 / (H / 2)));

         // Solve again but this time set the strain at the top
         // this example will have tension strains the rebar that exceed the fracture limit)
         solution = solver.Solve(0.00, 0.0, -0.0035, H / 2, MomentCapacitySolver::SolutionMethod::FixedStrain); // compression top, use angle = 0
         Assert::IsTrue(solution->GetGeneralSectionSolution()->ExceededStrainLimits() == true);

         Fz = solution->GetFz();
         Mx = solution->GetMx();
         My = solution->GetMy();
         incrementalStrainPlane = solution->GetIncrementalStrainPlane();

         Assert::IsTrue(IsZero(Fz, 0.001));
         Assert::IsTrue(IsClose(Mx, -7253.4864)); // the axial force tolerance of the solver allows this much
         Assert::IsTrue(IsZero(My));

         ec = incrementalStrainPlane.GetZ(0.00, H / 2);
         Assert::IsTrue(IsEqual(ec, -0.0035));

         // compute curvature
         k = ec / (H / 2);
         Assert::IsTrue(IsEqual(k, -0.0035 / (H / 2)));
      }

      TEST_METHOD(Test3)
      {
         // Source: Design Example of a UHPC Girder Bridge with a Conventional Concrete Deck (Graybeal, et.al.)
         // Presented April 5, 2021 to AASHTO T-10
         WBFL::Units::AutoSystem au;
         WBFL::Units::System::SetSystemUnits(WBFL::Units::Measure::_12KSlug, WBFL::Units::Measure::Inch, WBFL::Units::Measure::Second, WBFL::Units::Measure::Fahrenheit, WBFL::Units::Measure::Degree);

         WBFL::Geometry::NUBeam beam;
         beam.SetD1(3.8125);
         beam.SetD2(1.6875);
         beam.SetD3(35.5);
         beam.SetD4(5.5);
         beam.SetD5(7.5);
         beam.SetR1(8);
         beam.SetR2(8);
         beam.SetR3(0);
         beam.SetR4(2);
         beam.SetT(3.5/*6.5*/);
         beam.SetW1(21/*34*/);
         beam.SetW2(27/*30*/);
         beam.SetC1(0/*0.75*/);

         Float64 h = beam.GetHeight();

         // put top center of beam at (0,0)
         beam.SetLocatorPoint(WBFL::Geometry::Shape::LocatorPoint::TopCenter, WBFL::Geometry::Point2d(0, 0));

         // haunch
         WBFL::Geometry::Rectangle haunch;
         haunch.SetHeight(1.5);
         haunch.SetWidth(21);
         haunch.SetLocatorPoint(WBFL::Geometry::Shape::LocatorPoint::BottomCenter, beam.GetLocatorPoint(WBFL::Geometry::Shape::LocatorPoint::TopCenter));

         // deck
         WBFL::Geometry::Rectangle deck;
         deck.SetHeight(8.5);
         deck.SetWidth(108);
         deck.SetLocatorPoint(WBFL::Geometry::Shape::LocatorPoint::BottomCenter, haunch.GetLocatorPoint(WBFL::Geometry::Shape::LocatorPoint::TopCenter));

         Float64 H = h + haunch.GetHeight() + deck.GetHeight();

         // strands
         WBFL::Geometry::GenericShape layer1(13 * 0.294, WBFL::Geometry::Point2d(0.0, -h + 2)); // 54" down from top + up 2" per layer to the center of layer
         WBFL::Geometry::GenericShape layer2(13 * 0.294, WBFL::Geometry::Point2d(0.0, -h + 4)); // 54" down from top + up 2" per layer to the center of layer
         WBFL::Geometry::GenericShape layer3(13 * 0.294, WBFL::Geometry::Point2d(0.0, -h + 6)); // 54" down from top + up 2" per layer to the center of layer
         WBFL::Geometry::GenericShape layer4(9 * 0.294, WBFL::Geometry::Point2d(0.0, -h + 8)); // 54" down from top + up 2" per layer to the center of layer
         WBFL::Geometry::GenericShape layer5(5 * 0.294, WBFL::Geometry::Point2d(0.0, -h + 10)); // 54" down from top + up 2" per layer to the center of layer
         WBFL::Geometry::GenericShape layer6(1 * 0.294, WBFL::Geometry::Point2d(0.0, -h + 12)); // 54" down from top + up 2" per layer to the center of layer

         // materials

         // deck
         std::shared_ptr<WBFL::Materials::UnconfinedConcreteModel> deck_concrete(std::make_shared<WBFL::Materials::UnconfinedConcreteModel>(_T("Deck"), 4.0));

         // girder
         std::shared_ptr<WBFL::Materials::UHPCModel> girder_concrete(std::make_shared<WBFL::Materials::UHPCModel>(_T("Girder")));
         girder_concrete->SetFc(22.0);
         girder_concrete->SetCompressiveStrainLimit(-0.0035);
         girder_concrete->SetFtcr(1.2);
         girder_concrete->SetFtloc(1.2);
         girder_concrete->Set_etloc(0.0045);

         // strand
         std::shared_ptr<WBFL::Materials::PSPowerFormulaModel> strand(std::make_shared<WBFL::Materials::PSPowerFormulaModel>(_T("Strand")));
         strand->SetStrandGrade(WBFL::Materials::StrandGrade::Grade270);

         Float64 ei = 166.2 / 28500; // fps = 166.2 ksi at Service III
         std::shared_ptr<WBFL::Geometry::Plane3d> initialStrain(std::make_shared<WBFL::Geometry::Plane3d>(ei));

         std::shared_ptr<GeneralSection> section(std::make_shared<GeneralSection>());
         section->AddShape(_T("Deck"), deck, deck_concrete, nullptr, nullptr, 1.0);
         section->AddShape(_T("Haunch"), haunch, deck_concrete, nullptr, nullptr, 1.0);
         section->AddShape(_T("Girder"), beam, girder_concrete, nullptr, nullptr, 1.0, true);
         section->AddShape(_T("Strand Layer 1"), layer1, strand, nullptr, initialStrain, 1.0);
         section->AddShape(_T("Strand Layer 2"), layer2, strand, nullptr, initialStrain, 1.0);
         section->AddShape(_T("Strand Layer 3"), layer3, strand, nullptr, initialStrain, 1.0);
         section->AddShape(_T("Strand Layer 4"), layer4, strand, nullptr, initialStrain, 1.0);
         section->AddShape(_T("Strand Layer 5"), layer5, strand, nullptr, initialStrain, 1.0);
         section->AddShape(_T("Strand Layer 6"), layer6, strand, nullptr, initialStrain, 1.0);

         MomentCapacitySolver solver;
         solver.SetSlices(50);
         solver.SetTolerance(0.0001);
         solver.SetSection(section);

         // Compute nominal capacity when the stress in the bottom layer of reinforcement is equal to 0.80fy
         // Msl and Ysl
         Float64 fu = 270;
         Float64 fy = 0.9 * fu;
         Float64 esl = 0.8 * fy / 27931;// 28500;
         Float64 Y = layer1.GetLocatorPoint(WBFL::Geometry::Shape::LocatorPoint::CenterCenter).Y();

         auto solution = solver.Solve(0.00, 0.00, esl - ei, Y, MomentCapacitySolver::SolutionMethod::FixedStrain);
         Assert::IsTrue(solution->GetGeneralSectionSolution()->ExceededStrainLimits() == false);
         //std::cout << "Nominal moment when stress in bottom layer of strand is equal to 0.80fy, Msl" << std::endl;
         //UnitTest::DumpSolution(section,solution);

         Float64 Fz, Mx, My;
         Fz = solution->GetFz();
         Mx = solution->GetMx();
         My = solution->GetMy();
         auto incrementalStrainPlane = solution->GetIncrementalStrainPlane();

         Assert::IsTrue(IsZero(Fz, 0.001));
         Assert::IsTrue(IsClose(Mx, -181113.15));
         Assert::IsTrue(IsZero(My));
         Float64 Msl = -Mx;

         Float64 ec = incrementalStrainPlane.GetZ(0.00, Y);
         Assert::IsTrue(IsEqual(ec, esl - ei));

         Float64 c = solution->GetDepthToNeutralAxis(); // location of neutral axis below top of girder
         Assert::IsTrue(IsClose(c, 30.889571)); // 30.7" from top of girder from FHWA example slides

         Float64 Ysl = solution->GetCurvature();
         Assert::IsTrue(IsClose(Ysl, 3.6271748e-05)); // 0.0000545 from FHWA example slides

         // Nominal moment capacity at crack localization, Ml and Yl
         solution = solver.Solve(0.00, 0.00, 0.0045, 0.0, MomentCapacitySolver::SolutionMethod::FixedTensionStrain);
         Assert::IsTrue(solution->GetGeneralSectionSolution()->ExceededStrainLimits() == false);
         //std::cout << "Nominal moment at crack localization, Ml" << std::endl;
         //UnitTest::DumpSolution(section,solution);

         Fz = solution->GetFz();
         Mx = solution->GetMx();
         My = solution->GetMy();
         incrementalStrainPlane = solution->GetIncrementalStrainPlane();

         Assert::IsTrue(IsZero(Fz, 0.001));
         Assert::IsTrue(IsClose(Mx, -225570));
         Assert::IsTrue(IsZero(My));
         Float64 Ml = -Mx;

         ec = incrementalStrainPlane.GetZ(0.00, -h);
         Assert::IsTrue(IsEqual(ec, 0.0045));

         c = solution->GetDepthToNeutralAxis(); // location of neutral axis below top of girder
         Assert::IsTrue(IsClose(c, 20.38385)); // 25.5-10" = 15.5" from top of girder from FHWA example slides

         Float64 Yl = solution->GetCurvature();
         Assert::IsTrue(IsClose(Yl, 0.00010317279)); // 0.0001167 from FHWA example slides

         // Nominal moment capacity at compression strain limit in UHPC section, Mc, Yc
         // fixed strain at top of girder (not top of section/top of deck)
         solution = solver.Solve(0.00, 0.00, -0.0035, 0.0, MomentCapacitySolver::SolutionMethod::FixedStrain);  // strain in deck concrete exceeds crushing limit of -0.003
         Assert::IsTrue(solution->GetGeneralSectionSolution()->ExceededStrainLimits() == true);
         //std::cout << "Nominal moment at compression strain limit in UHPC section, Mc" << std::endl;
         //UnitTest::DumpSolution(section,solution);

         Fz = solution->GetFz();
         Mx = solution->GetMx();
         My = solution->GetMy();
         incrementalStrainPlane = solution->GetIncrementalStrainPlane();

         Assert::IsTrue(IsZero(Fz, 0.001));
         Assert::IsTrue(IsClose(Mx, -223619.66));
         Assert::IsTrue(IsZero(My));
         Float64 Mc = -Mx;

         ec = incrementalStrainPlane.GetZ(0.00, 10.0); // strain at top of deck
         Assert::IsTrue(IsClose(ec, -0.010025258));

         ec = incrementalStrainPlane.GetZ(0.00, -h); // strain at bottom of beam
         Assert::IsTrue(IsClose(ec, 0.031736392));

         ec = incrementalStrainPlane.GetZ(0.00, 0.00);
         Assert::IsTrue(IsEqual(ec, -0.0035)); // strain at top of girder

         c = solution->GetDepthToNeutralAxis(); // location of neutral axis
         Assert::IsTrue(IsClose(c, 15.363773));

         Float64 Yc = solution->GetCurvature();
         Assert::IsTrue(IsClose(Yc, 0.00065252578));

         // Nominal moment capacity at compression strain limit in deck, Md, Yd
         solution = solver.Solve(0.00, 0.00, -0.003, 0.0, MomentCapacitySolver::SolutionMethod::FixedCompressionStrain); // exceeds tensile capacity of UHPC
         Assert::IsTrue(solution->GetGeneralSectionSolution()->ExceededStrainLimits() == false);
         //std::cout << "Nominal moment at compression strain limit in deck, Md" << std::endl;
         //UnitTest::DumpSolution(section,solution);

         Fz = solution->GetFz();
         Mx = solution->GetMx();
         My = solution->GetMy();
         incrementalStrainPlane = solution->GetIncrementalStrainPlane();

         Assert::IsTrue(IsZero(Fz, 0.001));
         Assert::IsTrue(IsClose(Mx, -217431.19));
         Assert::IsTrue(IsZero(My));
         Float64 Md = -Mx;

         ec = incrementalStrainPlane.GetZ(0.00, haunch.GetHeight() + deck.GetHeight()); // top of deck
         Assert::IsTrue(IsEqual(ec, -0.003));

         c = solution->GetDepthToNeutralAxis(); // location of neutral axis
         Assert::IsTrue(IsClose(c, 17.188718));

         Float64 Yd = solution->GetCurvature();
         Assert::IsTrue(IsClose(Yd, 0.00017453308));

         // Nominal moment capacity at maximum usable strain of reinforcement, Mt, Yt
         solution = solver.Solve(0.00, 0.00, 0.035 - ei, Y, MomentCapacitySolver::SolutionMethod::FixedStrain); // strain exceeds crushing strain of UHPC
         Assert::IsTrue(solution->GetGeneralSectionSolution()->ExceededStrainLimits() == true);
         //std::cout << "Nominal moment at maximum usable strain in reinforcement, Mt" << std::endl;
         //UnitTest::DumpSolution(section,solution);

         Fz = solution->GetFz();
         Mx = solution->GetMx();
         My = solution->GetMy();
         incrementalStrainPlane = solution->GetIncrementalStrainPlane();

         Assert::IsTrue(IsZero(Fz, 0.001));
         Assert::IsTrue(IsClose(Mx, -223613.27));
         Assert::IsTrue(IsZero(My));
         Float64 Mt = -Mx;

         ec = incrementalStrainPlane.GetZ(0.00, Y); // strain in extreme layer of rebar
         Assert::IsTrue(IsEqual(ec, 0.035 - ei));

         c = solution->GetDepthToNeutralAxis(); // location of neutral axis
         Assert::IsTrue(IsClose(c, 15.457912));

         Float64 Yt = solution->GetCurvature();
         Assert::IsTrue(IsClose(Yt, 0.00062671063));

         // Ductility ratio
         IndexType i = MinIndex(fabs(Yl), fabs(Yc), fabs(Yd), fabs(Yt)); // want least curvature
         Float64 Mn = (i == 0 ? Ml : i == 1 ? Mc : i == 2 ? Md : Mt);
         Float64 Yn = (i == 0 ? Yl : i == 1 ? Yc : i == 2 ? Yd : Yt);
         Float64 mu = Yn / Ysl;
         Assert::IsTrue(IsClose(mu, 2.8444395));

         Float64 phi = 0.75 + 0.15 * (mu - 1.0) / (3.0 - 1.0);
         phi = std::clamp(phi, 0.75, 0.90);
         Assert::IsTrue(IsClose(phi, 0.88833296));
         //Float64 Mr = phi*Mn;
      }

      TEST_METHOD(Test4)
      {
         // Source: Design Example of a UHPC Girder Bridge with a Conventional Concrete Deck (Graybeal, et.al.)
         // Presented April 5, 2021 to AASHTO T-10
         //
         // This differs from the test above in that it applies initial strains to the concrete

         WBFL::Units::AutoSystem au;
         WBFL::Units::System::SetSystemUnits(WBFL::Units::Measure::_12KSlug, WBFL::Units::Measure::Inch, WBFL::Units::Measure::Second, WBFL::Units::Measure::Fahrenheit, WBFL::Units::Measure::Degree);

         WBFL::Geometry::NUBeam beam;
         beam.SetD1(3.8125);
         beam.SetD2(1.6875);
         beam.SetD3(35.5);
         beam.SetD4(5.5);
         beam.SetD5(7.5);
         beam.SetR1(8);
         beam.SetR2(8);
         beam.SetR3(0);
         beam.SetR4(2);
         beam.SetT(3.5/*6.5*/);
         beam.SetW1(21/*34*/);
         beam.SetW2(27/*30*/);
         beam.SetC1(0/*0.75*/);

         Float64 h = beam.GetHeight();

         // put top center of beam at (0,0)
         beam.SetLocatorPoint(WBFL::Geometry::Shape::LocatorPoint::TopCenter, WBFL::Geometry::Point2d(0, 0));

         // haunch
         WBFL::Geometry::Rectangle haunch;
         haunch.SetHeight(1.5);
         haunch.SetWidth(21);
         haunch.SetLocatorPoint(WBFL::Geometry::Shape::LocatorPoint::BottomCenter, beam.GetLocatorPoint(WBFL::Geometry::Shape::LocatorPoint::TopCenter));

         // deck
         WBFL::Geometry::Rectangle deck;
         deck.SetHeight(8.5);
         deck.SetWidth(108);
         deck.SetLocatorPoint(WBFL::Geometry::Shape::LocatorPoint::BottomCenter, haunch.GetLocatorPoint(WBFL::Geometry::Shape::LocatorPoint::TopCenter));

         Float64 H = h + haunch.GetHeight() + deck.GetHeight();

         // strands
         WBFL::Geometry::GenericShape layer1(13 * 0.294, WBFL::Geometry::Point2d(0.0, -h + 2)); // 54" down from top + up 2" per layer to the center of layer
         WBFL::Geometry::GenericShape layer2(13 * 0.294, WBFL::Geometry::Point2d(0.0, -h + 4)); // 54" down from top + up 2" per layer to the center of layer
         WBFL::Geometry::GenericShape layer3(13 * 0.294, WBFL::Geometry::Point2d(0.0, -h + 6)); // 54" down from top + up 2" per layer to the center of layer
         WBFL::Geometry::GenericShape layer4(9 * 0.294, WBFL::Geometry::Point2d(0.0, -h + 8)); // 54" down from top + up 2" per layer to the center of layer
         WBFL::Geometry::GenericShape layer5(5 * 0.294, WBFL::Geometry::Point2d(0.0, -h + 10)); // 54" down from top + up 2" per layer to the center of layer
         WBFL::Geometry::GenericShape layer6(1 * 0.294, WBFL::Geometry::Point2d(0.0, -h + 12)); // 54" down from top + up 2" per layer to the center of layer

         //
         // materials
         //

         // deck
         std::shared_ptr<WBFL::Materials::UnconfinedConcreteModel> deck_concrete(std::make_shared<WBFL::Materials::UnconfinedConcreteModel>(_T("Deck"), 4.0));

         // girder
         std::shared_ptr<WBFL::Materials::UHPCModel> girder_concrete(std::make_shared<WBFL::Materials::UHPCModel>(_T("Girder")));
         girder_concrete->SetFc(22.0);
         girder_concrete->SetCompressiveStrainLimit(-0.0035);
         girder_concrete->SetFtcr(1.2);
         girder_concrete->SetFtloc(1.2);
         girder_concrete->Set_etloc(0.0045);

         // strand
         std::shared_ptr<WBFL::Materials::PSPowerFormulaModel> strand(std::make_shared<WBFL::Materials::PSPowerFormulaModel>(_T("Strand")));
         strand->SetStrandGrade(WBFL::Materials::StrandGrade::Grade270);

         // Initial Strains
         WBFL::Geometry::Point3d p1, p2, p3; // use three points to define a plane

         // Deck
         // 4 ksi conventional concrete, E = 2500*f'c^0.33 = 3950 ksi
         p1.Move(-10000, 0, -0.88 / 3950); // 0.88 ksi compression bottom of deck at Service III (see slide 33)
         p2.Move(10000, 0, -0.88 / 3950);
         p3.Move(0, 10, -1.33 / 3950); // 1.33 ksi compression at top of deck at Service III (see slide 33)
         std::shared_ptr<WBFL::Geometry::Plane3d> deck_initial_strain(std::make_shared<WBFL::Geometry::Plane3d>(p1, p2, p3));

         // Girder
         p1.Move(-10000, 0, -11.02 / 6933); // 11.02 ksi compression at top of girder at Service III (see slide 33)
         p2.Move(10000, 0, -11.02 / 6933);
         p3.Move(0, -h, 0.99 / 6933); // 0.99 ksi tension at bottom of girder at Service III (see slide 33)
         std::shared_ptr<WBFL::Geometry::Plane3d> girder_initial_strain(std::make_shared<WBFL::Geometry::Plane3d>(p1, p2, p3));

         Float64 ei = 166.2 / 28500; // fps = 166.2 ksi at Service III
         std::shared_ptr<WBFL::Geometry::Plane3d> initialStrain(std::make_shared<WBFL::Geometry::Plane3d>(ei));

         // Get a general section
         std::shared_ptr<GeneralSection> section(std::make_shared<GeneralSection>());
         section->AddShape(_T("Deck"), deck, deck_concrete, nullptr, deck_initial_strain, 1.0);
         section->AddShape(_T("Haunch"), haunch, deck_concrete, nullptr, deck_initial_strain, 1.0);
         section->AddShape(_T("Girder"), beam, girder_concrete, nullptr, girder_initial_strain, 1.0, true);
         section->AddShape(_T("Strand Layer 1"), layer1, strand, nullptr, initialStrain, 1.0);
         section->AddShape(_T("Strand Layer 2"), layer2, strand, nullptr, initialStrain, 1.0);
         section->AddShape(_T("Strand Layer 3"), layer3, strand, nullptr, initialStrain, 1.0);
         section->AddShape(_T("Strand Layer 4"), layer4, strand, nullptr, initialStrain, 1.0);
         section->AddShape(_T("Strand Layer 5"), layer5, strand, nullptr, initialStrain, 1.0);
         section->AddShape(_T("Strand Layer 6"), layer6, strand, nullptr, initialStrain, 1.0);

         MomentCapacitySolver solver;
         solver.SetSlices(50);
         solver.SetTolerance(0.0001);
         solver.SetSection(section);

         // Compute nominal capacity when the stress in the bottom layer of reinforcement is equal to 0.80fy (slide 50)
         // Msl and Ysl
         Float64 fu = 270;
         Float64 fy = 0.9 * fu;
         Float64 esl = 0.8 * fy / 28500;
         Float64 Y = layer1.GetLocatorPoint(WBFL::Geometry::Shape::LocatorPoint::CenterCenter).Y();

         auto solution = solver.Solve(0.00, 0.00, esl - ei, Y, MomentCapacitySolver::SolutionMethod::FixedStrain);
         Assert::IsTrue(solution->GetGeneralSectionSolution()->ExceededStrainLimits() == false);
         //std::cout << "Nominal moment when stress in bottom layer of strand is equal to 0.80fy, Msl" << std::endl;
         //UnitTest::DumpSolution(section,solution);

         Float64 Fz, Mx, My;
         Fz = solution->GetFz();
         Mx = solution->GetMx();
         My = solution->GetMy();
         const auto& strainPlane = section->GetInitialStrain(2);
         auto incrementalStrainPlane = solution->GetIncrementalStrainPlane();

         Assert::IsTrue(IsZero(Fz, 0.001));
         Assert::IsTrue(IsClose(Mx, -164318.58));
         Assert::IsTrue(IsZero(My));
         Float64 Msl = -Mx;

         Float64 ec = strainPlane->GetZ(0.00, Y) + incrementalStrainPlane.GetZ(0.00, Y);
         Float64 _ec = girder_initial_strain->GetZ(0, Y); // initial strain in girder concrete
         Assert::IsTrue(IsEqual(ec - _ec, esl - ei));

         const auto* general_solution = solution->GetGeneralSectionSolution();
         auto slices = general_solution->FindSlices(3); // shape 3 is the lowest strand
         auto nSlices = slices.size();
         Assert::IsTrue(nSlices == 1);
         const auto* slice = slices[0];
         ec = slice->GetTotalStrain();
         Assert::IsTrue(IsEqual(ec, esl));

         Float64 c = solution->GetDepthToNeutralAxis(); // location of neutral axis below top of girder
         Assert::IsTrue(IsClose(c, 41.946991)); // 40.7" from top of girder from FHWA example slides

         ec = strainPlane->GetZ(0.00, -h) + incrementalStrainPlane.GetZ(0.00, -h); // strain at bottom of girder
         Assert::IsTrue(IsClose(ec, 0.0011746386)); // 0.00127 from FHWA example slides

         Float64 Ysl = ec / (H - c); // curvature
         Assert::IsTrue(IsClose(Ysl, 5.3264323e-05)); // 0.0000545 from FHWA example slides

         // Nominal moment capacity at crack localization, Ml and Yl (slide 51)
         solution = solver.Solve(0.00, 0.00, 0.0045 - 0.99 / 6933, 0.0, MomentCapacitySolver::SolutionMethod::FixedTensionStrain);
         Assert::IsTrue(solution->GetGeneralSectionSolution()->ExceededStrainLimits() == false);
         //std::cout << "Nominal moment at crack localization, Ml" << std::endl;
         //UnitTest::DumpSolution(section, solution);

         Fz = solution->GetFz();
         Mx = solution->GetMx();
         My = solution->GetMy();
         incrementalStrainPlane = solution->GetIncrementalStrainPlane();

         Assert::IsTrue(IsZero(Fz, 0.001));
         Assert::IsTrue(IsClose(Mx, -218748.89));
         Assert::IsTrue(IsZero(My));
         Float64 Ml = -Mx;

         ec = strainPlane->GetZ(0.00, -h) + incrementalStrainPlane.GetZ(0.00, -h);
         Assert::IsTrue(IsEqual(ec, 0.0045));

         c = solution->GetDepthToNeutralAxis(); // location of neutral axis below top of girder
         Assert::IsTrue(IsClose(c, 25.745189)); // 25.5" from top of girder from FHWA example slides

         Float64 Yl = solution->GetCurvature();
         Assert::IsTrue(IsClose(Yl, 0.00011763226)); // 0.0001167 from FHWN example slides

         // Nominal moment capacity at compression strain limit in UHPC section, Mc, Yc
         // fixed strain at top of girder (not top of section/top of deck)
         // this case not in FHWA example
         solution = solver.Solve(0.00, 0.00, -0.0035 + 11.02 / 6933, 0.0, MomentCapacitySolver::SolutionMethod::FixedStrain);  // strain in deck concrete exceeds crushing limit of -0.003
         Assert::IsTrue(solution->GetGeneralSectionSolution()->ExceededStrainLimits() == true);
         //std::cout << "Nominal moment at compression strain limit in UHPC section, Mc" << std::endl;
         //UnitTest::DumpSolution(section,solution);

         Fz = solution->GetFz();
         Mx = solution->GetMx();
         My = solution->GetMy();
         incrementalStrainPlane = solution->GetIncrementalStrainPlane();

         Assert::IsTrue(IsZero(Fz, 0.001));
         Assert::IsTrue(IsClose(Mx, -223659.24)); // the axial force tolerance of the solver allows this much
         Assert::IsTrue(IsZero(My));
         Float64 Mc = -Mx;

         ec = strainPlane->GetZ(0.00, 10.00) + incrementalStrainPlane.GetZ(0.00, 10.0); // strain at top of deck
         Assert::IsTrue(IsClose(ec, -0.010089861));

         ec = strainPlane->GetZ(0.00, -h) + incrementalStrainPlane.GetZ(0.00, -h); // strain at bottom of beam
         Assert::IsTrue(IsClose(ec, 0.032085252));

         ec = strainPlane->GetZ(0.00, 0.00) + incrementalStrainPlane.GetZ(0.00, 0.00);
         Assert::IsTrue(IsEqual(ec, -0.0035));

         c = solution->GetDepthToNeutralAxis(); // location of neutral axis
         Assert::IsTrue(IsClose(c, 15.311189));

         Float64 Yc = solution->GetCurvature();
         Assert::IsTrue(IsClose(Yc, 0.00065898614));

         // Nominal moment capacity at compression strain limit in deck, Md, Yd
         // this case not in FHWA example
         solution = solver.Solve(0.00, 0.00, -0.003 + 1.33 / 3950, 0.0, MomentCapacitySolver::SolutionMethod::FixedCompressionStrain); // exceeds tensile capacity of UHPC
         Assert::IsTrue(solution->GetGeneralSectionSolution()->ExceededStrainLimits() == false);
         //std::cout << "Nominal moment at compression strain limit in deck, Md" << std::endl;
         //UnitTest::DumpSolution(section,solution);

         Fz = solution->GetFz();
         Mx = solution->GetMx();
         My = solution->GetMy();
         incrementalStrainPlane = solution->GetIncrementalStrainPlane();

         Assert::IsTrue(IsZero(Fz, 0.001));
         Assert::IsTrue(IsClose(Mx, -220253.22));
         Assert::IsTrue(IsZero(My));
         Float64 Md = -Mx;

         ec = strainPlane->GetZ(0.00, 10.0) + incrementalStrainPlane.GetZ(0.00, 10.0); // this is at top of deck, using girder strain plane
         _ec = girder_initial_strain->GetZ(0, 10.0); // initial strain in girder concrete
         ec -= _ec; // remove effect of girder initial strain
         _ec = deck_initial_strain->GetZ(0, 10.);
         ec += _ec; // add effect of deck initial strain
         Assert::IsTrue(IsEqual(ec, -0.003));


         c = solution->GetDepthToNeutralAxis(); // location of neutral axis
         Assert::IsTrue(IsClose(c, 16.577214));

         Float64 Yd = solution->GetCurvature();
         Assert::IsTrue(IsClose(Yd, 0.00027589594));

         // Nominal moment capacity at maximum usable strain of reinforcement, Mt, Yt
         // this case not in FHWA example
         solution = solver.Solve(0.00, 0.00, 0.035 - ei, Y, MomentCapacitySolver::SolutionMethod::FixedStrain); // strain exceeds crushing strain of UHPC
         Assert::IsTrue(solution->GetGeneralSectionSolution()->ExceededStrainLimits() == true);
         //std::cout << "Nominal moment at maximum usable strain in reinforcement, Mt" << std::endl;
         //UnitTest::DumpSolution(section,solution);

         Fz = solution->GetFz();
         Mx = solution->GetMx();
         My = solution->GetMy();
         incrementalStrainPlane = solution->GetIncrementalStrainPlane();

         Assert::IsTrue(IsZero(Fz, 0.001));
         Assert::IsTrue(IsClose(Mx, -223664.4));
         Assert::IsTrue(IsZero(My));
         Float64 Mt = -Mx;

         ec = strainPlane->GetZ(0.00, Y) + incrementalStrainPlane.GetZ(0.00, Y); // strain in girder concrete
         _ec = girder_initial_strain->GetZ(0, Y); // initial strain in girder concrete
         Assert::IsTrue(IsEqual(ec - _ec, 0.035 - ei));

         const auto* general_solution2 = solution->GetGeneralSectionSolution();
         slices = general_solution2->FindSlices(3); // shape 3 is the lowest strand
         nSlices = slices.size();
         Assert::IsTrue(nSlices == 1);
         slice = slices[0];
         ec = slice->GetTotalStrain();
         Assert::IsTrue(IsEqual(ec, 0.035));

         c = solution->GetDepthToNeutralAxis(); // location of neutral axis
         Assert::IsTrue(IsClose(c, 15.413946));

         Float64 Yt = solution->GetCurvature();
         Assert::IsTrue(IsClose(Yt, 0.00062780714));

         // Ductility ratio
         IndexType i = MinIndex(fabs(Yl), fabs(Yc), fabs(Yd), fabs(Yt)); // want least curvature
         Float64 Mn = (i == 0 ? Ml : i == 1 ? Mc : i == 2 ? Md : Mt);
         Float64 Yn = (i == 0 ? Yl : i == 1 ? Yc : i == 2 ? Yd : Yt);
         Float64 mu = Yn / Ysl;
         Assert::IsTrue(IsClose(mu, 2.2084626)); // 2.14 from FHWA example slides

         Float64 phi = 0.75 + 0.15 * (mu - 1.0) / (3.0 - 1.0);
         phi = std::clamp(phi, 0.75, 0.90);
         Assert::IsTrue(IsClose(phi, 0.84063469)); // 0.83 from FHWA example
         //Float64 Mr = phi*Mn;
      }

      TEST_METHOD(Test5)
      {
         // These test cases are from "Analysis of a Rectangular Mild Steel Reinforced UHPC Beam", FHWA, Graybeal, et. al.

            // base units of kip and ksi
         WBFL::Units::AutoSystem au;
         WBFL::Units::System::SetSystemUnits(WBFL::Units::Measure::_12KSlug, WBFL::Units::Measure::Inch, WBFL::Units::Measure::Second, WBFL::Units::Measure::Fahrenheit, WBFL::Units::Measure::Degree);

         std::shared_ptr<GeneralSection> section(std::make_shared<GeneralSection>());

         //
         // materials
         //

         // concrete
         std::shared_ptr<WBFL::Materials::UHPCModel> concrete(std::make_shared<WBFL::Materials::UHPCModel>(_T("Concrete")));
         Float64 ecu = -0.0035;
         Float64 etcr = 0.000147;
         Float64 etloc = 0.003;
         Float64 esl = 0.00166;
         Float64 esy = 0.00207;
         Float64 esu = 0.09;
         concrete->SetFc(22.0);
         concrete->SetCompressiveStrainLimit(ecu);
         concrete->SetFtcr(1.2);
         concrete->SetFtloc(1.2);
         concrete->Set_etloc(etloc);

         // rebar
         std::shared_ptr<WBFL::Materials::RebarModel> rebar(std::make_shared<WBFL::Materials::RebarModel>(_T("Rebar"), 60.0, 29000.0, 0.09));

         //
         // shapes
         //

         // main beam
         Float64 H = WBFL::Units::ConvertToSysUnits(24, WBFL::Units::Measure::Inch);
         Float64 W = WBFL::Units::ConvertToSysUnits(12, WBFL::Units::Measure::Inch);
         WBFL::Geometry::Rectangle beam;
         beam.SetHeight(H);
         beam.SetWidth(W);
         auto tc = beam.GetLocatorPoint(WBFL::Geometry::Shape::LocatorPoint::TopCenter);

         // #11 rebar
         Float64 Ab = 1.56;
         Float64 Db = H / 2 - WBFL::Units::ConvertToSysUnits(21.795, WBFL::Units::Measure::Inch);
         WBFL::Geometry::GenericShape bar1(Ab, WBFL::Geometry::Point2d((W / 2 - 2), Db));
         WBFL::Geometry::GenericShape bar2(Ab, WBFL::Geometry::Point2d(0, Db));
         WBFL::Geometry::GenericShape bar3(Ab, WBFL::Geometry::Point2d(-(W / 2 - 2), Db));

         section->AddShape(_T("Beam"), beam, concrete, nullptr, nullptr, 1.0, true);
         section->AddShape(_T("Bar 1"), bar1, rebar, nullptr, nullptr, 1.0);
         section->AddShape(_T("Bar 2"), bar2, rebar, nullptr, nullptr, 1.0);
         section->AddShape(_T("Bar 3"), bar3, rebar, nullptr, nullptr, 1.0);

         MomentCapacitySolver solver;
         solver.SetSlices(100);
         solver.SetTolerance(0.001);
         solver.SetSection(section);

         // First crack in UHPC
         auto solution = solver.Solve(0.00, 0.00, etcr, -H / 2, MomentCapacitySolver::SolutionMethod::FixedStrain);
         //std::cout << "Nominal moment at first cracking, Mcr" << std::endl;
         //UnitTest::DumpSolution(section,solution);

         Float64 Fz = solution->GetFz();
         Float64 Mx = solution->GetMx();
         Float64 My = solution->GetMy();

         Mx = WBFL::Units::ConvertFromSysUnits(Mx, WBFL::Units::Measure::KipFeet);

         Assert::IsTrue(IsZero(Fz, 0.001));
         Assert::IsTrue(IsClose(Mx, -116.33248));
         Assert::IsTrue(IsZero(My));

         Float64 c = WBFL::Units::ConvertFromSysUnits(solution->GetDepthToNeutralAxis(), WBFL::Units::Measure::Inch);
         Assert::IsTrue(IsClose(c, 12.623387));

         Float64 dc = WBFL::Units::ConvertFromSysUnits(solution->GetDepthToCompressionResultant(), WBFL::Units::Measure::Inch);
         Assert::IsTrue(IsClose(dc, 4.2077975));

         Float64 de = WBFL::Units::ConvertFromSysUnits(solution->GetDepthToTensionResultant(), WBFL::Units::Measure::Inch);
         Assert::IsTrue(IsClose(de, 20.505838));

         Float64 moment_arm = solution->GetMomentArm();
         Assert::IsTrue(IsEqual(moment_arm, de - dc));

         Float64 k = solution->GetCurvature();
         Assert::IsTrue(IsClose(k, 1.2921244e-05));

         std::reference_wrapper<const WBFL::Geometry::Plane3d> incrementalStrainPlane = solution->GetIncrementalStrainPlane();

         Float64 ec = incrementalStrainPlane.get().GetZ(0.00, -H / 2);
         Assert::IsTrue(IsEqual(ec, etcr));

         // Steel Service
         solution = solver.Solve(0.00, 0.00, esl, Db, MomentCapacitySolver::SolutionMethod::FixedStrain);
         //std::cout << "Nominal moment at steel service stress, Msl" << std::endl;
         //UnitTest::DumpSolution(section,solution);

         Fz = solution->GetFz();
         Mx = solution->GetMx();
         My = solution->GetMy();

         Mx = WBFL::Units::ConvertFromSysUnits(Mx, WBFL::Units::Measure::KipFeet);

         Assert::IsTrue(IsZero(Fz, 0.001));
         Assert::IsTrue(IsClose(Mx, -591.45132));
         Assert::IsTrue(IsZero(My));

         c = WBFL::Units::ConvertFromSysUnits(solution->GetDepthToNeutralAxis(), WBFL::Units::Measure::Inch);
         Assert::IsTrue(IsClose(c, 8.9620903));

         dc = WBFL::Units::ConvertFromSysUnits(solution->GetDepthToCompressionResultant(), WBFL::Units::Measure::Inch);
         Assert::IsTrue(IsClose(dc, 2.9873661));

         de = WBFL::Units::ConvertFromSysUnits(solution->GetDepthToTensionResultant(), WBFL::Units::Measure::Inch);
         Assert::IsTrue(IsClose(de, 19.408681));

         moment_arm = solution->GetMomentArm();
         Assert::IsTrue(IsEqual(moment_arm, de - dc));

         k = solution->GetCurvature();
         Assert::IsTrue(IsClose(k, 0.00012935492));

         incrementalStrainPlane = solution->GetIncrementalStrainPlane();
         ec = incrementalStrainPlane.get().GetZ(0.00, Db);
         Assert::IsTrue(IsEqual(ec, esl));

         // Steel Yield
         solution = solver.Solve(0.00, 0.00, esy, Db, MomentCapacitySolver::SolutionMethod::FixedStrain);
         //std::cout << "Nominal moment at steel yield, Msy" << std::endl;
         //UnitTest::DumpSolution(section,solution);

         Fz = solution->GetFz();
         Mx = solution->GetMx();
         My = solution->GetMy();

         Mx = WBFL::Units::ConvertFromSysUnits(Mx, WBFL::Units::Measure::KipFeet);

         Assert::IsTrue(IsZero(Fz, 0.001));
         Assert::IsTrue(IsClose(Mx, -685.80722));
         Assert::IsTrue(IsZero(My));

         c = WBFL::Units::ConvertFromSysUnits(solution->GetDepthToNeutralAxis(), WBFL::Units::Measure::Inch);
         Assert::IsTrue(IsClose(c, 8.6737366));

         dc = WBFL::Units::ConvertFromSysUnits(solution->GetDepthToCompressionResultant(), WBFL::Units::Measure::Inch);
         Assert::IsTrue(IsClose(dc, 2.8912483));

         de = WBFL::Units::ConvertFromSysUnits(solution->GetDepthToTensionResultant(), WBFL::Units::Measure::Inch);
         Assert::IsTrue(IsClose(de, 19.559322));

         moment_arm = solution->GetMomentArm();
         Assert::IsTrue(IsEqual(moment_arm, de - dc));

         k = solution->GetCurvature();
         Assert::IsTrue(IsClose(k, 0.0001577592));

         incrementalStrainPlane = solution->GetIncrementalStrainPlane();
         ec = incrementalStrainPlane.get().GetZ(0.00, Db);
         Assert::IsTrue(IsEqual(ec, esy));

         // UHPC Localization
         solution = solver.Solve(0.00, 0.00, etloc, -H / 2, MomentCapacitySolver::SolutionMethod::FixedStrain);
         //std::cout << "Nominal moment at UHPC localization, Ml" << std::endl;
         //UnitTest::DumpSolution(section,solution);

         Fz = solution->GetFz();
         Mx = solution->GetMx();
         My = solution->GetMy();

         Mx = WBFL::Units::ConvertFromSysUnits(Mx, WBFL::Units::Measure::KipFeet);

         Assert::IsTrue(IsZero(Fz, 0.001));
         Assert::IsTrue(IsClose(Mx, -699.8262));
         Assert::IsTrue(IsZero(My));

         c = WBFL::Units::ConvertFromSysUnits(solution->GetDepthToNeutralAxis(), WBFL::Units::Measure::Inch);
         Assert::IsTrue(IsClose(c, 8.0314114));

         dc = WBFL::Units::ConvertFromSysUnits(solution->GetDepthToCompressionResultant(), WBFL::Units::Measure::Inch);
         Assert::IsTrue(IsClose(dc, 2.6771401));

         de = WBFL::Units::ConvertFromSysUnits(solution->GetDepthToTensionResultant(), WBFL::Units::Measure::Inch);
         Assert::IsTrue(IsClose(de, 19.335883));

         moment_arm = solution->GetMomentArm();
         Assert::IsTrue(IsEqual(moment_arm, de - dc));

         k = solution->GetCurvature();
         Assert::IsTrue(IsClose(k, 0.00018786883));

         incrementalStrainPlane = solution->GetIncrementalStrainPlane();
         ec = incrementalStrainPlane.get().GetZ(0.00, -H / 2);
         Assert::IsTrue(IsEqual(ec, etloc));


         // Compression crushing of UHPC
         solution = solver.Solve(0.00, 0.00, ecu, 0.0, MomentCapacitySolver::SolutionMethod::FixedCompressionStrain);
         //std::cout << "Nominal moment at UHPC crushing, Mc" << std::endl;
         //UnitTest::DumpSolution(section,solution);

         Fz = solution->GetFz();
         Mx = solution->GetMx();
         My = solution->GetMy();

         Mx = WBFL::Units::ConvertFromSysUnits(Mx, WBFL::Units::Measure::KipFeet);

         Assert::IsTrue(IsZero(Fz, 0.001));
         Assert::IsTrue(IsClose(Mx, -497.33184));
         Assert::IsTrue(IsZero(My));

         c = WBFL::Units::ConvertFromSysUnits(solution->GetDepthToNeutralAxis(), WBFL::Units::Measure::Inch);
         Assert::IsTrue(IsClose(c, 2.230528));

         dc = WBFL::Units::ConvertFromSysUnits(solution->GetDepthToCompressionResultant(), WBFL::Units::Measure::Inch);
         Assert::IsTrue(IsClose(dc, 0.77534061));

         de = WBFL::Units::ConvertFromSysUnits(solution->GetDepthToTensionResultant(), WBFL::Units::Measure::Inch);
         Assert::IsTrue(IsClose(de, 20.172369));

         moment_arm = solution->GetMomentArm();
         Assert::IsTrue(IsEqual(moment_arm, de - dc));

         k = solution->GetCurvature();
         Assert::IsTrue(IsClose(k, 0.0015691352));

         incrementalStrainPlane = solution->GetIncrementalStrainPlane();
         ec = incrementalStrainPlane.get().GetZ(0.00, H / 2);
         Assert::IsTrue(IsEqual(ec, ecu));
      }

      TEST_METHOD(TestNeutralAxisNotBounded)
      {
         // base units of kip and ksi
         WBFL::Units::AutoSystem au;
         WBFL::Units::System::SetSystemUnits(WBFL::Units::Measure::_12KSlug, WBFL::Units::Measure::Inch, WBFL::Units::Measure::Second, WBFL::Units::Measure::Fahrenheit, WBFL::Units::Measure::Degree);

         std::shared_ptr<GeneralSection> section(std::make_shared<GeneralSection>());
         std::shared_ptr<WBFL::Materials::UnconfinedConcreteModel> concrete(std::make_shared<WBFL::Materials::UnconfinedConcreteModel>(_T("Concrete"), 4.0));
         std::shared_ptr<WBFL::Materials::RebarModel> rebar(std::make_shared<WBFL::Materials::RebarModel>(_T("Rebar"), 60.0, 29000.0, 0.11));

         Float64 H = WBFL::Units::ConvertToSysUnits(4, WBFL::Units::Measure::Feet);
         Float64 W = WBFL::Units::ConvertToSysUnits(2, WBFL::Units::Measure::Feet);
         WBFL::Geometry::Rectangle beam;
         beam.SetHeight(H);
         beam.SetWidth(W);

         Float64 Ab = 1.27;
         WBFL::Geometry::GenericShape bar1(Ab, WBFL::Geometry::Point2d((W / 2 - 2), (H / 2 - 2)));
         WBFL::Geometry::GenericShape bar2(Ab, WBFL::Geometry::Point2d(-(W / 2 - 2), (H / 2 - 2)));
         WBFL::Geometry::GenericShape bar3(Ab, WBFL::Geometry::Point2d(-(W / 2 - 2), -(H / 2 - 2)));
         WBFL::Geometry::GenericShape bar4(Ab, WBFL::Geometry::Point2d((W / 2 - 2), -(H / 2 - 2)));

         section->AddShape(_T("Beam"), beam, concrete, nullptr, nullptr, 1.0, true);
         section->AddShape(_T("Bar 1"), bar1, rebar, nullptr, nullptr, 1.0);
         section->AddShape(_T("Bar 2"), bar2, rebar, nullptr, nullptr, 1.0);
         section->AddShape(_T("Bar 3"), bar3, rebar, nullptr, nullptr, 1.0);
         section->AddShape(_T("Bar 4"), bar4, rebar, nullptr, nullptr, 1.0);

         MomentCapacitySolver solver;
         solver.SetSlices(10);
         solver.SetTolerance(0.001);
         solver.SetSection(section);

         // this section's tension/compression capacity is on the order of a few hundred to a few
         // thousand kip - a target Fz several orders of magnitude beyond that cannot be bounded
         auto solve = [&solver]() { solver.Solve(1.0e8, 0.00, -0.003, 0.0, MomentCapacitySolver::SolutionMethod::FixedCompressionStrain); };
         Assert::ExpectException<WBFL::RCSection::XRCSection>(solve);
      }

      TEST_METHOD(TestDidNotConverge)
      {
         // base units of kip and ksi
         WBFL::Units::AutoSystem au;
         WBFL::Units::System::SetSystemUnits(WBFL::Units::Measure::_12KSlug, WBFL::Units::Measure::Inch, WBFL::Units::Measure::Second, WBFL::Units::Measure::Fahrenheit, WBFL::Units::Measure::Degree);

         std::shared_ptr<GeneralSection> section(std::make_shared<GeneralSection>());
         std::shared_ptr<WBFL::Materials::UnconfinedConcreteModel> concrete(std::make_shared<WBFL::Materials::UnconfinedConcreteModel>(_T("Concrete"), 4.0));
         std::shared_ptr<WBFL::Materials::RebarModel> rebar(std::make_shared<WBFL::Materials::RebarModel>(_T("Rebar"), 60.0, 29000.0, 0.11));

         Float64 H = WBFL::Units::ConvertToSysUnits(4, WBFL::Units::Measure::Feet);
         Float64 W = WBFL::Units::ConvertToSysUnits(2, WBFL::Units::Measure::Feet);
         WBFL::Geometry::Rectangle beam;
         beam.SetHeight(H);
         beam.SetWidth(W);

         Float64 Ab = 1.27;
         WBFL::Geometry::GenericShape bar1(Ab, WBFL::Geometry::Point2d((W / 2 - 2), (H / 2 - 2)));
         WBFL::Geometry::GenericShape bar2(Ab, WBFL::Geometry::Point2d(-(W / 2 - 2), (H / 2 - 2)));
         WBFL::Geometry::GenericShape bar3(Ab, WBFL::Geometry::Point2d(-(W / 2 - 2), -(H / 2 - 2)));
         WBFL::Geometry::GenericShape bar4(Ab, WBFL::Geometry::Point2d((W / 2 - 2), -(H / 2 - 2)));

         section->AddShape(_T("Beam"), beam, concrete, nullptr, nullptr, 1.0, true);
         section->AddShape(_T("Bar 1"), bar1, rebar, nullptr, nullptr, 1.0);
         section->AddShape(_T("Bar 2"), bar2, rebar, nullptr, nullptr, 1.0);
         section->AddShape(_T("Bar 3"), bar3, rebar, nullptr, nullptr, 1.0);
         section->AddShape(_T("Bar 4"), bar4, rebar, nullptr, nullptr, 1.0);

         MomentCapacitySolver solver;
         solver.SetSlices(10);
         solver.SetSection(section);
         // an unreachable tolerance combined with a single-iteration budget forces the outer
         // false-position search to exhaust its iterations without satisfying equilibrium
         solver.SetTolerance(0.0);
         solver.SetMaxIterations(1);

         auto solve = [&solver]() { solver.Solve(0.00, 0.00, -0.003, 0.0, MomentCapacitySolver::SolutionMethod::FixedCompressionStrain); };
         Assert::ExpectException<WBFL::RCSection::XRCSection>(solve);
      }

      TEST_METHOD(TestZeroCapacitySection)
      {
         // base units of kip and ksi
         WBFL::Units::AutoSystem au;
         WBFL::Units::System::SetSystemUnits(WBFL::Units::Measure::_12KSlug, WBFL::Units::Measure::Inch, WBFL::Units::Measure::Second, WBFL::Units::Measure::Fahrenheit, WBFL::Units::Measure::Degree);

         std::shared_ptr<GeneralSection> section(std::make_shared<GeneralSection>());

         WBFL::Geometry::Rectangle beam;
         beam.SetHeight(24);
         beam.SetWidth(12);

         // a shape with no foreground material contributes zero force/moment capacity in
         // both the pure-tension and pure-compression limit states
         section->AddShape(_T("Void"), beam, nullptr, nullptr, nullptr, 1.0, true);

         MomentCapacitySolver solver;
         solver.SetSlices(10);
         solver.SetSection(section);

         // no capacity is a result, not an error
         auto solution = solver.Solve(0.00, 0.00, -0.003, 0.0, MomentCapacitySolver::SolutionMethod::FixedCompressionStrain);
         Assert::AreEqual(0.0, solution->GetFz());
         Assert::AreEqual(0.0, solution->GetMx());
         Assert::AreEqual(0.0, solution->GetMy());
      }

      TEST_METHOD(TestNeutralAxisBracketingIsBoundedForFixedCurvature)
      {
         // Regression test: GetNeutralAxisParameterRange's bracket-widening loop previously had
         // no iteration cap for SolutionMethod::FixedCurvature (only FixedStrain was protected),
         // so a non-convergent case would hang instead of throwing. A tiny iteration budget forces
         // the (now shared) cap to trip, proving FixedCurvature is bounded too.
         WBFL::Units::AutoSystem au;
         WBFL::Units::System::SetSystemUnits(WBFL::Units::Measure::_12KSlug, WBFL::Units::Measure::Inch, WBFL::Units::Measure::Second, WBFL::Units::Measure::Fahrenheit, WBFL::Units::Measure::Degree);

         std::shared_ptr<GeneralSection> section(std::make_shared<GeneralSection>());
         std::shared_ptr<WBFL::Materials::UnconfinedConcreteModel> concrete(std::make_shared<WBFL::Materials::UnconfinedConcreteModel>(_T("Concrete"), 4.0));
         std::shared_ptr<WBFL::Materials::RebarModel> rebar(std::make_shared<WBFL::Materials::RebarModel>(_T("Rebar"), 60.0, 29000.0, 0.11));

         Float64 H = WBFL::Units::ConvertToSysUnits(4, WBFL::Units::Measure::Feet);
         Float64 W = WBFL::Units::ConvertToSysUnits(2, WBFL::Units::Measure::Feet);
         WBFL::Geometry::Rectangle beam;
         beam.SetHeight(H);
         beam.SetWidth(W);

         Float64 Ab = 1.27;
         WBFL::Geometry::GenericShape bar1(Ab, WBFL::Geometry::Point2d((W / 2 - 2), (H / 2 - 2)));
         WBFL::Geometry::GenericShape bar2(Ab, WBFL::Geometry::Point2d(-(W / 2 - 2), (H / 2 - 2)));
         WBFL::Geometry::GenericShape bar3(Ab, WBFL::Geometry::Point2d(-(W / 2 - 2), -(H / 2 - 2)));
         WBFL::Geometry::GenericShape bar4(Ab, WBFL::Geometry::Point2d((W / 2 - 2), -(H / 2 - 2)));

         section->AddShape(_T("Beam"), beam, concrete, nullptr, nullptr, 1.0, true);
         section->AddShape(_T("Bar 1"), bar1, rebar, nullptr, nullptr, 1.0);
         section->AddShape(_T("Bar 2"), bar2, rebar, nullptr, nullptr, 1.0);
         section->AddShape(_T("Bar 3"), bar3, rebar, nullptr, nullptr, 1.0);
         section->AddShape(_T("Bar 4"), bar4, rebar, nullptr, nullptr, 1.0);

         MomentCapacitySolver solver;
         solver.SetSlices(10);
         solver.SetSection(section);
         solver.SetMaxIterations(1);

         auto solve = [&solver]() { solver.Solve(0.00, 0.00, 0.0001, 0.0, MomentCapacitySolver::SolutionMethod::FixedCurvature); };
         Assert::ExpectException<WBFL::RCSection::XRCSection>(solve);
      }
	};
}
