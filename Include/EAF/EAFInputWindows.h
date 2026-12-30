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

/// \file EAFInputWindows.h
/// Finds the window for a place in the input, for the items of the Status Center

#include <EAF\EAFExp.h>
#include <EAF\EAFTypes.h>
#include <EAF\StatusEntry.h>

/*****************************************************************************
INTERFACE
   IEAFInputWindows

DESCRIPTION
   Knows which window has which part of the input. Only a program with windows has this
   interface. An agent adds its windows in IntegrateWithUI.
*****************************************************************************/
// {8C2F4D1B-96A3-4E57-B0D8-2A7E61C39F54}
DEFINE_GUID(IID_IEAFInputWindows,
0x8c2f4d1b, 0x96a3, 0x4e57, 0xb0, 0xd8, 0x2a, 0x7e, 0x61, 0xc3, 0x9f, 0x54);
class IEAFInputWindows
{
public:
   /// Adds the window for a part of the input, see WBFL::EAF::InputLocation.
   /// @return false if there is already a window for this part. Nothing is added then, as for graphs and reports.
   [[nodiscard]] virtual bool AddInputWindow(const std::_tstring& part, std::function<void(const WBFL::EAF::InputLocation&)> open) = 0;

   virtual bool CanOpen(const WBFL::EAF::InputLocation& location) const = 0;

   /// Opens the window for a location. There must be one, see CanOpen.
   virtual void Open(const WBFL::EAF::InputLocation& location) const = 0;

   /// Adds a window for a resolution that needs values, for example a window that shows calculated values before they are used.
   /// The window makes the change itself. Without such a window, the Status Center applies the resolution.
   /// @return false if there is already a window for this resolution
   [[nodiscard]] virtual bool AddResolutionWindow(const std::_tstring& rule, const std::_tstring& resolutionID, std::function<void(StatusItemIDType)> open) = 0;
};
