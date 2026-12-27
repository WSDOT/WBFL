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

#include "pch.h"
#include <CppUnitTest.h>
#include <ReportManager/ReportFile.h>
#include <Reporter/PngImage.h>
#include <System/ExpectThrow.h>
#include <fstream>
#include <future>
#include <iterator>
#include <regex>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using namespace WBFL::ReportMgr;
using namespace WBFL::Reporter;
using WBFL::System::ExpectThrow;

namespace ReportManagerUnitTests
{
   TEST_CLASS(TestReportFile)
   {
      /// A new folder that is deleted with its files
      struct Folder
      {
         Folder()
         {
            static std::atomic<int> count = 0;
            Path = std::filesystem::temp_directory_path() / std::format(L"WBFLReportFile{}_{}", ::GetCurrentProcessId(), count++);
            std::filesystem::create_directories(Path);
         }
         ~Folder() { std::error_code error; std::filesystem::remove_all(Path, error); }
         size_t GetFileCount() const { return std::distance(std::filesystem::directory_iterator(Path), std::filesystem::directory_iterator()); }
         std::filesystem::path Path;
      };

      static std::string ReadFile(const std::filesystem::path& file)
      {
         std::ifstream stream(file, std::ios::binary);
         return std::string((std::istreambuf_iterator<char>(stream)), std::istreambuf_iterator<char>());
      }

      static size_t CountPages(const std::string& pdf)
      {
         const std::regex page("/Type\\s*/Page\\b");
         return std::distance(std::sregex_iterator(pdf.begin(), pdf.end(), page), std::sregex_iterator());
      }

      static std::unique_ptr<Report> MakeReport()
      {
         auto pReport = std::make_unique<Report>(_T("A report"));
         auto* pChapter = new Chapter;
         *pReport << pChapter;
         auto* pPara = new Paragraph;
         *pChapter << pPara;
         *pPara << _T("Some text");

         CImage drawing;
         drawing.Create(20, 10, 32);
         ::SetPixel(drawing.GetDC(), 5, 5, RGB(255, 0, 0));
         drawing.ReleaseDC();
         auto image = CreatePngImage(drawing);
         Assert::IsNotNull(image.get());
         *pPara << image.release();
         return pReport;
      }

   public:
      TEST_METHOD(CreatePngImage_IsAPngInMemory)
      {
         CImage drawing;
         drawing.Create(20, 10, 32);
         auto image = CreatePngImage(drawing, Image::Middle, Image::Right);
         Assert::IsNotNull(image.get());
         Assert::AreEqual(_T("image/png"), image->GetMediaType().c_str());
         Assert::IsTrue(image->GetImageAlignment() == Image::Middle && image->GetImageFloat() == Image::Right);
         const char start[] = "\x89PNG\r\n\x1a\n";
         Assert::AreEqual(0, std::memcmp(image->GetData()->data(), start, 8));
         const char end[] = "IEND\xAE\x42\x60\x82";
         Assert::AreEqual(0, std::memcmp(image->GetData()->data() + image->GetData()->size() - 8, end, 8), L"There is something after the end of the image");
      }

      TEST_METHOD(SaveReportAsHtml_IsOneFile)
      {
         Folder folder;
         SaveReportAsHtml(*MakeReport(), folder.Path / L"a.html");
         const auto html = ReadFile(folder.Path / L"a.html");
         Assert::IsTrue(html.find("Some text") != std::string::npos);
         Assert::IsTrue(html.find("src=\"data:image/png;base64,iVBOR") != std::string::npos);
         Assert::AreEqual(size_t(1), folder.GetFileCount());
      }

      TEST_METHOD(SaveReportAsHtml_CantWrite)
      {
         Folder folder;
         auto e = ExpectThrow<XReportFile>([&] { SaveReportAsHtml(*MakeReport(), folder.Path / L"missing" / L"a.html"); });
         Assert::IsTrue(e.GetReasonCode() == XReportFile::Reason::CantWrite);
      }

      TEST_METHOD(SaveReportAsPdf_ReplacesTheFile)
      {
         Folder folder;
         const auto file = folder.Path / L"Report \x03A9.pdf"; // a character that isn't in the code page
         std::ofstream(file) << "old";
         SaveReportAsPdf(*MakeReport(), file);
         const auto pdf = ReadFile(file);
         Assert::IsTrue(pdf.starts_with("%PDF-"));
         Assert::AreEqual(size_t(1), CountPages(pdf));
         Assert::AreEqual(size_t(1), folder.GetFileCount(), L"A temporary file is left");
      }

      TEST_METHOD(SaveHtmlAsPdf_HasThePagesOfTheLayout)
      {
         Folder folder;
         PageLayout layout;
         layout.SetPageOrientation(PageLayout::poLandscape);
         SaveHtmlAsPdf(_T("<html><body>One<p style=\"page-break-before:always\">Two</p></body></html>"), layout, folder.Path / L"a.pdf");
         const auto pdf = ReadFile(folder.Path / L"a.pdf");
         Assert::AreEqual(size_t(2), CountPages(pdf));
         Assert::IsTrue(std::regex_search(pdf, std::regex("/MediaBox\\s*\\[0 0 79[12](\\.\\d+)? 61[12](\\.\\d+)?\\]")), L"The pages aren't landscape letter pages");
      }

      TEST_METHOD(SaveHtmlAsPdf_InTwoThreads)
      {
         Folder folder;
         auto save = [&](const wchar_t* name) { SaveHtmlAsPdf(_T("<html><body>Text</body></html>"), PageLayout(), folder.Path / name); };
         auto other = std::async(std::launch::async, save, L"a.pdf");
         save(L"b.pdf");
         other.get();
         Assert::IsTrue(ReadFile(folder.Path / L"a.pdf").starts_with("%PDF-"));
         Assert::IsTrue(ReadFile(folder.Path / L"b.pdf").starts_with("%PDF-"));
      }

      TEST_METHOD(SaveHtmlAsPdf_FileIsOpen_CantWrite)
      {
         Folder folder;
         const auto file = folder.Path / L"a.pdf";
         std::ofstream(file) << "old";
         const HANDLE hFile = ::CreateFile(file.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, 0, nullptr); // as a PDF viewer does
         auto e = ExpectThrow<XReportFile>([&] { SaveHtmlAsPdf(_T("<html></html>"), PageLayout(), file); });
         ::CloseHandle(hFile);
         Assert::IsTrue(e.GetReasonCode() == XReportFile::Reason::CantWrite);
         Assert::AreEqual(std::string("old"), ReadFile(file));
         Assert::AreEqual(size_t(1), folder.GetFileCount(), L"A temporary file is left");
      }

      TEST_METHOD(SaveHtmlAsPdf_NoTime_TimesOut)
      {
         Folder folder;
         auto e = ExpectThrow<XReportFile>([&] { SaveHtmlAsPdf(_T("<html></html>"), PageLayout(), folder.Path / L"a.pdf", std::chrono::seconds(0)); });
         Assert::IsTrue(e.GetReasonCode() == XReportFile::Reason::TimedOut);
         Assert::AreEqual(size_t(0), folder.GetFileCount());
      }

      TEST_METHOD(SaveHtmlAsPdf_EquationsWithoutMathJax)
      {
         // what a report has when MathJax can't be loaded
         const std::_tstring script = _T("<script id=\"MathJax-script\" src=\"file:///c:/no/such/file.js\"></script>");
         Folder folder;
         auto e = ExpectThrow<XReportFile>([&] { SaveHtmlAsPdf(_T("<html><head>") + script + _T("</head><body>$$x$$</body></html>"), PageLayout(), folder.Path / L"a.pdf"); });
         Assert::IsTrue(e.GetReasonCode() == XReportFile::Reason::EquationsNotShown);

         // it isn't needed when there are no equations
         SaveHtmlAsPdf(_T("<html><head>") + script + _T("</head><body>x</body></html>"), PageLayout(), folder.Path / L"a.pdf");
         Assert::AreEqual(size_t(1), folder.GetFileCount());
      }
   };
}
