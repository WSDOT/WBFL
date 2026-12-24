///////////////////////////////////////////////////////////////////////
// Reporter - Report Creation and Representation Library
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

#include <Reporter\ReporterLib.h>
#include <Reporter\FontStyleLibrary.h>        // class implementation

using namespace WBFL::Reporter;

/****************************************************************************
CLASS
   FontStyleLibrary
****************************************************************************/


//typedef std::pair<StyleMap::iterator, bool> StylePair;
#define StylePair std::pair<StyleMap::iterator,bool>

////////////////////////// PUBLIC     ///////////////////////////////////////



//======================== LIFECYCLE  =======================================

FontStyleLibrary* FontStyleLibrary::Instance()
{
   static FontStyleLibrary library;
   return &library;
}


//======================== OPERATORS  =======================================
//======================== OPERATIONS =======================================

bool FontStyleLibrary::AddNamedStyle(const StyleName& styleName, const Style& rmyStyle)
{
   CHECKX(styleName != _T("Default"),_T("Default is always in library"));

   StylePair my_pair;
   my_pair = m_StyleMap.insert( std::make_pair(styleName, rmyStyle) );
   return my_pair.second;
}

void FontStyleLibrary::SetHeadingStyle(IndexType hLevel, const Style& rmyStyle)
{
    PRECONDITION_RANGE(hLevel, 1, 6);
    m_headingStyleArray[hLevel-1] = rmyStyle;
}

void FontStyleLibrary::GetStyleNames(std::vector<StyleName, std::allocator<StyleName> >& myNames) const
{
   // clear out any existing stuff
   myNames.clear();

   // add "Default" to top of list
   myNames.push_back(_T("Default"));

   // get all names in map
   for(const auto& [name,style] : m_StyleMap)
   {
      myNames.push_back( name );
   }
}


const Style& FontStyleLibrary::GetNamedStyle(const StyleName& rmyStyleName) const
{
   // check for default style first
   if (rmyStyleName == _T("Default") )
      return m_DefaultStyle;

   // search through custom style list
   StyleMap::const_iterator my_i = m_StyleMap.find(rmyStyleName);
   PRECONDITION_FOUND(my_i != m_StyleMap.end(), rmyStyleName);
   return (*my_i).second;
}

Style& FontStyleLibrary::GetNamedStyle(const StyleName& rmyStyleName)
{
   // check for default style first
   if (rmyStyleName == _T("Default") )
      return m_DefaultStyle;

   // search through custom style list
   StyleMap::iterator my_i = m_StyleMap.find(rmyStyleName);
   PRECONDITION_FOUND(my_i != m_StyleMap.end(), rmyStyleName);
   return (*my_i).second;
}

const Style& FontStyleLibrary::GetHeadingStyle(IndexType hLevel) const
{
    return m_headingStyleArray[hLevel-1];
}

const Style& FontStyleLibrary::GetDefaultStyle() const
{
   return m_DefaultStyle;
}

Style& FontStyleLibrary::GetDefaultStyle()
{
   return m_DefaultStyle;
}
