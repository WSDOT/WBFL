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

      // What a user does in the window of an item with a callback: something happens while the item is open
      class Callback : public StatusCallback
      {
      public:
         std::function<void()> WhileOpen;
         StatusSeverityType GetSeverity() const override { return StatusSeverityType::Warning; }
         void Execute(std::shared_ptr<StatusItem>) override { if (WhileOpen) WhileOpen(); }
      };

      // The part of the interface that StatusSource uses
      class Interface : public IEAFStatusCenter
      {
      public:
         StatusCenter Center;
         StatusGroupIDType CreateStatusGroupID() override { return Center.CreateStatusGroupID(); }
         StatusItemIDType Add(std::shared_ptr<StatusItem> pItem) override { return Center.Add(pItem); }
         bool RemoveByID(StatusItemIDType id) override { return Center.RemoveByID(id); }
         bool RemoveByIndex(IndexType index) override { return Center.RemoveByIndex(index); }
         bool RemoveByStatusGroupID(StatusGroupIDType id) override { return Center.RemoveByStatusGroupID(id); }
         std::shared_ptr<StatusItem> FindByID(StatusItemIDType id) override { return Center.FindByID(id); }
         std::shared_ptr<StatusItem> GetByIndex(IndexType index) override { return Center.GetByIndex(index); }
         StatusSeverityType GetSeverity(std::shared_ptr<const StatusItem> pItem) override { return Center.GetSeverity(pItem->GetCallbackID()); }
         StatusSeverityType GetSeverity() override { return Center.GetSeverity(); }
         IndexType Count() override { return Center.Count(); }
         StatusCallbackIDType RegisterCallback(std::shared_ptr<StatusCallback> pCallback) override { return Center.RegisterCallbackItem(pCallback); }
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

      TEST_METHOD(AnItemWithACallback_CanBeReadAsData)
      {
         StatusCenter center;
         const auto callbackID = center.RegisterCallbackItem(std::make_shared<Callback>());
         const auto id = center.Add(std::make_shared<DefaultStatusItem>(center.CreateStatusGroupID(), callbackID, _T("Old")));
         const auto entry = center.GetEntry(id);
         Assert::IsTrue(ValidationSeverity::Warning == entry.Finding.Severity);
         Assert::AreEqual(_T("Old"), entry.Finding.Message.c_str());
         Assert::IsFalse(entry.Location.has_value());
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
         const auto callbackID = center.RegisterCallbackItem(std::make_shared<Callback>());
         const auto group = center.CreateStatusGroupID();
         const auto a = center.Add(std::make_shared<DefaultStatusItem>(group, callbackID, _T("A")));
         const auto b = center.Add(std::make_shared<DefaultStatusItem>(group, callbackID, _T("B")));
         Assert::IsTrue(center.RemoveByID(b));
         center.EditItem(a); // the user opens the item, and doesn't press Remove
         Assert::IsTrue(center.GetItems() == std::vector{ a });
      }

      TEST_METHOD(RemoveByIndex_RemovesTheItemWithThatIndex)
      {
         StatusCenter center;
         const auto group = center.CreateStatusGroupID();
         for (auto message : { _T("A"), _T("B"), _T("C") }) center.Post(group, MakeEntry(ValidationSeverity::Info, _T("R"), message));
         Assert::IsTrue(center.RemoveByIndex(1));
         Assert::AreEqual(_T("A"), center.GetByIndex(0)->GetDescription());
         Assert::AreEqual(_T("C"), center.GetByIndex(1)->GetDescription());
      }

      TEST_METHOD(AProblemThatIsFoundAgainWhileItsItemIsOpen_Stays)
      {
         Interface statusCenter;
         auto pCallback = std::make_shared<Callback>();
         const auto callbackID = statusCenter.RegisterCallback(pCallback);
         const auto group = statusCenter.CreateStatusGroupID();
         const auto add = [&] { return statusCenter.Add(std::make_shared<DefaultStatusItem>(group, callbackID, _T("A"))); };
         const auto id = add();
         pCallback->WhileOpen = [&] { statusCenter.RemoveByID(id); add(); };
         statusCenter.Center.EditItem(id);
         Assert::AreEqual(IndexType(1), statusCenter.Count());

         pCallback->WhileOpen = [&] { statusCenter.RemoveByID(id); };
         statusCenter.Center.EditItem(id);
         Assert::AreEqual(IndexType(0), statusCenter.Count());
      }

      TEST_METHOD(OnlyItemsThatAreData_AreShownByTheHost)
      {
         StatusCenter center;
         auto pCallback = std::make_shared<Callback>();
         int nCallback = 0;
         pCallback->WhileOpen = [&] { nCallback++; };
         const auto group = center.CreateStatusGroupID();
         const auto oldItem = center.Add(std::make_shared<DefaultStatusItem>(group, center.RegisterCallbackItem(pCallback), _T("Old")));
         const auto newItem = center.Post(group, MakeEntry(ValidationSeverity::Info, _T("I"), _T("New")));
         std::vector<StatusItemIDType> shown;
         center.SetEntryWindow([&](auto id) { shown.push_back(id); center.Remove(id); }); // the user presses Remove
         center.EditItem(oldItem);
         center.EditItem(newItem);
         Assert::AreEqual(1, nCallback);
         Assert::IsTrue(shown == std::vector{ newItem });
         Assert::IsTrue(center.GetItems() == std::vector{ oldItem });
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
