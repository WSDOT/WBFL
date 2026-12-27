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

/// \file PngImage.h
/// Turns a drawing into an image for a report. Not a part of Reporter.h because it needs ATL's CImage.

#include <Reporter\Image.h>
#include <atlimage.h>
#include <cstring>
#include <memory>
#include <vector>

namespace WBFL::Reporter
{
   /// Creates an image for a report from a drawing. The image is in memory, there is no file.
   /// \param drawing The drawing, not selected into a device context (call CImage::ReleaseDC first)
   /// \return The image, or nullptr if the drawing can't be turned into a PNG image
   inline std::unique_ptr<Image> CreatePngImage(const CImage& drawing, Image::Align align = Image::Baseline, Image::Float flt = Image::None)
   {
      CComPtr<IStream> stream;
      if (FAILED(::CreateStreamOnHGlobal(nullptr, TRUE, &stream)) || FAILED(drawing.Save(stream, Gdiplus::ImageFormatPNG)))
         return nullptr;

      STATSTG stat{};
      HGLOBAL hMemory = nullptr;
      if (FAILED(stream->Stat(&stat, STATFLAG_NONAME)) || stat.cbSize.QuadPart == 0 || FAILED(::GetHGlobalFromStream(stream, &hMemory)))
         return nullptr;

      std::vector<std::byte> data(static_cast<std::size_t>(stat.cbSize.QuadPart));
      const void* pMemory = ::GlobalLock(hMemory);
      if (pMemory == nullptr)
         return nullptr;
      std::memcpy(data.data(), pMemory, data.size());
      ::GlobalUnlock(hMemory);

      return std::make_unique<Image>(std::move(data), _T("image/png"), align, flt);
   }
}
