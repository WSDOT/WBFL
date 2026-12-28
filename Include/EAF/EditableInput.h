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

#pragma once

/// \file EditableInput.h
/// An application's input, divided into parts that edits copy, check, roll back and undo. No MFC.

#include <EAF\EAFExp.h>
#include <EAF\EditScope.h>
#include <EAF\Transaction.h>
#include <System\Checks.h>
#include <System\ValidationReport.h>
#include <concepts>
#include <memory>
#include <string>
#include <utility>
#include <vector>

#pragma warning(push)
#pragma warning(disable:4251) // std members of exported classes; WBFL and its clients share the C++ run time DLL

namespace WBFL
{
   namespace EAF
   {
      class EditableInput;

      /// Base class of the parts of an EditableInput. Use EditPart.
      class EAFCLASS EditPartBase
      {
      public:
         EditPartBase(const EditPartBase&) = delete;
         EditPartBase& operator=(const EditPartBase&) = delete;

         /// Returns true if the open edit changed this part.
         bool IsChanged() const noexcept { return m_Before != nullptr; }

      protected:
         explicit EditPartBase(EditableInput& owner);
         virtual ~EditPartBase(); // a part isn't deleted through this class

         /// Fails a precondition if no edit is open.
         void RequireEdit() const;

         /// Fails a precondition if an edit is open.
         void RequireNoEdit() const;

         /// Returns the input this is a part of.
         EditableInput& GetOwner() const noexcept { return m_Owner; }

         // the values. A value is never changed once an edit or the Undo list has it, so nothing needs a second copy
         std::shared_ptr<void> m_Value;  // the current value
         std::shared_ptr<void> m_Before; // the value before the open edit, if the edit changed it

      private:
         friend class EditableInput;
         friend class EditPartsTransaction;
         EditableInput& m_Owner;
      };

      /// A part of the input that can be copied on its own: a pier, the load factors, the alignment.
      ///
      /// Get() reads it. Edit() changes it, and only works in an open EditScope: the first call in an edit makes a copy,
      /// so the edit can be rolled back and undone. A part that isn't changed isn't copied.
      ///
      /// T needs only a copy constructor. What it points to must be copied too; a copied pointer would share the data
      /// with the value the edit has to put back.
      ///
      /// Don't keep the references across edits: after a part is changed, a reference to the old value is out of date,
      /// and may refer to an object that is gone. Get them again.
      template <class T>
      class EditPart : public EditPartBase
      {
      public:
         explicit EditPart(EditableInput& owner, T value = T()) : EditPartBase(owner)
         {
            m_Value = std::make_shared<T>(std::move(value));
         }

         /// Returns the value.
         const T& Get() const noexcept { return *static_cast<const T*>(m_Value.get()); }
         const T* operator->() const noexcept { return &Get(); }

         /// Returns the value for a change. Requires an open edit.
         T& Edit()
         {
            RequireEdit();
            if (!IsChanged())
            {
               auto copy = std::make_shared<T>(Get()); // if copying throws, nothing has changed
               m_Before = std::exchange(m_Value, std::move(copy));
            }
            return *static_cast<T*>(m_Value.get());
         }

         /// Replaces the value without an edit: no check, no events, no Undo step. It is for loading a file,
         /// which must open even if it has problems. Clear the transaction manager's histories afterwards.
         void Load(T value)
         {
            RequireNoEdit();
            m_Value = std::make_shared<T>(std::move(value));
         }

         /// Returns a transaction that gives this part a new value, or nullptr if it has that value already. Nothing changes until
         /// it is executed. It is for a change that is part of someone else's edit: what an extension's page returns from OnOK.
         ///
         /// The input must have joined the edits of the transaction manager (TxnManager::SetEditTarget or JoinEdits), which then
         /// undoes the change. The histories are cleared when the input leaves, so the transaction doesn't outlive the part.
         std::unique_ptr<Transaction> CreateTransaction(std::_tstring name, T value) requires std::equality_comparable<T>
         {
            if (value == Get())
            {
               return nullptr;
            }
            return std::make_unique<ValueTransaction>(*this, std::move(name), std::move(value));
         }

      private:
         class ValueTransaction : public Transaction
         {
         public:
            ValueTransaction(EditPart& part, std::_tstring name, T value) : m_Part(part), m_Name(std::move(name)), m_NewValue(std::move(value)) {}

            void Execute() override; // after EditableInput, which it needs
            std::unique_ptr<Transaction> CreateClone() const override { return std::make_unique<ValueTransaction>(m_Part, m_Name, m_NewValue); }
            std::_tstring Name() const override { return m_Name; }
            bool IsUndoable() const override { return true; }

         private:
            EditPart& m_Part;
            std::_tstring m_Name;
            T m_NewValue;
         };
      };

      /// The owner of an application's input. Derive from it, make each piece of input an EditPart member, and
      /// implement Validate and the events. Edits are then all-or-nothing, checked, and can be undone.
      ///
      /// ~~~
      /// class Culvert : public WBFL::EAF::EditableInput
      /// {
      /// public:
      ///    const Barrel& GetBarrel() const { return m_Barrel.Get(); }
      ///    void SetSpan(Float64 span)
      ///    {
      ///       WBFL::EAF::EditScope edit(*this, _T("Set span"));
      ///       m_Barrel.Edit().Span = span;
      ///       edit.Commit(); // checks the culvert, fires the events once, adds "Set span" to the Undo list
      ///    }
      /// protected:
      ///    void Validate(WBFL::System::ValidationReport& report) const override;
      /// private:
      ///    WBFL::EAF::EditPart<Barrel> m_Barrel{ *this };
      ///    WBFL::EAF::EditPart<Loads> m_Loads{ *this };
      /// };
      /// ~~~
      /// \ref WBFL_Error_Handling, "Changing state".
      class EAFCLASS EditableInput : public EditTarget
      {
      public:
         /// Checks all of the input, also in an open edit, and returns everything that Validate finds. Override it only to describe
         /// the problems in another way, such as with the name of the pier they are in: edits are refused by what Validate finds.
         WBFL::System::ValidationReport GetValidationReport() const override;

      protected:
         EditableInput() = default;

         /// Checks the input. An Error means the model can't be built: an edit that adds one is refused. A Warning or
         /// Info is accepted, and is for the Status Center.
         virtual void Validate(WBFL::System::ValidationReport& report) const = 0;

         /// Throws the application's exception for a refused edit. added has the errors the edit would add.
         /// The default throws WBFL::System::XValidation.
         virtual void RefuseEdit(const WBFL::System::ValidationReport& added) const;

         /// Called when an edit opens: hold events.
         virtual void HoldEvents() {}
         /// Called when an edit is committed, undone or redone: fire the held events, once. changed has the parts that
         /// have a new value; it is empty if the edit changed nothing.
         virtual void FireHeldEvents(const std::vector<const EditPartBase*>& changed) {}
         /// Called when an edit is rolled back: discard the held events.
         virtual void CancelHeldEvents() noexcept {}

      private:
         friend class EditPartBase;
         friend class EditPartsTransaction;
         std::vector<EditPartBase*> m_Parts;
         WBFL::System::ValidationReport m_ErrorsBefore; // the errors the input had when the edit opened

         WBFL::System::ValidationReport RunValidate() const;

         void BeginEdit() override;
         void CheckEdit() override;
         bool HasEditChanges() const override;
         std::unique_ptr<Transaction> CreateEditTransaction(const std::_tstring& name) override;
         void CommitEdit() override;
         void RollbackEdit() noexcept override;
      };

      template <class T>
      void EditPart<T>::ValueTransaction::Execute()
      {
         EditScope edit(m_Part.GetOwner(), m_Name);
         m_Part.Edit() = m_NewValue;
         edit.Commit();
      }
   };
};

#pragma warning(pop)
