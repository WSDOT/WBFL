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

#include "stdafx.h"
#include "StatusEntryDlg.h"
#include "InputWindows.h"
#include <EAF\EAFExceptions.h>
#include <EAF\StatusCenter.h>
#include <System\Logger.h>
#include <algorithm>

using namespace WBFL::EAF;
using WBFL::System::ValidationSeverity;

BEGIN_MESSAGE_MAP(CStatusEntryDlg, CDialog)
   ON_LBN_SELCHANGE(IDC_RESOLUTIONS, &CStatusEntryDlg::OnSelectionChanged)
   ON_LBN_DBLCLK(IDC_RESOLUTIONS, &CStatusEntryDlg::OnApply)
   ON_BN_CLICKED(IDC_APPLY_RESOLUTION, &CStatusEntryDlg::OnApply)
   ON_BN_CLICKED(IDC_GOTO_INPUT, &CStatusEntryDlg::OnGoToInput)
   ON_BN_CLICKED(IDREMOVE, &CStatusEntryDlg::OnRemove)
   ON_BN_CLICKED(IDCLOSE, &CStatusEntryDlg::OnClosePressed)
END_MESSAGE_MAP()

CStatusEntryDlg::CStatusEntryDlg(const StatusEntry& entry, bool bCanRemove, const InputWindows& windows, CWnd* pParent) :
   CDialog(IDD_STATUS_ENTRY, pParent), m_Entry(entry), m_Windows(windows), m_bCanRemove(bCanRemove)
{
}

const Resolution& CStatusEntryDlg::GetResolution() const
{
   return m_Entry.Resolutions[m_ResolutionIdx];
}

BOOL CStatusEntryDlg::OnInitDialog()
{
   CDialog::OnInitDialog();

   CString message(m_Entry.Finding.Message.c_str());
   message.Replace(_T("\r\n"), _T("\n"));
   message.Replace(_T("\n"), _T("\r\n")); // an edit control needs both
   SetDlgItemText(IDC_MESSAGE, message);

   const auto severity = m_Entry.Finding.Severity;
   SetDlgItemText(IDC_GROUP, severity == ValidationSeverity::Error ? _T("Error") : severity == ValidationSeverity::Warning ? _T("Warning") : _T("Information"));
   static_cast<CStatic*>(GetDlgItem(IDC_MY_ICON))->SetIcon(::LoadIcon(nullptr, severity == ValidationSeverity::Error ? IDI_ERROR : severity == ValidationSeverity::Warning ? IDI_WARNING : IDI_INFORMATION));

   GetDlgItem(IDREMOVE)->ShowWindow(m_bCanRemove ? SW_SHOW : SW_HIDE);
   GetDlgItem(IDC_GOTO_INPUT)->ShowWindow(m_Entry.Location && m_Windows.CanOpen(*m_Entry.Location) ? SW_SHOW : SW_HIDE);

   if (m_Entry.Resolutions.empty())
   {
      // no choices: the buttons go up to where the choices would be
      CRect choices, button, window;
      GetDlgItem(IDC_RESOLUTION_LABEL)->GetWindowRect(&choices);
      GetDlgItem(IDCLOSE)->GetWindowRect(&button);
      const int dy = button.top - choices.top;
      for (auto id : { IDC_RESOLUTION_LABEL, IDC_RESOLUTIONS, IDC_EXPLANATION, IDC_APPLY_RESOLUTION }) GetDlgItem(id)->ShowWindow(SW_HIDE);
      for (auto id : { IDC_GOTO_INPUT, IDREMOVE, IDCLOSE })
      {
         GetDlgItem(id)->GetWindowRect(&button);
         ScreenToClient(&button);
         button.OffsetRect(0, -dy);
         GetDlgItem(id)->MoveWindow(&button);
      }
      GetWindowRect(&window);
      SetWindowPos(nullptr, 0, 0, window.Width(), window.Height() - dy, SWP_NOMOVE | SWP_NOZORDER);
   }
   else
   {
      auto* pList = static_cast<CListBox*>(GetDlgItem(IDC_RESOLUTIONS));
      for (const auto& resolution : m_Entry.Resolutions) pList->AddString(resolution.Title.c_str());
      OnSelectionChanged(); // nothing is chosen for the user: it is an engineering decision
   }

   // Otherwise the message has the focus, and all of its text is selected
   GetDlgItem(m_Entry.Resolutions.empty() ? IDCLOSE : IDC_RESOLUTIONS)->SetFocus();
   return FALSE;
}

bool CStatusEntryDlg::CanApply(const Resolution& resolution) const
{
   // A resolution that needs values has its own window. Without one, only a script can apply it.
   return m_Windows.FindResolutionWindow(m_Entry.Finding.Rule, resolution.ID) ||
      std::ranges::none_of(resolution.Inputs, [](const auto& input) { return input.IsRequired && !input.Default; });
}

void CStatusEntryDlg::OnSelectionChanged()
{
   const int sel = static_cast<CListBox*>(GetDlgItem(IDC_RESOLUTIONS))->GetCurSel();
   if (sel != LB_ERR) m_ResolutionIdx = sel;
   SetDlgItemText(IDC_EXPLANATION, sel == LB_ERR ? _T("Select a choice to see what it does.") : GetResolution().Explanation.c_str());
   GetDlgItem(IDC_APPLY_RESOLUTION)->EnableWindow(sel != LB_ERR && CanApply(GetResolution()));
}

void CStatusEntryDlg::OnApply()
{
   if (GetDlgItem(IDC_APPLY_RESOLUTION)->IsWindowEnabled()) End(Choice::Apply);
}

void CStatusEntryDlg::OnGoToInput() { End(Choice::GoToInput); }
void CStatusEntryDlg::OnRemove() { End(Choice::Remove); }
void CStatusEntryDlg::OnClosePressed() { End(Choice::Close); }

void CStatusEntryDlg::End(Choice choice)
{
   m_Choice = choice;
   EndDialog(IDOK);
}

void ShowStatusEntry(StatusCenter& statusCenter, const InputWindows& windows, StatusItemIDType id)
{
   AFX_MANAGE_STATE(AfxGetAppModuleState());
   const auto entry = statusCenter.GetEntry(id);
   CStatusEntryDlg dlg(entry, statusCenter.CanRemove(id), windows);
   if (dlg.DoModal() != IDOK) return;

   try
   {
      switch (dlg.GetChoice())
      {
      case CStatusEntryDlg::Choice::Close:     break;
      case CStatusEntryDlg::Choice::Remove:    if (statusCenter.CanRemove(id)) statusCenter.Remove(id); break; // it can be gone already
      case CStatusEntryDlg::Choice::GoToInput: windows.Open(*entry.Location); break;
      case CStatusEntryDlg::Choice::Apply:
         if (const auto* pOpen = windows.FindResolutionWindow(entry.Finding.Rule, dlg.GetResolution().ID)) (*pOpen)(id);
         else statusCenter.Resolve(id, dlg.GetResolution().ID);
         break;
      }
   }
   catch (const XUnwind& e)
   {
      // nothing changed, and the item is still there
      WBFL::System::Logger::Exception(_T("EAF.StatusCenter"), e, e.GetLogSeverity());
      AfxMessageBox(e.GetUserMessage().empty() ? _T("The change can't be made.") : e.GetUserMessage().c_str(), MB_ICONEXCLAMATION);
   }
}
