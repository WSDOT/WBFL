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
#include <System\Logger.h>
#include <optional>
#include <string>

#pragma warning(push)
#pragma warning(disable:4251) // std members of exported classes; WBFL and its clients share the C++ run time DLL

namespace WBFL
{
   namespace EAF
   {
      class EditScope;

      /// The input owner's side of an edit scope. The owner of the data being edited (PGSuper's ProjectAgent,
      /// for example) derives from it and implements the snapshot, the restore and the event holding once;
      /// every edit then runs in an EditScope.
      ///
      /// Edits are made on one thread at a time.
      class EAFCLASS EditTarget
      {
      public:
         virtual ~EditTarget() = default;

         /// Returns true while an edit scope is open on this target.
         bool IsEditing() const noexcept { return 0 < m_Depth; }

         /// Returns how many edit scopes are open on this target (0 when none is).
         IndexType GetEditDepth() const noexcept { return m_Depth; }

         /// Returns the category edits are logged in. The default is "EAF.Edits"; an application uses its own ("PGS.Edits").
         virtual std::_tstring GetEditLogCategory() const;

      protected:
         EditTarget() = default;
         EditTarget(const EditTarget&) = delete;
         EditTarget& operator=(const EditTarget&) = delete;

         /// Called when the outermost scope opens: take a snapshot of the data and start holding events.
         /// If it throws, the scope doesn't open and nothing else is called.
         virtual void BeginEdit() = 0;

         /// Called when the outermost scope commits: discard the snapshot and fire the held events, once.
         /// The data is committed when it's called. If it throws, the edit stays committed and EditScope::Commit
         /// throws XShutDown (CorruptState): whoever was told of the change may not have been.
         virtual void CommitEdit() = 0;

         /// Called when the outermost scope ends without a commit: restore the snapshot and cancel the held events.
         /// It must not fail: restore by swapping the snapshot back in, never by rebuilding the data.
         virtual void RollbackEdit() noexcept = 0;

      private:
         friend class EditScope;
         IndexType m_Depth{ 0 };
         bool m_bInnerAbandoned{ false }; // an inner scope ended without a commit, so the outermost can't commit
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

         /// Commits the edit. An inner scope only marks itself finished; the outermost logs the edit and calls
         /// EditTarget::CommitEdit. Throws XShutDown (CorruptState) if CommitEdit fails after the data is committed.
         void Commit();

         /// Ends the scope now without committing. The outermost scope restores the snapshot; an inner one makes
         /// the whole edit roll back.
         void Rollback() noexcept;

         /// Returns true for the outermost scope on its target.
         bool IsOutermost() const noexcept { return m_bOutermost; }

         /// Returns true until the scope is committed or rolled back.
         bool IsOpen() const noexcept { return m_bOpen; }

         /// Returns the edit's name ("Set span length").
         const std::_tstring& GetName() const noexcept { return m_Name; }

      private:
         EditTarget& m_Target;
         std::_tstring m_Name;
         bool m_bOutermost{ false };
         bool m_bOpen{ true };
         int m_UncaughtExceptions{ 0 }; // to tell a rollback caused by an exception from a deliberate one
         std::optional<WBFL::System::LogScope> m_LogScope; // the outermost scope's records carry "Edit: <name>"

         void End(bool bCommitted) noexcept;
      };
   };
};

#pragma warning(pop)
