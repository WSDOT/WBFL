///////////////////////////////////////////////////////////////////////
// System - WBFL low level system services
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
#include <memory>
#include <vector>

#pragma warning(push)
#pragma warning(disable:4251) // std members of exported classes; WBFL and its clients share the C++ run time DLL

namespace WBFL
{
   namespace EAF
   {
      /// @brief A macro transaction is a collection of other transactions, executed in the order they were added
      /// and undone in the reverse order.
      ///
      /// Execute() and Undo() are all-or-nothing as far as the steps allow: if a step throws, the steps already
      /// done are reversed (undone after a failed Execute, executed again after a failed Undo) and the exception
      /// goes on unchanged. A step that isn't undoable, or that throws while it's being reversed, can't be
      /// reversed: that is logged at Error ("EAF.Edits") and the other steps are still reversed. When the
      /// TxnManager has an edit target, its edit scope restores the data in that case.
      class EAFCLASS MacroTxn : public Transaction
      {
      public:
         MacroTxn() = default;
         virtual ~MacroTxn() = default; 

         MacroTxn(const MacroTxn&) = delete;
         MacroTxn& operator=(const MacroTxn&) = delete;

         virtual void Execute() override;
         virtual void Undo() override;
         virtual std::_tstring Name() const override;
         virtual std::unique_ptr<Transaction> CreateClone() const override;
         virtual void Log(std::_tostream& os) const override;
         virtual bool IsUndoable() const override;
         virtual bool IsRepeatable() const override;
         virtual bool ChangesOnlyInput() const override; ///< true if it is for all of its transactions
   
         /// @brief Sets the transactions name
         void Name(const std::_tstring& name);
   
         /// @brief Adds a transaction to this macro. The transcation will be cloned.
         void AddTransaction(Transaction& rTxn);

         /// @brief Adds a transaction to this macro.
         void AddTransaction(std::unique_ptr<Transaction>&& pTxn);

         /// @brief Returns the number of transactions in this macro.
         IndexType GetTxnCount() const;

      protected:
         std::_tstring m_Name{ _T("Macro") };
         using TxnContainer = std::vector<std::unique_ptr<Transaction>>;
         TxnContainer m_Transactions;

      private:
         void UndoSteps(IndexType count) noexcept; // undoes steps [0,count) in reverse, after a failed Execute
         void RedoSteps(IndexType first) noexcept; // executes steps [first,size) again, after a failed Undo
      };
   };
};

#pragma warning(pop)
