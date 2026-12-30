#include "pch.h"
#include "CppUnitTest.h"
#include "TestEntry.h"
#include <System/System.h>
#include <System/ExpectThrow.h>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using namespace WBFL::Library;
using WBFL::System::ExpectThrow;
using WBFL::System::XProgrammingError;

namespace
{
   using LibType = Library<TestEntry, 2>;

   // a library of another kind of entry
   class OtherEntry : public TestEntry {};

   // A library with entries A and B, in a manager
   struct Fixture
   {
      LibraryManager manager;
      LibType* pLib = new LibType(_T("LIB"), _T("Library"));
      Fixture()
      {
         manager.AddLibrary(pLib);
         pLib->NewEntry(_T("A"));
         pLib->NewEntry(_T("B"));
         pLib->AddReservedName(_T("Reserved"));
      }
      TestEntry& Get(LPCTSTR key) { return const_cast<TestEntry&>(dynamic_cast<const TestEntry&>(*pLib->FindEntry(key))); }
   };
}

namespace LibraryFWUnitTests
{
   TEST_CLASS(TestLibrary)
   {
   public:
      TEST_METHOD(NewEntry_NameTakenOrReserved_NotAdded)
      {
         Fixture f;
         Assert::IsFalse(f.pLib->NewEntry(_T("A")));
         Assert::IsFalse(f.pLib->NewEntry(_T("Reserved")));
         Assert::AreEqual((IndexType)2, f.pLib->GetCount());
         Assert::AreEqual((IndexType)2, f.pLib->GetMinCount());
         Assert::AreEqual((size_t)1, f.pLib->GetReservedNamesList().size());
      }

      TEST_METHOD(AddEntry_NameTakenOrReserved_NotAdded)
      {
         Fixture f;
         TestEntry entry;
         Assert::IsFalse(f.pLib->AddEntry(entry, _T("A")));
         Assert::IsFalse(f.pLib->AddEntry(entry, _T("Reserved")));
         Assert::IsTrue(f.pLib->AddEntry(entry, _T("C"), true));
         Assert::AreEqual((Uint32)1, f.pLib->GetEntryRefCount(_T("C")));
         f.Get(_T("C")).Release();
      }

      TEST_METHOD(AddEntry_Polymorphic)
      {
         Fixture f;
         ILibrary* pLib = f.pLib;
         TestEntry entry;
         entry.SetValue(5);
         Assert::IsTrue(pLib->AddEntry(static_cast<const LibraryEntry&>(entry), _T("C")));
         Assert::AreEqual(5.0, f.Get(_T("C")).GetValue());

         Library<OtherEntry, 0> other(_T("OTHER"), _T("Other"));
         ILibrary* pOther = &other;
         ExpectThrow<XProgrammingError>([&] { pOther->AddEntry(static_cast<const LibraryEntry&>(entry), _T("C")); });
         Assert::IsTrue(other.IsEmpty());
      }

      TEST_METHOD(CloneEntry_BadNames_NotCloned)
      {
         Fixture f;
         Assert::IsFalse(f.pLib->CloneEntry(_T("A"), _T("Reserved")));
         Assert::IsFalse(f.pLib->CloneEntry(_T("Unknown"), _T("C")));
         Assert::IsFalse(f.pLib->CloneEntry(_T("A"), _T("B")));
         Assert::IsFalse(f.pLib->CloneEntry(_T("A"), _T("A")));
         Assert::AreEqual((IndexType)2, f.pLib->GetCount());
      }

      TEST_METHOD(CreateEntryClone_UnknownKey_Null)
      {
         Fixture f;
         Assert::IsNull(f.pLib->CreateEntryClone(_T("Unknown")).get());
      }

      TEST_METHOD(EditEntry_Accepted_Notifies)
      {
         Fixture f;
         auto& a = f.Get(_T("A"));
         a.OnEdit = [](TestEntry& e) { e.SetValue(3); return true; };
         Assert::IsTrue(ILibrary::EntryEditOutcome::Ok == f.pLib->EditEntry(_T("A")));
         Assert::AreEqual(3.0, a.GetValue());
         Assert::IsTrue(std::vector<int>{ Hint_EntryEdited } == a.Hints);
      }

      TEST_METHOD(EditEntry_CancelledOrUnknown)
      {
         Fixture f;
         Assert::IsTrue(ILibrary::EntryEditOutcome::Cancelled == f.pLib->EditEntry(_T("A")));
         Assert::IsTrue(ILibrary::EntryEditOutcome::NotFound == f.pLib->EditEntry(_T("Unknown")));
         Assert::IsTrue(f.Get(_T("A")).Hints.empty());
      }

      TEST_METHOD(EditEntry_Renamed)
      {
         Fixture f;
         auto& a = f.Get(_T("A"));
         a.OnEdit = [](TestEntry& e) { e.SetName(_T("C")); return true; };
         Assert::IsTrue(ILibrary::EntryEditOutcome::Ok == f.pLib->EditEntry(_T("A")));
         Assert::IsFalse(f.pLib->IsEntry(_T("A")));
         Assert::IsTrue(&a == &f.Get(_T("C"))); // the same entry
         Assert::IsTrue(std::vector<int>{ Hint_EntryRenamed, Hint_EntryRenamed | Hint_EntryEdited } == a.Hints);
      }

      TEST_METHOD(EditEntry_NewNameTakenOrReserved_KeepsNameAndOtherEdits)
      {
         for (LPCTSTR name : { _T("B"), _T("Reserved") })
         {
            Fixture f;
            auto& a = f.Get(_T("A"));
            a.OnEdit = [name](TestEntry& e) { e.SetName(name); e.SetValue(3); return true; };
            Assert::IsTrue(ILibrary::EntryEditOutcome::RenameFailed == f.pLib->EditEntry(_T("A")));
            Assert::AreEqual(std::_tstring(_T("A")), a.GetName()); // the key and the name must match, or the library can't be loaded
            Assert::AreEqual(3.0, a.GetValue());
            Assert::IsTrue(std::vector<int>{ Hint_EntryEdited } == a.Hints);
         }
      }

      TEST_METHOD(EditEntry_KeyIsTheEntrysOwnName)
      {
         // the text of the key changes when the entry is renamed
         Fixture f;
         auto& a = f.Get(_T("A"));
         a.OnEdit = [](TestEntry& e) { e.SetName(_T("C")); return true; };
         Assert::IsTrue(ILibrary::EntryEditOutcome::Ok == f.pLib->EditEntry(a.GetName().c_str()));
         Assert::IsFalse(f.pLib->IsEntry(_T("A")));
         Assert::IsTrue(f.pLib->IsEntry(_T("C")));

         a.OnEdit = [](TestEntry& e) { e.SetName(_T("B")); return true; };
         Assert::IsTrue(ILibrary::EntryEditOutcome::RenameFailed == f.pLib->EditEntry(a.GetName().c_str()));
         Assert::AreEqual(std::_tstring(_T("C")), a.GetName());
      }

      TEST_METHOD(UpdateEntry_KeyIsTheEntrysOwnName)
      {
         Fixture f;
         TestEntry entry;
         entry.SetName(_T("Z"));
         auto& a = f.Get(_T("A"));
         Assert::IsTrue(f.pLib->UpdateEntry(entry, a.GetName().c_str()));
         Assert::AreEqual(std::_tstring(_T("A")), a.GetName());
      }

      TEST_METHOD(SetName_OwnName)
      {
         TestEntry entry;
         entry.SetName(_T("A"));
         entry.SetName(entry.GetName().c_str());
         Assert::AreEqual(std::_tstring(_T("A")), entry.GetName());
      }

      TEST_METHOD(EditEntry_UserEditsACopy_WhichIsUsedIfTheEntryIs)
      {
         Fixture f;
         auto& a = f.Get(_T("A"));
         a.AddRef();
         a.OnEdit = [&a](TestEntry& e)
         {
            Assert::IsFalse(&a == &e);
            Assert::AreEqual((Uint32)1, e.GetRefCount()); // the dialogs ask for it
            e.SetValue(3);
            return false;
         };
         Assert::IsTrue(ILibrary::EntryEditOutcome::Cancelled == f.pLib->EditEntry(_T("A")));
         Assert::AreEqual(0.0, a.GetValue()); // a dialog that changes the entry before it is cancelled doesn't matter
         a.Release();
      }

      TEST_METHOD(ChangeHandler_MakesEveryChange_AndHasItsName)
      {
         Fixture f;
         std::vector<std::_tstring> names;
         f.manager.SetChangeHandler([&](const auto& name, const auto& change) { names.push_back(name); change(); });
         auto& a = f.Get(_T("A"));
         a.OnEdit = [](TestEntry& e) { e.SetName(_T("A2")); return true; };
         TestEntry entry;

         f.pLib->NewEntry(_T("C"));
         f.pLib->AddEntry(entry, _T("D"));
         f.pLib->CloneEntry(_T("B"), _T("B2"));
         f.pLib->EditEntry(_T("A"));
         f.pLib->UpdateEntry(entry, _T("B"));
         f.pLib->RenameEntry(_T("C"), _T("C2"));
         f.pLib->RemoveEntry(_T("D"));
         Assert::IsTrue(std::vector<std::_tstring>{ _T("Add library entry C"), _T("Add library entry D"), _T("Copy library entry B"), _T("Edit library entry A"),
            _T("Edit library entry B"), _T("Rename library entry C"), _T("Delete library entry D") } == names);

         // what can't be done isn't a change
         names.clear();
         a.AddRef();
         a.OnEdit = nullptr;
         f.pLib->NewEntry(_T("B"));
         f.pLib->AddEntry(entry, _T("B"));
         f.pLib->CloneEntry(_T("B"), _T("B2"));
         f.pLib->EditEntry(_T("A2"));
         f.pLib->UpdateEntry(entry, _T("Unknown"));
         f.pLib->RenameEntry(_T("B"), _T("B2"));
         f.pLib->RemoveEntry(_T("A2"));
         a.Release();
         Assert::IsTrue(names.empty());
      }

      TEST_METHOD(EditEntry_OkWithoutAChange_IsNotAChange)
      {
         Fixture f;
         int nChanges = 0;
         f.manager.SetChangeHandler([&](const auto&, const auto& change) { nChanges++; change(); });
         auto& a = f.Get(_T("A"));
         a.SetValue(0.3048);
         const auto before = f.manager.GetContents();
         const auto edit = [&](const auto& what) { a.Hints.clear(); a.OnEdit = [&](TestEntry& e) { what(e); return true; }; return f.pLib->EditEntry(_T("A")); };

         Assert::IsTrue(ILibrary::EntryEditOutcome::Ok == edit([](TestEntry&) {}));
         Assert::IsTrue(ILibrary::EntryEditOutcome::Ok == edit([](TestEntry& e) { e.SetValue(e.GetValue() * (1 + 4e-16)); })); // converted to feet and back
         Assert::IsTrue(ILibrary::EntryEditOutcome::RenameFailed == edit([](TestEntry& e) { e.SetName(_T("B")); })); // the user is still told
         Assert::AreEqual(0, nChanges);
         Assert::IsTrue(a.Hints.empty() && a.GetValue() == 0.3048);
         Assert::IsTrue(before[0]->IsSame(*f.manager.GetContents()[0]));

         // a small change is a change
         edit([](TestEntry& e) { e.SetValue(0.30481); });
         Assert::AreEqual(1, nChanges);
         Assert::AreEqual(0.30481, a.GetValue());
         edit([](TestEntry& e) { e.SetName(_T("A2")); });
         Assert::AreEqual(2, nChanges);
         Assert::IsTrue(f.pLib->IsEntry(_T("A2")));
      }

      TEST_METHOD(Contents_PutBack_SameObjectsWithTheirValues)
      {
         Fixture f;
         auto& a = f.Get(_T("A"));
         auto& b = f.Get(_T("B"));
         a.SetValue(1);
         b.SetValue(2);
         const auto before = f.manager.GetContents();
         Assert::IsTrue(before[0]->IsSame(*f.manager.GetContents()[0]));

         TestEntry entry;
         entry.SetValue(9);
         f.pLib->UpdateEntry(entry, _T("A"));
         f.pLib->RenameEntry(_T("A"), _T("A2"));
         f.pLib->RemoveEntry(_T("B"));
         f.pLib->NewEntry(_T("C"));
         a.AddRef();
         const auto after = f.manager.GetContents();
         Assert::IsFalse(before[0]->IsSame(*after[0]));

         for (int i = 0; i < 2; i++) // Undo and Redo, again and again
         {
            Assert::AreEqual((size_t)2, f.manager.SetContents(before).size()); // A has other values, and B is there again
            Assert::AreEqual((IndexType)2, f.pLib->GetCount());
            Assert::IsTrue(&a == &f.Get(_T("A")) && &b == &f.Get(_T("B")));
            Assert::AreEqual(1.0, a.GetValue());
            Assert::AreEqual(std::_tstring(_T("A")), a.GetName());
            Assert::AreEqual(2.0, b.GetValue());
            Assert::AreEqual((Uint32)1, a.GetRefCount()); // who uses the entry isn't one of its values
            Assert::IsTrue(before[0]->IsSame(*f.manager.GetContents()[0]));

            f.manager.SetContents(after);
            Assert::AreEqual((IndexType)2, f.pLib->GetCount());
            Assert::IsTrue(&a == &f.Get(_T("A2")) && f.pLib->IsEntry(_T("C")));
            Assert::AreEqual(9.0, a.GetValue());
         }
         Assert::IsTrue(f.manager.SetContents(after).empty()); // nothing to do
         a.Release();
      }

      TEST_METHOD(Contents_SeeWhetherAnEntryCanBeEdited)
      {
         Fixture f;
         const auto before = f.pLib->GetContents();
         f.pLib->EnableEditing(_T("A"), false);
         Assert::IsFalse(before->IsSame(*f.pLib->GetContents()));
         f.pLib->SetContents(*before);
         Assert::IsTrue(f.pLib->IsEditingEnabled(_T("A")));
         f.pLib->EnableEditingForAll(false);
         Assert::IsFalse(before->IsSame(*f.pLib->GetContents()));
      }

      TEST_METHOD(LookupEntry_And_GetEntryKey_Unknown)
      {
         Fixture f;
         Assert::IsNull(f.pLib->LookupEntry(_T("Unknown")));
         Assert::IsNull(f.pLib->FindEntry(_T("Unknown")));
         TestEntry entry;
         std::_tstring key;
         Assert::IsFalse(f.pLib->GetEntryKey(entry, key));
      }

      TEST_METHOD(UpdateEntry_KeepsNameAndLibrary)
      {
         Fixture f;
         TestEntry entry; // not in a library
         entry.SetName(_T("Other"));
         entry.SetValue(7);
         Assert::IsTrue(f.pLib->UpdateEntry(entry, _T("A")));
         auto& a = f.Get(_T("A"));
         Assert::AreEqual(7.0, a.GetValue());
         Assert::AreEqual(std::_tstring(_T("A")), a.GetName());
         Assert::IsTrue(a.GetLibrary() == f.pLib);

         Assert::IsFalse(f.pLib->UpdateEntry(entry, _T("Unknown")));
         Assert::IsFalse(f.pLib->UpdateEntry(entry, _T("Reserved")));
         Assert::IsFalse(f.pLib->UpdateEntry(a, _T("A"))); // itself
      }

      TEST_METHOD(RenameEntry_BadNames_NotRenamed)
      {
         Fixture f;
         Assert::IsFalse(f.pLib->RenameEntry(_T("A"), _T("Reserved")));
         Assert::IsFalse(f.pLib->RenameEntry(_T("A"), _T("B")));
         Assert::IsFalse(f.pLib->RenameEntry(_T("Unknown"), _T("C")));
         Assert::IsTrue(f.pLib->IsEntry(_T("A")));
      }

      TEST_METHOD(RemoveAll_ReferencedEntry_Removed)
      {
         struct OpenLibrary : public LibType { using LibType::LibType; using LibType::m_EntryList; };
         OpenLibrary library(_T("LIB"), _T("Library"));
         library.NewEntry(_T("A"));
         auto a = library.m_EntryList.begin()->second; // keeps the entry until its reference is released
         a->AddRef();
         library.RemoveAll();
         Assert::IsTrue(library.IsEmpty());
         Assert::AreEqual((Uint32)1, a->GetRefCount());
         a->Release();
      }

      TEST_METHOD(EditingAndCopying_Flags)
      {
         Fixture f;
         Assert::IsTrue(f.pLib->IsEditingEnabled(_T("A")));
         Assert::IsTrue(f.pLib->IsCopyingEnabled(_T("A")));
         f.pLib->EnableEditing(_T("A"), false);
         f.pLib->EnableCopy(_T("A"), false);
         Assert::IsFalse(f.pLib->IsEditingEnabled(_T("A")));
         Assert::IsFalse(f.pLib->IsCopyingEnabled(_T("A")));
         Assert::IsTrue(f.pLib->IsEditingEnabled(_T("B")));
         f.manager.EnableEditingForAllEntries(true);
         Assert::IsTrue(f.pLib->IsEditingEnabled(_T("A")));
      }

      TEST_METHOD(EntryFunctions_UnknownKey_Precondition)
      {
         Fixture f;
         auto check = [](auto fn)
         {
            auto e = ExpectThrow<XProgrammingError>(fn);
            Assert::IsTrue(XProgrammingError::Reason::NotFound == e.GetReasonCode());
            Assert::AreEqual(std::_tstring(_T("Unknown")), *e.FindContextValue(_T("key")));
         };
         check([&] { f.pLib->GetEntryRefCount(_T("Unknown")); });
         check([&] { f.pLib->IsEditingEnabled(_T("Unknown")); });
         check([&] { f.pLib->EnableEditing(_T("Unknown"), true); });
         check([&] { f.pLib->IsCopyingEnabled(_T("Unknown")); });
         check([&] { f.pLib->EnableCopy(_T("Unknown"), true); });
      }

      TEST_METHOD(GetUniqueEntryName_SkipsEntriesAndReservedNames)
      {
         Fixture f;
         Assert::AreEqual(std::_tstring(_T("X0")), f.pLib->GetUniqueEntryName(_T("X")));
         f.pLib->NewEntry(_T("X0"));
         f.pLib->AddReservedName(_T("X1"));
         Assert::AreEqual(std::_tstring(_T("X2")), f.pLib->GetUniqueEntryName(_T("X")));
      }
   };

   TEST_CLASS(TestLibraryManager)
   {
   public:
      TEST_METHOD(AddLibrary_IdNamesMustBeUnique)
      {
         LibraryManager manager;
         manager.AddLibrary(new LibType(_T("LIB1"), _T("Library 1")));

         // the id name of the second library is the display name of the first: they are different names
         Assert::AreEqual((IndexType)1, manager.AddLibrary(new LibType(_T("Library 1"), _T("Library 2"))));

         LibType duplicate(_T("LIB1"), _T("Library 3"));
         ExpectThrow<XProgrammingError>([&] { manager.AddLibrary(&duplicate); });
         auto e = ExpectThrow<XProgrammingError>([&] { manager.AddLibrary(nullptr); });
         Assert::IsTrue(XProgrammingError::Reason::NullArgument == e.GetReasonCode());
         Assert::AreEqual((IndexType)2, manager.GetLibraryCount());
      }

      TEST_METHOD(Names_And_Find)
      {
         LibraryManager manager;
         manager.SetName(_T("Manager"));
         Assert::AreEqual(std::_tstring(_T("Manager")), manager.GetName());
         manager.AddLibrary(new LibType(_T("LIB1"), _T("Library 1")));
         manager.AddLibrary(new LibType(_T("LIB2"), _T("Library 2"), true));
         Assert::AreEqual(std::_tstring(_T("LIB2")), manager.GetLibraryIdName(1));
         Assert::AreEqual(std::_tstring(_T("Library 2")), manager.GetLibraryDisplayName(1));
         Assert::IsFalse(manager.IsDepreciated(0));
         Assert::IsTrue(manager.IsDepreciated(1));

         const LibraryManager& cmanager = manager;
         Assert::IsTrue(manager.GetLibrary(1) == manager.FindLibrary(_T("Library 2")));
         Assert::IsTrue(cmanager.GetLibrary(1) == cmanager.FindLibrary(_T("Library 2")));
         Assert::AreEqual((IndexType)1, manager.FindIndex(_T("Library 2")));
         Assert::IsNull(manager.FindLibrary(_T("LIB2"))); // it's found by its display name
         Assert::IsNull(cmanager.FindLibrary(_T("LIB2")));
         Assert::AreEqual((IndexType)INVALID_INDEX, manager.FindIndex(_T("LIB2")));

         auto e = ExpectThrow<XProgrammingError>([&] { manager.GetLibraryIdName(2); });
         Assert::IsTrue(XProgrammingError::Reason::IndexOutOfRange == e.GetReasonCode());
         e = ExpectThrow<XProgrammingError>([&] { manager.GetLibraryDisplayName(2); });
         Assert::IsTrue(XProgrammingError::Reason::IndexOutOfRange == e.GetReasonCode());

         manager.ClearLibraries();
         Assert::AreEqual((IndexType)0, manager.GetLibraryCount());
      }

      TEST_METHOD(GetInUseLibraryEntries)
      {
         Fixture f;
         Assert::IsTrue(f.manager.GetInUseLibraryEntries().empty());
         auto& b = f.Get(_T("B"));
         b.AddRef();
         b.EnableEditing(false);
         auto records = f.manager.GetInUseLibraryEntries();
         b.Release();
         Assert::AreEqual((size_t)1, records.size());
         Assert::IsTrue(EntryUsageRecord{ _T("Library"), _T("B"), false } == records.front());
         Assert::IsTrue(records.front() < EntryUsageRecord{ _T("Z"), _T("A"), false });
      }
   };
}
