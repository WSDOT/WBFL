#include "pch.h"
#include "CppUnitTest.h"
#include <EAF\MailMessage.h>
#include <System\ExpectThrow.h>
#include <System\XProgrammingError.h>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using namespace WBFL::EAF;

// Opening a message needs a mail program and a user, so it is tried by hand (Help > Create Problem Report)
namespace EAFUnitTests
{
   TEST_CLASS(TestMailMessage)
   {
   public:
      TEST_METHOD(SplitMailAddresses_SemicolonsCommasAndBlanks)
      {
         Assert::IsTrue(SplitMailAddresses(L"").empty()); // no address in the registry
         Assert::IsTrue(SplitMailAddresses(L" ; ,").empty());
         Assert::IsTrue(SplitMailAddresses(L"a@example.com") == std::vector<std::wstring>{ L"a@example.com" });
         Assert::IsTrue(SplitMailAddresses(L" a@example.com; b@example.com ,c@example.com;") == std::vector<std::wstring>{ L"a@example.com", L"b@example.com", L"c@example.com" });
      }

      TEST_METHOD(MakeMailToAddress_WithoutAnAddress_LeavesToBlank)
      {
         Assert::AreEqual(L"mailto:?subject=Problem&body=Text", MakeMailToAddress(L"", L"Problem", L"Text").c_str());
      }

      TEST_METHOD(MakeMailToAddress_EncodesWhatIsNotPlain)
      {
         Assert::AreEqual(L"mailto:a%2Bb@example.com,c@example.com?subject=A%20%26%20B%3F&body=One%0D%0A%C3%A9", MakeMailToAddress(L"a+b@example.com;c@example.com", L"A & B?", L"One\r\n\x00E9").c_str());
      }

      TEST_METHOD(MakeMailToAddress_CutsOffALongText)
      {
         auto address = MakeMailToAddress(L"a@example.com", L"Problem", std::wstring(5000, L' ')); // three characters each when encoded
         Assert::IsTrue(address.size() <= 1900 && 1000 < address.size());
         Assert::IsTrue(address.starts_with(L"mailto:a@example.com?subject=Problem&body=%20"));
         Assert::AreEqual((size_t)0, (address.size() - std::wstring(L"mailto:a@example.com?subject=Problem&body=").size()) % 3); // no letter is cut in two
      }

      TEST_METHOD(OpenMailMessage_NeedsAFile)
      {
         WBFL::System::ExpectThrow<WBFL::System::XProgrammingError>([] { OpenMailMessage(nullptr, L"", L"", L"", {}); });
      }
   };
}
