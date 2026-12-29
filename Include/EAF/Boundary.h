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

// conformance-file: boundary

#pragma once

/// \file Boundary.h
/// The core every host's boundary is built on: the operation scope, and classifying and logging a failure once
/// (devdocs "Error Handling", "Hosts and boundaries"). No MFC: the UI host's boundary handles MFC's CException*
/// itself before it reaches this core.

#include <EAF\EAFExp.h>
#include <System\Logger.h>
#include <exception>
#include <filesystem>
#include <functional>
#include <optional>
#include <string>
#include <string_view>

#pragma warning(push)
#pragma warning(disable:4251) // std members of exported classes; WBFL and its clients share the C++ run time DLL

namespace WBFL
{
   namespace EAF
   {
      /// Names one request made at a boundary ("Edit Girder", "Report: Details", "script: design.py") and gives
      /// it an ID. Every record logged while it's open carries "<name> #<id>", so the log, and the flight recorder's
      /// "context before the error", show which request a record belongs to. RAII; scopes nest per thread.
      class EAFCLASS OperationScope
      {
      public:
         explicit OperationScope(std::_tstring name);
         ~OperationScope();

         OperationScope(const OperationScope&) = delete;
         OperationScope& operator=(const OperationScope&) = delete;

         /// Returns the operation's ID, unique in the process.
         Uint64 GetId() const noexcept { return m_Id; }

         /// Returns the operation's name.
         const std::_tstring& GetName() const noexcept { return m_Name; }

         /// Returns the innermost operation open on this thread, or nullptr.
         static const OperationScope* GetCurrent() noexcept;

      private:
         Uint64 m_Id;
         std::_tstring m_Name;
         WBFL::System::LogScope m_LogScope;
         const OperationScope* m_Previous;
      };

      /// The kinds of failure a boundary can see (devdocs "Error Handling", "Outcomes").
      enum class FailureKind
      {
         RequestFailed,    ///< XUnwind: the request failed and nothing changed (UNWIND)
         Fatal,            ///< XShutDown: the program can't go on safely (SHUTDOWN)
         ProgrammingError, ///< XProgrammingError: a failed precondition (a bug)
         Unknown           ///< anything else: a bug, a standard-library exception, out of memory, a library exception nobody translated
      };

      /// What a boundary found when a request failed. The host presents it in its own way.
      struct EAFCLASS Failure
      {
         FailureKind Kind{ FailureKind::Unknown };

         /// The severity the failure was logged at.
         WBFL::System::LogSeverity Severity{ WBFL::System::LogSeverity::Critical };

         /// The application's message for the user (XUnwind and XShutDown). Empty when there is none:
         /// the host then shows its generic message ("An internal error occurred...").
         std::_tstring UserMessage;

         /// For Fatal: whether the host should offer to save before closing.
         bool AttemptSave{ false };

         /// The exception.
         std::exception_ptr Exception;

         /// The operation that failed (the innermost OperationScope when the failure was handled), if any.
         Uint64 OperationId{ 0 };
         std::_tstring Operation;
         /// The crash dump written for a Critical failure (WBFL::System::CrashDump), or empty when there is none.
         /// The host's message gives its path.
         std::filesystem::path DumpFile;

         /// True if the failure happened inside an edit, and the edit was put back completely (EditScope::WasPutBack). The input
         /// is as it was before the request.
         bool EditPutBack{ false };

         /// Returns true for a failure nobody planned for (ProgrammingError and Unknown). A host goes on after one only when it
         /// is known that nothing was damaged: EditPutBack, and all results can be discarded. See devdocs "Error Handling".
         bool IsUnexpected() const noexcept { return Kind == FailureKind::ProgrammingError || Kind == FailureKind::Unknown; }
      };

      /// The shared core of the hosts' boundaries.
      class EAFCLASS Boundary
      {
      public:
         /// The category failures are logged in unless the host gives its own.
         static constexpr LPCTSTR DefaultCategory = _T("EAF.Boundary");

         /// Works out what kind of failure an exception is, without logging it. Never throws: if the details
         /// can't be read (out of memory), the failure is Unknown, Critical.
         static Failure Classify(const std::exception_ptr& ex) noexcept;

         /// Classifies the exception and logs it once (Logger::Exception at the failure's severity, which writes the
         /// flight recorder's records of the failing operation first at Error and Critical). A Critical failure also
         /// writes a crash dump, if the host configured them (Failure::DumpFile). Call it inside the failing
         /// operation's OperationScope, and inside the catch block, so the dump shows where the exception was
         /// thrown. Never throws.
         static Failure Handle(std::_tstring_view category, const std::exception_ptr& ex) noexcept;

         /// Sets memory aside for the time when there is none left. Classify and Handle release it when the failure is std::bad_alloc, so
         /// that the log, the message and the save still work. A host calls it when it starts. Does nothing if the memory is
         /// set aside already; returns false if it can't be.
         static bool SetAsideMemory() noexcept;

         /// Releases the memory that was set aside. Classify and Handle do it for std::bad_alloc; a host that catches another kind of "out of
         /// memory" (MFC's CMemoryException) calls it first. Returns false if there was none.
         static bool ReleaseMemory() noexcept;

         /// Runs a request at a boundary: opens an OperationScope named name, calls f, and if anything is thrown,
         /// handles it (Handle) and returns the failure. Returns nothing when f succeeds. Never throws.
         ///
         ///    if (auto failure = Boundary::Run(_T("PGS.Boundary"), _T("Edit Girder"), [&] { ... }))
         ///    {
         ///       ... present *failure in the host's way ...
         ///    }
         template <class F>
         static std::optional<Failure> Run(std::_tstring_view category, std::_tstring name, F&& f) noexcept
         {
            std::optional<OperationScope> scope;
            try
            {
               scope.emplace(std::move(name));
               std::invoke(std::forward<F>(f));
               return std::nullopt;
            }
            catch (...)
            {
               return Handle(category, std::current_exception());
            }
         }
      };
   };
};

#pragma warning(pop)
