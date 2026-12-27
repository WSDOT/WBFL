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

#include "stdafx.h"
#include <ReportManager\ReportFile.h>
#include <Reporter\Report.h>
#include <Reporter\HtmlReportVisitor.h>
#include "EdgeReportView.h"

#include <fstream>
#include <future>
#include <optional>
#include <thread>

using namespace Microsoft::WRL;
using namespace WBFL::Reporter;

namespace WBFL::ReportMgr
{
   std::_tstring XReportFile::GetReasonText() const
   {
      const auto reason = GetReasonCode();
      if (reason == Reason::CantWrite)         return _T("The report file can't be written");
      if (reason == Reason::NoBrowser)         return _T("The WebView2 run time isn't installed");
      if (reason == Reason::BrowserFailed)     return _T("WebView2 can't make the PDF");
      if (reason == Reason::EquationsNotShown) return _T("MathJax couldn't be loaded, so the equations can't be shown");
      if (reason == Reason::TimedOut)          return _T("The PDF wasn't ready in time");
      return XBaseT::GetReasonText();
   }

   namespace
   {
      constexpr Uint32 PixelsPerInch = 96; // CSS pixels, not those of a screen

      std::_tstring GetHtml(Report& report)
      {
         std::_tostringstream html;
         HtmlReportVisitor visitor(&html, PixelsPerInch, PixelsPerInch, HtmlHelper::BrowserType::Edge, *FontStyleLibrary::Instance(), HtmlHelper::ImageFiles::Embedded);
         visitor.VisitReport(&report);
         return html.str();
      }

      /// Returns a file name that isn't used, in a folder
      std::filesystem::path MakeFileName(const std::filesystem::path& folder, const wchar_t* extension)
      {
         GUID guid{};
         WCHAR name[40]{};
         if (FAILED(::CoCreateGuid(&guid)) || ::StringFromGUID2(guid, name, 40) == 0)
            THROW_REPORTFILE(CantWrite, { {_T("file"), folder.wstring()} });
         return folder / (std::wstring(name) + extension);
      }

      /// A file that is deleted with this object, unless it was moved to its place
      class TemporaryFile
      {
      public:
         explicit TemporaryFile(std::filesystem::path path) : m_Path(std::move(path)) {}
         ~TemporaryFile() { std::error_code error; std::filesystem::remove(m_Path, error); }
         TemporaryFile(const TemporaryFile&) = delete;
         TemporaryFile& operator=(const TemporaryFile&) = delete;

         const std::filesystem::path& GetPath() const { return m_Path; }

         void MoveTo(const std::filesystem::path& file) const
         {
            std::error_code error;
            std::filesystem::rename(m_Path, file, error); // replaces a file that exists
            if (error)
               THROW_REPORTFILE(CantWrite, { {_T("file"), file.wstring()}, {_T("error"), error.value()} });
         }

      private:
         std::filesystem::path m_Path;
      };

      void WriteHtml(const std::filesystem::path& file, const std::_tstring& html)
      {
         std::ofstream stream(file);
         HtmlHelper::WriteFile(stream, html);
         stream.close();
         if (!stream)
            THROW_REPORTFILE(CantWrite, { {_T("file"), file.wstring()} });
      }

      /// The folder of a file, which can be given without one
      std::filesystem::path GetFolder(const std::filesystem::path& file)
      {
         return std::filesystem::absolute(file).parent_path();
      }

      /// Tells if the page is ready to be printed: "done", "wait" or "failed". The first call takes away the margins of the
      /// page's body, because the PDF's pages have the margins. MathJax draws the equations after the page is loaded.
      constexpr const wchar_t* ReadyScript = LR"((function() {
   var w = window;
   if (!w.pdfState) {
      var style = document.createElement('style');
      style.textContent = '@media print { body { margin: 0 !important; } }';
      document.head.appendChild(style);
      var equations = document.getElementById('MathJax-script') && /\\\(|\$\$/.test(document.body.textContent);
      if (!equations) w.pdfState = 'done';
      else if (!w.MathJax || !w.MathJax.startup || !w.MathJax.startup.promise) w.pdfState = 'failed';
      else {
         w.pdfState = 'wait';
         w.MathJax.startup.promise.then(function() { return document.fonts.ready; }).then(function() { w.pdfState = 'done'; }, function() { w.pdfState = 'failed'; });
      }
   }
   return w.pdfState;
})())";

      /// Makes a PDF of an HTML file. WebView2 answers through messages of the thread that uses it, so this has its own thread.
      class PdfPrinter
      {
      public:
         PdfPrinter(std::chrono::seconds timeLimit) : m_TimeLimit(timeLimit), m_End(std::chrono::steady_clock::now() + timeLimit)
         {
            // a window that is never shown and only gets messages
            m_hWnd = ::CreateWindowEx(0, L"STATIC", L"", 0, 0, 0, 0, 0, HWND_MESSAGE, nullptr, nullptr, nullptr);
            if (m_hWnd == nullptr)
               THROW_REPORTFILE(BrowserFailed, { {_T("step"), _T("window")}, {_T("hr"), HRESULT_FROM_WIN32(::GetLastError())} });
         }

         ~PdfPrinter()
         {
            if (m_Controller) m_Controller->Close();
            m_View.reset();
            m_Controller.reset();
            m_Environment.reset();
            ::DestroyWindow(m_hWnd);
         }

         PdfPrinter(const PdfPrinter&) = delete;
         PdfPrinter& operator=(const PdfPrinter&) = delete;

         void Print(const std::filesystem::path& htmlFile, const PageLayout& layout, const std::filesystem::path& pdfFile)
         {
            Start();
            Open(htmlFile);
            WaitUntilReady();
            WritePdf(layout, pdfFile);
         }

      private:
         void Start()
         {
            const auto folder = GetWebViewUserDataFolder();
            HRESULT hr = ::CreateCoreWebView2EnvironmentWithOptions(nullptr, folder.empty() ? nullptr : folder.c_str(), nullptr,
               Callback<ICoreWebView2CreateCoreWebView2EnvironmentCompletedHandler>([this](HRESULT result, ICoreWebView2Environment* pEnvironment) -> HRESULT
               {
                  m_Environment = pEnvironment;
                  return Done(result);
               }).Get());
            if (hr == HRESULT_FROM_WIN32(ERROR_FILE_NOT_FOUND))
               THROW_REPORTFILE(NoBrowser, { {_T("hr"), hr} });
            Wait(_T("start WebView2"), hr);

            hr = m_Environment->CreateCoreWebView2Controller(m_hWnd,
               Callback<ICoreWebView2CreateCoreWebView2ControllerCompletedHandler>([this](HRESULT result, ICoreWebView2Controller* pController) -> HRESULT
               {
                  m_Controller = pController;
                  return Done(result);
               }).Get());
            Wait(_T("create the view"), hr);
            Check(_T("get the view"), m_Controller->get_CoreWebView2(&m_View));
         }

         void Open(const std::filesystem::path& htmlFile)
         {
            EventRegistrationToken token{};
            Check(_T("watch the page"), m_View->add_NavigationCompleted(
               Callback<ICoreWebView2NavigationCompletedEventHandler>([this](ICoreWebView2*, ICoreWebView2NavigationCompletedEventArgs* pArgs) -> HRESULT
               {
                  BOOL bSuccess = FALSE;
                  pArgs->get_IsSuccess(&bSuccess);
                  return Done(bSuccess ? S_OK : E_FAIL);
               }).Get(), &token));
            Wait(_T("open the report"), m_View->Navigate(htmlFile.c_str()));
         }

         void WaitUntilReady()
         {
            while (true)
            {
               std::wstring state;
               const HRESULT hr = m_View->ExecuteScript(ReadyScript,
                  Callback<ICoreWebView2ExecuteScriptCompletedHandler>([this, &state](HRESULT result, LPCWSTR json) -> HRESULT
                  {
                     if (json) state = json;
                     return Done(result);
                  }).Get());
               Wait(_T("look at the report"), hr);

               if (state == L"\"done\"") return;
               if (state == L"\"failed\"") THROW_REPORTFILE(EquationsNotShown);
               if (state != L"\"wait\"") THROW_REPORTFILE(BrowserFailed, { {_T("step"), _T("look at the report")}, {_T("state"), state} });
               Pause(50);
            }
         }

         void WritePdf(const PageLayout& layout, const std::filesystem::path& pdfFile)
         {
            const auto environment = m_Environment.try_query<ICoreWebView2Environment6>();
            const auto view = m_View.try_query<ICoreWebView2_7>();
            if (!environment || !view)
               THROW_REPORTFILE(BrowserFailed, { {_T("step"), _T("the WebView2 run time is too old")}, {_T("hr"), E_NOINTERFACE} });

            wil::com_ptr<ICoreWebView2PrintSettings> settings;
            const bool bLandscape = layout.GetPageOrientation() == PageLayout::poLandscape;
            Check(_T("page settings"), environment->CreatePrintSettings(&settings));
            Check(_T("page settings"), settings->put_Orientation(bLandscape ? COREWEBVIEW2_PRINT_ORIENTATION_LANDSCAPE : COREWEBVIEW2_PRINT_ORIENTATION_PORTRAIT));
            Check(_T("page settings"), settings->put_PageWidth(layout.GetPageWidth()));
            Check(_T("page settings"), settings->put_PageHeight(layout.GetPageHeight()));
            Check(_T("page settings"), settings->put_MarginTop(layout.GetTopMargin()));
            Check(_T("page settings"), settings->put_MarginBottom(layout.GetBottomMargin()));
            Check(_T("page settings"), settings->put_MarginLeft(layout.GetLeftMargin()));
            Check(_T("page settings"), settings->put_MarginRight(layout.GetRightMargin()));
            Check(_T("page settings"), settings->put_ShouldPrintBackgrounds(TRUE)); // the stripes of tables
            Check(_T("page settings"), settings->put_ShouldPrintHeaderAndFooter(TRUE)); // title, date and page numbers
            Check(_T("page settings"), settings->put_FooterUri(L"")); // not the path of the temporary file

            BOOL bWritten = FALSE;
            const HRESULT hr = view->PrintToPdf(pdfFile.c_str(), settings.get(),
               Callback<ICoreWebView2PrintToPdfCompletedHandler>([this, &bWritten](HRESULT result, BOOL bSuccess) -> HRESULT
               {
                  bWritten = bSuccess;
                  return Done(result);
               }).Get());
            Wait(_T("write the PDF"), hr);
            if (!bWritten)
               THROW_REPORTFILE(CantWrite, { {_T("file"), pdfFile.wstring()} });
         }

         HRESULT Done(HRESULT result)
         {
            m_Result = result;
            return S_OK;
         }

         void Check(const TCHAR* step, HRESULT hr) const
         {
            if (FAILED(hr))
               THROW_REPORTFILE(BrowserFailed, { {_T("step"), step}, {_T("hr"), hr} });
         }

         /// Waits for the answer to a request. started is what the request itself returned.
         void Wait(const TCHAR* step, HRESULT started)
         {
            Check(step, started);
            while (!m_Result)
            {
               if (m_End <= std::chrono::steady_clock::now())
                  THROW_REPORTFILE(TimedOut, { {_T("step"), step}, {_T("seconds"), m_TimeLimit.count()} });
               Pause(50);
            }
            const HRESULT result = *m_Result;
            m_Result.reset();
            Check(step, result);
         }

         /// Handles messages until there are none, then waits for a new one
         static void Pause(DWORD milliseconds)
         {
            MSG msg;
            while (::PeekMessage(&msg, nullptr, 0, 0, PM_REMOVE))
            {
               ::TranslateMessage(&msg);
               ::DispatchMessage(&msg);
            }
            ::MsgWaitForMultipleObjectsEx(0, nullptr, milliseconds, QS_ALLINPUT, MWMO_INPUTAVAILABLE);
         }

         std::chrono::seconds m_TimeLimit;
         std::chrono::steady_clock::time_point m_End;
         HWND m_hWnd = nullptr;
         std::optional<HRESULT> m_Result; // the answer to the request that is waited for
         wil::com_ptr<ICoreWebView2Environment> m_Environment;
         wil::com_ptr<ICoreWebView2Controller> m_Controller;
         wil::com_ptr<ICoreWebView2> m_View;
      };
   }

   void SaveReportAsHtml(Report& report, const std::filesystem::path& file)
   {
      const TemporaryFile html(MakeFileName(GetFolder(file), L".tmp")); // a file that exists stays as it is if this fails
      WriteHtml(html.GetPath(), GetHtml(report));
      html.MoveTo(file);
   }

   void SaveReportAsPdf(Report& report, const std::filesystem::path& file, std::chrono::seconds timeLimit)
   {
      SaveHtmlAsPdf(GetHtml(report), *report.GetPageLayout(), file, timeLimit);
   }

   void SaveHtmlAsPdf(const std::_tstring& html, const PageLayout& layout, const std::filesystem::path& file, std::chrono::seconds timeLimit)
   {
      std::error_code error;
      const TemporaryFile htmlFile(MakeFileName(std::filesystem::temp_directory_path(error), L".htm"));
      WriteHtml(htmlFile.GetPath(), html);

      const TemporaryFile pdfFile(MakeFileName(GetFolder(file), L".tmp"));
      if (std::ofstream stream(pdfFile.GetPath()); !stream) // before the browser is started
         THROW_REPORTFILE(CantWrite, { {_T("file"), file.wstring()} });

      std::packaged_task<void()> task([&]
      {
         const HRESULT hr = ::CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
         if (FAILED(hr))
            THROW_REPORTFILE(BrowserFailed, { {_T("step"), _T("COM")}, {_T("hr"), hr} });
         struct Uninitialize { ~Uninitialize() { ::CoUninitialize(); } } uninitialize;
         PdfPrinter(timeLimit).Print(htmlFile.GetPath(), layout, pdfFile.GetPath());
      });
      auto result = task.get_future();
      std::thread(std::move(task)).join();
      result.get(); // throws what the thread threw

      pdfFile.MoveTo(file);
   }
}
