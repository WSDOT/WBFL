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

#include <type_traits>
#include <utility>

namespace WBFL
{
   namespace System
   {
      /// Makes sure that a calculation that fails leaves nothing half done in a cache.
      /// See devdocs "Error Handling", "Changing state".
      ///
      ///    InvalidateOnException guard([this]() noexcept { m_Reactions.clear(); });
      ///    ... calculate and store the reactions ...
      ///    guard.Release(); // complete, keep them
      ///
      /// The function must be noexcept, because it is called while an exception is on its way.
      template <class F>
         requires std::is_nothrow_invocable_v<F&>
      class [[nodiscard]] InvalidateOnException
      {
      public:
         explicit InvalidateOnException(F invalidate) : m_Invalidate(std::move(invalidate)) {}

         /// Calls the function, unless Release was called
         ~InvalidateOnException() { if (m_bActive) m_Invalidate(); }

         InvalidateOnException(const InvalidateOnException&) = delete;
         InvalidateOnException& operator=(const InvalidateOnException&) = delete;

         /// The calculation is complete. The results are kept.
         void Release() noexcept { m_bActive = false; }

      private:
         F m_Invalidate;
         bool m_bActive{ true };
      };
   }
}
