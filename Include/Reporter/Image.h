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
#include <Reporter\ReportContent.h>
#include <cstddef>
#include <memory>
#include <string>
#include <vector>

namespace WBFL::Reporter
{

/// Report content for an image.
///
/// The image is a file, such as the pictures that are installed with a program, or it is in memory, such as a graph that is
/// drawn for the report. An image in memory becomes part of the report's HTML, so there is no temporary file to keep and delete,
/// and the report can be moved or sent to someone without losing its images. See CreatePngImage in PngImage.h.
class REPORTERCLASS Image : public ReportContent
{
public:
   /// Image alignment type
   enum Align
   {
      Baseline,
      Middle,
      Subscript,
      Superscript,
      TextTop,
      TextBottom,
      Top,
      Bottom
   };

   /// Image float type
   enum Float
   {
      Left,
      Right,
      None
   };

   /// Creates an image content with an unspecified image file
   Image();

   Image(
      const std::_tstring& fileName, ///< Path to image file
      Align align=Baseline, ///< image alignment
      Float flt=None ///< image float
   );

   /// Creates an image from the content of an image file that is in memory
   Image(
      std::vector<std::byte> data, ///< the bytes of the image file. Can't be empty.
      const std::_tstring& mediaType, ///< what the bytes are, such as "image/png"
      Align align=Baseline, ///< image alignment
      Float flt=None ///< image float
   );

   Image(const Image& rOther) = default;

   virtual ~Image() = default;

   Image& operator=(const Image& rOther) = default;

   /// Accepts a visitor and calls VisitImage(this)
   virtual void Accept( ContentVisitor& rVisitor ) override;

   /// Creates a clone
   virtual ReportContent* CreateClone() const override;

   /// Returns the bytes of an image that is in memory, or nullptr if the image is a file
   const std::vector<std::byte>* GetData() const;

   /// Returns what the bytes of GetData are, such as "image/png". Empty if the image is a file.
   const std::_tstring& GetMediaType() const;

   /// Returns the name of the image file. Empty if the image is in memory.
   const std::_tstring& GetFileName() const;

   /// Sets the name of the image file. The image is that file then, not the one in memory.
   void SetFileName(const std::_tstring& fileName);

   /// Returns the image description text
   const std::_tstring& GetPictureDescription() const;

   /// Sets the image description text
   void SetPictureDescription(const std::_tstring& PictureDescription);

   /// Sets the image alignment
   void SetImageAlignment(Align a);

   /// Returns the image aligment
   Align GetImageAlignment() const;

   /// Sets the image float
   void SetImageFloat(Float flt);

   /// Returns the image float
   Float GetImageFloat() const;

private:
   std::_tstring m_FileName;
   std::shared_ptr<const std::vector<std::byte>> m_pData; // copies of the image share it
   std::_tstring m_MediaType;
   std::_tstring m_PictureDescription;
   Align m_Align;
   Float m_Float;
};

} // namespace WBFL::Reporter

