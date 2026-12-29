#include "pch.h"
#include "CppUnitTest.h"

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using namespace WBFL::LRFD;

namespace LrfdUnitTests
{
	TEST_CLASS(TestApproximateLosses2005)
	{
	public:
		
      ApproximateLosses2005 CreateTestObject()
      {
         ApproximateLosses2005 loss(
            17.5, // location where losses computed
            39.0144,    // girder length
            Losses::SectionPropertiesType::Gross,
            WBFL::Materials::PsStrand::Grade::Gr1860,
            WBFL::Materials::PsStrand::Type::LowRelaxation,
            WBFL::Materials::PsStrand::Coating::None,
            WBFL::Materials::PsStrand::Grade::Gr1860,
            WBFL::Materials::PsStrand::Type::LowRelaxation,
            WBFL::Materials::PsStrand::Coating::None,
            1396186227.0505831, // fpj permanent strands
            1396188385.8038988, // fpj of temporary strands
            0.0051799896399999995,  // area of permanent strand
            0.00055999887999999998,  // area of TTS 
            0.00013999972000000000,      // area of one strand
            WBFL::Geometry::Point2d(0, 0.73344249937779116), // eccentricity of permanent ps strands with respect to CG of girder
            WBFL::Geometry::Point2d(0, 0.73344249937779116), // eccentricity of permanent ps strands with respect to CG of girder
            WBFL::Geometry::Point2d(0, -0.81870344656815441), // eccentricity of temporary strands with respect to CG of girder
            Losses::TempStrandUsage::Pretensioned, // temporary strand usage
            0.0095250000000000005, // anchor set
            0.00065616797900200005, // wobble
            0.25000000000000000, // friction
            0, // angle change

            41368543.759020001,   // 28 day strength of girder concrete
            35852736.609413415,  // Release strength
            27579029.172680002, // FcSlab
            35668801112.349388,   // Modulus of elasticity of girder
            33205846111.428368,  // Modulus of elasticity of girder at transfer
            29123454154.024353,  // Modulus of elasticity of deck

            2701223.1744837998,  // Dead load moment of girder only
            std::vector<std::pair<Float64, Float64>>{std::make_pair(2144430.8154568151, 1.0)},  // Additional dead load on girder section
            std::vector<std::pair<Float64, Float64>>{std::make_pair(0, 1.0)},
            std::vector<std::pair<Float64, Float64>>{std::make_pair(494526.00384487113, 1.0)}, // Superimposed dead loads

            0.56485774124999988,   // gross area of girder for the approximate loss equation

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

            75,  // Relative humidity [0,100]
            86400.000000000000,   // Time until prestress transfer
            false, // ignore initial relaxation
            true // validate parameters
         );

         return loss;
      }

      TEST_METHOD(Test)
      {
         auto loss = CreateTestObject();

         BDSAutoVersion av;

         BDSManager::SetEdition(BDSManager::Edition::ThirdEdition2004); // loss method became invalid in 2005
         Assert::ExpectException<XPsLosses>([&]() {loss.PermanentStrand_AfterTransfer(); });

         BDSManager::SetEdition(BDSManager::Edition::ThirdEditionWith2005Interims); // first time loss method was added to 

         // permanent strands
         Assert::AreEqual(13649748.378800517, loss.PermanentStrand_BeforeTransfer(), 0.00001);
         Assert::AreEqual(13649748.378800517, loss.PermanentStrand_AfterTransfer(), 0.00001);
         Assert::AreEqual(13649748.378800517, loss.PermanentStrand_AfterTemporaryStrandInstallation(), 0.00001);
         Assert::AreEqual(13649748.378800517, loss.PermanentStrand_AtLifting(), 0.00001);
         Assert::AreEqual(66096071.793492742, loss.PermanentStrand_AtShipping(), 0.00001);
         Assert::AreEqual(66096071.793492742, loss.PermanentStrand_BeforeTemporaryStrandRemoval(), 0.00001);
         Assert::AreEqual(66096071.793492742, loss.PermanentStrand_AfterTemporaryStrandRemoval(), 0.00001);
         Assert::AreEqual(191407286.20541495, loss.PermanentStrand_AfterDeckPlacement(), 0.00001);
         Assert::AreEqual(191407286.20541495, loss.PermanentStrand_AfterSIDL(), 0.00001);
         Assert::AreEqual(191407286.20541495, loss.PermanentStrand_Final(), 0.00001);

         // temporary strands
         Assert::AreEqual(13649831.557409566, loss.TemporaryStrand_BeforeTransfer(), 0.00001);
         Assert::AreEqual(13649831.557409566, loss.TemporaryStrand_AfterTransfer(), 0.00001);
         Assert::AreEqual(13649831.557409566, loss.TemporaryStrand_AfterTemporaryStrandInstallation(), 0.00001);
         Assert::AreEqual(13649831.557409566, loss.TemporaryStrand_AtLifting(), 0.00001);
         Assert::AreEqual(66096154.972101793, loss.TemporaryStrand_AtShipping(), 0.00001);
         Assert::AreEqual(66096154.972101793, loss.TemporaryStrand_BeforeTemporaryStrandRemoval(), 0.00001);
         Assert::AreEqual(0., loss.TemporaryStrand_AfterTemporaryStrandRemoval(), 0.00001);
         Assert::AreEqual(0., loss.TemporaryStrand_AfterDeckPlacement(), 0.00001);
         Assert::AreEqual(0., loss.TemporaryStrand_AfterSIDL(), 0.00001);
         Assert::AreEqual(0., loss.TemporaryStrand_Final(), 0.00001);

         BDSManager::SetEdition(BDSManager::Edition::FourthEdition2007); // relaxation losses changed in 4th edition 2007

         // permanent strands
         Assert::AreEqual(13649748.378800517, loss.PermanentStrand_BeforeTransfer(), 0.00001);
         Assert::AreEqual(13649748.378800517, loss.PermanentStrand_AfterTransfer(), 0.00001);
         Assert::AreEqual(13649748.378800517, loss.PermanentStrand_AfterTemporaryStrandInstallation(), 0.00001);
         Assert::AreEqual(13649748.378800517, loss.PermanentStrand_AtLifting(), 0.00001);
         Assert::AreEqual(65923702.861163490, loss.PermanentStrand_AtShipping(), 0.00001);
         Assert::AreEqual(65923702.861163490, loss.PermanentStrand_BeforeTemporaryStrandRemoval(), 0.00001);
         Assert::AreEqual(65923702.861163490, loss.PermanentStrand_AfterTemporaryStrandRemoval(), 0.00001);
         Assert::AreEqual(190717810.47609794, loss.PermanentStrand_AfterDeckPlacement(), 0.00001);
         Assert::AreEqual(190717810.47609794, loss.PermanentStrand_AfterSIDL(), 0.00001);
         Assert::AreEqual(190717810.47609794, loss.PermanentStrand_Final(), 0.00001);

         // temporary strands
         Assert::AreEqual(13649831.557409566, loss.TemporaryStrand_BeforeTransfer(), 0.00001);
         Assert::AreEqual(13649831.557409566, loss.TemporaryStrand_AfterTransfer(), 0.00001);
         Assert::AreEqual(13649831.557409566, loss.TemporaryStrand_AfterTemporaryStrandInstallation(), 0.00001);
         Assert::AreEqual(13649831.557409566, loss.TemporaryStrand_AtLifting(), 0.00001);
         Assert::AreEqual(65923786.039772540, loss.TemporaryStrand_AtShipping(), 0.00001);
         Assert::AreEqual(65923786.039772540, loss.TemporaryStrand_BeforeTemporaryStrandRemoval(), 0.00001);
         Assert::AreEqual(0., loss.TemporaryStrand_AfterTemporaryStrandRemoval(), 0.00001);
         Assert::AreEqual(0., loss.TemporaryStrand_AfterDeckPlacement(), 0.00001);
         Assert::AreEqual(0., loss.TemporaryStrand_AfterSIDL(), 0.00001);
         Assert::AreEqual(0., loss.TemporaryStrand_Final(), 0.00001);

         // Concrete limit exceptions
         BDSManager::SetEdition(BDSManager::Edition::ThirdEditionWith2005Interims); // max f'c = 15 ksi
         loss.SetFc(WBFL::Units::ConvertToSysUnits(20.0, WBFL::Units::Measure::KSI));
         Assert::ExpectException<XPsLosses>([&]() {loss.PermanentStrand_AfterTransfer(); });

         BDSManager::SetEdition(BDSManager::Edition::FourthEditionWith2009Interims); // max f'c = 10 ksi
         loss.SetFc(WBFL::Units::ConvertToSysUnits(13.0, WBFL::Units::Measure::KSI));
         Assert::ExpectException<XPsLosses>([&]() {loss.PermanentStrand_AfterTransfer(); });
      }

      // The creep term of the loss at hauling has the area of the permanent and the temporary strands, in both unit systems
      TEST_METHOD(LossesAtHauling_IncludeTheTemporaryStrands)
      {
         BDSAutoVersion av;
         BDSManager::SetEdition(BDSManager::Edition::ThirdEditionWith2005Interims);

         const Float64 ApsPerm = 0.0051799896399999995;
         const Float64 ApsTemp = 0.00055999887999999998;
         const Float64 Ag = 0.56485774124999988;
         for (auto units : { BDSManager::Units::US, BDSManager::Units::SI })
         {
            BDSManager::SetUnits(units);
            const bool bSI = (units == BDSManager::Units::SI);
            const auto& unit = bSI ? WBFL::Units::Measure::MPa : WBFL::Units::Measure::KSI;

            auto loss = CreateTestObject();
            const Float64 PpiPerm = ApsPerm * (1396186227.0505831 - loss.PermanentStrand_BeforeTransfer());
            const Float64 PpiTemp = ApsTemp * (1396188385.8038988 - loss.TemporaryStrand_BeforeTransfer());
            const Float64 fci = WBFL::Units::ConvertFromSysUnits(35852736.609413415, unit);
            const Float64 factors = (1.7 - 0.01 * 75) * (bSI ? 35 / (7 + fci) : 5 / (1 + fci));

            // fpi*Aps is the total prestress force
            const Float64 creep = 3 * WBFL::Units::ConvertFromSysUnits(PpiPerm + PpiTemp, unit) / Ag * factors;
            const Float64 shrinkage = (bSI ? 21 : 3) * factors;
            const Float64 relaxation = (bSI ? 17 : 2.5) / 4;
            const Float64 expected = WBFL::Units::ConvertToSysUnits(creep + shrinkage + relaxation, unit);
            Assert::AreEqual(expected, loss.PermanentStrand_TimeDependentLossesAtShipping(), 1.0);
            Assert::AreEqual(expected, loss.TemporaryStrand_TimeDependentLossesAtShipping(), 1.0);
         }
      }
	};
}
