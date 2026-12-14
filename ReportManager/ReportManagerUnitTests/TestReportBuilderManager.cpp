#include "pch.h"
#include "CppUnitTest.h"
#include <System/ExpectThrow.h>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using namespace WBFL::ReportMgr;
using WBFL::System::ExpectThrow;
using WBFL::System::XProgrammingError;

namespace ReportManagerUnitTests
{
   namespace
   {
      std::shared_ptr<ReportBuilderManager> CreateManagerWithAlpha()
      {
         auto mgr = ReportBuilderManager::Create();
         auto builder = std::make_shared<ReportBuilder>(_T("Alpha"));
         mgr->AddReportBuilder(builder);
         return mgr;
      }
   }

   TEST_CLASS(TestReportBuilderManager)
   {
   public:
      TEST_METHOD(FindReportBuilder_UnknownName_ReturnsNull)
      {
         auto mgr = CreateManagerWithAlpha();
         Assert::IsNotNull(mgr->FindReportBuilder(_T("Alpha")).get());
         Assert::IsNull(mgr->FindReportBuilder(_T("Junk")).get());
      }

      TEST_METHOD(GetReportDescription_UnknownName_Precondition)
      {
         auto mgr = CreateManagerWithAlpha();

         auto e = ExpectThrow<XProgrammingError>([&] { mgr->GetReportDescription(_T("Junk")); });
         Assert::IsTrue(e.GetReasonCode() == XProgrammingError::Reason::NotFound);
      }

      TEST_METHOD(GetMenuBitmap_UnknownName_Precondition)
      {
         auto mgr = CreateManagerWithAlpha();

         auto e = ExpectThrow<XProgrammingError>([&] { mgr->GetMenuBitmap(_T("Junk")); });
         Assert::IsTrue(e.GetReasonCode() == XProgrammingError::Reason::NotFound);
      }

      TEST_METHOD(GetReportSpecificationBuilder_UnknownName_Precondition)
      {
         auto mgr = CreateManagerWithAlpha();

         auto e = ExpectThrow<XProgrammingError>([&] { mgr->GetReportSpecificationBuilder(_T("Junk")); });
         Assert::IsTrue(e.GetReasonCode() == XProgrammingError::Reason::NotFound);
      }

      TEST_METHOD(RemoveReportBuilder_UnknownName_ReturnsNull)
      {
         auto mgr = CreateManagerWithAlpha();
         Assert::IsNull(mgr->RemoveReportBuilder(_T("Junk")).get());
         Assert::IsNotNull(mgr->RemoveReportBuilder(_T("Alpha")).get());
         Assert::AreEqual((IndexType)0, mgr->GetReportBuilderCount(true));
      }
   };
}
