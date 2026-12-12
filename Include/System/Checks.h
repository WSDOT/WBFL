///////////////////////////////////////////////////////////////////////
// System - WBFL low level system services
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

#ifndef __cplusplus
#error Must use C++ for CHECKS.H
#endif

// Checking macros (see devdocs "Error Handling"):
//
//   PRECONDITION(cond)                API contracts. Always on (Debug and Release). Throws WBFL::System::XProgrammingError.
//   PRECONDITION_INDEX(i, count)      0 <= i < count                (kind IndexOutOfRange)
//   PRECONDITION_RANGE(v, lo, hi)     lo <= v <= hi                 (kind OutOfRange)
//   PRECONDITION_NOT_NULL(p)          p isn't null                  (kind NullArgument)
//   PRECONDITION_FOUND(found, key)    a Get...() lookup found key   (kind NotFound)
//   PRECONDITIONX(cond, text)         like PRECONDITION, with your own text and no value capture
//   CHECK(cond), CHECKX(cond, text)   a library's own invariants. Debug builds only. Logs the failure and
//                                     breaks into an attached debugger; doesn't throw.
//   ASSERTVALID[X]                    calls the class's AssertValid() method (Debug builds with __ASSERTVALID)
//   WATCH[X], WARN[X]                 debugging output (retired in favour of Logger; Debug builds only)
//
// PRECONDITION captures the values of a simple comparison: a failure of PRECONDITION(idx < m_Items.size())
// records "idx < m_Items.size() failed: 7 < 5". Because capturing values would lose short-circuiting,
// a top-level && or || doesn't compile: split the condition into two preconditions, use PRECONDITION_RANGE,
// or wrap it in extra parentheses, PRECONDITION((a && b)), to check it without capturing values.
//
// A failed precondition shows no dialog: in a Debug build it breaks into the debugger if one is attached,
// and otherwise just throws. A UI host may turn on a dialog for interactive Debug runs with
// WBFL::Debug::Checks::EnablePreconditionDialog(true). Release builds never show it.
//
// Data read from a file must never reach a PRECONDITION: check it and throw a load error instead.
//
// WATCH and WARN are switched on with __WATCH and __WARN, ASSERTVALID with __ASSERTVALID (see WBFLDebug.h).

#include <System\SysExp.h>
#include <System\XProgrammingError.h>
#include <sstream>
#include <type_traits>
#include <utility>

#if !defined _DEBUG
#undef __WATCH
#undef __WARN
#undef __ASSERTVALID
#endif

#if defined _UNICODE
#define WBFL_FUNCTION __FUNCTIONW__
#else
#define WBFL_FUNCTION __FUNCTION__
#endif

#define DIAG_GROUP_DISABLE 0
#define DIAG_GROUP_ENABLE  1
#define MAX_DIAG_GROUP_LEVEL 127

namespace WBFL
{
   namespace Debug
   {
      /// Base class for the dbgDiagGroup classes and handles basic message output (WATCH and WARN).
      /// Retired in favour of Logger categories at Debug and Trace.
      class SYSCLASS Diagnostics
      {
      public:
         /// When enabled, warnings are displayed in a popup window
         static void EnableWarnPopup(bool bEnable);
         /// Returns true if warning popup is enabled
         static bool IsWarnPopupEnabled();

      protected:
         static void Watch(const std::_tstring& group, const std::_tstring& msg,
            const std::_tstring& fname, Uint32 line );
         static void Warn(const std::_tstring& group, const std::_tstring& msg,
            const std::_tstring& fname, Uint32 line );

      public:
          struct Flags
          {
              Uint8 Enabled : 1;
              Uint8 Level   : 7;
          };

      private:
          static bool bWarnPopup;

          static void Message(const std::_tstring& type,
             const std::_tstring& group, const std::_tstring& msg,
             const std::_tstring& fname, Uint32 line, bool bPopup );
          static void Output(const std::_tstring& msg );
      };

      /// Called by the checking macros when a check fails, and the switch for the precondition dialog.
      class SYSCLASS Checks
      {
      public:
         /// Turns the Debug precondition dialog on or off. Off by default; only a UI host turns it on.
         /// When on, a failed precondition in a Debug build with no debugger attached shows a dialog
         /// offering to debug (attach a debugger with the stack intact) or to continue (throw).
         static void EnablePreconditionDialog(bool bEnable) noexcept;

         /// Returns true if the Debug precondition dialog is on.
         static bool IsPreconditionDialogEnabled() noexcept;

         /// Throws XProgrammingError for a failed precondition, after breaking into an attached debugger
         /// (or showing the dialog, if a UI host turned it on) in a Debug build.
         [[noreturn]] static void PreconditionFailed(WBFL::System::XProgrammingError::Reason kind,
            LPCTSTR condition, const std::_tstring& values, WBFL::System::ContextFields context,
            LPCTSTR function, LPCTSTR file, Uint32 line);

         /// Reports a failed CHECK: writes it to the debugger output and the log, and breaks into an attached debugger.
         static void CheckFailed(LPCTSTR condition, LPCTSTR function, LPCTSTR file, Uint32 line) noexcept;
      };

      namespace Detail
      {
#pragma warning(push)
#pragma warning(disable:4018) // signed/unsigned mismatch: the comparison is the caller's, written as it was before value capture
#pragma warning(disable:4389) // signed/unsigned mismatch
#pragma warning(disable:4388) // signed/unsigned mismatch
#pragma warning(disable:4296) // expression is always true/false (e.g. 0 <= unsigned)
#pragma warning(disable:4805) // unsafe mix of bool and int
#pragma warning(disable:4800) // forcing value to bool

         // Comparisons of a pointer (or smart pointer) with the literal 0 or NULL compile in the caller's code
         // because 0 is a null pointer constant there. Here the 0 arrives as an int, so compare with nullptr.
         template <class L, class R>
         constexpr bool IsNullComparison = std::is_integral_v<std::remove_cvref_t<R>> && !std::is_same_v<std::remove_cvref_t<R>, bool>
            && !requires(const L & l, const R & r) { l == r; } && requires(const L & l) { l == nullptr; };

         template <class L, class R> bool CompareEqual(const L& l, const R& r)
         {
            if constexpr (IsNullComparison<L, R>) return r == 0 && l == nullptr;
            else if constexpr (IsNullComparison<R, L>) return l == 0 && r == nullptr;
            else return static_cast<bool>(l == r);
         }
         template <class L, class R> bool CompareNotEqual(const L& l, const R& r)
         {
            if constexpr (IsNullComparison<L, R>) return !(r == 0 && l == nullptr);
            else if constexpr (IsNullComparison<R, L>) return !(l == 0 && r == nullptr);
            else return static_cast<bool>(l != r);
         }

         /// The result of a captured comparison: its value and a description of the operands.
         template <class L, class R>
         class BinaryExpr
         {
         public:
            BinaryExpr(bool result, const L& lhs, LPCTSTR op, const R& rhs) : m_Result(result), m_Lhs(lhs), m_Op(op), m_Rhs(rhs) {}
            bool GetResult() const { return m_Result; }
            std::_tstring Describe() const
            {
               return WBFL::System::ToContextString(m_Lhs) + _T(" ") + m_Op + _T(" ") + WBFL::System::ToContextString(m_Rhs);
            }
            explicit operator bool() const { return m_Result; } // a ternary in a precondition still compiles (only part of it is captured)

            // A top-level && or || in a precondition: capturing values would lose short-circuiting.
            template <class T> bool operator&&(T&&) const
            {
               static_assert(sizeof(T) == 0, "PRECONDITION with a top-level && doesn't compile: split it into two preconditions, use PRECONDITION_RANGE, or write PRECONDITION((a && b))");
               return false;
            }
            template <class T> bool operator||(T&&) const
            {
               static_assert(sizeof(T) == 0, "PRECONDITION with a top-level || doesn't compile: wrap the condition in extra parentheses, PRECONDITION((a || b))");
               return false;
            }

         private:
            bool m_Result;
            const L& m_Lhs;
            LPCTSTR m_Op;
            const R& m_Rhs;
         };

         /// The left-hand side of a precondition, waiting for a comparison operator.
         template <class L>
         class ExprLhs
         {
         public:
            explicit ExprLhs(const L& lhs) : m_Lhs(lhs) {}

            template <class R> auto operator==(const R& rhs) const { return BinaryExpr<L, R>(CompareEqual(m_Lhs, rhs), m_Lhs, _T("=="), rhs); }
            template <class R> auto operator!=(const R& rhs) const { return BinaryExpr<L, R>(CompareNotEqual(m_Lhs, rhs), m_Lhs, _T("!="), rhs); }
            template <class R> auto operator<(const R& rhs) const { return BinaryExpr<L, R>(static_cast<bool>(m_Lhs < rhs), m_Lhs, _T("<"), rhs); }
            template <class R> auto operator>(const R& rhs) const { return BinaryExpr<L, R>(static_cast<bool>(m_Lhs > rhs), m_Lhs, _T(">"), rhs); }
            template <class R> auto operator<=(const R& rhs) const { return BinaryExpr<L, R>(static_cast<bool>(m_Lhs <= rhs), m_Lhs, _T("<="), rhs); }
            template <class R> auto operator>=(const R& rhs) const { return BinaryExpr<L, R>(static_cast<bool>(m_Lhs >= rhs), m_Lhs, _T(">="), rhs); }
            template <class R> auto operator&(const R& rhs) const { return BinaryExpr<L, R>(static_cast<bool>(m_Lhs & rhs), m_Lhs, _T("&"), rhs); }
            template <class R> auto operator|(const R& rhs) const { return BinaryExpr<L, R>(static_cast<bool>(m_Lhs | rhs), m_Lhs, _T("|"), rhs); }
            template <class R> auto operator^(const R& rhs) const { return BinaryExpr<L, R>(static_cast<bool>(m_Lhs ^ rhs), m_Lhs, _T("^"), rhs); }

            // A top-level && or || in a precondition: capturing values would lose short-circuiting.
            template <class T> bool operator&&(T&&) const
            {
               static_assert(sizeof(T) == 0, "PRECONDITION with a top-level && doesn't compile: split it into two preconditions, use PRECONDITION_RANGE, or write PRECONDITION((a && b))");
               return false;
            }
            template <class T> bool operator||(T&&) const
            {
               static_assert(sizeof(T) == 0, "PRECONDITION with a top-level || doesn't compile: wrap the condition in extra parentheses, PRECONDITION((a || b))");
               return false;
            }

            explicit operator bool() const { return static_cast<bool>(m_Lhs); } // a ternary in a precondition still compiles

            bool GetResult() const { return static_cast<bool>(m_Lhs); }
            std::_tstring Describe() const
            {
               if constexpr (std::is_same_v<std::remove_cvref_t<L>, bool>)
                  return std::_tstring(); // "false" adds nothing to the condition's text
               else
                  return WBFL::System::ToContextString(m_Lhs);
            }

         private:
            const L& m_Lhs;
         };

         /// Starts the capture: Decomposer{} <= a < b is (Decomposer{} <= a) < b, because <= and < have equal
         /// precedence and group left to right, and every operator that binds more tightly (+, *, <<, ...) is
         /// evaluated first.
         struct Decomposer
         {
            template <class L> friend ExprLhs<L> operator<=(Decomposer, const L& lhs) { return ExprLhs<L>(lhs); }
         };

#pragma warning(pop)

         // The checks are evaluated in one full expression, so the temporaries the captured operands refer to
         // (the result of m_Items.size(), for example) are still alive when the description is made.
         template <class Expr>
         inline void CheckPrecondition(const Expr& expr, LPCTSTR condition, LPCTSTR function, LPCTSTR file, Uint32 line)
         {
            if (!expr.GetResult()) [[unlikely]]
            {
               Checks::PreconditionFailed(WBFL::System::XProgrammingError::Reason::General, condition, expr.Describe(), {}, function, file, line);
            }
         }

         inline void CheckPrecondition(bool result, LPCTSTR condition, LPCTSTR function, LPCTSTR file, Uint32 line)
         {
            if (!result) [[unlikely]]
            {
               Checks::PreconditionFailed(WBFL::System::XProgrammingError::Reason::General, condition, std::_tstring(), {}, function, file, line);
            }
         }

#pragma warning(push)
#pragma warning(disable:4018 4389 4388 4296)
         template <class T> constexpr bool IsInteger = std::is_integral_v<std::remove_cvref_t<T>> && !std::is_same_v<std::remove_cvref_t<T>, bool>;

         template <class A, class B> bool Less(const A& a, const B& b)
         {
            if constexpr (IsInteger<A> && IsInteger<B>) return std::cmp_less(a, b); // no signed/unsigned surprises
            else return static_cast<bool>(a < b);
         }

         template <class I, class N> bool IsIndexInRange(const I& i, const N& count)
         {
            if constexpr (IsInteger<I>)
            {
               if constexpr (std::is_signed_v<std::remove_cvref_t<I>>)
               {
                  if (i < 0) return false;
               }
            }
            return Less(i, count);
         }

         template <class V, class Lo, class Hi> bool IsInRange(const V& v, const Lo& lo, const Hi& hi)
         {
            if constexpr (std::is_floating_point_v<std::remove_cvref_t<V>>)
            {
               if (v != v) return false; // NaN is never in range
            }
            return !Less(v, lo) && !Less(hi, v);
         }
#pragma warning(pop)

         template <class I, class N>
         [[noreturn]] void IndexFailed(const I& i, const N& count, LPCTSTR indexText, LPCTSTR countText, LPCTSTR function, LPCTSTR file, Uint32 line)
         {
            auto strIndex = WBFL::System::ToContextString(i);
            auto strCount = WBFL::System::ToContextString(count);
            std::_tstring values = (count == 0)
               ? std::_tstring(_T("index ")) + strIndex + _T(", but the collection is empty")
               : std::_tstring(_T("index ")) + strIndex + _T(" is out of range 0..") + WBFL::System::ToContextString(count - 1);
            std::_tstring condition = std::_tstring(_T("0 <= ")) + indexText + _T(" < ") + countText;
            Checks::PreconditionFailed(WBFL::System::XProgrammingError::Reason::IndexOutOfRange, condition.c_str(), values,
               { {_T("index"), strIndex}, {_T("count"), strCount} }, function, file, line);
         }

         template <class V, class Lo, class Hi>
         [[noreturn]] void RangeFailed(const V& v, const Lo& lo, const Hi& hi, LPCTSTR valueText, LPCTSTR loText, LPCTSTR hiText, LPCTSTR function, LPCTSTR file, Uint32 line)
         {
            auto strValue = WBFL::System::ToContextString(v);
            auto strLo = WBFL::System::ToContextString(lo);
            auto strHi = WBFL::System::ToContextString(hi);
            std::_tstring values = std::_tstring(_T("value ")) + strValue + _T(" is outside the range ") + strLo + _T("..") + strHi;
            std::_tstring condition = std::_tstring(loText) + _T(" <= ") + valueText + _T(" <= ") + hiText;
            Checks::PreconditionFailed(WBFL::System::XProgrammingError::Reason::OutOfRange, condition.c_str(), values,
               { {_T("value"), strValue}, {_T("min"), strLo}, {_T("max"), strHi} }, function, file, line);
         }

         template <class K>
         [[noreturn]] void NotFoundFailed(const K& key, LPCTSTR foundText, LPCTSTR keyText, LPCTSTR function, LPCTSTR file, Uint32 line)
         {
            auto strKey = WBFL::System::ToContextString(key);
            std::_tstring values = std::_tstring(keyText) + _T(" = ") + strKey + _T(" wasn't found");
            Checks::PreconditionFailed(WBFL::System::XProgrammingError::Reason::NotFound, foundText, values,
               { {_T("key"), strKey} }, function, file, line);
         }
      };
   };
};


// The diagnostic macros below wrap their bodies in do { ... } while(0) so that each one is exactly one statement
// that needs a trailing semicolon, like a function call. A bare "if (...) { ... }" or "{ ... }" body is unsafe as
// the only statement of an unbraced if/else:
//    if (a) CHECK(x); else DoSomething(); // with a bare body, the ";" ends the outer if and the else fails to compile
//    if (a) CHECK(x) else DoSomething();  // with a bare body, compiles in debug builds with the else bound to the macro's if
// With do/while(0) the first form works as written and the second fails to compile in every build.
// The macros are statements: don't use them in an expression.

#undef PRECONDITION
#undef PRECONDITIONX
#undef PRECONDITION_INDEX
#undef PRECONDITION_RANGE
#undef PRECONDITION_NOT_NULL
#undef PRECONDITION_FOUND

#define PRECONDITION(cond) \
   do { WBFL::Debug::Detail::CheckPrecondition(WBFL::Debug::Detail::Decomposer{} <= cond, _T(#cond), WBFL_FUNCTION, _T(__FILE__), __LINE__); } while(0)

#define PRECONDITIONX(cond, text) \
   do { if (!(cond)) { WBFL::Debug::Checks::PreconditionFailed(WBFL::System::XProgrammingError::Reason::General, text, std::_tstring(), {}, WBFL_FUNCTION, _T(__FILE__), __LINE__); } } while(0)

#define PRECONDITION_INDEX(i, count) \
   do { const auto& wbfl_pre_i_ = (i); const auto& wbfl_pre_n_ = (count); \
        if (!WBFL::Debug::Detail::IsIndexInRange(wbfl_pre_i_, wbfl_pre_n_)) { WBFL::Debug::Detail::IndexFailed(wbfl_pre_i_, wbfl_pre_n_, _T(#i), _T(#count), WBFL_FUNCTION, _T(__FILE__), __LINE__); } } while(0)

#define PRECONDITION_RANGE(v, lo, hi) \
   do { const auto& wbfl_pre_v_ = (v); const auto& wbfl_pre_lo_ = (lo); const auto& wbfl_pre_hi_ = (hi); \
        if (!WBFL::Debug::Detail::IsInRange(wbfl_pre_v_, wbfl_pre_lo_, wbfl_pre_hi_)) { WBFL::Debug::Detail::RangeFailed(wbfl_pre_v_, wbfl_pre_lo_, wbfl_pre_hi_, _T(#v), _T(#lo), _T(#hi), WBFL_FUNCTION, _T(__FILE__), __LINE__); } } while(0)

#define PRECONDITION_NOT_NULL(p) \
   do { if (!static_cast<bool>(p)) { WBFL::Debug::Checks::PreconditionFailed(WBFL::System::XProgrammingError::Reason::NullArgument, _T(#p) _T(" != nullptr"), std::_tstring(_T(#p) _T(" is null")), { {_T("argument"), std::_tstring(_T(#p))} }, WBFL_FUNCTION, _T(__FILE__), __LINE__); } } while(0)

#define PRECONDITION_FOUND(found, key) \
   do { if (!static_cast<bool>(found)) { WBFL::Debug::Detail::NotFoundFailed((key), _T(#found), _T(#key), WBFL_FUNCTION, _T(__FILE__), __LINE__); } } while(0)

#undef CHECK
#undef CHECKX

#if defined _DEBUG

#define CHECKX(p,s)   \
   do { if(!(p)) { WBFL::Debug::Checks::CheckFailed(s, WBFL_FUNCTION, _T(__FILE__), __LINE__); } } while(0)

#else

#define CHECKX(p,s)    __noop

#endif // _DEBUG

#define CHECK(p) CHECKX(p,_T(#p))


#undef ASSERTVALID
#undef ASSERTVALIDX
#define ASSERTVALID ASSERTVALIDX( _T("AssertValid()") )

#if defined __ASSERTVALID

#define ASSERTVALIDX(s) \
   do { if (!AssertValid()) { WBFL::Debug::Checks::PreconditionFailed(WBFL::System::XProgrammingError::Reason::General, s, std::_tstring(), {}, WBFL_FUNCTION, _T(__FILE__), __LINE__); } } while(0)

#else

#define ASSERTVALIDX(S) __noop

#endif // __ASSERTVALID

#if defined(__WATCH) || defined(__WARN)

#if defined (BUILDSYSLIB) && !defined(SYSLIB)
#define DIAG_IMPORT __declspec(dllimport)
#define DIAG_EXPORT __declspec(dllexport)
#elif defined(DBGLIB)
#define DIAG_IMPORT
#define DIAG_EXPORT
#else
#define DIAG_IMPORT
#define DIAG_EXPORT
#endif

#define DECLARE_DIAG_GROUP(g,qual)                                         \
class qual dbgDiagGroup##g : private WBFL::Debug::Diagnostics                           \
{                                                                          \
public:                                                                    \
    static void Watch( Uint8 level, const std::_tstring& msg,                       \
                       const std::_tstring& fname, Uint32 line );                   \
                                                                           \
    static void Warn( Uint8 level, const std::_tstring& msg,                        \
                      const std::_tstring& fname, Uint32 line );                    \
                                                                           \
    static void Enable(Uint8 enabled)                                      \
                    { Flags.Enabled = Uint8(enabled ? 1 : 0); }            \
    static int  IsEnabled() { return Flags.Enabled; }                      \
                                                                           \
    static void SetLevel( Uint8 level ) { Flags.Level = level; }           \
    static Uint8 GetLevel() { return Flags.Level; }                        \
                                                                           \
private:                                                                   \
     static Flags Flags;                                                   \
     static LPCTSTR Name;                                                    \
}

#define DIAG_DECLARE_GROUP(g)                                              \
DECLARE_DIAG_GROUP(g,DIAG_IMPORT);

#define DIAG_DEFINE_GROUP(g,e,l)                                           \
DECLARE_DIAG_GROUP(g,DIAG_EXPORT);                                         \
void dbgDiagGroup##g::Watch( Uint8 level, const std::_tstring& msg,                 \
                             const std::_tstring& fname, Uint32 line )              \
{                                                                          \
     if( IsEnabled() && level <= GetLevel() )                              \
          WBFL::Debug::Diagnostics::Watch( Name, msg, fname, line );                    \
}                                                                          \
                                                                           \
void dbgDiagGroup##g::Warn( Uint8 level, const std::_tstring& msg,                  \
                            const std::_tstring& fname, Uint32 line )               \
{                                                                          \
     if( IsEnabled() && level <= GetLevel() )                              \
          WBFL::Debug::Diagnostics::Warn( Name, msg, fname, line );                     \
}                                                                          \
                                                                           \
LPCTSTR dbgDiagGroup##g::Name = _T(#g);                                          \
WBFL::Debug::Diagnostics::Flags dbgDiagGroup##g::Flags = { (e), (l) }

#define DIAG_ENABLE(g,s)            dbgDiagGroup##g::Enable(s)
#define DIAG_ISENABLED(g)           dbgDiagGroup##g::IsEnabled()
#define DIAG_SETLEVEL(g,l)          dbgDiagGroup##g::SetLevel(l)
#define DIAG_GETLEVEL(g)            dbgDiagGroup##g::GetLevel()

#define DIAG_WARNPOPUP(b)           WBFL::Debug::Diagnostics::EnableWarnPopup(b)
#define DIAG_ISENABLED_WARNPOPUP    WBFL::Debug::Diagnostics::IsWarnPopupEnabled()

#if !defined( BUILD_CHECKS ) && !defined( _DEF_DECLARED )
#define _DEF_DECLARED
DECLARE_DIAG_GROUP(Def, SYSCLASS);
#endif

#else   // !defined(__WATCH) && !defined(__WARN)

#define DIAG_DECLARE_GROUP(g)
#define DIAG_DEFINE_GROUP(g,e,l)

#define DIAG_ENABLE(g,s)            __noop
#define DIAG_ISENABLED(g)           __noop
#define DIAG_SETLEVEL(g,l)          __noop
#define DIAG_GETLEVEL(g)            __noop

#define DIAG_WARNPOPUP(b)           __noop
#define DIAG_ISENABLED_WARNPOPUP    __noop

#endif

#if defined(__WATCH)
    #define WATCH(m)                    WATCHX(Def,0,m)
    #define WATCHX(g,l,m)\
            do {\
                std::_tostringstream Out; \
                Out << m;\
                dbgDiagGroup##g::Watch(l,Out.str().c_str(),_T(__FILE__),__LINE__);\
            } while(0)
#else
    #define WATCH(m)                    __noop
    #define WATCHX(g,l,m)               __noop
#endif

#if defined(__WARN)
    #define WARN(c,m)                   WARNX(Def,c,0,m)
    #define WARNX(g,c,l,m)\
            do {\
                if(c)\
                {\
                    std::_tostringstream Out; \
                    Out << m;\
                    dbgDiagGroup##g::Warn(l,Out.str().c_str(),_T(__FILE__),__LINE__);\
                }\
            } while(0)
#else
    #define WARN(c,m)                   __noop
    #define WARNX(g,c,l,m)              __noop
#endif
