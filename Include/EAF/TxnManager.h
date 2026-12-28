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

#include <EAF\EAFExp.h>
#include <EAF\Transaction.h>
#include <System\ValidationReport.h>

#include <functional>
#include <list>
#include <memory>

#pragma warning(push)
#pragma warning(disable:4251) // std members of exported classes; WBFL and its clients share the C++ run time DLL

namespace WBFL
{
   namespace EAF
   {
      class EditScope;
      class EditTarget;
      class EditTargetGroup;

      /// @brief Manages transactions.  A transaction is a unit of change to an object.
      /// See The Windows Interface Guidelines for Software Design pg 64.
      ///
      /// This class is responsible for maintaining a transaction and undo history,
      /// as well as providing command update services for Undo/Redo/Repeat.
      ///
      /// Each document has its own transaction manager (CEAFDocument::GetTransactionManager), so documents
      /// and the brokers of headless hosts keep separate histories. A customized transaction manager may be
      /// defined through inheritance; the document creates it in CEAFDocument::CreateTransactionManager.
      ///
      /// Execute, Undo and Redo complete or throw (devdocs "Error Handling", "Changing state"):
      /// - the histories change only when the step succeeds; a step that throws leaves them as they were, so
      ///   the transaction can be undone or redone again and the history still matches the data;
      /// - when an edit target is set (the input owner, SetEditTarget), each step runs in an EditScope on it,
      ///   so a step that throws also leaves the data as it was, and its events fire once, when it commits;
      /// - with an edit target, edits made directly in an EditScope are in the same history as executed transactions.
      ///   A transaction executed while such an edit is open is part of that edit, and isn't in the history itself;
      /// - each step is logged as it happens (Info), and a step that fails is logged (Warning) before its
      ///   exception goes on unchanged, in the edit target's log category ("EAF.Edits" without one).
      ///
      /// Transactions are undone in the reverse order they were made. One that can't be undone stops Undo: the ones
      /// before it can't be undone either, because they would put back data from before it. A new transaction
      /// discards the ones that were undone, so they can't be redone.
      class EAFCLASS TxnManager
      {
      public:
         TxnManager();
         virtual ~TxnManager();

         TxnManager(const TxnManager&) = delete;
         TxnManager& operator=(const TxnManager&) = delete;

         /// @brief Sets the input owner that transactions edit, or nullptr for none (the default). Execute, Undo
         /// and Redo then run in an EditScope on it. A target has one manager at a time. If the target
         /// is replaced or destroyed, the histories are cleared, because they are about its data.
         /// It replaces every target, also those that joined (JoinEdits).
         void SetEditTarget(EditTarget* pTarget) noexcept;

         /// @brief Adds an input owner that is edited together with the others: the input of an extension agent. An edit
         /// or a transaction then covers all of them (EditTargetGroup). What a transaction changes in the input of an
         /// owner is part of its step in the Undo list, so the transaction needs no code to undo it.
         /// Not allowed while an edit is open.
         void JoinEdits(EditTarget& target);

         /// @brief Removes an input owner and clears the histories. Does nothing if it isn't an edit target of this manager.
         /// A target that is destroyed is removed too.
         void LeaveEdits(EditTarget& target) noexcept;

         /// @brief Returns the edit target, or nullptr if there is none. If owners have joined, it is their group.
         EditTarget* GetEditTarget() const noexcept { return m_pEditTarget; }

         /// @brief Checks the input of every owner, and returns everything that is wrong or unusual.
         WBFL::System::ValidationReport GetValidationReport() const;

         /// @brief Sets what is called after every edit, transaction, Undo and Redo on the edit target, when the owners have been
         /// told of it. The document uses it to update the Status Center. It must not throw or start an edit.
         void SetCommitHandler(std::function<void()> handler) { m_CommitHandler = std::move(handler); }

         /// @brief Executes a transaction.
         /// A copy of this transaction is made using CreateClone()
         /// The cloned transaction is maintained in the transaction history
         /// and will be used for Undo/Redo/Repeat if permitted
         virtual void Execute(const Transaction& rTxn);

         /// @brief Executes a transaction.
         /// The transaction is maintained in the transaction history
         /// and will be used for Undo/Redo/Repeat if permitted.
         /// If the transaction throws, pTxn still owns it and the history is unchanged.
         virtual void Execute(std::unique_ptr<Transaction>&& pTxn);

         /// @brief Undoes the last transaction. If its Undo throws, it stays in the transaction history.
         /// Call CanUndo first. Not allowed while an edit is open on the edit target.
         virtual void Undo();

         /// @brief Executes the last undone transaction. If it throws, it stays in the undo history.
         /// Call CanRedo first. Not allowed while an edit is open on the edit target.
         virtual void Redo();

         /// @brief Repeats the last transaction
         virtual void Repeat();

         /// @brief Returns true if the last transaction can be undone
         virtual bool CanUndo() const;

         /// @brief Returns true if there is a transaction to be redone
         virtual bool CanRedo() const;

         /// @brief Returns true if there is a transaction to be repeated
         virtual bool CanRepeat() const;

         /// @brief Returns the name of the transaction to be undone
         virtual std::_tstring UndoName() const;

         /// @brief Returns the name of the transaction to be redone
         virtual std::_tstring RedoName() const;

         /// @brief Returns the name of the transaction to be repeated
         virtual std::_tstring RepeatName() const;

         /// @brief Returns the number of executed transactions
         virtual IndexType GetTxnCount() const;

         /// @brief Returns the number of transactions that have been undone.
         virtual IndexType GetUndoCount() const;

         /// @brief Writes a log of all the transactions that have been done to a standard ostream.
         virtual void WriteTransactionLog(std::_tostream& os) const;

         /// @brief Clears the list of all transactions that have been done
         virtual void ClearTxnHistory();

         /// @brief Clears the list of all transactions that have been undone
         virtual void ClearUndoHistory();

         /// @brief Clears both the transaction and undo histories.
         virtual void Clear();

         /// @brief Returns true if the Transaction manager is in repeat mode.  It is
         /// useful to know this mode so the Repeat/Redo item on the edit menu
         /// can have the correct text.
         virtual bool IsRepeatMode() const {return m_Mode == Mode::Repeat;}

         /// @brief Returns true if the Transaction manager is in redo mode.  It is
         /// useful to know this mode so the Repeat/Redo item on the edit menu
         /// can have the correct text.
         virtual bool IsRedoMode()   const {return m_Mode == Mode::Redo;  }

         /// @brief Returns the category transactions are logged in: the edit target's, or "EAF.Edits".
         virtual std::_tstring GetLogCategory() const;

      protected:
         enum class Mode { Repeat, Redo };

         /// @brief Called by WriteTransactionLog() just before the log is written. This
         /// method does nothing by default.  Derived classes can override this
         /// to provide application specific information.
         virtual void WriteLogIntroduction(std::_tostream& os) const;

         /// @brief Called by WriteTransactionLog() immediately after the log is written.
         /// This method does nothing by default.  Derived classes can override this
         /// to provide application specific information.
         virtual void WriteLogConclusion(std::_tostream& os) const;

      protected:
         using TxnContainer = std::list<std::unique_ptr<Transaction>>;

         TxnContainer m_TxnHistory;   // Txn that have been executed
         TxnContainer m_UndoHistory;  // Txn that have been undone

         Mode m_Mode{ Mode::Repeat };

         /// @brief Returns the last transaction if it can be undone, otherwise the end of the transaction history
         TxnContainer::iterator FindUndoableTxn();
         TxnContainer::const_iterator FindUndoableTxn() const;

      private:
         friend class EditScope;
         friend class EditTarget;
         friend class EditTargetGroup;

         void ClearHistories() noexcept;

         // Called by EditScope when an edit is done
         void OnCommitted() const { if (m_CommitHandler) m_CommitHandler(); }
         std::function<void()> m_CommitHandler;

         // Called by EditTarget's destructor
         void ReleaseEditTarget() noexcept;

         // Returns a list with the transaction. Without one, it has a transaction that has the name and can't be undone
         static TxnContainer CreateEditNode(std::unique_ptr<Transaction>&& txn, const std::_tstring& name);

         // Moves the node's transaction, which is done, to the history, and discards the undone ones
         void Record(TxnContainer& node) noexcept;

         EditTarget* m_pEditTarget{ nullptr };
         std::unique_ptr<EditTargetGroup> m_pGroup; // the edit target, once an owner has joined

         template <class F> void RunStep(LPCTSTR failedVerb, const std::_tstring& txnName, const std::_tstring& editName, bool bRestore, F&& step);
         void LogStep(LPCTSTR verb, const std::_tstring& txnName) const noexcept;
      };
   };
};

#pragma warning(pop)
