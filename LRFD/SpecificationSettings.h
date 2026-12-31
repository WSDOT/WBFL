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

#include <Lrfd/BDSManager.h>
#include <Lrfd/MBEManager.h>
#include <memory>

namespace WBFL
{
   namespace LRFD
   {
      /// The settings that a SpecificationContext has. Only this library uses them; others use BDSManager and MBEManager.
      struct SpecificationSettings
      {
         BDSManager::Edition BDSEdition = BDSManager::GetLatestEdition();
         BDSManager::Units BDSUnits = BDSManager::Units::US;
         MBEManager::Edition MBEEdition = MBEManager::GetLatestEdition();

         /// Returns the settings of the current project, or those of the program if there isn't a project
         static SpecificationSettings& GetCurrent();

         /// The same, for code that needs the settings after the project may have been closed
         static std::shared_ptr<SpecificationSettings> ShareCurrent();
      };
   };
};
