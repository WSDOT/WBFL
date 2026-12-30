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

/// \file StatusSource.h
/// The Status Center items of one owner

#include <EAF\EAFExp.h>
#include <EAF\EAFTypes.h>
#include <EAF\StatusEntry.h>

class IEAFStatusCenter;

#pragma warning(push)
#pragma warning(disable:4251) // std members of exported classes; WBFL and its clients share the C++ run time DLL

namespace WBFL
{
   namespace EAF
   {
      /// The Status Center items of one owner, such as an agent. The items are removed with this object.
      ///
      /// The owner calls Clear before it checks the input again, and posts what it finds. An item is removed because the problem
      /// is gone, and not because somebody opened a window to look at it.
      class EAFCLASS StatusSource
      {
      public:
         /// The Status Center must outlive this object. An agent makes it in Init and destroys it in ShutDown.
         explicit StatusSource(IEAFStatusCenter& statusCenter);
         ~StatusSource();
         StatusSource(const StatusSource&) = delete;
         StatusSource& operator=(const StatusSource&) = delete;

         /// Posts an item and returns its ID. If there is an item with the same message, rule and location, that one stays and its ID is returned.
         StatusItemIDType Post(StatusEntry entry);

         /// Removes all items of this owner
         void Clear();

         /// Removes the items of this owner for one rule
         void Clear(const std::_tstring& rule);

      private:
         IEAFStatusCenter& m_StatusCenter;
         StatusGroupIDType m_GroupID;
         std::vector<std::pair<std::_tstring, StatusItemIDType>> m_Posted; // rule and item
      };
   };
};

#pragma warning(pop)
