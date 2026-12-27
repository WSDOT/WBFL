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
#include <Reporter\ReportImages.h>
#include <WBFLSTL.h>

using namespace WBFL::Reporter;

namespace
{
   std::_tstring cover_image;
   std::_tstring image_path;
}

LPCTSTR ReportImages::GetImagePath()
{
   if (image_path.empty())
   {
      // get the full path to the EXE file (this includes the EXE name and extensinon)
      TCHAR szBuff[_MAX_PATH];
      ::GetModuleFileName(::GetModuleHandle(nullptr), szBuff, _MAX_PATH);
      std::_tstring filename(szBuff);
      make_upper(filename.begin(), filename.end());

      // in the build enviroment, we have the EXE go into a RegFreeCOM\<configuration>\<platform> folder
      // however the images are under the main application source folder as they would be in a real release
      // remove the RegFreeCOM\<configuration>\<platform>. It's ok if this fails (and it will in a real release)
      // because it doesn't do anything.
#if defined _DEBUG
#if defined _WIN64
      std::_tstring strTarget(_T("REGFREECOM\\X64\\DEBUG\\"));
#else
      std::_tstring strTarget(_T("REGFREECOM\\WIN32\\DEBUG\\"));
#endif
#else
      // in a real release, the path doesn't contain RegFreeCOM\\Release, but that's
      // ok... the replace will fail and the string wont be altered.
#if defined _WIN64
      std::_tstring strTarget(_T("REGFREECOM\\X64\\RELEASE\\"));
#else
      std::_tstring strTarget(_T("REGFREECOM\\WIN32\\RELEASE\\"));
#endif
#endif
      auto pos = filename.find(strTarget);
      if (pos != std::_tstring::npos)
      {
         filename.replace(filename.begin() + pos, filename.begin() + pos + strTarget.size(), _T("")); // coverage: only when the program runs from its RegFreeCOM folder
      }

      /*
      // The image file is at the same level as the EXE file. Work backwards to find last occurance of "\\"
      // and then replace everything after it (which is the application name and .EXE) with \IMAGES\
      */
      auto loc = filename.find_last_of(_T("\\"));
      filename.replace(filename.begin()+loc,filename.end(),_T("\\IMAGES\\"));
      image_path = filename;
   }

   return image_path.c_str();
}

void ReportImages::SetImagePath(LPCTSTR strFolder)
{
   image_path = strFolder;
   if (!image_path.empty() && image_path.back() != _T('\\'))
      image_path += _T("\\");
}

void ReportImages::SetCoverImage(LPCTSTR strImagePath)
{
   cover_image = strImagePath;
   make_upper(cover_image.begin(), cover_image.end());
}

LPCTSTR ReportImages::GetCoverImage()
{
   if (cover_image.empty())
   {
      SetCoverImage((std::_tstring(GetImagePath()) + _T("title_page_art.gif")).c_str());
   }
   return cover_image.c_str();
}
