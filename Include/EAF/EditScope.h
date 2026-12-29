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

/// \file EditScope.h
/// Edit scopes: all-or-nothing edits (devdocs "Error Handling", "Changing state"). No MFC.

#include <EAF\EAFExp.h>
#include <System\Exception.h>
#include <System\Logger.h>
#include <System\ValidationReport.h>
#include <exception>
#include <memory>
#include <optional>
#include <string>
#include <vector>

#pragma warning(push)
#pragma warning(disable:4251) // std members of exported classes; WBFL and its clients share the C++ run time DLL

namespace WBFL
{
   namespace EAF
   {
      class EditScope;
      class EditTargetGroup;
      class Transaction;
      class TxnManager;

      /// The input owner's side of an edit scope. The owner of the data being edited (PGSuper's ProjectAgent,
      /// for example) derives from it and implements the snapshot, the restore and the event holding once;
      /// every edit then runs in an EditScope.
      ///
      /// Edits are made on one thread at a time.
      class EAFCLASS EditTarget
      {
      public:
         /// Detaches the target from its transaction manager and its group, and clears the manager's histories: they are about data that is gone.
         virtual ~EditTarget();

         /// Returns true while an edit scope is open on this target.
         /// Targets in a group (EditTargetGroup) are edited together: it is true for all of them.
         bool IsEditing() const noexcept { return 0 < GetEditDepth(); }

         /// Returns how many edit scopes are open on this target (0 when none is).
         IndexType GetEditDepth() const noexcept;

         /// Returns the category edits are logged in. The default is "EAF.Edits"; an application uses its own ("PGS.Edits").
         virtual std::_tstring GetEditLogCategory() const;

         /// Checks all of the input and returns everything that is wrong or unusual. The default has no rules and finds nothing.
         virtual WBFL::System::ValidationReport GetValidationReport() const;

         /// Returns the problems the document must list in the Status Center (ValidationStatus). The default is all of them. An
         /// owner that lists its own, because its items do more than show a message, returns none.
         virtual WBFL::System::ValidationReport GetProblemsToList() const;

      protected:
         EditTarget() = default;
         EditTarget(const EditTarget&) = delete;
         EditTarget& operator=(const EditTarget&) = delete;

         /// Called when the outermost scope opens: take a snapshot of the data and start holding events.
         /// If it throws, the scope doesn't open and nothing else is called.
         virtual void BeginEdit() = 0;

         /// Called when the outermost scope commits, before the edit is checked and before its transaction is made: update the data
         /// that follows from what was changed (a schedule that is made from the bridge, a computed modulus). Then the check sees
         /// it, and Undo puts it back. It is called only if the edit changed something, can be called more than once, and isn't
         /// called for Undo and Redo, which put back data that is complete. If it throws, the edit is rolled back.
         /// Does nothing by default.
         virtual void CompleteEdit() {}

         /// Called when the outermost scope commits, while the edit can still be refused: throw to refuse it. The scope
         /// then rolls back as it ends. It isn't called for Undo and Redo, which put back data the target has had before.
         /// Does nothing by default.
         virtual void CheckEdit() {}

         /// Returns false if the open edit changed nothing; it is then left out of the Undo list. The default is true.
         virtual bool HasEditChanges() const { return true; }

         /// Called when an edit commits: returns the transaction that undoes and redoes it. Every edit that is kept is a
         /// transaction, because Undo can't go back past a change that it can't put back. Never returns nullptr.
         /// EditableInput makes the transaction for its owners.
         virtual std::unique_ptr<Transaction> CreateEditTransaction(const std::_tstring& name) = 0;

         /// Called when the outermost scope commits: discard the snapshot and fire the held events, once.
         /// The data is committed when it's called. If it throws, the edit stays committed and EditScope::Commit
         /// throws XShutDown (CorruptState): whoever was told of the change may not have been.
         virtual void CommitEdit() = 0;

         /// Called when the outermost scope ends without a commit: restore the snapshot and cancel the held events.
         /// It must not fail: restore by swapping the snapshot back in, never by rebuilding the data.
         virtual void RollbackEdit() noexcept = 0;

         /// Called after RollbackEdit: returns false if something that was told of the edit couldn't be told that it was put
         /// back. After an unexpected error the program then closes, because it may show results of the old model. The default is true.
         virtual bool IsRollbackComplete() const noexcept { return true; }

      private:
         friend class EditScope;
         friend class EditTargetGroup;
         friend class TxnManager;
         TxnManager* m_pTxnManager{ nullptr }; // set by TxnManager::SetEditTarget
         EditTargetGroup* m_pGroup{ nullptr }; // set by EditTargetGroup::Add
         EditTarget& GetRoot() noexcept; // the group, or this target if it isn't in one: what the scopes are opened on
         IndexType m_Depth{ 0 };
         bool m_bInnerAbandoned{ false }; // an inner scope ended without a commit, so the outermost can't commit
      };

      /// Several input owners that are edited together: a document's own input, and the input of its extension agents.
      /// An edit of one is an edit of all of them. They are kept or put back together, and are one step in the Undo list.
      ///
      /// Only the owners whose own data the edit changed are asked to check it (HasEditChanges, CheckEdit). So an extension
      /// can refuse a change to its own input, but never a change to the bridge that makes its input wrong; that is a
      /// problem for its validation report. Undo and Redo aren't checked, as for a single owner.
      ///
      /// TxnManager::JoinEdits makes the group of a document. The group doesn't own the targets.
      class EAFCLASS EditTargetGroup : public EditTarget
      {
      public:
         EditTargetGroup() = default;
         ~EditTargetGroup() override;

         /// Adds a target. Not allowed while it or the group is being edited, or if it has a group or a transaction manager.
         void Add(EditTarget& target);

         /// Removes a target, and clears the transaction manager's histories, which can be about its data. Does nothing if the
         /// target isn't in the group. Don't remove a target while an edit is open.
         void Remove(EditTarget& target) noexcept;

         /// Returns true if there are no targets.
         bool IsEmpty() const noexcept { return m_Targets.empty(); }

         /// Returns the first target's category.
         std::_tstring GetEditLogCategory() const override;

         /// Return the findings of every target, in the order they joined.
         WBFL::System::ValidationReport GetValidationReport() const override;
         WBFL::System::ValidationReport GetProblemsToList() const override;

      protected:
         void BeginEdit() override;
         void CompleteEdit() override;
         void CheckEdit() override;
         bool HasEditChanges() const override;
         std::unique_ptr<Transaction> CreateEditTransaction(const std::_tstring& name) override;
         void CommitEdit() override;
         void RollbackEdit() noexcept override;
         bool IsRollbackComplete() const noexcept override;

      private:
         std::vector<EditTarget*> m_Targets;
         bool m_bCommitting{ false };
      };

      /// An all-or-nothing edit (RAII).
      ///
      /// The outermost scope on a target takes the snapshot and holds events when it opens. Commit() keeps the
      /// changes, logs the edit (Info) and fires the held events once. If the scope ends without Commit() (an
      /// exception, or a deliberate Rollback()), the snapshot is restored, the held events are cancelled and
      /// the rollback is logged (Warning). Inner scopes only join the outermost one.
      ///
      /// If an inner scope ends without a commit, the whole edit is rolled back: the outermost scope's Commit()
      /// then fails a precondition (the inner failure was caught and ignored, which is a programming error) and
      /// the outermost scope rolls back as it ends.
      ///
      /// If the target has a transaction manager (TxnManager::SetEditTarget), a committed edit is also a transaction:
      /// it goes in the Undo list under its name, whoever made it: a dialog, a script or an importer.
      /// Undo and Redo can't be used while an edit is open.
      ///
      /// An abandoned scope is also a dry run: make the edit, read the validation report, and let the scope roll it back.
      ///
      ///    void CProjectAgentImp::SetSpanLength(SpanIndexType spanIdx, Float64 length)
      ///    {
      ///       ... check the arguments first: a rejected edit changes nothing ...
      ///       WBFL::EAF::EditScope edit(*this, _T("Set span length"));
      ///       ... change the data, possibly in several steps ...
      ///       edit.Commit();
      ///    }
      class EAFCLASS EditScope
      {
      public:
         /// Opens a scope on the target. The outermost scope calls EditTarget::BeginEdit; if it throws, so does this.
         EditScope(EditTarget& target, std::_tstring name);

         /// Rolls the edit back if the scope wasn't committed.
         ~EditScope();

         EditScope(const EditScope&) = delete;
         EditScope& operator=(const EditScope&) = delete;

         /// Commits the edit. An inner scope only marks itself finished; the outermost calls EditTarget::CheckEdit, logs
         /// the edit, puts it in the Undo list and calls EditTarget::CommitEdit. If CheckEdit throws, nothing is committed
         /// and the scope rolls back as it ends. Throws XShutDown (CorruptState) if CommitEdit fails after the data is committed.
         void Commit();

         /// Ends the scope now without committing. The outermost scope restores the snapshot; an inner one makes
         /// the whole edit roll back.
         void Rollback() noexcept;

         /// Returns true if the exception was made on this thread inside the edit that was rolled back last, and everything was
         /// put back. The edit's data is then as it was before, whatever the error was, so the program can go on after it (devdocs
         /// "Error Handling", "After an unexpected error").
         ///
         /// It is known only for exceptions derived from XBase, which are numbered (XBase::GetSequence). It returns false for all
         /// others, such as std::out_of_range: nothing tells whether they came from inside the edit.
         static bool WasPutBack(const std::exception_ptr& ex) noexcept;

         /// Returns true for the outermost scope on its target.
         bool IsOutermost() const noexcept { return m_bOutermost; }

         /// Returns true until the scope is committed or rolled back.
         bool IsOpen() const noexcept { return m_bOpen; }

         /// Returns the edit's name ("Set span length").
         const std::_tstring& GetName() const noexcept { return m_Name; }

      private:
         friend class TxnManager;
         enum class Kind
         {
            Edit,        // recorded in the Undo list
            Transaction, // the transaction manager records it
            Restore      // Undo or Redo: recorded by the transaction manager, and not checked
         };
         EditScope(EditTarget& target, std::_tstring name, Kind kind);

         EditTarget& m_Target; // the target's group, if it is in one
         Kind m_Kind;
         std::_tstring m_Name;
         bool m_bOutermost{ false };
         bool m_bOpen{ true };
         int m_UncaughtExceptions{ 0 }; // to tell a rollback caused by an exception from a deliberate one
         Uint64 m_FirstSequence{ WBFL::System::XBase::GetLastSequence() }; // exceptions with a higher number were made after the scope opened
         IndexType m_IncompleteRollbacks; // on this thread, before the scope opened
         std::optional<WBFL::System::LogScope> m_LogScope; // the outermost scope's records carry "Edit: <name>"

         void End(bool bCommitted) noexcept;
      };
   };
};

#pragma warning(pop)
