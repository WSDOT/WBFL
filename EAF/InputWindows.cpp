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

#include "stdafx.h"
#include "InputWindows.h"
#include <System\Checks.h>

using namespace WBFL::EAF;

bool InputWindows::AddInputWindow(const std::_tstring& part, OpenInput open)
{
   PRECONDITION_NOT_NULL(open);
   return m_InputWindows.emplace(part, std::move(open)).second;
}

bool InputWindows::CanOpen(const InputLocation& location) const
{
   return m_InputWindows.contains(location.Part);
}

void InputWindows::Open(const InputLocation& location) const
{
   const auto found = m_InputWindows.find(location.Part);
   PRECONDITION(found != m_InputWindows.end());
   found->second(location);
}

bool InputWindows::AddResolutionWindow(const std::_tstring& rule, const std::_tstring& resolutionID, OpenResolution open)
{
   PRECONDITION_NOT_NULL(open);
   return m_ResolutionWindows.emplace(std::make_pair(rule, resolutionID), std::move(open)).second;
}

const InputWindows::OpenResolution* InputWindows::FindResolutionWindow(const std::_tstring& rule, const std::_tstring& resolutionID) const
{
   const auto found = m_ResolutionWindows.find({ rule, resolutionID });
   return found == m_ResolutionWindows.end() ? nullptr : &found->second;
}

void InputWindows::Clear()
{
   m_InputWindows.clear();
   m_ResolutionWindows.clear();
}
