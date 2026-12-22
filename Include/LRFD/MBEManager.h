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
#include <optional>

namespace WBFL
{
   namespace LRFD
   {
      /// @brief Manual for Bridge Evaluation (MBE) manager. This class is a global manager of the
      /// MBE specification currently in use.
      class LRFDCLASS MBEManager
      {
      public:
         /// @brief Identifies the specification edition
         enum class Edition { FirstEdition2008              = 1,
                        // no interims in 2009
                        FirstEditionWith2010Interims  = 2,
                        SecondEdition2011             = 3, // Is this 2010 or 2011... Original document says 2011, interims say 2010... very confusing
                        SecondEditionWith2011Interims = 4,
                        SecondEditionWith2013Interims = 5,
                        SecondEditionWith2014Interims = 6,
                        SecondEditionWith2015Interims = 7,
                        SecondEditionWith2016Interims = 8,
                        ThirdEdition2018              = 9,
                        ThirdEditionWith2020Interims = 10,
                        LastEdition
      };

         MBEManager() = delete;
         MBEManager(const MBEManager&) = delete;
         MBEManager& operator=(const MBEManager&) = delete;
         ~MBEManager() = delete;

         /// @brief Sets the current edition of the LRFR specification.  Returns the previous edition.
         static Edition SetEdition(Edition edition);

         /// @brief Returns the current edition of the specification.
         static Edition GetEdition();

         /// @brief Returns the must recent edition
         static Edition GetLatestEdition();

         /// @brief Returns the name of the specification - "The Manual for Bridge Evaluation"
         static LPCTSTR GetSpecificationName();

         /// @brief Returns the current edition of the specification as a string.
         /// @param bAbbreviated If true, an abbreviated version is returned. The abbreviated version
         /// is a single word useful as a key
         static LPCTSTR GetEditionAsString(bool bAbbreviated=false);

         /// @brief Returns the specified version of the specification as a string.
         /// @param version The version for which a string is returned
         /// @param bAbbreviated If true, an abbreviated version is returned. The abbreviated version
         /// is a single word useful as a key
         static LPCTSTR GetEditionAsString(MBEManager::Edition version,bool bAbbreviated=false);

         /// @brief Finds the edition with this abbreviated name (see GetEditionAsString). Empty if there isn't one, for example if the name is from a newer version of the software.
         static std::optional<Edition> FindEdition(LPCTSTR strAbbrev);

      private:
         static Edition ms_Edition;
      };
   };
};
