///////////////////////////////////////////////////////////////////////
// ReportManager - Manages report definitions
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

/// \file ReportFile.h
/// Writes reports to files. Nothing here opens a window or needs MFC, so a program without windows can use it.

#include <ReportManager\ReportManagerExp.h>
#include <Reporter\PageLayout.h>
#include <System\Exception.h>
#include <chrono>
#include <filesystem>

namespace WBFL::Reporter { class Report; }

namespace WBFL::ReportMgr
{
   /// Reasons for XReportFile
   enum class XReportFileReason
   {
      CantWrite,         ///< The file can't be written; context: file
      NoBrowser,         ///< The WebView2 run time, which makes the PDF, isn't installed; context: hr
      BrowserFailed,     ///< WebView2 can't start or can't show the report; context: step, hr
      EquationsNotShown, ///< The report has equations, but MathJax, which draws them, couldn't be loaded from the internet
      TimedOut           ///< The PDF wasn't ready in time; context: step, seconds
   };

#pragma warning(push)
#pragma warning(disable:4275) // the base class is a template in WBFL's headers
   /// A report can't be written to a file. A file that existed before hasn't changed.
   class REPORTMANAGERCLASS XReportFile : public WBFL::System::XBaseT<XReportFile, XReportFileReason>
   {
   public:
      using Reason = XReportFileReason;
      using XBaseT::XBaseT;

      std::_tstring GetReasonText() const override;
   };
#pragma warning(pop)

   /// Writes a report as one HTML file, with all of its images in it, so it can be moved or sent to someone.
   /// Equations need an internet connection when the file is opened, as in the report windows.
   /// \throws XReportFile if the file can't be written
   void REPORTMANAGERFUNC SaveReportAsHtml(WBFL::Reporter::Report& report, const std::filesystem::path& file);

   /// Writes a report as a PDF file, with the page size and margins of the report's page layout. The pages have the
   /// title, the date and page numbers. The PDF is made with WebView2, whichever browser shows reports in the program.
   ///
   /// The call returns when the file is written. The work is done in a thread of its own, so any thread can call this.
   /// \throws XReportFile if the PDF can't be made
   void REPORTMANAGERFUNC SaveReportAsPdf(WBFL::Reporter::Report& report, const std::filesystem::path& file, std::chrono::seconds timeLimit = std::chrono::minutes(5));

   /// Writes HTML, such as a text report in a <pre> element, as a PDF file. See SaveReportAsPdf.
   void REPORTMANAGERFUNC SaveHtmlAsPdf(const std::_tstring& html, const WBFL::Reporter::PageLayout& layout, const std::filesystem::path& file, std::chrono::seconds timeLimit = std::chrono::minutes(5));
}

/// Throws XReportFile, e.g. THROW_REPORTFILE(CantWrite, {{_T("file"), file.wstring()}});
#define THROW_REPORTFILE(reason, ...) WBFL_THROW(WBFL::ReportMgr::XReportFile, reason, __VA_ARGS__)
