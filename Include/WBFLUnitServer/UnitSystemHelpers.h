///////////////////////////////////////////////////////////////////////
// UnitServer - Unit Conversion and Display Unit Management Library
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

#include <WBFLUnitServer\UnitServerExp.h>
#include <WBFLUnitServer.h>

// Helpers that create the application and document unit systems used by the applications
// (formerly EAFCreateAppUnitSystem/EAFCreateDocUnitSystem in EAF).
// The application unit system uses kg, m, sec, C and rad as its system units and has two
// display unit groups: "SpanLength" (m, ft) and "Station" (m, ft, with station formatting).
// These go away when UnitServer is replaced by native WBFL::Units.

// Creates and configures an application unit system.
// Returns FALSE, after telling the user, if the unit system can't be created.
BOOL UNITSERVERFUNC WBFLCreateAppUnitSystem(IAppUnitSystem** ppAppUnitSystem);

// Creates a document unit system attached to the application unit system
void UNITSERVERFUNC WBFLCreateDocUnitSystem(IAppUnitSystem* pAppUnitSystem,IDocUnitSystem** ppDocUnitSystem);
