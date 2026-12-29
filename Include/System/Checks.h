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

/// \file Checks.h
/// The checking macros (see devdocs "Error Handling"):
///
/// | Macro | Checks | Builds | On failure |
/// |---|---|---|---|
/// | `PRECONDITION(cond)` | an API contract | Debug and Release | throws `WBFL::System::XProgrammingError` (kind General) |
/// | `PRECONDITION_INDEX(i, count)` | 0 <= i < count | Debug and Release | kind IndexOutOfRange |
/// | `PRECONDITION_RANGE(v, lo, hi)` | lo <= v <= hi | Debug and Release | kind OutOfRange |
/// | `PRECONDITION_NOT_NULL(p)` | p isn't null | Debug and Release | kind NullArgument |
/// | `PRECONDITION_FOUND(found, key)` | a Get...() lookup found key | Debug and Release | kind NotFound |
/// | `PRECONDITIONX(cond, text)` | like PRECONDITION, with your own text and no value capture | Debug and Release | kind General |
/// | `CHECK(cond)`, `CHECKX(cond, text)` | a library's own invariants | Debug only (`_DEBUG`) | logs at Error and breaks into an attached debugger; doesn't throw |
///
/// PRECONDITION captures the values of a simple comparison: a failure of PRECONDITION(idx < m_Items.size())
/// records "idx < m_Items.size() failed: 7 < 5". Because capturing values would lose short-circuiting,
/// a top-level && or || doesn't compile: split the condition into two preconditions, use PRECONDITION_RANGE,
/// or wrap it in extra parentheses, PRECONDITION((a && b)), to check it without capturing values.
///
/// A failed precondition shows no dialog: in a Debug build it breaks into the debugger if one is attached,
/// and otherwise just throws. A UI host may turn on a dialog for interactive Debug runs with
/// WBFL::Debug::Checks::EnablePreconditionDialog(true). Release builds never show it.
///
/// Data read from a file must never reach a PRECONDITION: check it and throw a load error instead.
///
/// A class that checks its own state does it with `CHECK(AssertValid())`. Only `_DEBUG` changes what these macros
/// do; see WBFLDebug.h for the switches. For debugging output, use WBFL_LOG (System/Logger.h).

#include <System\SysExportMacros.h> // not SysExp.h: WbflAll.h reaches this header (see SysExportMacros.h)
#include <WBFLTypes.h>
#include <string>
#include <tchar.h>
#include <System\XProgrammingError.h>
#include <sstream>
#include <type_traits>
#include <utility>

/// \def WBFL_FUNCTION
/// The name of the enclosing function as TCHAR text, which the checking macros record with a failure.
#if defined _UNICODE
#define WBFL_FUNCTION __FUNCTIONW__
#else
#define WBFL_FUNCTION __FUNCTION__
#endif

namespace WBFL
{
   namespace Debug
   {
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

         /// Turns the break into an attached debugger on or off. On by default. Unit tests that make checks fail on
         /// purpose turn it off, so they can run in a debugger. The coverage tool runs the tests as a debugger does.
         static void EnableDebuggerBreak(bool bEnable) noexcept;

         /// Returns true if a failed check breaks into an attached debugger.
         static bool IsDebuggerBreakEnabled() noexcept;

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
         } // coverage: not reached: every path above returns or throws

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
         } // coverage: not reached: every path above returns or throws

         // PRECONDITION_INDEX and PRECONDITION_RANGE pass their arguments to a function, and don't keep them in references first.
         // An argument such as (std::max)(n, 1) is a reference to a temporary that lives until the end of the expression. A reference
         // that is kept for the next statement would be used after the temporary is gone.
         template <class I, class N>
         inline void CheckIndex(const I& i, const N& count, LPCTSTR indexText, LPCTSTR countText, LPCTSTR function, LPCTSTR file, Uint32 line)
         {
            if (!IsIndexInRange(i, count)) [[unlikely]] IndexFailed(i, count, indexText, countText, function, file, line);
         }

         template <class V, class Lo, class Hi>
         inline void CheckRange(const V& v, const Lo& lo, const Hi& hi, LPCTSTR valueText, LPCTSTR loText, LPCTSTR hiText, LPCTSTR function, LPCTSTR file, Uint32 line)
         {
            if (!IsInRange(v, lo, hi)) [[unlikely]] RangeFailed(v, lo, hi, valueText, loText, hiText, function, file, line);
         }

         template <class K>
         [[noreturn]] void NotFoundFailed(const K& key, LPCTSTR foundText, LPCTSTR keyText, LPCTSTR function, LPCTSTR file, Uint32 line)
         {
            auto strKey = WBFL::System::ToContextString(key);
            std::_tstring values = std::_tstring(keyText) + _T(" = ") + strKey + _T(" wasn't found");
            Checks::PreconditionFailed(WBFL::System::XProgrammingError::Reason::NotFound, foundText, values,
               { {_T("key"), strKey} }, function, file, line);
         } // coverage: not reached: every path above returns or throws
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

/// \def PRECONDITION(cond)
/// Requires cond, an API contract, in Debug and Release builds. On failure, throws WBFL::System::XProgrammingError
/// (kind General) with the condition's text, the operands' values of a simple comparison, the function, file and line.
#define PRECONDITION(cond) \
   do { WBFL::Debug::Detail::CheckPrecondition(WBFL::Debug::Detail::Decomposer{} <= cond, _T(#cond), WBFL_FUNCTION, _T(__FILE__), __LINE__); } while(0)

/// \def PRECONDITIONX(cond, text)
/// Like PRECONDITION, but records your text instead of the condition, and captures no values.
#define PRECONDITIONX(cond, text) \
   do { if (!(cond)) { WBFL::Debug::Checks::PreconditionFailed(WBFL::System::XProgrammingError::Reason::General, text, std::_tstring(), {}, WBFL_FUNCTION, _T(__FILE__), __LINE__); } } while(0)

/// \def PRECONDITION_INDEX(i, count)
/// Requires 0 <= i < count. On failure, throws XProgrammingError with kind IndexOutOfRange and the index and count.
#define PRECONDITION_INDEX(i, count) \
   do { WBFL::Debug::Detail::CheckIndex((i), (count), _T(#i), _T(#count), WBFL_FUNCTION, _T(__FILE__), __LINE__); } while(0)

/// \def PRECONDITION_RANGE(v, lo, hi)
/// Requires lo <= v <= hi. On failure, throws XProgrammingError with kind OutOfRange and the value and limits.
#define PRECONDITION_RANGE(v, lo, hi) \
   do { WBFL::Debug::Detail::CheckRange((v), (lo), (hi), _T(#v), _T(#lo), _T(#hi), WBFL_FUNCTION, _T(__FILE__), __LINE__); } while(0)

/// \def PRECONDITION_NOT_NULL(p)
/// Requires p (a pointer or smart pointer) not to be null. On failure, throws XProgrammingError with kind NullArgument.
#define PRECONDITION_NOT_NULL(p) \
   do { if (!static_cast<bool>(p)) { WBFL::Debug::Checks::PreconditionFailed(WBFL::System::XProgrammingError::Reason::NullArgument, _T(#p) _T(" != nullptr"), std::_tstring(_T(#p) _T(" is null")), { {_T("argument"), std::_tstring(_T(#p))} }, WBFL_FUNCTION, _T(__FILE__), __LINE__); } } while(0)

/// \def PRECONDITION_FOUND(found, key)
/// For Get...() lookups: requires found (the lookup's result) to be true or non-null. On failure, throws
/// XProgrammingError with kind NotFound and key, the value that wasn't found.
#define PRECONDITION_FOUND(found, key) \
   do { if (!static_cast<bool>(found)) { WBFL::Debug::Detail::NotFoundFailed((key), _T(#found), _T(#key), WBFL_FUNCTION, _T(__FILE__), __LINE__); } } while(0)

#undef CHECK
#undef CHECKX

/// \def CHECKX(p, s)
/// Checks p, a library's own invariant, in Debug builds (`_DEBUG`) only. On failure, logs s at Error with the function,
/// file and line, and breaks into an attached debugger; it doesn't throw. In Release builds it compiles to nothing
/// and p isn't evaluated, so p must have no side effects.

#if defined _DEBUG

#define CHECKX(p,s)   \
   do { if(!(p)) { WBFL::Debug::Checks::CheckFailed(s, WBFL_FUNCTION, _T(__FILE__), __LINE__); } } while(0)

#else

#define CHECKX(p,s)    __noop

#endif // _DEBUG

/// \def CHECK(p)
/// CHECKX with the condition's text as the message.
#define CHECK(p) CHECKX(p,_T(#p))
