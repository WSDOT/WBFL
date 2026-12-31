///////////////////////////////////////////////////////////////////////
// LRFD - Utility library to support equations, methods, and procedures
//        from the AASHTO LRFD Bridge Design Specification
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

#include <Lrfd\LrfdExp.h>
#include <Lrfd/BDSManager.h>
#include <Lrfd/MBEManager.h>
#include <memory>

#pragma warning(push)
#pragma warning(disable:4251) // std members of exported classes; WBFL and its clients share the C++ run time DLL

namespace WBFL
{
   namespace LRFD
   {
      struct SpecificationSettings;

      /// @brief Automatic object used to reset LRFD specification edition settings.
      /// It resets those of the project that is the current one when it is created (see SpecificationContext), even if another
      /// project is opened or this one is closed in the meantime.
      class LRFDCLASS BDSAutoVersion
      {
      public:
         /// @brief Sets edition and units to the current edition and units returned from BDSManager.
         BDSAutoVersion();

         BDSAutoVersion(const BDSAutoVersion&) = delete;

         ~BDSAutoVersion();

         BDSAutoVersion& operator=(const BDSAutoVersion&) = delete;

      private:
         std::shared_ptr<SpecificationSettings> m_pSettings;
         BDSManager::Edition m_Edition;
         BDSManager::Units m_Units;
      };

      /// @brief Automatic object used to reset LRFR specification edition settings, in the same way as BDSAutoVersion.
      class LRFDCLASS MBEAutoVersion
      {
      public:
         MBEAutoVersion();
         MBEAutoVersion(const MBEAutoVersion&) = delete;
         ~MBEAutoVersion();

         MBEAutoVersion& operator=(const MBEAutoVersion& rOther) = delete;

      private:
         std::shared_ptr<SpecificationSettings> m_pSettings;
         MBEManager::Edition m_Edition;
      };
   };
};

#pragma warning(pop)
