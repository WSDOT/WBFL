///////////////////////////////////////////////////////////////////////
// PGSuper - Prestressed Girder SUPERstructure Design and Analysis
// Copyright © 1999-2026  Washington State Department of Transportation
//                        Bridge and Structures Office
//
// This program is free software; you can redistribute it and/or modify
// it under the terms of the Alternate Route Open Source License as 
// published by the Washington State Department of Transportation, 
// Bridge and Structures Office.
//
// This program is distributed in the hope that it will be useful, but 
// distribution is AS IS, WITHOUT ANY WARRANTY; without even the implied 
// warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See 
// the Alternate Route Open Source License for more details.
//
// You should have received a copy of the Alternate Route Open Source 
// License along with this program; if not, write to the Washington 
// State Department of Transportation, Bridge and Structures Office, 
// P.O. Box  47340, Olympia, WA 98503, USA or e-mail 
// Bridge_Support@wsdot.wa.gov
///////////////////////////////////////////////////////////////////////

#pragma once

/// \file EAFViewGuard.h
/// What happens when a window (a view) can't be updated or drawn (devdocs "Error Handling", "A window that can't be updated").
/// An edit is complete before the views are told about it, so a view that fails must not undo the edit, stop the other
/// views from being updated, or close the program. The message is shown in the view that failed.
///
/// There are two kinds of views:
/// - An input view draws the input, such as the bridge plan and the girder section. Valid input can always be drawn, so a
///   failure is an error in the program.
/// - An output view shows results, such as a report or a graph. It has three states that must not be mixed up:
///   - the results are up to date
///   - the results are out of date, because AutoCalc is off. They stay visible in the license plate frame
///   - there are no results, because they can't be calculated with this input. A message is shown and no results
///
/// This is about views, so it is a part of the document. The document's proxy agent isn't involved: its only job is to
/// translate events of the Agent/Broker architecture to updates in the Document/View architecture.

#include <EAF\EAFExp.h>
#include <exception>
#include <functional>
#include <string>

namespace WBFL
{
   namespace EAF
   {
      namespace UI
      {
         /// Marks a view that draws the input. A view without it is an output view.
         class EAFCLASS IInputView
         {
         public:
            virtual ~IInputView() = default;
         };

         /// What the guard needs from the document
         class EAFCLASS IViewGuardDocument
         {
         public:
            virtual ~IViewGuardDocument() = default;

            /// Returns true if the input has errors that prevent an analysis. A view then has a good reason to fail.
            virtual bool HasInputErrors() const = 0;

            /// What a view shows while HasInputErrors is true. Every view shows this same text: the one that failed, and those
            /// that aren't updated because of the errors.
            virtual std::_tstring GetInputErrorMessage() const = 0;

            /// Discards every calculated result. After an unexpected error, a calculation that stopped half way can have left results that
            /// are wrong, and the next view would show them. Returns false if the document can't do this. The error then goes to
            /// the application, which closes the program: a wrong result is worse than a closed program.
            virtual bool DiscardResults() = 0;
         };

         /// Updates views so that a failure stays in the view that failed.
         class EAFCLASS ViewGuard
         {
         public:
            explicit ViewGuard(IViewGuardDocument& document) : m_Document(document) {}

            /// Does what CDocument::UpdateAllViews does, but goes on with the other views when one fails.
            void UpdateAllViews(CDocument& document, CView* pSender, LPARAM lHint, CObject* pHint);

            /// Calls update, which is some work for the view. An exception that OnFailed doesn't handle comes through.
            void Run(CView& view, const std::function<void()>& update);

            /// Handles an exception from a view. Call it in the catch block. The failure is logged and the view gets the message with the
            /// hint EAF_HINT_UPDATEERROR. Returns false, and does nothing, if the program can't go on after this
            /// exception. The caller then throws it again.
            bool OnFailed(CView& view, const std::exception_ptr& ex);

         private:
            IViewGuardDocument& m_Document;
         };

         /// Hands an exception that a view's window procedure caught for message to the view's document (CEAFDocument::OnViewFailed).
         /// Only painting, sizing and the first update are about what the view shows. Returns false for other messages, and
         /// when the document can't handle the exception. The failure then goes the usual way (GuardWindowProc).
         EAFFUNC bool HandleViewException(CView* pView, UINT message, const std::exception_ptr& ex);
      };
   };
};
