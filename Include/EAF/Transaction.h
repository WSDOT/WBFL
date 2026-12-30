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
#include <string>

namespace WBFL
{
   namespace EAF
   {
      /// @brief Abstract base class of all transactions. A transaction is a unit of change in the system.
      /// Transactions are executed, undone, and redone, by the document's TxnManager.
      ///
      /// Execute() and Undo() complete or throw (devdocs "Error Handling", "Changing state"). A transaction that
      /// can't be carried out throws the reason it failed; it never fails silently. When the TxnManager has an edit
      /// target (the input owner), each call runs in an EditScope, so a call that throws leaves the data as it was.
      class EAFCLASS Transaction
      {
      public:
         Transaction() = default;
         virtual ~Transaction() = default;

         Transaction(const Transaction&) = delete;
         Transaction& operator=(const Transaction&) = delete;

         /// @brief Executes the transaction. Completes, or throws the reason it can't. Does nothing by default.
         virtual void Execute();

         /// @brief Undoes the transaction. Completes, or throws the reason it can't. Does nothing by default.
         virtual void Undo();

         /// @brief Creates a copy of the transaction
         virtual std::unique_ptr<Transaction> CreateClone() const = 0;

         /// @brief Writes the name of the transaction to a stream
         virtual void Log(std::_tostream& os) const;

         /// @brief Returns the name of the transaction. This is useful for Undo/Redo menu commands.
         virtual std::_tstring Name() const = 0;

         /// @brief Returns true if the transaction can be undone
         virtual bool IsUndoable() const;

         /// @brief Returns true if the transaction can be repeated
         virtual bool IsRepeatable() const;

         /// @brief Returns true if everything that the transaction can change is input of the TxnManager's edit target.
         /// The TxnManager then sees whether it changed anything, and doesn't put it in the Undo list if it didn't. The default is
         /// false: the transaction is always put in the list, because it can have changed something that the TxnManager doesn't know of.
         virtual bool ChangesOnlyInput() const { return false; }
      };

      /// @brief Base class of the transactions that change only input, such as those of the editing dialogs.
      /// OK in a dialog without a change isn't a step in the Undo list: there would be nothing to undo.
      class EAFCLASS InputTransaction : public Transaction
      {
      public:
         bool ChangesOnlyInput() const override { return true; }
      };
   };
};
