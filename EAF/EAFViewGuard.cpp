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

#include "stdafx.h"
#include "resource.h"
#include <EAF\EAFViewGuard.h>
#include <EAF\EAFUIBoundary.h>
#include <EAF\EAFDocument.h>
#include <EAF\EAFHints.h>
#include <MfcTools\XUnwind.h>
#include <format>

using namespace WBFL::EAF;

namespace
{
   // CView::OnUpdate is protected. MFC's CDocument is a friend of CView and our documents aren't, so the function is named through a
   // derived class. The call is virtual as always.
   class ViewAccess : public CView
   {
   public:
      static void Update(CView& view, CView* pSender, LPARAM lHint, CObject* pHint)
      {
         void (CView::*update)(CView*, LPARAM, CObject*) = &ViewAccess::OnUpdate;
         (view.*update)(pSender, lHint, pHint);
      }
   };

   std::_tstring GetName(const CView& view)
   {
      CString strTitle;
      if (view.GetSafeHwnd())
      {
         if (auto pFrame = view.GetParentFrame()) pFrame->GetWindowText(strTitle);
      }
      return std::format(_T("Window {} ({})"), CString(view.GetRuntimeClass()->m_lpszClassName).GetString(), strTitle.GetString());
   }

   std::_tstring GetText(UINT nID)
   {
      CString str;
      VERIFY(str.LoadString(nID));
      return str.GetString();
   }

   // The agents still throw some errors as MFC exceptions (THROW_UNWIND). Returns the message if this is one, and deletes the exception.
   bool TakeMFCUnwind(const std::exception_ptr& ex, std::_tstring* pMessage, bool* pbOtherMFCException)
   {
      *pbOtherMFCException = false;
      try
      {
         std::rethrow_exception(ex);
      }
      catch (CXUnwind* pUnwind) // conformance: MFC exceptions are thrown as pointers
      {
         pUnwind->GetErrorMessage(pMessage);
         pUnwind->Delete();
         return true;
      }
      catch (CException*)
      {
         *pbOtherMFCException = true; // still owned by the exception that the caller throws again
      }
      catch (...) // conformance: only looks at the type; the caller handles the exception
      {
      }
      return false;
   }
}

void UI::ViewGuard::UpdateAllViews(CDocument& document, CView* pSender, LPARAM lHint, CObject* pHint)
{
   POSITION pos = document.GetFirstViewPosition();
   while (pos != nullptr)
   {
      CView* pView = document.GetNextView(pos);
      if (pView != pSender)
      {
         Run(*pView, [&] { ViewAccess::Update(*pView, pSender, lHint, pHint); });
      }
   }
}

void UI::ViewGuard::Run(CView& view, const std::function<void()>& update)
{
   try
   {
      update();
   }
   catch (...) // conformance: goes on when the program can't continue after it
   {
      if (!OnFailed(view, std::current_exception())) throw;
   }
}

bool UI::ViewGuard::OnFailed(CView& view, const std::exception_ptr& ex)
{
   OperationScope operation(GetName(view)); // the log says which window it was

   std::_tstring message;
   bool bOtherMFCException;
   const bool bMFCUnwind = TakeMFCUnwind(ex, &message, &bOtherMFCException);
   if (bOtherMFCException) return false; // CXShutDown, no memory, or a user who canceled: MFC and the application know what to do

   bool bExpected = bMFCUnwind;
   if (bMFCUnwind)
   {
      WBFL_LOG(LogCategory, Error, _T("{}"), message); // the same as Boundary::Handle does for XUnwind
   }
   else
   {
      const auto kind = Boundary::Classify(ex).Kind;
      if (kind == FailureKind::Fatal) return false;

      bExpected = kind == FailureKind::RequestFailed;

      // Before the failure is logged: if this isn't possible, the application handles the failure and logs it
      if (!bExpected && !m_Document.DiscardResults()) return false;

      message = Boundary::Handle(LogCategory, ex).UserMessage;
   }

   if (!bExpected)
   {
      message = GetText(IDS_E_VIEW_UNEXPECTED);
   }
   else if (m_Document.HasInputErrors())
   {
      message = m_Document.GetInputErrorMessage(); // the exception's own message is in the log
   }
   else if (dynamic_cast<IInputView*>(&view))
   {
      // Nobody planned for this one either: there is nothing in the input that the user could correct
      WBFL_LOG(LogCategory, Error, _T("The input is valid, but this input view can't show it. This is a programming error: {}"), message);
      CString str;
      AfxFormatString1(str, IDS_E_INPUTVIEW, message.c_str());
      message = str.GetString();
   }
   else if (message.empty())
   {
      message = GetText(IDS_E_REQUESTFAILED);
   }

   try
   {
      CString strMessage(message.c_str());
      ViewAccess::Update(view, nullptr, EAF_HINT_UPDATEERROR, (CObject*)&strMessage);
   }
   catch (CException*)
   {
      throw;
   }
   catch (...) // conformance: reported here
   {
      // The view can't show a message, so the application does
      ReportException(std::current_exception(), _T("Show an error in a window"));
   }
   return true;
}

bool UI::HandleViewException(CView* pView, UINT message, const std::exception_ptr& ex)
{
   PRECONDITION_NOT_NULL(pView);
   if (message != WM_PAINT && message != WM_SIZE && message != WM_INITIALUPDATE) return false;

   auto pDocument = dynamic_cast<CEAFDocument*>(pView->GetDocument());
   return pDocument && pDocument->OnViewFailed(pView, ex);
}
