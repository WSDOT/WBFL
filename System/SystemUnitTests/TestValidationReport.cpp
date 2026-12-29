#include "pch.h"
#include "CppUnitTest.h"
#include <System/ValidationReport.h>
#include <System/ExpectThrow.h>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using namespace WBFL::System;

namespace SystemUnitTests
{
   enum class TestReason { Unused, NegativeLength, PiersOutOfOrder };

   enum class XTestLibraryReason { InvalidModel };
   class XTestLibrary : public XBaseT<XTestLibrary, XTestLibraryReason>
   {
   public:
      using Reason = XTestLibraryReason;
      using XBaseT::XBaseT;
   };

   TEST_CLASS(TestValidationReport)
   {
   public:
      TEST_METHOD(TheEntriesOfATemporaryReport_CanBeRead)
      {
         const auto validate = [] { ValidationReport report; report.AddError(_T("A"), _T("message")); return report; };
         static_assert(!std::is_reference_v<decltype(validate().GetEntries())>); // otherwise the loop reads entries that are gone
         IndexType count = 0;
         for (const auto& entry : validate().GetEntries())
         {
            Assert::AreEqual(_T("message"), entry.Message.c_str());
            count++;
         }
         Assert::AreEqual(IndexType(1), count);
      }

      TEST_METHOD(GetAddedErrors)
      {
         ValidationReport before, after;
         before.AddError(_T("A"), _T("one"));
         before.AddError(_T("B"), _T("two"));
         after.AddError(_T("B"), _T("two"));
         after.AddError(_T("B"), _T("two"));   // a second one
         after.AddError(_T("A"), _T("other")); // the same rule finds something else
         after.AddWarning(_T("C"), _T("three"));

         auto added = after.GetAddedErrors(before);
         Assert::AreEqual((IndexType)2, added.GetCount());
         Assert::IsTrue(added.GetEntries()[0].Rule == _T("B"));
         Assert::IsTrue(added.GetEntries()[1].Message == _T("other"));
         Assert::IsTrue(before.GetAddedErrors(before).IsEmpty());
      }

      TEST_METHOD(Empty)
      {
         ValidationReport report;
         Assert::IsTrue(report.IsEmpty());
         Assert::IsFalse(report.HasErrors());
         Assert::IsFalse(report.HasWarnings());
         Assert::AreEqual((IndexType)0, report.GetCount());
         Assert::IsTrue(report.GetText().empty());
         ThrowIfErrors(report); // doesn't throw
      }

      TEST_METHOD(AddAndCount)
      {
         ValidationReport report;
         report.AddInfo(_T("Test.Info"), _T("information"));
         report.AddWarning(_T("Test.Skew"), _T("unusual skew"), { {_T("pier"), 2}, {_T("skew"), 61.5} });
         report.Add(ValidationSeverity::Error, TestReason::PiersOutOfOrder, _T("Test.PierOrder"), _T("piers out of order"), { {_T("pier"), 3} });

         Assert::IsFalse(report.IsEmpty());
         Assert::IsTrue(report.HasErrors());
         Assert::IsTrue(report.HasWarnings());
         Assert::AreEqual((IndexType)3, report.GetCount());
         Assert::AreEqual((IndexType)1, report.GetCount(ValidationSeverity::Error));
         Assert::AreEqual((IndexType)1, report.GetCount(ValidationSeverity::Warning));
         Assert::AreEqual((IndexType)1, report.GetCount(ValidationSeverity::Info));

         const auto& error = report.GetEntries().back();
         Assert::IsTrue(error.Reason.has_value());
         Assert::AreEqual((Int32)TestReason::PiersOutOfOrder, *error.Reason);
         Assert::IsFalse(report.GetEntries().front().Reason.has_value());

         Assert::IsTrue(report.Contains(_T("Test.Skew")));
         Assert::IsFalse(report.Contains(_T("Test.Missing")));
         Assert::AreEqual((size_t)1, report.FindEntries(_T("Test.PierOrder")).size());
         Assert::IsTrue(report.FindEntries(_T("Test.Missing")).empty());

         report.Clear();
         Assert::IsTrue(report.IsEmpty());
      }

      TEST_METHOD(Text)
      {
         ValidationReport report;
         report.AddWarning(_T("Test.Skew"), _T("unusual skew"), { {_T("pier"), 2}, {_T("skew"), 61.5} });
         report.AddError(_T("Test.Length"), _T("negative length"));
         Assert::AreEqual(std::_tstring(_T("Warning [Test.Skew] unusual skew (pier = 2, skew = 61.5)\nError [Test.Length] negative length\n")), report.GetText());
      }

      TEST_METHOD(Append)
      {
         ValidationReport a, b;
         a.AddError(_T("A"), _T("a"));
         b.AddWarning(_T("B"), _T("b"));
         a.Append(b);
         Assert::AreEqual((IndexType)2, a.GetCount());
         a.Append(a); // appending a report to itself copies its findings once
         Assert::AreEqual((IndexType)4, a.GetCount());
      }

      TEST_METHOD(AppendPart_SaysWhereTheFindingsAre)
      {
         ValidationReport part, report;
         part.AddError(_T("Test.Rule"), _T("Fc must be greater than zero."), { {_T("value"), 0} });
         report.AppendPart(part, _T("Girder B"), { {_T("girder"), 1} });

         const auto& entry = report.GetEntries().front();
         Assert::AreEqual(_T("Test.Rule"), entry.Rule.c_str());
         Assert::AreEqual(_T("Girder B: Fc must be greater than zero."), entry.Message.c_str());
         Assert::AreEqual((size_t)2, entry.Context.size());
         Assert::AreEqual(_T("girder"), entry.Context[0].Name.c_str());
         Assert::AreEqual(_T("value"), entry.Context[1].Name.c_str());
      }

      TEST_METHOD(GetAddedErrors_FindsAnErrorThatMovedToAnotherPart)
      {
         ValidationReport part, before, after;
         part.AddError(_T("Test.Rule"), _T("Fc must be greater than zero."));
         before.AppendPart(part, _T("Girder A"));
         after.AppendPart(part, _T("Girder B"));
         Assert::AreEqual((IndexType)1, after.GetAddedErrors(before).GetCount());
         Assert::AreEqual((IndexType)0, after.GetAddedErrors(after).GetCount());
      }

      TEST_METHOD(Tiers_StopAtTheFirstTierWithErrors)
      {
         ValidationReport report;
         int nRun = 0;
         auto warn = [&nRun](ValidationReport& r) { nRun++; r.AddWarning(_T("Test.Warning"), _T("warning")); };
         auto fail = [&nRun](ValidationReport& r) { nRun++; r.AddError(_T("Test.Error"), _T("error")); };
         auto pass = [&nRun](ValidationReport&) { nRun++; };

         Assert::IsTrue(report.Tier(warn, pass)); // warnings don't stop the next tier
         Assert::IsFalse(report.Tier(fail, pass)); // both checks of a tier run, even after one finds an error
         Assert::AreEqual(4, nRun);
         Assert::IsFalse(report.Tier(pass)); // a later tier doesn't run
         Assert::AreEqual(4, nRun);
      }

      TEST_METHOD(ThrowIfErrors_ThrowsXValidationWithTheReport)
      {
         ValidationReport report;
         report.AddWarning(_T("Test.Skew"), _T("unusual skew"));
         ThrowIfErrors(report); // warnings don't throw

         report.AddError(_T("Test.Length"), _T("negative length"), { {_T("span"), 1} });
         report.AddError(_T("Test.PierOrder"), _T("piers out of order"));
         auto e = ExpectThrow<XValidation>([&] { ThrowIfErrors(report, _T(__FILE__), __LINE__); });

         Assert::IsTrue(e.GetReasonCode() == XValidation::Reason::HasErrors);
         Assert::AreEqual((IndexType)3, e.GetReport().GetCount());
         Assert::AreEqual(std::_tstring(_T("2")), *e.FindContextValue(_T("errors")));
         Assert::AreEqual(std::_tstring(_T("Test.Length")), *e.FindContextValue(_T("rule")));
         auto message = e.GetErrorMessage();
         Assert::IsTrue(message.find(_T("[Test.Length] negative length")) != std::_tstring::npos);
         Assert::IsTrue(message.find(_T("[Test.PierOrder] piers out of order")) != std::_tstring::npos);
         Assert::IsTrue(message.find(_T("unusual skew")) == std::_tstring::npos); // only the errors
      }

      TEST_METHOD(ThrowIfErrors_ThrowsALibraryExceptionWithTheReportAsItsCause)
      {
         ValidationReport report;
         ThrowIfErrors<XTestLibrary>(report, XTestLibrary::Reason::InvalidModel); // no errors, no throw

         report.AddError(_T("Test.Length"), _T("negative length"));
         auto e = ExpectThrow<XTestLibrary>([&] { ThrowIfErrors<XTestLibrary>(report, XTestLibrary::Reason::InvalidModel, _T(__FILE__), __LINE__); });
         Assert::IsTrue(e.GetReasonCode() == XTestLibrary::Reason::InvalidModel);
         Assert::AreEqual(std::_tstring(_T("Test.Length")), *e.FindContextValue(_T("rule")));

         Assert::IsTrue(e.GetCause() != nullptr);
         try
         {
            std::rethrow_exception(e.GetCause());
         }
         catch (const XValidation& cause)
         {
            Assert::AreEqual((IndexType)1, cause.GetReport().GetCount());
         }
      }

      TEST_METHOD(CopyAndMove)
      {
         ValidationReport report;
         report.AddError(_T("rule"), _T("message"));
         ValidationReport copy(report), assigned;
         assigned = copy;
         Assert::IsTrue(assigned.HasErrors());
         ValidationReport moved(std::move(copy)), moveAssigned;
         moveAssigned = std::move(moved);
         Assert::IsTrue(moveAssigned.HasErrors());

         XValidation a, b(report, _T("Test.cpp"), 1);
         a = b;
         Assert::IsTrue(std::string(a.what()).find("message") != std::string::npos);
      }

      TEST_METHOD(SeverityNames)
      {
         Assert::AreEqual(_T("Info"), GetValidationSeverityName(ValidationSeverity::Info));
         Assert::AreEqual(_T("Warning"), GetValidationSeverityName(ValidationSeverity::Warning));
         Assert::AreEqual(_T("Error"), GetValidationSeverityName(ValidationSeverity::Error));
         Assert::AreEqual(_T("Unknown"), GetValidationSeverityName((ValidationSeverity)99));
      }
   };
}
