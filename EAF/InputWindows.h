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

#include <EAF\EAFInputWindows.h>
#include <map>

namespace WBFL
{
   namespace EAF
   {
      /// The windows that the agents have added, see IEAFInputWindows
      class EAFCLASS InputWindows
      {
      public:
         using OpenInput = std::function<void(const InputLocation&)>;
         using OpenResolution = std::function<void(StatusItemIDType)>;

         bool AddInputWindow(const std::_tstring& part, OpenInput open);
         bool CanOpen(const InputLocation& location) const;
         void Open(const InputLocation& location) const;
         bool AddResolutionWindow(const std::_tstring& rule, const std::_tstring& resolutionID, OpenResolution open);
         const OpenResolution* FindResolutionWindow(const std::_tstring& rule, const std::_tstring& resolutionID) const;
         void Clear();

      private:
#pragma warning(suppress:4251)
         std::map<std::_tstring, OpenInput> m_InputWindows;
#pragma warning(suppress:4251)
         std::map<std::pair<std::_tstring, std::_tstring>, OpenResolution> m_ResolutionWindows;
      };
   };
};
