#include "pch.h"
#include "CppUnitTest.h"

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using namespace WBFL::LRFD;

namespace LrfdUnitTests
{
	TEST_CLASS(TestRefinedLosses2005)
	{
	public:
		
      RefinedLosses2005 MakeLosses(RefinedLosses2005::RelaxationLossMethod relaxationMethod,
         WBFL::Materials::PsStrand::Coating coatingPerm = WBFL::Materials::PsStrand::Coating::None,
         WBFL::Materials::PsStrand::Coating coatingTemp = WBFL::Materials::PsStrand::Coating::None,
         RefinedLosses2005::SectionPropertiesType sectionProperties = RefinedLosses2005::SectionPropertiesType::Gross)
      {
         std::shared_ptr<CreepCoefficient2005> pGirderCreep = std::make_shared<CreepCoefficient2005>();
         pGirderCreep->SetCuringMethod(CreepCoefficient2005::CuringMethod::Accelerated);
         pGirderCreep->SetCuringMethodTimeAdjustmentFactor(WBFL::Units::ConvertToSysUnits(7, WBFL::Units::Measure::Day));
         pGirderCreep->SetFci(35852736.609413415);
         pGirderCreep->SetRelHumidity(75);
         pGirderCreep->SetSurfaceArea(6.9711699425657105);
         pGirderCreep->SetVolume(0.56485774124999988);
         pGirderCreep->SetK1(1.0);
         pGirderCreep->SetK2(1.0);

         std::shared_ptr<CreepCoefficient2005> pDeckCreep = std::make_shared<CreepCoefficient2005>();
         pDeckCreep->SetCuringMethod(CreepCoefficient2005::CuringMethod::Normal);
         pDeckCreep->SetCuringMethodTimeAdjustmentFactor(WBFL::Units::ConvertToSysUnits(7, WBFL::Units::Measure::Day));
         pDeckCreep->SetFci(0.8 * 27579029.172680002); // deck is non-prestressed. Use 80% of strength. See NCHRP 496 (page 27 and 30)
         pDeckCreep->SetRelHumidity(75);
         pDeckCreep->SetSurfaceArea(1.8288000000760127);
         pDeckCreep->SetVolume(0.32516064001351508);
         pDeckCreep->SetK1(1.0);
         pDeckCreep->SetK2(1.0);


         return RefinedLosses2005(19.5072, // location along girder where losses are computed
            39.0144,    // girder length
            sectionProperties,
            WBFL::Materials::PsStrand::Grade::Gr1860,
            WBFL::Materials::PsStrand::Type::LowRelaxation,
            coatingPerm,
            WBFL::Materials::PsStrand::Grade::Gr1860,
            WBFL::Materials::PsStrand::Type::LowRelaxation,
            coatingTemp,
            1396186227.0505831, // fpj permanent strands
            1396188385.8038988, // fpj of temporary strands
            0.0051799896399999995,  // area of permanent strand
            0.00055999887999999998,  // area of TTS 
            0.00013999972000000000,      // area of one strand
            WBFL::Geometry::Point2d(0, 0.73344249937779116), // eccentricity of permanent ps strands with respect to CG of girder
            WBFL::Geometry::Point2d(0, 0.73344249937779116), // eccentricity of permanent ps strands with respect to CG of girder
            WBFL::Geometry::Point2d(0, -0.81870344656815441), // eccentricity of temporary strands with respect to CG of girder

            RefinedLosses2005::TempStrandUsage::Pretensioned, // temporary strand usage

            0.0095250000000000005, // anchor set
            0.00065616797900200005, // wobble
            0.25000000000000000, // friction
            0, // angle change

            1, 1, // K for girder
            1, 1, // K fog slab

            41368543.759020001,   // 28 day strength of girder concrete
            35852736.609413415,  // Release strength
            27579029.172680002,
            35668801112.349388,   // Modulus of elasticity of girder
            33205846111.428368,  // Modulus of elasticity of girder at transfer
            29123454154.024353,  // Modulus of elasticity of deck

            // Gross
            0.56485774124999988,   // area of girder
            0.23197765412628035,   // moment of inertia of girder Ixx
            0.23197765412628035,   // moment of inertia of girder Iyy
            0.0, // Ixy
            0.80689655343184530,  // Centroid of girder measured from bottom
            0.83035029207347855,   // area of composite girder
            0.39856959307884982,   // moment of inertia of composite
            1.1133322567444859,  // Centroid of composite measured from bottom
            0.83035029207347855,   // area of composite girder
            0.39856959307884982,   // moment of inertia of composite
            1.1133322567444859,  // Centroid of composite measured from bottom

            // Net
            0.56485774124999988,   // area of girder
            0.23197765412628035,   // moment of inertia of girder
            0.23197765412628035,   // moment of inertia of girder Iyy
            0.0, // Ixy
            0.80689655343184530,  // Centroid of girder measured from bottom
            0.83035029207347855,   // area of composite girder
            0.39856959307884982,   // moment of inertia of composite
            1.1133322567444859,  // Centroid of composite measured from bottom

            0.34838640001448046,   // area of deck
            -0.65196774325551399,   // eccentricity of deck CG with respect to CG of composite
            1.0,

            2701223.1744837998,  // Dead load moment of girder only
            std::vector<std::pair<Float64, Float64>>{std::make_pair(2144430.8154568151, 1.0)},  // Additional dead load on girder section
            std::vector<std::pair<Float64, Float64>>{std::make_pair(0, 1.0)},
            std::vector<std::pair<Float64, Float64>>{std::make_pair(494526.00384487113, 1.0)}, // Superimposed dead loads

            75,  // Relative humidity [0,100]
            86400.000000000000,   // Time until prestress transfer
            864000.00000000000,   // Time at hauling
            10368000.000000000,   // Time to deck placement
            172800000.00000000,   // Final time
            false, true, relaxationMethod,
            std::shared_ptr<const CreepCoefficient2005>(pGirderCreep),
            std::shared_ptr<const CreepCoefficient2005>(pDeckCreep)
         );
      }

		TEST_METHOD(Test)
		{
         BDSAutoVersion av;

         auto loss = MakeLosses(RefinedLosses2005::RelaxationLossMethod::Refined);
         BDSManager::SetEdition(BDSManager::Edition::ThirdEditionWith2005Interims);
         BDSManager::SetUnits(BDSManager::Units::US);

         // permanent strands
         Assert::AreEqual(13649748.378800517, loss.PermanentStrand_BeforeTransfer(), 0.00001);
         Assert::AreEqual(13649748.378800517, loss.PermanentStrand_AfterTransfer(), 0.00001);
         Assert::AreEqual(13649748.378800517, loss.PermanentStrand_AfterTemporaryStrandInstallation(), 0.00001);
         Assert::AreEqual(13649748.378800517, loss.PermanentStrand_AtLifting(), 0.00001);
         Assert::AreEqual(55943871.442225523, loss.PermanentStrand_AtShipping(), 0.00001);
         Assert::AreEqual(55943871.442225523, loss.PermanentStrand_BeforeTemporaryStrandRemoval(), 0.00001);
         Assert::AreEqual(55943871.442225523, loss.PermanentStrand_AfterTemporaryStrandRemoval(), 0.00001);
         Assert::AreEqual(163455953.25443751, loss.PermanentStrand_AfterDeckPlacement(), 0.00001);
         Assert::AreEqual(163455953.25443751, loss.PermanentStrand_AfterSIDL(), 0.00001);
         Assert::AreEqual(178391688.87407646, loss.PermanentStrand_Final(), 0.00001);

         // temporary strands
         Assert::AreEqual(13649831.557409566, loss.TemporaryStrand_BeforeTransfer(), 0.00001);
         Assert::AreEqual(13649831.557409566, loss.TemporaryStrand_AfterTransfer(), 0.00001);
         Assert::AreEqual(13649831.557409566, loss.TemporaryStrand_AfterTemporaryStrandInstallation(), 0.00001);
         Assert::AreEqual(13649831.557409566, loss.TemporaryStrand_AtLifting(), 0.00001);
         Assert::AreEqual(52381165.854266986, loss.TemporaryStrand_AtShipping(), 0.00001);
         Assert::AreEqual(52381165.854266986, loss.TemporaryStrand_BeforeTemporaryStrandRemoval(), 0.00001);
         Assert::AreEqual(0., loss.TemporaryStrand_AfterTemporaryStrandRemoval(), 0.00001);
         Assert::AreEqual(0., loss.TemporaryStrand_AfterDeckPlacement(), 0.00001);
         Assert::AreEqual(0., loss.TemporaryStrand_AfterSIDL(), 0.00001);
         Assert::AreEqual(0., loss.TemporaryStrand_Final(), 0.00001);
      }

      void CheckThrows(XPsLosses::Reason reason, const RefinedLosses2005& loss)
      {
         try
         {
            loss.PermanentStrand_Final();
         }
         catch (const XPsLosses& e)
         {
            Assert::IsTrue(e.GetReasonCode() == reason);
            return;
         }
         Assert::Fail(_T("XPsLosses wasn't thrown"));
      }

      TEST_METHOD(InvalidInput)
      {
         BDSAutoVersion av;
         BDSManager::SetEdition(BDSManager::Edition::ThirdEditionWith2005Interims);
         BDSManager::SetUnits(BDSManager::Units::US);

         using Method = RefinedLosses2005::RelaxationLossMethod;
         using WBFL::Materials::PsStrand;
         using Reason = XPsLosses::Reason;

         auto loss = MakeLosses(Method::Refined);
         loss.SetFc(WBFL::Units::ConvertToSysUnits(3.9, WBFL::Units::Measure::KSI));
         CheckThrows(Reason::fcOutOfRange, loss);
         loss.SetFc(WBFL::Units::ConvertToSysUnits(15.1, WBFL::Units::Measure::KSI));
         CheckThrows(Reason::fcOutOfRange, loss);

         // The equations for relaxation are for a jacking stress of more than half of the ultimate strength of the strand
         loss = MakeLosses(Method::Refined);
         loss.SetFpjPermanent(WBFL::Units::ConvertToSysUnits(134, WBFL::Units::Measure::KSI));
         CheckThrows(Reason::fpjOutOfRange, loss);
         loss = MakeLosses(Method::Refined);
         loss.SetFpjTemporary(WBFL::Units::ConvertToSysUnits(134, WBFL::Units::Measure::KSI));
         CheckThrows(Reason::fpjOutOfRange, loss);
         loss.SetTemporaryStrandGrade(PsStrand::Grade::Gr1725); // 250 ksi: 134 ksi is more than half
         Assert::AreEqual(WBFL::LRFD::PsStrand::GetYieldStrength(PsStrand::Grade::Gr1725, PsStrand::Type::LowRelaxation), loss.GetFpyTemporary());
         Assert::IsTrue(0 < loss.PermanentStrand_Final());
         loss.SetPermanentStrandGrade(PsStrand::Grade::Gr1725);
         loss.SetPermanentStrandType(PsStrand::Type::StressRelieved);
         Assert::AreEqual(WBFL::LRFD::PsStrand::GetYieldStrength(PsStrand::Grade::Gr1725, PsStrand::Type::StressRelieved), loss.GetFpyPermanent());

         // the lump sum relaxation loss is for low relaxation strands
         loss = MakeLosses(Method::LumpSum);
         Assert::IsTrue(0 < loss.PermanentStrand_Final());
         loss.SetPermanentStrandType(PsStrand::Type::StressRelieved);
         CheckThrows(Reason::StrandType, loss);
         loss.SetTemporaryStrandType(PsStrand::Type::StressRelieved);
         CheckThrows(Reason::StrandType, loss);

         BDSManager::SetEdition(BDSManager::Edition::ThirdEdition2004); // before the method was in the specification
         CheckThrows(Reason::Specification, MakeLosses(Method::Refined));

         CreepCoefficient2005 creep;
         Assert::ExpectException<XCreepCoefficient>([&]() { creep.GetCreepCoefficient(100, 1); });
      }

      // The relaxation loss of epoxy-coated strand is twice the loss of uncoated strand with the same stress. The coating also
      // changes the relaxation before transfer, so the stress after transfer, fpt, isn't quite the same as with uncoated strand.
      // For this reason the expected values are from the equation, LRFD 5.9.5.4.2c-1 with KL = 30, and the fpt of the same strand.
      TEST_METHOD(EpoxyCoating_DoublesTheRelaxationAtHauling)
      {
         BDSAutoVersion av;
         BDSManager::SetEdition(BDSManager::Edition::ThirdEditionWith2005Interims);
         BDSManager::SetUnits(BDSManager::Units::US);

         using Method = RefinedLosses2005::RelaxationLossMethod;
         using Coating = WBFL::Materials::PsStrand::Coating;
         const auto equation = [](Float64 fpt, Float64 fpy) { return fpt / 30 * (fpt / fpy - 0.55); };
         const Float64 lumpSum = WBFL::Units::ConvertToSysUnits(1.2, WBFL::Units::Measure::KSI);
         for (auto [coatingPerm, coatingTemp] : { std::pair(Coating::None, Coating::None), std::pair(Coating::None, Coating::GritEpoxy),
                                                  std::pair(Coating::GritEpoxy, Coating::None), std::pair(Coating::GritEpoxy, Coating::GritEpoxy) })
         {
            const Float64 perm = (coatingPerm == Coating::None ? 1.0 : 2.0);
            const Float64 temp = (coatingTemp == Coating::None ? 1.0 : 2.0);

            auto loss = MakeLosses(Method::Simplified, coatingPerm, coatingTemp);
            Assert::AreEqual(temp * equation(loss.GetTemporaryStrandFpt(), loss.GetFpyTemporary()), loss.TemporaryStrand_RelaxationLossAtShipping(), 1.0);
            Assert::AreEqual(perm * equation(loss.GetPermanentStrandFpt(), loss.GetFpyPermanent()), loss.PermanentStrand_RelaxationLossAtShipping(), 1.0);

            loss = MakeLosses(Method::LumpSum, coatingPerm, coatingTemp);
            Assert::AreEqual(temp * lumpSum, loss.TemporaryStrand_RelaxationLossAtShipping(), 1.0);
            Assert::AreEqual(perm * lumpSum, loss.PermanentStrand_RelaxationLossAtShipping(), 1.0);
         }
      }

      // fpt is the stress in the strand immediately after transfer (LRFD 5.9.5.4.2c), so elastic shortening is subtracted for
      // gross and transformed sections. The expected values are from LRFD 5.9.5.4.2c-1 with KL = 30.
      TEST_METHOD(RelaxationAtHauling_ElasticShorteningIsSubtracted)
      {
         BDSAutoVersion av;
         BDSManager::SetEdition(BDSManager::Edition::ThirdEditionWith2005Interims);
         BDSManager::SetUnits(BDSManager::Units::US);

         using Section = RefinedLosses2005::SectionPropertiesType;
         using Coating = WBFL::Materials::PsStrand::Coating;
         const auto equation = [](Float64 fpj, Float64 dfpR0, Float64 dfpES, Float64 fpy)
         {
            const Float64 fpt = fpj - dfpR0 - dfpES;
            return fpt / 30 * (fpt / fpy - 0.55);
         };
         for (auto section : { Section::Gross, Section::Transformed })
         {
            const auto loss = MakeLosses(RefinedLosses2005::RelaxationLossMethod::Simplified, Coating::None, Coating::None, section);
            Assert::IsTrue(0 < loss.PermanentStrand_ElasticShorteningLosses() && 0 < loss.TemporaryStrand_ElasticShorteningLosses());
            Assert::AreEqual(equation(loss.GetFpjPermanent(), loss.PermanentStrand_RelaxationLossesBeforeTransfer(), loss.PermanentStrand_ElasticShorteningLosses(), loss.GetFpyPermanent()),
               loss.PermanentStrand_RelaxationLossAtShipping(), 1.0);
            Assert::AreEqual(equation(loss.GetFpjTemporary(), loss.TemporaryStrand_RelaxationLossesBeforeTransfer(), loss.TemporaryStrand_ElasticShorteningLosses(), loss.GetFpyTemporary()),
               loss.TemporaryStrand_RelaxationLossAtShipping(), 1.0);
         }
      }
	};
}
