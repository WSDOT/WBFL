///////////////////////////////////////////////////////////////////////
// EAF - Extensible Application Framework
// Copyright © 1999-2026  Washington State Department of Transportation
//                        Bridge and Structures Office
//
// This library is a part of the Washington Bridge Foundation Libraries
// and was developed as part of the Alternate Route Project
//
// This library is free software; you can redistribute it and/or modify it under
// the terms of the Alternate Route Library Open Source License as published by
// the Washington State Department of Transportation, Bridge and Structures Office.
//
// This program is distributed in the hope that it will be useful, but is distributed
// AS IS, WITHOUT ANY WARRANTY; without even the implied warranty of MERCHANTABILITY
// or FITNESS FOR A PARTICULAR PURPOSE. See the Alternate Route Library Open Source
// License for more details.
//
// You should have received a copy of the Alternate Route Library Open Source License
// along with this program; if not, write to the Washington State Department of
// Transportation, Bridge and Structures Office, P.O. Box  47340,
// Olympia, WA 98503, USA or e-mail Bridge_Support@wsdot.wa.gov
///////////////////////////////////////////////////////////////////////


// Tests for the Status Center: items as data, resolutions, and who can remove an item

#include "pch.h"
#include "CppUnitTest.h"
#include "..\InputWindows.h"
#include <EAF\EAFExceptions.h>
#include <EAF\StatusCenter.h>
#include <EAF\StatusSource.h>
#include <EAF\EAFStatusCenter.h>
#include <System\ExpectThrow.h>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using namespace WBFL::EAF;
using WBFL::System::ExpectThrow;
using WBFL::System::ValidationSeverity;

namespace EAFUnitTests
{
   namespace
   {
      StatusEntry MakeEntry(ValidationSeverity severity, LPCTSTR rule, LPCTSTR message)
      {
         StatusEntry entry;
         entry.Finding.Severity = severity;
         entry.Finding.Rule = rule;
         entry.Finding.Message = message;
         return entry;
      }

      StatusEntry MakePierEntry(LPCTSTR message, int pier)
      {
         auto entry = MakeEntry(ValidationSeverity::Error, _T("Test.Pier"), message);
         entry.Location = InputLocation{ _T("Test.Pier"), { {_T("pier"), pier} }, _T("Connections") };
         return entry;
      }

      // The part of the interface that StatusSource uses
      class Interface : public IEAFStatusCenter
      {
      public:
         StatusCenter Center;
         StatusGroupIDType CreateStatusGroupID() override { return Center.CreateStatusGroupID(); }
         bool RemoveByID(StatusItemIDType id) override { return Center.RemoveByID(id); }
         bool RemoveByStatusGroupID(StatusGroupIDType id, const std::_tstring& rule) override { return Center.RemoveByStatusGroupID(id, rule); }
         StatusSeverityType GetSeverity() override { return Center.GetSeverity(); }
         IndexType Count() override { return Center.Count(); }
         StatusItemIDType Post(StatusGroupIDType id, StatusEntry entry) override { return Center.Post(id, std::move(entry)); }
         std::vector<StatusItemIDType> GetItems() const override { return Center.GetItems(); }
         StatusEntry GetEntry(StatusItemIDType id) const override { return Center.GetEntry(id); }
         void Resolve(StatusItemIDType id, const std::_tstring& resolutionID, const ResolutionValues& values) override { Center.Resolve(id, resolutionID, values); }
         bool CanRemove(StatusItemIDType id) const override { return Center.CanRemove(id); }
         void Remove(StatusItemIDType id) override { Center.Remove(id); }
      };
   }

   TEST_CLASS(TestStatusCenter)
   {
   public:
      TEST_METHOD(AnItemIsData)
      {
         StatusCenter center;
         const auto id = center.Post(center.CreateStatusGroupID(), MakePierEntry(_T("The bearings don't fit"), 2));
         Assert::IsTrue(center.GetItems() == std::vector{ id });
         Assert::IsTrue(center.GetSeverity() == StatusSeverityType::Error);

         const auto entry = center.GetEntry(id);
         Assert::AreEqual(_T("Test.Pier"), entry.Finding.Rule.c_str());
         Assert::AreEqual(_T("The bearings don't fit"), entry.Finding.Message.c_str());
         Assert::AreEqual(_T("Connections"), entry.Location->Page.c_str());
         Assert::AreEqual(_T("2"), entry.Location->IDs.front().Value.c_str());
      }

      TEST_METHOD(TheSameProblem_IsListedOnce_ButOnceForEachPlace)
      {
         StatusCenter center;
         const auto group = center.CreateStatusGroupID();
         const auto id = center.Post(group, MakePierEntry(_T("The bearings don't fit"), 2));
         Assert::IsTrue(id == center.Post(group, MakePierEntry(_T("The bearings don't fit"), 2)));
         Assert::IsTrue(id != center.Post(group, MakePierEntry(_T("The bearings don't fit"), 3)));
         Assert::AreEqual(IndexType(2), center.Count());
      }

      TEST_METHOD(GetErrorMessages_GivesEachErrorOnce_AndNoWarnings)
      {
         StatusCenter center;
         const auto group = center.CreateStatusGroupID();
         center.Post(group, MakeEntry(ValidationSeverity::Warning, _T("Test.Warning"), _T("A warning")));
         Assert::AreEqual(_T(""), center.GetErrorMessages().c_str());

         center.Post(group, MakePierEntry(_T("The bearings don't fit"), 2));
         center.Post(group, MakePierEntry(_T("The bearings don't fit"), 3));
         Assert::AreEqual(_T("The bearings don't fit"), center.GetErrorMessages().c_str());

         center.Post(group, MakeEntry(ValidationSeverity::Error, _T("Test.Span"), _T("The span is too long\n")));
         Assert::AreEqual(_T("The bearings don't fit\n\nThe span is too long"), center.GetErrorMessages().c_str());
      }

      TEST_METHOD(TheUserCanRemoveInformationAndWarnings_ButNotErrors)
      {
         StatusCenter center;
         const auto group = center.CreateStatusGroupID();
         const auto info = center.Post(group, MakeEntry(ValidationSeverity::Info, _T("I"), _T("Info")));
         const auto warning = center.Post(group, MakeEntry(ValidationSeverity::Warning, _T("W"), _T("Warning")));
         const auto error = center.Post(group, MakeEntry(ValidationSeverity::Error, _T("E"), _T("Error")));
         center.Remove(info);
         center.Remove(warning);
         Assert::IsFalse(center.CanRemove(error));
         Assert::IsFalse(center.CanRemove(info), L"it is gone");
         ExpectThrow<WBFL::System::XProgrammingError>([&] { center.Remove(error); });
         Assert::IsTrue(center.GetItems() == std::vector{ error });
      }

      TEST_METHOD(Resolve_ChecksTheValues_AndUsesDefaults)
      {
         ResolutionValues applied;
         int nApplied = 0;
         Resolution resolution;
         resolution.ID = _T("DirectInput");
         resolution.Title = _T("Enter the factors");
         resolution.Inputs = { { _T("fill"), _T("How to fill in the values"), { _T("LeverRule"), _T("OneValue") } },
                               { _T("value"), _T("The value"), {}, std::nullopt, false },
                               { _T("lanes"), _T("Lanes"), {}, _T("1") } };
         resolution.Apply = [&](const ResolutionValues& values) { applied = values; nApplied++; };
         auto entry = MakeEntry(ValidationSeverity::Error, _T("R"), _T("Out of range"));
         entry.Resolutions.push_back(resolution);

         StatusCenter center;
         const auto id = center.Post(center.CreateStatusGroupID(), entry);
         const auto refused = [&](const std::_tstring& resolutionID, const ResolutionValues& values, LPCTSTR text)
         {
            const auto e = ExpectThrow<XUnwind>([&] { center.Resolve(id, resolutionID, values); });
            Assert::IsTrue(e.GetUserMessage().find(text) != std::_tstring::npos, e.GetUserMessage().c_str());
         };
         refused(_T("Junk"), {}, _T("Junk"));
         refused(_T("DirectInput"), {}, _T("fill"));
         refused(_T("DirectInput"), { {_T("fill"), _T("Guess")} }, _T("Guess"));
         refused(_T("DirectInput"), { {_T("fill"), _T("OneValue")}, {_T("value"), _T("0.5x")} }, _T("0.5x"));
         refused(_T("DirectInput"), { {_T("fill"), _T("OneValue")}, {_T("junk"), _T("1")} }, _T("junk"));
         Assert::AreEqual(0, nApplied);

         center.Resolve(id, _T("DirectInput"), { {_T("fill"), _T("OneValue")}, {_T("value"), _T("0.55")} });
         Assert::AreEqual(1, nApplied);
         Assert::AreEqual(_T("0.55"), applied[_T("value")].c_str());
         Assert::AreEqual(_T("1"), applied[_T("lanes")].c_str());
         Assert::AreEqual(IndexType(1), center.Count(), L"the owner removes the item, when the problem is gone");

         center.RemoveByID(id);
         refused(_T("DirectInput"), {}, _T("no longer"));
      }

      TEST_METHOD(Resolve_TheChangeCanRemoveTheItem)
      {
         StatusCenter center;
         const auto group = center.CreateStatusGroupID();
         auto entry = MakeEntry(ValidationSeverity::Error, _T("R"), _T("Out of range"));
         bool bDone = false;
         entry.Resolutions.push_back({ _T("Fix"), _T("Fix"), _T(""), {}, [&](const auto&) { center.RemoveByStatusGroupID(group); bDone = true; } });
         center.Resolve(center.Post(group, entry), _T("Fix"));
         Assert::IsTrue(bDone);
         Assert::AreEqual(IndexType(0), center.Count());
      }

      TEST_METHOD(RemoveByID_LeavesTheOtherItemsAlone)
      {
         StatusCenter center;
         const auto group = center.CreateStatusGroupID();
         const auto a = center.Post(group, MakeEntry(ValidationSeverity::Warning, _T("R"), _T("A")));
         const auto b = center.Post(group, MakeEntry(ValidationSeverity::Error, _T("R"), _T("B")));
         Assert::IsTrue(center.RemoveByID(b));
         Assert::IsFalse(center.RemoveByID(b));
         Assert::IsTrue(center.GetItems() == std::vector{ a });
      }

      TEST_METHOD(RemoveByStatusGroupID_CanBeForOneRule)
      {
         StatusCenter center;
         const auto group = center.CreateStatusGroupID();
         const auto other = center.Post(center.CreateStatusGroupID(), MakeEntry(ValidationSeverity::Info, _T("R"), _T("Other group")));
         center.Post(group, MakeEntry(ValidationSeverity::Info, _T("R"), _T("A")));
         center.Post(group, MakeEntry(ValidationSeverity::Info, _T("S"), _T("B")));
         Assert::IsTrue(center.RemoveByStatusGroupID(group, _T("R")));
         Assert::AreEqual(IndexType(2), center.Count());
         Assert::IsTrue(center.RemoveByStatusGroupID(group));
         Assert::IsFalse(center.RemoveByStatusGroupID(group));
         Assert::IsTrue(center.GetItems() == std::vector{ other });
      }

      TEST_METHOD(ASinkHearsOfAChange_WhenTheListIsComplete)
      {
         class Sink : public StatusCenterEventSink
         {
         public:
            Sink(StatusCenter& center) : m_Center(center) {}
            void OnStatusItemAdded(StatusItemIDType, const StatusEntry& entry) override { Added.push_back(entry.Finding.Message); }
            void OnStatusItemRemoved(StatusItemIDType) override { Severity = m_Center.GetSeverity(); nRemoved++; }
            std::vector<std::_tstring> Added;
            StatusSeverityType Severity = StatusSeverityType::Information;
            int nRemoved = 0;
         private:
            StatusCenter& m_Center;
         };

         StatusCenter center;
         auto pSink = std::make_shared<Sink>(center);
         const auto cookie = center.RegisterEventSink(pSink);
         const auto group = center.CreateStatusGroupID();
         center.Post(group, MakeEntry(ValidationSeverity::Info, _T("R"), _T("A")));
         center.Post(group, MakeEntry(ValidationSeverity::Info, _T("R"), _T("B")));
         center.Post(group, MakeEntry(ValidationSeverity::Info, _T("R"), _T("B"))); // listed already
         center.Post(center.CreateStatusGroupID(), MakeEntry(ValidationSeverity::Error, _T("R"), _T("Z")));
         Assert::AreEqual(size_t(3), pSink->Added.size());
         center.RemoveByStatusGroupID(group);
         Assert::AreEqual(2, pSink->nRemoved);
         Assert::IsTrue(StatusSeverityType::Error == pSink->Severity, L"the error of the other group is still there");
         center.UnregisterEventSink(cookie);
      }

      TEST_METHOD(AProblemThatIsFoundAgainWhileItsItemIsOpen_Stays)
      {
         StatusCenter center;
         const auto group = center.CreateStatusGroupID();
         const auto post = [&] { return center.Post(group, MakeEntry(ValidationSeverity::Warning, _T("R"), _T("A"))); };
         const auto id = post();
         center.SetEntryWindow([&](auto) { center.RemoveByStatusGroupID(group); post(); });
         center.EditItem(id);
         Assert::AreEqual(IndexType(1), center.Count());
         Assert::IsFalse(center.CanRemove(id), L"it is a new item");

         int nShown = 0;
         center.SetEntryWindow([&](auto) { nShown++; });
         center.EditItem(id); // gone
         Assert::AreEqual(0, nShown);
      }

      TEST_METHOD(InputWindows_APartHasOneWindow)
      {
         InputWindows windows;
         std::_tstring opened;
         const InputLocation pier{ _T("Test.Pier"), { {_T("pier"), 2} } };
         Assert::IsFalse(windows.CanOpen(pier));
         ExpectThrow<WBFL::System::XProgrammingError>([&] { windows.Open(pier); });
         Assert::IsTrue(windows.AddInputWindow(_T("Test.Pier"), [&](const auto& location) { opened = location.IDs.front().Value; }));
         Assert::IsFalse(windows.AddInputWindow(_T("Test.Pier"), [](const auto&) {}), L"the first one stays");
         windows.Open(pier);
         Assert::AreEqual(_T("2"), opened.c_str());

         Assert::IsNull(windows.FindResolutionWindow(_T("R"), _T("Fix")));
         Assert::IsTrue(windows.AddResolutionWindow(_T("R"), _T("Fix"), [](auto) {}));
         Assert::IsFalse(windows.AddResolutionWindow(_T("R"), _T("Fix"), [](auto) {}));
         Assert::IsNotNull(windows.FindResolutionWindow(_T("R"), _T("Fix")));
         windows.Clear();
         Assert::IsFalse(windows.CanOpen(pier));
      }

      TEST_METHOD(ASource_RemovesOnlyItsOwnItems)
      {
         Interface statusCenter;
         StatusSource first(statusCenter);
         {
            StatusSource second(statusCenter);
            const auto id = first.Post(MakePierEntry(_T("Same"), 1));
            Assert::IsTrue(id == second.Post(MakePierEntry(_T("Same"), 1)));
            second.Post(MakeEntry(ValidationSeverity::Info, _T("I"), _T("One")));
            second.Post(MakeEntry(ValidationSeverity::Info, _T("J"), _T("Two")));
            second.Clear(_T("Test.Pier"));
            Assert::AreEqual(IndexType(3), statusCenter.Count(), L"the item of the first source stays");
            second.Clear(_T("I"));
            Assert::AreEqual(IndexType(2), statusCenter.Count());
         }
         Assert::AreEqual(IndexType(1), statusCenter.Count());
         first.Clear();
         Assert::AreEqual(IndexType(0), statusCenter.Count());
      }
   };
}
