///////////////////////////////////////////////////////////////////////
// LibraryFW - Framework for implementing library features in programs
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

#include <LibraryFw\LibraryFwLib.h>
#include <LibraryFw\LibraryEntry.h>
#include <LibraryFw\Library.h>
#include <System\IStructuredSave.h>
#include <variant>

using namespace WBFL::Library;

namespace
{
   // Keeps what an entry saves, to compare it with another
   class SavedValues : public WBFL::System::IStructuredSave
   {
   public:
      void BeginUnit(LPCTSTR name, Float64 version) override { m_Versions.push_back(version); Add(name, version); }
      void EndUnit() override { m_Versions.pop_back(); Add(_T(""), Int64(0)); }
      Float64 GetVersion() override { return m_Versions.empty() ? 0 : m_Versions.back(); }
      Float64 GetTopVersion() override { return m_Versions.empty() ? 0 : m_Versions.front(); }
      void Property(LPCTSTR name, LPCTSTR value) override { Add(name, std::_tstring(value)); }
      void Property(LPCTSTR name, Float64 value) override { Add(name, value); }
      void Property(LPCTSTR name, Int16 value) override { Add(name, Int64(value)); }
      void Property(LPCTSTR name, Uint16 value) override { Add(name, Int64(value)); }
      void Property(LPCTSTR name, Int32 value) override { Add(name, Int64(value)); }
      void Property(LPCTSTR name, Uint32 value) override { Add(name, Int64(value)); }
      void Property(LPCTSTR name, Int64 value) override { Add(name, value); }
      void Property(LPCTSTR name, Uint64 value) override { Add(name, Int64(value)); }
      void Property(LPCTSTR name, LONG value) override { Add(name, Int64(value)); }
      void Property(LPCTSTR name, ULONG value) override { Add(name, Int64(value)); }
      void Property(LPCTSTR name, bool value) override { Add(name, Int64(value)); }
      void PutUnit(LPCTSTR xml) override { Add(_T(""), std::_tstring(xml)); }

      bool IsSame(const SavedValues& other) const
      {
         return std::equal(m_Values.begin(), m_Values.end(), other.m_Values.begin(), other.m_Values.end(), [](const auto& a, const auto& b)
         {
            if (a.first != b.first || a.second.index() != b.second.index()) return false;
            if (const auto* pA = std::get_if<Float64>(&a.second))
            {
               // A dialog converts to the display units and back. That changes the last digits only. What a user can enter is a bigger change
               const Float64 x = *pA, y = std::get<Float64>(b.second);
               return x == y || fabs(x - y) <= 1e-12 * (std::max)(fabs(x), fabs(y));
            }
            return a.second == b.second;
         });
      }

   private:
      using Value = std::variant<Int64, Float64, std::_tstring>;
      void Add(LPCTSTR name, Value value) { m_Values.emplace_back(name, std::move(value)); }

      std::vector<std::pair<std::_tstring, Value>> m_Values;
      std::vector<Float64> m_Versions;
   };
}

LibraryEntry::LibraryEntry(const LibraryEntry& rOther)
{
   CopyValuesAndAttributes(rOther);
}

LibraryEntry::~LibraryEntry()
{
   CHECKX(!m_UsageRefCnt,_T("Can't destroy an entry until all references are gone"));
}

LibraryEntry& LibraryEntry::operator=(const LibraryEntry& rOther)
{
   if( this != &rOther )
   {
      CopyValuesAndAttributes(rOther);
   }

   return *this;
}

void LibraryEntry::SetName(LPCTSTR name)
{
   m_Name = name;
}

const std::_tstring& LibraryEntry::GetName() const
{
   return m_Name;
}

void LibraryEntry::SetLibrary(const ILibrary* pLibrary)
{
   m_pLibrary = pLibrary ? pLibrary->weak_from_this() : std::weak_ptr<const ILibrary>();
}

const ILibrary* LibraryEntry::GetLibrary() const
{
   return m_pLibrary.lock().get();
}

Uint32 LibraryEntry::AddRef() const
{
   m_UsageRefCnt++;
   return m_UsageRefCnt;
}

Uint32 LibraryEntry::Release() const
{
   CHECKX(0 < m_UsageRefCnt,_T("Reference count cannot be negative"));

   // just some safety code for release builds
   if ( 0 < m_UsageRefCnt )
      m_UsageRefCnt--;

   return m_UsageRefCnt;
}

Uint32 LibraryEntry::GetRefCount() const
{
   return m_UsageRefCnt;
}

bool LibraryEntry::IsEditingEnabled() const
{
   return m_IsEditingEnabled;
}

void LibraryEntry::EnableEditing(bool enable)
{
   m_IsEditingEnabled = enable;
}

void LibraryEntry::EnableCopying(bool bEnable)
{
   m_bCanCopy = bEnable;
}

bool LibraryEntry::IsCopyingEnabled() const
{
   return m_bCanCopy;
}

bool LibraryEntry::IsSavedTheSame(LibraryEntry& other)
{
   SavedValues mine, others;
   return SaveMe(&mine) && other.SaveMe(&others) && mine.IsSame(others);
}

void LibraryEntry::CopyValuesAndAttributes(const LibraryEntry& rOther)
{
   // copied entries don't get reference counted.
   m_pLibrary         = rOther.m_pLibrary;
   m_Name             = rOther.m_Name;
   m_IsEditingEnabled = rOther.m_IsEditingEnabled;
   m_bCanCopy         = rOther.m_bCanCopy;
}
