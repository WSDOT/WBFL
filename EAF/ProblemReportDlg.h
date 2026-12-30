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

#include <System\ProblemReport.h>

/// Help > Create Problem Report: the user describes the problem, sees what goes in the report, can leave items out,
/// and saves it. If they want, a message with the report opens in their mail program. The program itself sends nothing.
class CProblemReportDlg : public CDialog
{
public:
   CProblemReportDlg(WBFL::System::ProblemReport& report, CWnd* pParent = nullptr);

protected:
   BOOL OnInitDialog() override;
   void OnOK() override; // Save

   WBFL::System::ProblemReport& m_Report;
   CListCtrl m_ctrlItems;

   // Opens a message to technical support with the report. Returns false if the user must attach the file
   bool OpenMessage(const CString& strFile, const CString& strDescription);
};
