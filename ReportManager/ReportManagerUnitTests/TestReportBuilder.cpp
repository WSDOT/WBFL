#include "pch.h"
#include "CppUnitTest.h"
#include <System/ExpectThrow.h>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using namespace WBFL::ReportMgr;
using WBFL::System::ExpectThrow;
using WBFL::System::XProgrammingError;

namespace ReportManagerUnitTests
{
   TEST_CLASS(TestReportBuilder)
   {
   public:
      TEST_METHOD(GetChapterBuilder_IndexPastEnd_Precondition)
      {
         ReportBuilder builder(_T("Alpha"));
         Assert::AreEqual((IndexType)0, builder.GetChapterBuilderCount());

         auto e = ExpectThrow<XProgrammingError>([&] { builder.GetChapterBuilder(0); });
         Assert::IsTrue(e.GetReasonCode() == XProgrammingError::Reason::IndexOutOfRange);
      }

      TEST_METHOD(GetChapterBuilder_Const_IndexPastEnd_Precondition)
      {
         const ReportBuilder builder(_T("Alpha"));

         auto e = ExpectThrow<XProgrammingError>([&] { builder.GetChapterBuilder(0); });
         Assert::IsTrue(e.GetReasonCode() == XProgrammingError::Reason::IndexOutOfRange);
      }

      TEST_METHOD(FindChapterBuilder_UnknownKey_ReturnsNull)
      {
         ReportBuilder builder(_T("Alpha"));
         Assert::IsNull(builder.FindChapterBuilder(_T("Junk")).get());
      }
   };
}
