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

#pragma once

#include <Reporter\ReporterExp.h>

namespace WBFL::Reporter
{

/// The location of the images in reports
class REPORTERCLASS ReportImages
{
public:
   ReportImages() = delete;

   /// Returns the path to the folder with the images of the application, with a trailing backslash
   static LPCTSTR GetImagePath();

   /// Sets the folder with the images, for a program that isn't in the application's folder, such as a unit test. The default is the folder
   /// Images next to the program.
   static void SetImagePath(LPCTSTR strFolder);

   /// Sets the image on the cover of reports
   static void SetCoverImage(LPCTSTR strImagePath);

   /// Returns the image on the cover of reports, title_page_art.gif in the image folder by default
   static LPCTSTR GetCoverImage();
};

} // namespace WBFL::Reporter
