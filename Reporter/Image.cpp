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

#include <Reporter\Image.h>
#include <Reporter\ContentVisitor.h>
#include <sstream>

using namespace WBFL::Reporter;

Image::Image() :
ReportContent(),
m_FileName( _T("Unspecified") ),
m_Align(Bottom),
m_Float(None)
{
}

Image::Image(const std::_tstring& fileName,Image::Align align,Image::Float flt):
ReportContent(),
m_FileName( fileName ),
m_Align(align),
m_Float(flt)
{
}

Image::Image(std::vector<std::byte> data,const std::_tstring& mediaType,Image::Align align,Image::Float flt):
ReportContent(),
m_MediaType(mediaType),
m_Align(align),
m_Float(flt)
{
   PRECONDITION(!data.empty());
   PRECONDITION(!mediaType.empty());
   m_pData = std::make_shared<const std::vector<std::byte>>(std::move(data));
}

const std::vector<std::byte>* Image::GetData() const
{
   return m_pData.get();
}

const std::_tstring& Image::GetMediaType() const
{
   return m_MediaType;
}

void Image::Accept( ContentVisitor& rVisitor )
{
   rVisitor.VisitImage( this );
}

ReportContent* Image::CreateClone() const
{
   return new Image( *this );
}

const std::_tstring& Image::GetFileName() const
{
   return m_FileName;
}

void Image::SetFileName(const std::_tstring& fileName)
{
   m_FileName = fileName;
   m_pData.reset();
   m_MediaType.clear();
}

const std::_tstring& Image::GetPictureDescription() const
{
   return m_PictureDescription;
}

void Image::SetPictureDescription(const std::_tstring& rPictureDescription)
{
   m_PictureDescription = rPictureDescription;
}

void Image::SetImageAlignment(Image::Align a)
{
   m_Align = a;
}

Image::Align Image::GetImageAlignment() const
{
   return m_Align;
}

void Image::SetImageFloat(Image::Float flt)
{
   m_Float = flt;
}

Image::Float Image::GetImageFloat() const
{
   return m_Float;
}
