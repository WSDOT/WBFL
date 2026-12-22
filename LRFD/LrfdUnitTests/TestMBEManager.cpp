#include "pch.h"
#include "CppUnitTest.h"
#include <System/ExpectThrow.h>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using WBFL::System::ExpectThrow;
using WBFL::System::XProgrammingError;
using namespace WBFL::LRFD;

namespace LrfdUnitTests
{
	TEST_CLASS(TestMBEManager)
	{
	public:
		
      TEST_METHOD(Version)
      {
         MBEAutoVersion av;

         Assert::IsTrue(MBEManager::GetLatestEdition() == MBEManager::SetEdition(MBEManager::Edition::ThirdEdition2018));
         Assert::IsTrue(MBEManager::Edition::ThirdEdition2018 == MBEManager::GetEdition());
      }

      TEST_METHOD(Strings)
      {
         MBEAutoVersion av;

         Assert::AreEqual(_T("The Manual for Bridge Evaluation"), MBEManager::GetSpecificationName());

         MBEManager::SetEdition(MBEManager::Edition::SecondEdition2011);
         Assert::AreEqual(_T("Second Edition 2011"), MBEManager::GetEditionAsString());
         Assert::AreEqual(_T("LRFR2011"), MBEManager::GetEditionAsString(true));

         Assert::AreEqual(_T("LRFR2008"), MBEManager::GetEditionAsString(MBEManager::Edition::FirstEdition2008, true));
         Assert::AreEqual(_T("First Edition 2008"), MBEManager::GetEditionAsString(MBEManager::Edition::FirstEdition2008, false));

         Assert::AreEqual(_T("LRFR2010"), MBEManager::GetEditionAsString(MBEManager::Edition::FirstEditionWith2010Interims, true));
         Assert::AreEqual(_T("First Edition 2008, with 2010 interim provisions"), MBEManager::GetEditionAsString(MBEManager::Edition::FirstEditionWith2010Interims, false));

         Assert::AreEqual(_T("LRFR2011"), MBEManager::GetEditionAsString(MBEManager::Edition::SecondEdition2011, true));
         Assert::AreEqual(_T("Second Edition 2011"), MBEManager::GetEditionAsString(MBEManager::Edition::SecondEdition2011, false));

         Assert::AreEqual(_T("LRFR2011i"), MBEManager::GetEditionAsString(MBEManager::Edition::SecondEditionWith2011Interims, true));
         Assert::AreEqual(_T("Second Edition 2011, with 2011 interim provisions"), MBEManager::GetEditionAsString(MBEManager::Edition::SecondEditionWith2011Interims, false));

         Assert::AreEqual(_T("LRFR2013"), MBEManager::GetEditionAsString(MBEManager::Edition::SecondEditionWith2013Interims, true));
         Assert::AreEqual(_T("Second Edition 2011, with 2011-2013 interim provisions"), MBEManager::GetEditionAsString(MBEManager::Edition::SecondEditionWith2013Interims, false));

         Assert::AreEqual(_T("LRFR2014"), MBEManager::GetEditionAsString(MBEManager::Edition::SecondEditionWith2014Interims, true));
         Assert::AreEqual(_T("Second Edition 2011, with 2011-2014 interim provisions"), MBEManager::GetEditionAsString(MBEManager::Edition::SecondEditionWith2014Interims, false));

         Assert::AreEqual(_T("LRFR2015"), MBEManager::GetEditionAsString(MBEManager::Edition::SecondEditionWith2015Interims, true));
         Assert::AreEqual(_T("Second Edition 2011, with 2011-2015 interim provisions"), MBEManager::GetEditionAsString(MBEManager::Edition::SecondEditionWith2015Interims, false));

         Assert::AreEqual(_T("LRFR2016"), MBEManager::GetEditionAsString(MBEManager::Edition::SecondEditionWith2016Interims, true));
         Assert::AreEqual(_T("Second Edition 2011, with 2011-2016 interim provisions"), MBEManager::GetEditionAsString(MBEManager::Edition::SecondEditionWith2016Interims, false));

         Assert::AreEqual(_T("LRFR2018"), MBEManager::GetEditionAsString(MBEManager::Edition::ThirdEdition2018, true));
         Assert::AreEqual(_T("Third Edition 2018"), MBEManager::GetEditionAsString(MBEManager::Edition::ThirdEdition2018, false));

         Assert::AreEqual(_T("LRFR2020"), MBEManager::GetEditionAsString(MBEManager::Edition::ThirdEditionWith2020Interims, true));
         Assert::AreEqual(_T("Third Edition 2018, with 2020 interim provisions"), MBEManager::GetEditionAsString(MBEManager::Edition::ThirdEditionWith2020Interims, false));

         // these will fail when new editions are added
         // this means more tests are required for the new editions and this test needs to be updated
         // for the new last version. also update the tests below
         Assert::AreEqual(_T("LRFR2020"), MBEManager::GetEditionAsString(MBEManager::Edition::LastEdition, true));
         Assert::AreEqual(_T("Third Edition 2018, with 2020 interim provisions"), MBEManager::GetEditionAsString(MBEManager::Edition::LastEdition, false));

         Assert::IsTrue(MBEManager::FindEdition(_T("LRFR2008")) == MBEManager::Edition::FirstEdition2008);
         Assert::IsTrue(MBEManager::FindEdition(_T("LRFR2010")) == MBEManager::Edition::FirstEditionWith2010Interims);
         Assert::IsTrue(MBEManager::FindEdition(_T("LRFR2011")) == MBEManager::Edition::SecondEdition2011);
         Assert::IsTrue(MBEManager::FindEdition(_T("LRFR2011i")) == MBEManager::Edition::SecondEditionWith2011Interims);
         Assert::IsTrue(MBEManager::FindEdition(_T("LRFR2013")) == MBEManager::Edition::SecondEditionWith2013Interims);
         Assert::IsTrue(MBEManager::FindEdition(_T("LRFR2014")) == MBEManager::Edition::SecondEditionWith2014Interims);
         Assert::IsTrue(MBEManager::FindEdition(_T("LRFR2015")) == MBEManager::Edition::SecondEditionWith2015Interims);
         Assert::IsTrue(MBEManager::FindEdition(_T("LRFR2016")) == MBEManager::Edition::SecondEditionWith2016Interims);
         Assert::IsTrue(MBEManager::FindEdition(_T("LRFR2018")) == MBEManager::Edition::ThirdEdition2018);
         Assert::IsTrue(MBEManager::FindEdition(_T("LRFR2020")) == MBEManager::Edition::ThirdEditionWith2020Interims);

         Assert::IsFalse(MBEManager::FindEdition(_T("BadVersion")).has_value());
         Assert::IsFalse(MBEManager::FindEdition(_T("")).has_value());
      }

		TEST_METHOD(EveryEditionRoundTrips)
		{
			// what is saved in a file has to come back as the same edition
			const auto last = static_cast<int>(MBEManager::GetLatestEdition());
			for (int i = 1; i <= last; i++)
			{
				const auto edition = static_cast<MBEManager::Edition>(i);
				Assert::IsTrue(MBEManager::FindEdition(MBEManager::GetEditionAsString(edition, true)) == edition);
			}
		}

		TEST_METHOD(FindEdition_NullName_Precondition)
		{
			ExpectThrow<XProgrammingError>([] { (void)MBEManager::FindEdition(nullptr); });
		}
	};
}
