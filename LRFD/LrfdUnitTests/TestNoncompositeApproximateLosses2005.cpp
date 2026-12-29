#include "pch.h"
#include "CppUnitTest.h"

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using namespace WBFL::LRFD;

namespace LrfdUnitTests
{
	TEST_CLASS(TestNoncompositeApproximateLosses2005)
	{
	public:
		
      NoncompositeApproximateLosses2005 GetLossModel(WBFL::Materials::PsStrand::Grade grade, WBFL::Materials::PsStrand::Type type, NoncompositeApproximateLosses2005::BeamType beamType, NoncompositeApproximateLosses2005::Level level, Float64 fpj = 1396186227.0505831)
      {
         NoncompositeApproximateLosses2005 loss(
            grade,
            type,
            beamType,
            level,
            fpj, // fpj permanent strands
            0.56485774124999988,   // area of girder
            0.23197765412628035,   // moment of inertia of girder Ixx
            0.80689655343184530,  // Centroid of girder measured from bottom
            0.73344249937779116, // eccentricity of permanent ps strands with respect to CG of girder
            0.73344249937779116, // eccentricity of permanent ps strands with respect to CG of girder
            0.0051799896399999995,  // area of permanent strand
            2701223.1744837998,  // Dead load moment of girder only
            1.0, // K for elastic shortening of PT members
            33205846111.428368,  // Modulus of elasticity of girder at transfer
            41368543.759020001,   // 28 day strength of girder concrete
            0.95, // PPR
            86400.000000000000   // Time until prestress transfer
            );
            return loss;
      }

      TEST_METHOD(JackingStressOutOfRange)
      {
         BDSAutoVersion av;
         BDSManager::SetEdition(BDSManager::Edition::ThirdEditionWith2005Interims);
         auto loss = GetLossModel(WBFL::Materials::PsStrand::Grade::Gr1860, WBFL::Materials::PsStrand::Type::LowRelaxation, NoncompositeApproximateLosses2005::BeamType::BoxBeam, NoncompositeApproximateLosses2005::Level::Average, WBFL::Units::ConvertToSysUnits(134, WBFL::Units::Measure::KSI));
         Assert::ExpectException<XPsLosses>([&]() { loss.FinalLosses(); });
      }

      TEST_METHOD(BoxBeam)
		{
         auto loss = GetLossModel(WBFL::Materials::PsStrand::Grade::Gr1860, WBFL::Materials::PsStrand::Type::LowRelaxation, NoncompositeApproximateLosses2005::BeamType::BoxBeam, NoncompositeApproximateLosses2005::Level::Average);

         BDSAutoVersion av;

         BDSManager::SetEdition(BDSManager::Edition::ThirdEdition2004); // loss method became invalid in 2005
         Assert::ExpectException<XPsLosses>([&]() {loss.FinalLosses(); });

         BDSManager::SetEdition(BDSManager::Edition::FifthEdition2010); // loss method became invalid in 2010
         Assert::ExpectException<XPsLosses>([&]() {loss.FinalLosses(); });

         BDSManager::SetEdition(BDSManager::Edition::ThirdEditionWith2005Interims); // first time loss method was added to 

         loss.SetLevel(NoncompositeApproximateLosses2005::Level::Average);
         Assert::AreEqual(109087651.86937881, loss.ElasticShorteningLosses(), 0.00001);
         Assert::AreEqual(13649748.378800517, loss.RelaxationLossesAtXfer(), 0.00001);
         Assert::AreEqual(13649748.378800517, loss.ImmediatelyBeforeXferLosses(), 0.00001);
         Assert::AreEqual(122737400.24817932, loss.ImmediatelyAfterXferLosses(), 0.00001);
         Assert::AreEqual(129621437.11159602, loss.ApproxLosses(), 0.00001);
         Assert::AreEqual(225059340.60217431, loss.FinalLosses(), 0.00001);
         Assert::AreEqual(18434285.171043362, loss.GetFcgp(), 0.00001);
         Assert::AreEqual(1675426022.2403100, loss.GetFpy(), 0.00001);
         Assert::AreEqual(-6596451.7299161749, loss.GetP(), 0.00001);
         Assert::AreEqual(196500582855.34500, loss.GetEp(), 0.00001);

         loss.SetLevel(NoncompositeApproximateLosses2005::Level::UpperBound);
         Assert::AreEqual(109087651.86937881, loss.ElasticShorteningLosses(), 0.00001);
         Assert::AreEqual(13649748.378800517, loss.RelaxationLossesAtXfer(), 0.00001);
         Assert::AreEqual(13649748.378800517, loss.ImmediatelyBeforeXferLosses(), 0.00001);
         Assert::AreEqual(122737400.24817932, loss.ImmediatelyAfterXferLosses(), 0.00001);
         Assert::AreEqual(143410951.69793603, loss.ApproxLosses(), 0.00001);
         Assert::AreEqual(238848855.18851432, loss.FinalLosses(), 0.00001);
         Assert::AreEqual(18434285.171043362, loss.GetFcgp(), 0.00001);
         Assert::AreEqual(1675426022.2403100, loss.GetFpy(), 0.00001);
         Assert::AreEqual(-6596451.7299161749, loss.GetP(), 0.00001);
         Assert::AreEqual(196500582855.34500, loss.GetEp(), 0.00001);

         // Stress Relieved
         loss.SetStrandType(WBFL::Materials::PsStrand::Type::StressRelieved);

         loss.SetLevel(NoncompositeApproximateLosses2005::Level::Average);
         Assert::AreEqual(103474217.41441727, loss.ElasticShorteningLosses(), 0.1);
         Assert::AreEqual(64045214.07111965, loss.RelaxationLossesAtXfer(), 0.1);
         Assert::AreEqual(64045214.07111965, loss.ImmediatelyBeforeXferLosses(), 0.1);
         Assert::AreEqual(167519431.48553693, loss.ImmediatelyAfterXferLosses(), 0.1);
         Assert::AreEqual(157200466.28427601, loss.ApproxLosses(), 0.00001);
         Assert::AreEqual(196629469.6275736, loss.FinalLosses(), 0.1);
         Assert::AreEqual(17485693.375744406, loss.GetFcgp(), 0.1);
         Assert::AreEqual(1582346798.782515, loss.GetFpy(), 0.1);
         Assert::AreEqual(-6364481.272038938, loss.GetP(), 0.1);
         Assert::AreEqual(196500582855.34500, loss.GetEp(), 0.00001);

         loss.SetLevel(NoncompositeApproximateLosses2005::Level::UpperBound);
         Assert::AreEqual(103474217.41441727, loss.ElasticShorteningLosses(), 0.1);
         Assert::AreEqual(64045214.07111965, loss.RelaxationLossesAtXfer(), 0.1);
         Assert::AreEqual(64045214.07111965, loss.ImmediatelyBeforeXferLosses(), 0.1);
         Assert::AreEqual(167519431.48553693, loss.ImmediatelyAfterXferLosses(), 0.1);
         Assert::AreEqual(170989980.87061602, loss.ApproxLosses(), 0.00001);
         Assert::AreEqual(210418984.21391362, loss.FinalLosses(), 0.1);
         Assert::AreEqual(17485693.375744406, loss.GetFcgp(), 0.1);
         Assert::AreEqual(1582346798.782515, loss.GetFpy(), 0.1);
         Assert::AreEqual(-6364481.272038938, loss.GetP(), 0.1);
         Assert::AreEqual(196500582855.34500, loss.GetEp(), 0.00001);


         // Concrete limit exceptions
         loss.SetFc(WBFL::Units::ConvertToSysUnits(12.0, WBFL::Units::Measure::KSI)); // 10 ksi max
         Assert::ExpectException<XPsLosses>([&]() {loss.ElasticShorteningLosses(); });
      }

      TEST_METHOD(DoubleT)
      {
         auto loss = GetLossModel(WBFL::Materials::PsStrand::Grade::Gr1860, WBFL::Materials::PsStrand::Type::LowRelaxation, NoncompositeApproximateLosses2005::BeamType::DoubleT, NoncompositeApproximateLosses2005::Level::Average);

         BDSAutoVersion av;
         BDSManager::SetEdition(BDSManager::Edition::ThirdEditionWith2005Interims); // first time loss method was added to 

         loss.SetLevel(NoncompositeApproximateLosses2005::Level::Average);
         Assert::AreEqual(109087651.86937881, loss.ElasticShorteningLosses(), 0.00001);
         Assert::AreEqual(13649748.378800517, loss.RelaxationLossesAtXfer(), 0.00001);
         Assert::AreEqual(13649748.378800517, loss.ImmediatelyBeforeXferLosses(), 0.00001);
         Assert::AreEqual(122737400.24817932, loss.ImmediatelyAfterXferLosses(), 0.00001);
         Assert::AreEqual(211669048.90031904, loss.ApproxLosses(), 0.00001);
         Assert::AreEqual(307106952.39089733, loss.FinalLosses(), 0.00001);
         Assert::AreEqual(18434285.171043362, loss.GetFcgp(), 0.00001);
         Assert::AreEqual(1675426022.2403100, loss.GetFpy(), 0.00001);
         Assert::AreEqual(-6596451.7299161749, loss.GetP(), 0.00001);
         Assert::AreEqual(196500582855.34500, loss.GetEp(), 0.00001);

         loss.SetLevel(NoncompositeApproximateLosses2005::Level::UpperBound);
         Assert::AreEqual(109087651.86937881, loss.ElasticShorteningLosses(), 0.00001);
         Assert::AreEqual(13649748.378800517, loss.RelaxationLossesAtXfer(), 0.00001);
         Assert::AreEqual(13649748.378800517, loss.ImmediatelyBeforeXferLosses(), 0.00001);
         Assert::AreEqual(122737400.24817932, loss.ImmediatelyAfterXferLosses(), 0.00001);
         Assert::AreEqual(253037592.65933904, loss.ApproxLosses(), 0.00001);
         Assert::AreEqual(348475496.14991736, loss.FinalLosses(), 0.00001);
         Assert::AreEqual(18434285.171043362, loss.GetFcgp(), 0.00001);
         Assert::AreEqual(1675426022.2403100, loss.GetFpy(), 0.00001);
         Assert::AreEqual(-6596451.7299161749, loss.GetP(), 0.00001);
         Assert::AreEqual(196500582855.34500, loss.GetEp(), 0.00001);

         // Stress Relieved
         loss.SetStrandType(WBFL::Materials::PsStrand::Type::StressRelieved);

         loss.SetLevel(NoncompositeApproximateLosses2005::Level::Average);
         Assert::AreEqual(103474217.41441727, loss.ElasticShorteningLosses(), 0.1);
         Assert::AreEqual(64045214.07111965, loss.RelaxationLossesAtXfer(), 0.1);
         Assert::AreEqual(64045214.07111965, loss.ImmediatelyBeforeXferLosses(), 0.1);
         Assert::AreEqual(167519431.48553693, loss.ImmediatelyAfterXferLosses(), 0.1);
         Assert::AreEqual(266827107.24567905, loss.ApproxLosses(), 0.00001);
         Assert::AreEqual(306256110.5889767, loss.FinalLosses(), 0.1);
         Assert::AreEqual(17485693.375744406, loss.GetFcgp(), 0.1);
         Assert::AreEqual(1582346798.782515, loss.GetFpy(), 0.1);
         Assert::AreEqual(-6364481.272038938, loss.GetP(), 0.1);
         Assert::AreEqual(196500582855.34500, loss.GetEp(), 0.00001);

         loss.SetLevel(NoncompositeApproximateLosses2005::Level::UpperBound);
         Assert::AreEqual(103474217.41441727, loss.ElasticShorteningLosses(), 0.1);
         Assert::AreEqual(64045214.07111965, loss.RelaxationLossesAtXfer(), 0.1);
         Assert::AreEqual(64045214.07111965, loss.ImmediatelyBeforeXferLosses(), 0.1);
         Assert::AreEqual(167519431.48553693, loss.ImmediatelyAfterXferLosses(), 0.1);
         Assert::AreEqual(308195651.00469905, loss.ApproxLosses(), 0.00001);
         Assert::AreEqual(347624654.34799665, loss.FinalLosses(), 0.1);
         Assert::AreEqual(17485693.375744406, loss.GetFcgp(), 0.1);
         Assert::AreEqual(1582346798.782515, loss.GetFpy(), 0.1);
         Assert::AreEqual(-6364481.272038938, loss.GetP(), 0.1);
         Assert::AreEqual(196500582855.34500, loss.GetEp(), 0.00001);
      }

      TEST_METHOD(HollowCore)
      {
         auto loss = GetLossModel(WBFL::Materials::PsStrand::Grade::Gr1860, WBFL::Materials::PsStrand::Type::LowRelaxation, NoncompositeApproximateLosses2005::BeamType::HollowCore, NoncompositeApproximateLosses2005::Level::Average);

         BDSAutoVersion av;
         BDSManager::SetEdition(BDSManager::Edition::ThirdEditionWith2005Interims); // first time loss method was added to 

         loss.SetLevel(NoncompositeApproximateLosses2005::Level::Average);
         Assert::AreEqual(109087651.86937881, loss.ElasticShorteningLosses(), 0.00001);
         Assert::AreEqual(13649748.378800517, loss.RelaxationLossesAtXfer(), 0.00001);
         Assert::AreEqual(13649748.378800517, loss.ImmediatelyBeforeXferLosses(), 0.00001);
         Assert::AreEqual(122737400.24817932, loss.ImmediatelyAfterXferLosses(), 0.00001);
         Assert::AreEqual(211669048.90031904, loss.ApproxLosses(), 0.00001);
         Assert::AreEqual(307106952.39089733, loss.FinalLosses(), 0.00001);
         Assert::AreEqual(18434285.171043362, loss.GetFcgp(), 0.00001);
         Assert::AreEqual(1675426022.2403100, loss.GetFpy(), 0.00001);
         Assert::AreEqual(-6596451.7299161749, loss.GetP(), 0.00001);
         Assert::AreEqual(196500582855.34500, loss.GetEp(), 0.00001);

         loss.SetLevel(NoncompositeApproximateLosses2005::Level::UpperBound);
         Assert::AreEqual(109087651.86937881, loss.ElasticShorteningLosses(), 0.00001);
         Assert::AreEqual(13649748.378800517, loss.RelaxationLossesAtXfer(), 0.00001);
         Assert::AreEqual(13649748.378800517, loss.ImmediatelyBeforeXferLosses(), 0.00001);
         Assert::AreEqual(122737400.24817932, loss.ImmediatelyAfterXferLosses(), 0.00001);
         Assert::AreEqual(253037592.65933904, loss.ApproxLosses(), 0.00001);
         Assert::AreEqual(348475496.14991736, loss.FinalLosses(), 0.00001);
         Assert::AreEqual(18434285.171043362, loss.GetFcgp(), 0.00001);
         Assert::AreEqual(1675426022.2403100, loss.GetFpy(), 0.00001);
         Assert::AreEqual(-6596451.7299161749, loss.GetP(), 0.00001);
         Assert::AreEqual(196500582855.34500, loss.GetEp(), 0.00001);

         // Stress Relieved
         loss.SetStrandType(WBFL::Materials::PsStrand::Type::StressRelieved);

         loss.SetLevel(NoncompositeApproximateLosses2005::Level::Average);
         Assert::AreEqual(103474217.41441727, loss.ElasticShorteningLosses(), 0.1);
         Assert::AreEqual(64045214.07111965, loss.RelaxationLossesAtXfer(), 0.1);
         Assert::AreEqual(64045214.07111965, loss.ImmediatelyBeforeXferLosses(), 0.1);
         Assert::AreEqual(167519431.48553693, loss.ImmediatelyAfterXferLosses(), 0.1);
         Assert::AreEqual(266827107.24567905, loss.ApproxLosses(), 0.00001);
         Assert::AreEqual(306256110.5889767, loss.FinalLosses(), 0.1);
         Assert::AreEqual(17485693.375744406, loss.GetFcgp(), 0.1);
         Assert::AreEqual(1582346798.782515, loss.GetFpy(), 0.1);
         Assert::AreEqual(-6364481.272038938, loss.GetP(), 0.1);
         Assert::AreEqual(196500582855.34500, loss.GetEp(), 0.00001);

         loss.SetLevel(NoncompositeApproximateLosses2005::Level::UpperBound);
         Assert::AreEqual(103474217.41441727, loss.ElasticShorteningLosses(), 0.1);
         Assert::AreEqual(64045214.07111965, loss.RelaxationLossesAtXfer(), 0.1);
         Assert::AreEqual(64045214.07111965, loss.ImmediatelyBeforeXferLosses(), 0.1);
         Assert::AreEqual(167519431.48553693, loss.ImmediatelyAfterXferLosses(), 0.1);
         Assert::AreEqual(308195651.00469905, loss.ApproxLosses(), 0.00001);
         Assert::AreEqual(347624654.34799665, loss.FinalLosses(), 0.1);
         Assert::AreEqual(17485693.375744406, loss.GetFcgp(), 0.1);
         Assert::AreEqual(1582346798.782515, loss.GetFpy(), 0.1);
         Assert::AreEqual(-6364481.272038938, loss.GetP(), 0.1);
         Assert::AreEqual(196500582855.34500, loss.GetEp(), 0.00001);
      }

      TEST_METHOD(SingleT)
      {
         auto loss = GetLossModel(WBFL::Materials::PsStrand::Grade::Gr1860, WBFL::Materials::PsStrand::Type::LowRelaxation, NoncompositeApproximateLosses2005::BeamType::SingleT, NoncompositeApproximateLosses2005::Level::Average);

         BDSAutoVersion av;
         BDSManager::SetEdition(BDSManager::Edition::ThirdEditionWith2005Interims); // first time loss method was added to 

         loss.SetLevel(NoncompositeApproximateLosses2005::Level::Average);
         Assert::AreEqual(109087651.86937881, loss.ElasticShorteningLosses(), 0.00001);
         Assert::AreEqual(13649748.378800517, loss.RelaxationLossesAtXfer(), 0.00001);
         Assert::AreEqual(13649748.378800517, loss.ImmediatelyBeforeXferLosses(), 0.00001);
         Assert::AreEqual(122737400.24817932, loss.ImmediatelyAfterXferLosses(), 0.00001);
         Assert::AreEqual(211669048.90031904, loss.ApproxLosses(), 0.00001);
         Assert::AreEqual(307106952.39089733, loss.FinalLosses(), 0.00001);
         Assert::AreEqual(18434285.171043362, loss.GetFcgp(), 0.00001);
         Assert::AreEqual(1675426022.2403100, loss.GetFpy(), 0.00001);
         Assert::AreEqual(-6596451.7299161749, loss.GetP(), 0.00001);
         Assert::AreEqual(196500582855.34500, loss.GetEp(), 0.00001);

         loss.SetLevel(NoncompositeApproximateLosses2005::Level::UpperBound);
         Assert::AreEqual(109087651.86937881, loss.ElasticShorteningLosses(), 0.00001);
         Assert::AreEqual(13649748.378800517, loss.RelaxationLossesAtXfer(), 0.00001);
         Assert::AreEqual(13649748.378800517, loss.ImmediatelyBeforeXferLosses(), 0.00001);
         Assert::AreEqual(122737400.24817932, loss.ImmediatelyAfterXferLosses(), 0.00001);
         Assert::AreEqual(253037592.65933904, loss.ApproxLosses(), 0.00001);
         Assert::AreEqual(348475496.14991736, loss.FinalLosses(), 0.00001);
         Assert::AreEqual(18434285.171043362, loss.GetFcgp(), 0.00001);
         Assert::AreEqual(1675426022.2403100, loss.GetFpy(), 0.00001);
         Assert::AreEqual(-6596451.7299161749, loss.GetP(), 0.00001);
         Assert::AreEqual(196500582855.34500, loss.GetEp(), 0.00001);

         // Stress Relieved
         loss.SetStrandType(WBFL::Materials::PsStrand::Type::StressRelieved);

         loss.SetLevel(NoncompositeApproximateLosses2005::Level::Average);
         Assert::AreEqual(103474217.41441727, loss.ElasticShorteningLosses(), 0.1);
         Assert::AreEqual(64045214.07111965, loss.RelaxationLossesAtXfer(), 0.1);
         Assert::AreEqual(64045214.07111965, loss.ImmediatelyBeforeXferLosses(), 0.1);
         Assert::AreEqual(167519431.48553693, loss.ImmediatelyAfterXferLosses(), 0.1);
         Assert::AreEqual(266827107.24567905, loss.ApproxLosses(), 0.00001);
         Assert::AreEqual(306256110.5889767, loss.FinalLosses(), 0.1);
         Assert::AreEqual(17485693.375744406, loss.GetFcgp(), 0.1);
         Assert::AreEqual(1582346798.782515, loss.GetFpy(), 0.1);
         Assert::AreEqual(-6364481.272038938, loss.GetP(), 0.1);
         Assert::AreEqual(196500582855.34500, loss.GetEp(), 0.00001);

         loss.SetLevel(NoncompositeApproximateLosses2005::Level::UpperBound);
         Assert::AreEqual(103474217.41441727, loss.ElasticShorteningLosses(), 0.1);
         Assert::AreEqual(64045214.07111965, loss.RelaxationLossesAtXfer(), 0.1);
         Assert::AreEqual(64045214.07111965, loss.ImmediatelyBeforeXferLosses(), 0.1);
         Assert::AreEqual(167519431.48553693, loss.ImmediatelyAfterXferLosses(), 0.1);
         Assert::AreEqual(308195651.00469905, loss.ApproxLosses(), 0.00001);
         Assert::AreEqual(347624654.34799665, loss.FinalLosses(), 0.1);
         Assert::AreEqual(17485693.375744406, loss.GetFcgp(), 0.1);
         Assert::AreEqual(1582346798.782515, loss.GetFpy(), 0.1);
         Assert::AreEqual(-6364481.272038938, loss.GetP(), 0.1);
         Assert::AreEqual(196500582855.34500, loss.GetEp(), 0.00001);
      }

      TEST_METHOD(VoidedSlab)
      {
         auto loss = GetLossModel(WBFL::Materials::PsStrand::Grade::Gr1860, WBFL::Materials::PsStrand::Type::LowRelaxation, NoncompositeApproximateLosses2005::BeamType::VoidedSlab, NoncompositeApproximateLosses2005::Level::Average);

         BDSAutoVersion av;
         BDSManager::SetEdition(BDSManager::Edition::ThirdEditionWith2005Interims); // first time loss method was added to 

         loss.SetLevel(NoncompositeApproximateLosses2005::Level::Average);
         Assert::AreEqual(109087651.86937881, loss.ElasticShorteningLosses(), 0.00001);
         Assert::AreEqual(13649748.378800517, loss.RelaxationLossesAtXfer(), 0.00001);
         Assert::AreEqual(13649748.378800517, loss.ImmediatelyBeforeXferLosses(), 0.00001);
         Assert::AreEqual(122737400.24817932, loss.ImmediatelyAfterXferLosses(), 0.00001);
         Assert::AreEqual(211669048.90031904, loss.ApproxLosses(), 0.00001);
         Assert::AreEqual(307106952.39089733, loss.FinalLosses(), 0.00001);
         Assert::AreEqual(18434285.171043362, loss.GetFcgp(), 0.00001);
         Assert::AreEqual(1675426022.2403100, loss.GetFpy(), 0.00001);
         Assert::AreEqual(-6596451.7299161749, loss.GetP(), 0.00001);
         Assert::AreEqual(196500582855.34500, loss.GetEp(), 0.00001);

         loss.SetLevel(NoncompositeApproximateLosses2005::Level::UpperBound);
         Assert::AreEqual(109087651.86937881, loss.ElasticShorteningLosses(), 0.00001);
         Assert::AreEqual(13649748.378800517, loss.RelaxationLossesAtXfer(), 0.00001);
         Assert::AreEqual(13649748.378800517, loss.ImmediatelyBeforeXferLosses(), 0.00001);
         Assert::AreEqual(122737400.24817932, loss.ImmediatelyAfterXferLosses(), 0.00001);
         Assert::AreEqual(253037592.65933904, loss.ApproxLosses(), 0.00001);
         Assert::AreEqual(348475496.14991736, loss.FinalLosses(), 0.00001);
         Assert::AreEqual(18434285.171043362, loss.GetFcgp(), 0.00001);
         Assert::AreEqual(1675426022.2403100, loss.GetFpy(), 0.00001);
         Assert::AreEqual(-6596451.7299161749, loss.GetP(), 0.00001);
         Assert::AreEqual(196500582855.34500, loss.GetEp(), 0.00001);

         // Stress Relieved
         loss.SetStrandType(WBFL::Materials::PsStrand::Type::StressRelieved);

         loss.SetLevel(NoncompositeApproximateLosses2005::Level::Average);
         Assert::AreEqual(103474217.41441727, loss.ElasticShorteningLosses(), 0.1);
         Assert::AreEqual(64045214.07111965, loss.RelaxationLossesAtXfer(), 0.1);
         Assert::AreEqual(64045214.07111965, loss.ImmediatelyBeforeXferLosses(), 0.1);
         Assert::AreEqual(167519431.48553693, loss.ImmediatelyAfterXferLosses(), 0.1);
         Assert::AreEqual(266827107.24567905, loss.ApproxLosses(), 0.00001);
         Assert::AreEqual(306256110.5889767, loss.FinalLosses(), 0.1);
         Assert::AreEqual(17485693.375744406, loss.GetFcgp(), 0.1);
         Assert::AreEqual(1582346798.782515, loss.GetFpy(), 0.1);
         Assert::AreEqual(-6364481.272038938, loss.GetP(), 0.1);
         Assert::AreEqual(196500582855.34500, loss.GetEp(), 0.00001);

         loss.SetLevel(NoncompositeApproximateLosses2005::Level::UpperBound);
         Assert::AreEqual(103474217.41441727, loss.ElasticShorteningLosses(), 0.1);
         Assert::AreEqual(64045214.07111965, loss.RelaxationLossesAtXfer(), 0.1);
         Assert::AreEqual(64045214.07111965, loss.ImmediatelyBeforeXferLosses(), 0.1);
         Assert::AreEqual(167519431.48553693, loss.ImmediatelyAfterXferLosses(), 0.1);
         Assert::AreEqual(308195651.00469905, loss.ApproxLosses(), 0.00001);
         Assert::AreEqual(347624654.34799665, loss.FinalLosses(), 0.1);
         Assert::AreEqual(17485693.375744406, loss.GetFcgp(), 0.1);
         Assert::AreEqual(1582346798.782515, loss.GetFpy(), 0.1);
         Assert::AreEqual(-6364481.272038938, loss.GetP(), 0.1);
         Assert::AreEqual(196500582855.34500, loss.GetEp(), 0.00001);
      }

      TEST_METHOD(SolidSlab)
      {
         auto loss = GetLossModel(WBFL::Materials::PsStrand::Grade::Gr1860, WBFL::Materials::PsStrand::Type::LowRelaxation, NoncompositeApproximateLosses2005::BeamType::SolidSlab, NoncompositeApproximateLosses2005::Level::Average);

         BDSAutoVersion av;
         BDSManager::SetEdition(BDSManager::Edition::ThirdEditionWith2005Interims); // first time loss method was added to 

         loss.SetLevel(NoncompositeApproximateLosses2005::Level::Average);
         Assert::AreEqual(109087651.86937881, loss.ElasticShorteningLosses(), 0.00001);
         Assert::AreEqual(13649748.378800517, loss.RelaxationLossesAtXfer(), 0.00001);
         Assert::AreEqual(13649748.378800517, loss.ImmediatelyBeforeXferLosses(), 0.00001);
         Assert::AreEqual(122737400.24817932, loss.ImmediatelyAfterXferLosses(), 0.00001);
         Assert::AreEqual(164095223.57744601, loss.ApproxLosses(), 0.00001);
         Assert::AreEqual(259533127.06802428, loss.FinalLosses(), 0.00001);
         Assert::AreEqual(18434285.171043362, loss.GetFcgp(), 0.00001);
         Assert::AreEqual(1675426022.2403100, loss.GetFpy(), 0.00001);
         Assert::AreEqual(-6596451.7299161749, loss.GetP(), 0.00001);
         Assert::AreEqual(196500582855.34500, loss.GetEp(), 0.00001);

         loss.SetLevel(NoncompositeApproximateLosses2005::Level::UpperBound);
         Assert::AreEqual(109087651.86937881, loss.ElasticShorteningLosses(), 0.00001);
         Assert::AreEqual(13649748.378800517, loss.RelaxationLossesAtXfer(), 0.00001);
         Assert::AreEqual(13649748.378800517, loss.ImmediatelyBeforeXferLosses(), 0.00001);
         Assert::AreEqual(122737400.24817932, loss.ImmediatelyAfterXferLosses(), 0.00001);
         Assert::AreEqual(184779495.45695600, loss.ApproxLosses(), 0.00001);
         Assert::AreEqual(280217398.94753432, loss.FinalLosses(), 0.00001);
         Assert::AreEqual(18434285.171043362, loss.GetFcgp(), 0.00001);
         Assert::AreEqual(1675426022.2403100, loss.GetFpy(), 0.00001);
         Assert::AreEqual(-6596451.7299161749, loss.GetP(), 0.00001);
         Assert::AreEqual(196500582855.34500, loss.GetEp(), 0.00001);

         // Stress Relieved
         loss.SetStrandType(WBFL::Materials::PsStrand::Type::StressRelieved);

         loss.SetLevel(NoncompositeApproximateLosses2005::Level::Average);
         Assert::AreEqual(103474217.41441727, loss.ElasticShorteningLosses(), 0.1);
         Assert::AreEqual(64045214.07111965, loss.RelaxationLossesAtXfer(), 0.1);
         Assert::AreEqual(64045214.07111965, loss.ImmediatelyBeforeXferLosses(), 0.1);
         Assert::AreEqual(167519431.48553693, loss.ImmediatelyAfterXferLosses(), 0.1);
         Assert::AreEqual(205463767.33646601, loss.ApproxLosses(), 0.00001);
         Assert::AreEqual(244892770.67976362, loss.FinalLosses(), 0.1);
         Assert::AreEqual(17485693.375744406, loss.GetFcgp(), 0.1);
         Assert::AreEqual(1582346798.782515, loss.GetFpy(), 0.1);
         Assert::AreEqual(-6364481.272038938, loss.GetP(), 0.1);
         Assert::AreEqual(196500582855.34500, loss.GetEp(), 0.00001);

         loss.SetLevel(NoncompositeApproximateLosses2005::Level::UpperBound);
         Assert::AreEqual(103474217.41441727, loss.ElasticShorteningLosses(), 0.1);
         Assert::AreEqual(64045214.07111965, loss.RelaxationLossesAtXfer(), 0.1);
         Assert::AreEqual(64045214.07111965, loss.ImmediatelyBeforeXferLosses(), 0.1);
         Assert::AreEqual(167519431.48553693, loss.ImmediatelyAfterXferLosses(), 0.1);
         Assert::AreEqual(226148039.21597600, loss.ApproxLosses(), 0.00001);
         Assert::AreEqual(265577042.55927363, loss.FinalLosses(), 0.1);
         Assert::AreEqual(17485693.375744406, loss.GetFcgp(), 0.1);
         Assert::AreEqual(1582346798.782515, loss.GetFpy(), 0.1);
         Assert::AreEqual(-6364481.272038938, loss.GetP(), 0.1);
         Assert::AreEqual(196500582855.34500, loss.GetEp(), 0.00001);
      }

      // K = (N-1)/2N is the coefficient for the elastic shortening of post-tensioned members, LRFD 5.9.5.2.3b
      TEST_METHOD(ElasticShortening_UsesTheCoefficientForPostTensionedMembers)
      {
         BDSAutoVersion av;
         BDSManager::SetEdition(BDSManager::Edition::ThirdEditionWith2005Interims);
         auto loss = GetLossModel(WBFL::Materials::PsStrand::Grade::Gr1860, WBFL::Materials::PsStrand::Type::LowRelaxation, NoncompositeApproximateLosses2005::BeamType::BoxBeam, NoncompositeApproximateLosses2005::Level::Average);
         loss.SetK(0.5);
         Assert::AreEqual(57760743.816141754, loss.ElasticShorteningLosses(), 0.1); // fES = K(Ep/Eci)fcgp, solved for fES
      }

      // The object is created in memory that isn't zero, so a value that isn't initialized is found every time
      TEST_METHOD(DefaultObject_TimeToTransferIsInitialized)
      {
         alignas(NoncompositeApproximateLosses2005) unsigned char memory[sizeof(NoncompositeApproximateLosses2005)];
         memset(memory, 0x55, sizeof(memory));
         auto* loss = new (memory) NoncompositeApproximateLosses2005;
         const Float64 time = loss->GetTimeToXfer();
         loss->~NoncompositeApproximateLosses2005();
         Assert::AreEqual(0.0, time);
      }
   };
}
