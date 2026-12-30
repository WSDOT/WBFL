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

/// \file StatusEntry.h
/// The items of the Status Center as data: what is wrong, where in the input it is, and what the program can do about it.
/// There is no window code here, so scripts, command line programs and MCP servers can use the items too.

#include <EAF\EAFExp.h>
#include <System\ValidationReport.h>
#include <functional>
#include <map>
#include <optional>
#include <string>
#include <vector>

namespace WBFL
{
   namespace EAF
   {
      /// Where in the input a problem is, for programs. A host decides what to do with it: open a window, or tell a script.
      struct InputLocation
      {
         std::_tstring Part;              ///< The kind of input, such as "PGS.Pier" or "PGS.DistributionFactors"
         WBFL::System::ContextFields IDs; ///< Which one, such as pier = 2. Use the ID of a load, not its position in a list: that changes
         std::_tstring Page;              ///< The group of input, such as "Connections". Can be empty
      };

      /// A value that a resolution needs
      struct ResolutionInput
      {
         std::_tstring Name;                  ///< For programs
         std::_tstring Description;           ///< For people
         std::vector<std::_tstring> Choices;  ///< The values that are possible. If there are none, the value is a number
         std::optional<std::_tstring> Default;
         bool IsRequired = true;              ///< False if the value is needed only together with some other value. Resolution::Apply checks that
      };

      /// The values for a resolution, by name
      using ResolutionValues = std::map<std::_tstring, std::_tstring>;

      /// A change that solves the problem. It is an engineering decision, so the program never applies it by itself.
      struct Resolution
      {
         std::_tstring ID;          ///< For programs, such as "LeverRule"
         std::_tstring Title;       ///< For people, such as "Use the lever rule for all distribution factors"
         std::_tstring Explanation; ///< What it changes, and what the engineer has to consider
         std::vector<ResolutionInput> Inputs;
         std::function<void(const ResolutionValues&)> Apply; ///< Makes the change as one edit, or throws and changes nothing
      };

      /// A problem in a project, or something worth knowing
      struct StatusEntry
      {
         WBFL::System::ValidationEntry Finding; ///< Severity, rule, message and values, as for the checks of the input
         std::optional<InputLocation> Location;
         std::vector<Resolution> Resolutions;
      };
   };
};
