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

#include <list>
#include <memory>

#pragma warning(push)
#pragma warning(disable:4251) // std members of exported classes; WBFL and its clients share the C++ run time DLL

namespace WBFL
{
   namespace EAF
   {
      class EditTarget;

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
      /// - each step is logged as it happens (Info), and a step that fails is logged (Warning) before its
      ///   exception goes on unchanged, in the edit target's log category ("EAF.Edits" without one).
      class EAFCLASS TxnManager
      {
      public:
         TxnManager() = default;
         virtual ~TxnManager() = default;

         TxnManager(const TxnManager&) = delete;
         TxnManager& operator=(const TxnManager&) = delete;

         /// @brief Sets the input owner that transactions edit, or nullptr for none (the default). Execute, Undo
         /// and Redo then run in an EditScope on it. The target must outlive this object or be reset first.
         void SetEditTarget(EditTarget* pTarget) noexcept { m_pEditTarget = pTarget; }

         /// @brief Returns the edit target, or nullptr if there is none.
         EditTarget* GetEditTarget() const noexcept { return m_pEditTarget; }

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

         ///@brief  Undoes the last undoable transaction. If its Undo throws, it stays in the transaction history.
         virtual void Undo();

         /// @brief Executes the last undone transaction. If it throws, it stays in the undo history.
         virtual void Redo();

         /// @brief Repeats the last transaction
         virtual void Repeat();

         /// @brief Returns true if there is a transaction to be undone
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

         TxnContainer::iterator FindFirstUndoableTxn();
         TxnContainer::const_iterator FindFirstUndoableTxn() const;

      private:
         EditTarget* m_pEditTarget{ nullptr };

         template <class F> void RunStep(LPCTSTR failedVerb, const std::_tstring& txnName, const std::_tstring& editName, F&& step);
         void LogStep(LPCTSTR verb, const std::_tstring& txnName) const noexcept;
      };
   };
};

#pragma warning(pop)
