///////////////////////////////////////////////////////////////////////
// FEA2D - Two-dimensional Finite Element Analysis Engine
// Copyright © 1999-2026  Washington State Department of Transportation
//                        Bridge and Structures Office
///////////////////////////////////////////////////////////////////////
// FEA2DTestUtil.h
//
// Small assertion helpers for the FEA2DUnitTests suite: a plain
// value-equality helper, and helpers for calls that must throw XFEA2D
// or fail a precondition, for a specific reason.

#pragma once

// value comparison via == rather than Assert::AreEqual, since several
// enum class / ID typedef types here don't have a ToString<T>
// specialization CppUnitTestFramework needs to render a failure message
#define ASSERT_EQ(actual, expected) Assert::IsTrue((actual) == (expected))
#define ASSERT_TRUE(expr) Assert::IsTrue((expr))
#define ASSERT_FALSE(expr) Assert::IsFalse((expr))

// Runs expr (a statement) and asserts it throws WBFL::FEA2D::XFEA2D with the given reason
#define ASSERT_THROWS(expr, reason) \
   Assert::IsTrue(ExpectThrow<XFEA2D>([&] { expr; }).GetReasonCode() == (reason))

// Runs expr (a statement) and asserts it fails a precondition of the given kind
#define ASSERT_PRECONDITION(expr, kind) \
   Assert::IsTrue(ExpectThrow<XProgrammingError>([&] { expr; }).GetReasonCode() == (kind))
