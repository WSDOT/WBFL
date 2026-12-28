///////////////////////////////////////////////////////////////////////
// GenericBridgeTools - Tools for manipulating the Generic Bridge Modeling library
// Copyright © 1999-2026  Washington State Department of Transportation
//                        Bridge and Structures Office
//
// This library is a part of the Washington Bridge Foundation Libraries
// and was developed as part of the Alternate Route Project
//
// This program is free software; you can redistribute it and/or modify
// it under the terms of the Alternate Route Open Source License as
// published by the Washington State Department of Transportation,
// Bridge and Structures Office.
//
// This program is distributed in the hope that it will be useful,
// but is distributed AS IS, WITHOUT ANY WARRANTY; without even the
// implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR
// PURPOSE.  See the Alternate Route Library Open Source License for more details.
//
// You should have received a copy of the Alternate Route Open Source License
// along with this program; if not, write to the Washington State
// Department of Transportation, Bridge and Structures Office,
// P.O. Box 47340, Olympia, WA 98503, USA or e-mail
// Bridge_Support@wsdot.wa.gov
///////////////////////////////////////////////////////////////////////
// pch.h
//
// Unit tests of WBFLGenericBridgeTools.dll. They use the library through its COM interfaces only.

#pragma once

#define WIN32_LEAN_AND_MEAN
#include <atlbase.h>
extern CComModule _Module;
#include <atlcom.h>
#include <objsafe.h>

#include "CppUnitTest.h"

#include <WBFLTools.h>
#include <WBFLGeometry.h>
#include <WBFLCogo.h>
#include <WBFLGenericBridge.h>
#include <WBFLGenericBridgeTools.h>

#include <MathEx.h>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
