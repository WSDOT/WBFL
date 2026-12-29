#include "pch.h"
#include "CppUnitTest.h"
#include <System/ExpectThrow.h>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using WBFL::System::ExpectThrow;
using WBFL::System::XProgrammingError;
using namespace WBFL::LRFD;

namespace LrfdUnitTests
{
	TEST_CLASS(TestStrandPool)
	{
	public:
		
		TEST_METHOD(StrandPoolTest)
		{
         BDSAutoVersion auto_ver;

         BDSManager::SetUnits(BDSManager::Units::US);

         const StrandPool* pPool = StrandPool::GetInstance();
         const WBFL::Materials::PsStrand* pStrand;
         WBFL::Materials::PsStrand::Grade grade;
         WBFL::Materials::PsStrand::Type type;
         WBFL::Materials::PsStrand::Size size[] = { 
            WBFL::Materials::PsStrand::Size::D635,// 1/4"
            WBFL::Materials::PsStrand::Size::D794,// 5/16"
            WBFL::Materials::PsStrand::Size::D953,// 3/8"
            WBFL::Materials::PsStrand::Size::D1111,// 7/16"
            WBFL::Materials::PsStrand::Size::D1270,// 1/2"
            WBFL::Materials::PsStrand::Size::D1524,// 0.6"
            WBFL::Materials::PsStrand::Size::D1778,// 0.7"
            WBFL::Materials::PsStrand::Size::D1320,// 1/2 HBS (Special)
            WBFL::Materials::PsStrand::Size::D1575// 0.62"
         };

         Int64 hashval;
         Int16 cGrade, cType, cCoating, cSize;
         Int16 nSize;

         for (cGrade = 0; cGrade < 3; cGrade++)
         {
            grade = (cGrade == 0 ? WBFL::Materials::PsStrand::Grade::Gr1725 : cGrade == 1 ? WBFL::Materials::PsStrand::Grade::Gr1860 : WBFL::Materials::PsStrand::Grade::Gr2070);
            nSize = (cGrade == 0 ? 0 : 2);

            for (cType = 0; cType < 2; cType++)
            {
               type = (cType == 0 ? WBFL::Materials::PsStrand::Type::StressRelieved : WBFL::Materials::PsStrand::Type::LowRelaxation);

               for (cCoating = 0; cCoating < 2; cCoating++)
               {
                  WBFL::Materials::PsStrand::Coating coating = (cCoating == 0 ? WBFL::Materials::PsStrand::Coating::None : WBFL::Materials::PsStrand::Coating::GritEpoxy);
                  for (cSize = nSize; cSize < sizeof(size) / sizeof(WBFL::Materials::PsStrand::Size); cSize++)
                  {
                     hashval = pPool->GetStrandKey(grade, type, coating, size[cSize]);
                     pStrand = pPool->FindStrand(hashval);
                     if (pStrand)
                     {
                        Assert::IsTrue(pStrand->GetGrade() == grade);
                        Assert::IsTrue(pStrand->GetType() == type);
                        Assert::IsTrue(pStrand->GetCoating() == coating);
                        Assert::IsTrue(pStrand->GetSize() == size[cSize]);
                     }
                  }
               }
            }
         }
      }

      TEST_METHOD(GetStrand_KnownStrand_SameAsFindStrand)
      {
         auto pool = WBFL::LRFD::StrandPool::GetInstance();
         const auto* found = pool->FindStrand(WBFL::Materials::PsStrand::Grade::Gr1860, WBFL::Materials::PsStrand::Type::LowRelaxation, WBFL::Materials::PsStrand::Coating::None, WBFL::Materials::PsStrand::Size::D1524);
         Assert::IsNotNull(found);
         Assert::IsTrue(found == pool->GetStrand(WBFL::Materials::PsStrand::Grade::Gr1860, WBFL::Materials::PsStrand::Type::LowRelaxation, WBFL::Materials::PsStrand::Coating::None, WBFL::Materials::PsStrand::Size::D1524));
         Assert::IsTrue(found == pool->GetStrand(pool->GetStrandKey(found)));
      }

      TEST_METHOD(FindStrand_UnknownKey_ReturnsNull)
      {
         Assert::IsNull(WBFL::LRFD::StrandPool::GetInstance()->FindStrand(-12345));
      }

      TEST_METHOD(GetStrand_UnknownKey_Precondition)
      {
         auto e = ExpectThrow<XProgrammingError>([] { WBFL::LRFD::StrandPool::GetInstance()->GetStrand(-12345); });
         Assert::IsTrue(e.GetReasonCode() == XProgrammingError::Reason::NotFound);
      }

      TEST_METHOD(StrandIterator)
      {
         StrandIter iter;
         WBFL::Materials::PsStrand::Grade grade;
         WBFL::Materials::PsStrand::Type type;
         Int16 cGrade, cType;
         Int16 nStrand;

         for (cGrade = 0; cGrade < 2; cGrade++)
         {
            grade = (cGrade == 0 ? WBFL::Materials::PsStrand::Grade::Gr1725 : WBFL::Materials::PsStrand::Grade::Gr1860);
            for (cType = 0; cType < 2; cType++)
            {
               nStrand = 0;

               type = (cType == 0 ? WBFL::Materials::PsStrand::Type::StressRelieved : WBFL::Materials::PsStrand::Type::LowRelaxation);

               iter.SetGrade(grade);
               iter.SetType(type);

               for (iter.Begin(); iter; iter.Next())
               {
                  const WBFL::Materials::PsStrand* pStrand = iter.GetCurrentStrand();
                  Assert::IsNotNull(pStrand);

                  Assert::IsTrue(pStrand->GetGrade() == grade);
                  Assert::IsTrue(pStrand->GetType() == type);
                  nStrand++;
               }

               Assert::IsTrue(nStrand == (cGrade == 0 ? 9 : 7));
            }
         }
      }

      // Checks every strand in the US and SI lists. The two lists have the same strands so a mistake in one of them is found by the comparison.
      TEST_METHOD(AllStrands_PropertiesAreConsistent)
      {
         using PsStrand = WBFL::Materials::PsStrand;
         const auto* pool = StrandPool::GetInstance();
         int nStrands = 0;
         for (auto grade : { PsStrand::Grade::Gr1725, PsStrand::Grade::Gr1860, PsStrand::Grade::Gr2070 })
         for (auto type : { PsStrand::Type::LowRelaxation, PsStrand::Type::StressRelieved })
         for (auto coating : { PsStrand::Coating::None, PsStrand::Coating::GritEpoxy })
         for (auto size : { PsStrand::Size::D635, PsStrand::Size::D794, PsStrand::Size::D953, PsStrand::Size::D1111, PsStrand::Size::D1270, PsStrand::Size::D1320, PsStrand::Size::D1524, PsStrand::Size::D1575, PsStrand::Size::D1778 })
         {
            const auto key = pool->GetStrandKey(grade, type, coating, size);
            const auto* us = pool->FindStrand(key, BDSManager::Units::US);
            const auto* si = pool->FindStrand(key, BDSManager::Units::SI);
            Assert::AreEqual(us == nullptr, si == nullptr);
            if (us == nullptr) continue;
            nStrands++;

            // LRFD Table 5.4.4.1-1, fpy is 90% of fpu for low relaxation strand and 85% for stress relieved strand
            const Float64 ratio = (type == PsStrand::Type::LowRelaxation ? 0.90 : 0.85);
            for (const auto* strand : { us, si })
            {
               Assert::AreEqual(ratio, strand->GetYieldStrength() / strand->GetUltimateStrength(), 1e-6, strand->GetName().c_str());
            }

            // the SI values are rounded
            Assert::AreEqual(1.0, si->GetNominalDiameter() / us->GetNominalDiameter(), 0.002, si->GetName().c_str());
            Assert::AreEqual(1.0, si->GetNominalArea() / us->GetNominalArea(), 0.002, si->GetName().c_str());
            Assert::AreEqual(1.0, si->GetUltimateStrength() / us->GetUltimateStrength(), 0.002, si->GetName().c_str());
         }
         Assert::AreEqual(2 * (2 * 9 + 2 * 7 + 1), nStrands);
      }
	};
}
