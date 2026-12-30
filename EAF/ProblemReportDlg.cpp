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
#include "resource.h"
#include "ProblemReportDlg.h"
#include <EAF\EAFApp.h>
#include <EAF\MailMessage.h>
#include <System\DateTime.h>
#include <System\Logger.h>
#include <System\XProblemReport.h>
#include <format>

CProblemReportDlg::CProblemReportDlg(WBFL::System::ProblemReport& report, CWnd* pParent) :
   CDialog(IDD_PROBLEM_REPORT, pParent), m_Report(report)
{
}

BOOL CProblemReportDlg::OnInitDialog()
{
   CDialog::OnInitDialog();

   m_ctrlItems.SubclassDlgItem(IDC_PROBLEM_ITEMS, this);
   m_ctrlItems.SetExtendedStyle(LVS_EX_CHECKBOXES | LVS_EX_FULLROWSELECT);
   m_ctrlItems.InsertColumn(0, _T("Item"));
   m_ctrlItems.InsertColumn(1, _T("Name in the report"));

   int row = 0;
   for (const auto& item : m_Report.GetItems())
   {
      m_ctrlItems.InsertItem(row, item.Description.c_str());
      m_ctrlItems.SetItemText(row, 1, item.Name.c_str());
      m_ctrlItems.SetCheck(row, item.IsIncluded);
      row++;
   }
   m_ctrlItems.SetColumnWidth(0, LVSCW_AUTOSIZE_USEHEADER);
   m_ctrlItems.SetColumnWidth(1, LVSCW_AUTOSIZE_USEHEADER);

   return TRUE;
}

bool CProblemReportDlg::OpenMessage(const CString& strFile, const CString& strDescription)
{
   // The installer writes the address of the organization that supports this installation. A user can have another one.
   // Without either, To is blank and the user fills it in.
   auto* pApp = EAFGetApp();
   CString strTo = pApp->GetProfileString(_T("Settings"), _T("SupportEmail"), pApp->GetLocalMachineString(_T("Settings"), _T("SupportEmail"), _T("")));

   CString strSubject;
   strSubject.Format(_T("%s Problem Report"), pApp->m_pszAppName);

   UINT nID = 0;
   switch (WBFL::EAF::OpenMailMessage(GetSafeHwnd(), strTo.GetString(), strSubject.GetString(), strDescription.GetString(), strFile.GetString()))
   {
   case WBFL::EAF::MailResult::Opened:
   case WBFL::EAF::MailResult::Cancelled:
      return true;
   case WBFL::EAF::MailResult::WithoutFile:
      nID = IDS_MAIL_WITHOUTFILE;
      break;
   case WBFL::EAF::MailResult::NotAvailable:
      nID = IDS_E_MAIL;
      break;
   }

   CString strMsg;
   AfxFormatString1(strMsg, nID, strFile);
   AfxMessageBox(strMsg, MB_OK | MB_ICONINFORMATION);
   return false;
}

void CProblemReportDlg::OnOK()
{
   CString strDescription;
   GetDlgItemText(IDC_PROBLEM_DESCRIPTION, strDescription);
   m_Report.SetDescription(strDescription.GetString());
   for (int row = 0; row < m_ctrlItems.GetItemCount(); row++)
   {
      m_Report.Include(row, m_ctrlItems.GetCheck(row) ? true : false);
   }

   CString strFile;
   strFile.Format(_T("%s Problem Report %s.zip"), AfxGetApp()->m_pszAppName, (LPCTSTR)CTime::GetCurrentTime().Format(_T("%Y-%m-%d %H%M")));
   CFileDialog dlg(FALSE, _T("zip"), strFile, OFN_HIDEREADONLY | OFN_OVERWRITEPROMPT | OFN_NOCHANGEDIR, _T("Zip files (*.zip)|*.zip||"), this);
   if (dlg.DoModal() != IDOK)
   {
      return; // back to this window: the description isn't lost
   }

   try
   {
      CWaitCursor wait;
      m_Report.Save(dlg.GetPathName().GetString());
   }
   catch (const WBFL::System::XProblemReport& e)
   {
      WBFL::System::Logger::Exception(_T("EAF.App"), std::current_exception(), WBFL::System::LogSeverity::Error);
      CString strMsg;
      AfxFormatString1(strMsg, IDS_E_PROBLEMREPORT, e.GetErrorMessage().c_str());
      AfxMessageBox(strMsg, MB_OK | MB_ICONEXCLAMATION);
      return; // so that another folder can be tried
   }

   WBFL_LOG(_T("EAF.App"), Info, _T("Problem report saved: {}"), dlg.GetPathName().GetString());
   if (IsDlgButtonChecked(IDC_PROBLEM_EMAIL) == BST_CHECKED && OpenMessage(dlg.GetPathName(), strDescription))
   {
      CDialog::OnOK();
      return;
   }

   // Show the file, so that the user can find it or attach it
   CString strSelect;
   strSelect.Format(_T("/select,\"%s\""), (LPCTSTR)dlg.GetPathName());
   ::ShellExecute(nullptr, nullptr, _T("explorer.exe"), strSelect, nullptr, SW_SHOWNORMAL);

   CDialog::OnOK();
}
