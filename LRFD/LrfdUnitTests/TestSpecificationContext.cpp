#include "pch.h"
#include "CppUnitTest.h"
#include <future>
#include <memory>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using namespace WBFL::LRFD;

namespace LrfdUnitTests
{
   /// Each project has its own editions and units
   TEST_CLASS(TestSpecificationContext)
   {
      static void Set(BDSManager::Edition bdsEdition, BDSManager::Units bdsUnits, MBEManager::Edition mbeEdition)
      {
         BDSManager::SetEdition(bdsEdition);
         BDSManager::SetUnits(bdsUnits);
         MBEManager::SetEdition(mbeEdition);
      }

      static bool Is(BDSManager::Edition bdsEdition, BDSManager::Units bdsUnits, MBEManager::Edition mbeEdition)
      {
         return BDSManager::GetEdition() == bdsEdition && BDSManager::GetUnits() == bdsUnits && MBEManager::GetEdition() == mbeEdition;
      }

      static void SetOld() { Set(BDSManager::Edition::SecondEdition1998, BDSManager::Units::SI, MBEManager::Edition::FirstEdition2008); }
      static bool IsOld() { return Is(BDSManager::Edition::SecondEdition1998, BDSManager::Units::SI, MBEManager::Edition::FirstEdition2008); }
      static bool IsLatest() { return Is(BDSManager::GetLatestEdition(), BDSManager::Units::US, MBEManager::GetLatestEdition()); }

   public:
      TEST_METHOD(ANewProject_HasTheLatestEditions_WhateverWasSetBefore)
      {
         const BDSAutoVersion bds;
         const MBEAutoVersion mbe;
         SetOld(); // without a project
         {
            const SpecificationContext project;
            Assert::IsTrue(IsLatest());
         }
         Assert::IsTrue(IsOld());
      }

      TEST_METHOD(AClosedProject_LeavesNothingBehind)
      {
         {
            const SpecificationContext project;
            SetOld();
            Assert::IsTrue(IsOld());
         }
         Assert::IsTrue(IsLatest());

         const SpecificationContext next;
         Assert::IsTrue(IsLatest());
      }

      TEST_METHOD(OpenProjects_KeepTheirOwnEditions)
      {
         SpecificationContext first;
         SetOld();
         {
            SpecificationContext second;
            Assert::IsTrue(IsLatest());
            BDSManager::SetEdition(BDSManager::Edition::NinthEdition2020);

            first.MakeCurrent();
            Assert::IsTrue(IsOld());
            second.MakeCurrent();
            Assert::IsTrue(BDSManager::Edition::NinthEdition2020 == BDSManager::GetEdition());
         }
         Assert::IsTrue(IsOld()); // the project before it
      }

      TEST_METHOD(ClosingAnEarlierProject_ChangesNothing)
      {
         auto pFirst = std::make_unique<SpecificationContext>();
         const SpecificationContext second;
         SetOld();
         pFirst.reset();
         Assert::IsTrue(IsOld());
      }

      TEST_METHOD(OtherThreads_UseTheEditionsOfTheProject)
      {
         const SpecificationContext project;
         SetOld();
         Assert::IsTrue(std::async(std::launch::async, [] { return IsOld(); }).get());
      }

      TEST_METHOD(AutoVersion_RestoresTheProjectItWasCreatedIn)
      {
         const SpecificationContext first;
         SetOld();
         std::unique_ptr<SpecificationContext> pSecond;
         {
            const BDSAutoVersion bds;
            const MBEAutoVersion mbe;
            Set(BDSManager::Edition::NinthEdition2020, BDSManager::Units::US, MBEManager::Edition::SecondEdition2011);
            pSecond = std::make_unique<SpecificationContext>();
         }
         Assert::IsTrue(IsLatest()); // the second project hasn't changed
         pSecond.reset();
         Assert::IsTrue(IsOld());
      }

      TEST_METHOD(AutoVersion_CanOutliveItsProject)
      {
         auto pProject = std::make_unique<SpecificationContext>();
         {
            const BDSAutoVersion bds;
            const MBEAutoVersion mbe;
            SetOld();
            pProject.reset();
         }
         Assert::IsTrue(IsLatest());
      }
   };
}
