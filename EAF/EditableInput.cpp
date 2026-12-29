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

#include "stdafx.h"
#include <EAF\EditableInput.h>
#include <EAF\Transaction.h>
#include <algorithm>

using namespace WBFL::EAF;
using WBFL::System::ValidationEntry;
using WBFL::System::ValidationReport;
using WBFL::System::ValidationSeverity;

namespace WBFL
{
   namespace EAF
   {
      /// An edit in the Undo list: the values before and after of the parts it changed
      class EditPartsTransaction : public Transaction
      {
      public:
         struct Step
         {
            EditPartBase* pPart;
            std::shared_ptr<void> Before;
            std::shared_ptr<void> After;
         };

         EditPartsTransaction(std::_tstring name, std::vector<Step> steps) : m_Name(std::move(name)), m_Steps(std::move(steps)) {}

         void Execute() override { for (auto& step : m_Steps) step.pPart->Put(step.After); }
         void Undo() override { for (auto& step : m_Steps) step.pPart->Put(step.Before); }
         std::unique_ptr<Transaction> CreateClone() const override { return std::make_unique<EditPartsTransaction>(m_Name, m_Steps); }
         std::_tstring Name() const override { return m_Name; }
         bool IsUndoable() const override { return true; }

      private:
         std::_tstring m_Name;
         std::vector<Step> m_Steps;
      };
   }
}

EditPartBase::EditPartBase(EditableInput& owner) : m_Owner(owner)
{
   m_Owner.m_Parts.push_back(this);
}

EditPartBase::~EditPartBase()
{
   std::erase(m_Owner.m_Parts, this);
}

void EditPartBase::RequireEdit() const
{
   PRECONDITION(m_Owner.IsEditing()); // open an EditScope first
}

void EditPartBase::Put(const std::shared_ptr<void>& value)
{
   RequireEdit();
   if (!m_Before)
   {
      m_Before = m_Value;
   }
   m_Value = value;
}

void EditPartBase::Rollback() noexcept
{
   if (m_Before)
   {
      m_Value = std::move(m_Before);
      m_Before.reset();
   }
}

void EditPartBase::RequireNoEdit() const
{
   PRECONDITION(!m_Owner.IsEditing()); // use Edit() in an edit
}

ValidationReport EditableInput::GetValidationReport() const
{
   return RunValidate();
}

ValidationReport EditableInput::RunValidate() const
{
   ValidationReport report;
   Validate(report);
   return report;
}

ValidationReport EditableInput::GetAddedErrors(const ValidationReport& before, const ValidationReport& after) const
{
   return after.GetAddedErrors(before);
}

void EditableInput::RefuseEdit(const ValidationReport& added) const
{
   WBFL::System::ThrowIfErrors(added, _T(__FILE__), __LINE__);
}

void EditableInput::BeginEdit()
{
   m_ErrorsBefore = RunValidate();
   try
   {
      for (auto* pPart : m_Parts)
      {
         pPart->BeginEdit();
      }
      HoldEvents();
   }
   catch (...) // conformance: the edit doesn't open, and nothing has changed; the exception goes on unchanged
   {
      for (auto* pPart : m_Parts)
      {
         pPart->EndEdit();
      }
      throw;
   }
}

void EditableInput::CheckEdit()
{
   if (!HasEditChanges())
   {
      return;
   }

   // A file with problems can be opened, and they are fixed one at a time: only an error that wasn't there before counts
   const auto added = GetAddedErrors(m_ErrorsBefore, RunValidate());
   if (added.HasErrors())
   {
      RefuseEdit(added);
      CHECK(false); // RefuseEdit must throw
      WBFL::System::ThrowIfErrors(added, _T(__FILE__), __LINE__);
   }
}

bool EditableInput::HasEditChanges() const
{
   return std::any_of(m_Parts.begin(), m_Parts.end(), [](const auto* pPart) { return pPart->IsChanged(); });
}

std::unique_ptr<Transaction> EditableInput::CreateEditTransaction(const std::_tstring& name)
{
   std::vector<EditPartsTransaction::Step> steps;
   for (auto* pPart : m_Parts)
   {
      if (pPart->IsChanged())
      {
         steps.push_back({ pPart, pPart->m_Before, pPart->GetAfter() });
      }
   }
   return std::make_unique<EditPartsTransaction>(name, std::move(steps));
}

void EditableInput::CommitEdit()
{
   std::vector<const EditPartBase*> changed;
   for (auto* pPart : m_Parts)
   {
      if (pPart->IsChanged())
      {
         changed.push_back(pPart);
      }
      pPart->EndEdit();
   }
   m_ErrorsBefore.Clear();
   FireHeldEvents(changed);
}

void EditableInput::RollbackEdit() noexcept
{
   for (auto* pPart : m_Parts)
   {
      pPart->Rollback();
   }
   m_ErrorsBefore.Clear();
   CancelHeldEvents();
}
