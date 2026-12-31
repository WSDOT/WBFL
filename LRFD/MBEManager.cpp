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

#include <Lrfd\LrfdLib.h>
#include <Lrfd/MBEManager.h>
#include "SpecificationSettings.h"

using namespace WBFL::LRFD;

MBEManager::Edition MBEManager::SetEdition(Edition edition)
{
   auto& settings = SpecificationSettings::GetCurrent();
   if (edition == settings.MBEEdition )
      return settings.MBEEdition;

   Edition temp = settings.MBEEdition;
   settings.MBEEdition = edition;
   return temp;
}

MBEManager::Edition MBEManager::GetEdition()
{
   return SpecificationSettings::GetCurrent().MBEEdition;
}

MBEManager::Edition MBEManager::GetLatestEdition()
{
   return (MBEManager::Edition)(std::underlying_type<MBEManager::Edition>::type(Edition::LastEdition) - 1);
}

LPCTSTR MBEManager::GetSpecificationName()
{
   return _T("The Manual for Bridge Evaluation");
}

LPCTSTR MBEManager::GetEditionAsString(bool bAbbreviated)
{
   return GetEditionAsString(GetEdition(),bAbbreviated);
}

LPCTSTR MBEManager::GetEditionAsString(MBEManager::Edition edition,bool bAbbreviated)
{
   switch(edition)
   {
   case Edition::FirstEdition2008:
      return (bAbbreviated ? _T("LRFR2008") : _T("First Edition 2008"));

   case Edition::FirstEditionWith2010Interims:
      return (bAbbreviated ? _T("LRFR2010") : _T("First Edition 2008, with 2010 interim provisions"));

   case Edition::SecondEdition2011:
      return (bAbbreviated ? _T("LRFR2011") : _T("Second Edition 2011"));
      
   case Edition::SecondEditionWith2011Interims:
      return (bAbbreviated ? _T("LRFR2011i") : _T("Second Edition 2011, with 2011 interim provisions"));

   case Edition::SecondEditionWith2013Interims:
      return (bAbbreviated ? _T("LRFR2013") : _T("Second Edition 2011, with 2011-2013 interim provisions"));

   case Edition::SecondEditionWith2014Interims:
      return (bAbbreviated ? _T("LRFR2014") : _T("Second Edition 2011, with 2011-2014 interim provisions"));

   case Edition::SecondEditionWith2015Interims:
      return (bAbbreviated ? _T("LRFR2015") : _T("Second Edition 2011, with 2011-2015 interim provisions"));
   
   case Edition::SecondEditionWith2016Interims:
      return (bAbbreviated ? _T("LRFR2016") : _T("Second Edition 2011, with 2011-2016 interim provisions"));

   case Edition::ThirdEdition2018:
      return (bAbbreviated ? _T("LRFR2018") : _T("Third Edition 2018"));

   case Edition::ThirdEditionWith2020Interims:
      return (bAbbreviated ? _T("LRFR2020") : _T("Third Edition 2018, with 2020 interim provisions"));

   case Edition::LastEdition:
      return GetEditionAsString(GetLatestEdition(), bAbbreviated);

   default:
      CHECK(false);
      return _T("LRFR2008");
   }
}

std::optional<MBEManager::Edition> MBEManager::FindEdition(LPCTSTR strAbbrev)
{
   PRECONDITION_NOT_NULL(strAbbrev);
   using Value = std::underlying_type_t<Edition>;
   for (Value i = static_cast<Value>(Edition::FirstEdition2008); i < static_cast<Value>(Edition::LastEdition); i++)
   {
      const Edition edition = static_cast<Edition>(i);
      if (_tcscmp(GetEditionAsString(edition, true), strAbbrev) == 0)
         return edition;
   }

   return std::nullopt;
}
