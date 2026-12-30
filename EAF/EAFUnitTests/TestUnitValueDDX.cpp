// Tests of the exchange of values with units between a dialog and its edit controls (MfcTools). They are here because MfcTools has no
// unit tests of its own, and the exchange decides whether OK without a change is an edit.
#include "pch.h"
#include "CppUnitTest.h"
#include <afxwin.h>
#include <MfcTools\CustomDDX.h>
#include <MfcTools\CogoDDX.h>
#include <Units\Units.h>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;

namespace
{
   constexpr int IdEdit = 101;
   constexpr int IdTag = 102;

   // A hidden window with an edit control and the text for its unit
   struct Window
   {
      CWnd wnd;
      CEdit edit;
      CStatic tag;
      Window()
      {
         Assert::IsTrue(wnd.CreateEx(0, _T("STATIC"), _T("Test"), WS_POPUP, CRect(0, 0, 200, 100), nullptr, 0));
         Assert::IsTrue(edit.Create(WS_CHILD, CRect(0, 0, 100, 20), &wnd, IdEdit));
         Assert::IsTrue(tag.Create(_T(""), WS_CHILD, CRect(100, 0, 150, 20), &wnd, IdTag));
      }
      ~Window() { edit.DestroyWindow(); tag.DestroyWindow(); wnd.DestroyWindow(); }

      template <class F> void Exchange(bool bSave, F exchange) { CDataExchange dx(&wnd, bSave); exchange(&dx); }

      // the user replaces the text
      void Type(LPCTSTR text) { edit.SetWindowText(text); edit.SetModify(TRUE); }
   };

   const WBFL::Units::LengthData Feet(WBFL::Units::Measure::Feet, 0.001, 9, 2);

   template <class F> void Test(double value, LPCTSTR shown, LPCTSTR typed, double expected, F exchange)
   {
      Window window;
      double data = value;
      const auto run = [&](CDataExchange* pDX) { exchange(pDX, data); };
      window.Exchange(false, run);
      CString text;
      window.edit.GetWindowText(text);
      Assert::AreEqual(shown, text.GetString());

      window.Exchange(true, run); // OK without a change
      Assert::AreEqual(value, data, L"changed by rounding");

      window.Type(shown); // the user wants exactly what is shown
      window.Exchange(true, run);
      Assert::AreNotEqual(value, data);
      Assert::AreEqual(value, data, 0.01);

      window.Exchange(false, run);
      window.Type(typed);
      window.Exchange(true, run);
      Assert::AreEqual(expected, data, 1e-9);

      data = value; // the program put another text in the control after the exchange
      window.edit.SetWindowText(typed);
      window.Exchange(true, run);
      Assert::AreEqual(expected, data, 1e-9);
   }
}

namespace EAFUnitTests
{
   TEST_CLASS(TestUnitValueDDX)
   {
   public:
      TEST_METHOD(AValueThatIsntTouched_IsntRounded)
      {
         Test(36.5777, _T("120.01"), _T("100"), 30.48, [](auto* pDX, auto& data) { DDX_UnitValue(pDX, IdEdit, data, Feet); });
         Test(36.5777, _T("120.01"), _T("100"), 30.48, [](auto* pDX, auto& data) { DDX_UnitValueAndTag(pDX, IdEdit, IdTag, data, Feet); });
         Test(-1.2345, _T("4.05 L"), _T("10 L"), -3.048, [](auto* pDX, auto& data) { DDX_OffsetAndTag(pDX, IdEdit, IdTag, data, Feet); });
         Test(36.57777, _T("1+20.01"), _T("1+00.00"), 30.48, [](auto* pDX, auto& data) { DDX_Station(pDX, IdEdit, data, WBFL::Units::StationFormats::US); });
      }

      TEST_METHOD(AVariableWithoutAValue_GetsWhatIsInTheControl)
      {
         for (const double nothing : { std::numeric_limits<double>::quiet_NaN(), Float64_Inf, -9.26e61 })
         {
            Window window;
            window.edit.SetWindowText(_T("100"));
            double data = nothing;
            window.Exchange(true, [&](auto* pDX) { DDX_UnitValue(pDX, IdEdit, data, Feet); });
            Assert::AreEqual(30.48, data, 1e-9);
            window.edit.SetWindowText(_T("1+00.00"));
            data = nothing;
            window.Exchange(true, [&](auto* pDX) { DDX_Station(pDX, IdEdit, data, WBFL::Units::StationFormats::US); });
            Assert::AreEqual(30.48, data, 1e-9);
         }
      }
   };
}
