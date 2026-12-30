///////////////////////////////////////////////////////////////////////
// Geometry - Geometric Modeling Library
// Copyright © 1999-2026  Washington State Department of Transportation
//                        Bridge and Structures Office
//
// This library is a part of the Washington Bridge Foundation Libraries
// and was developed as part of the Alternate Route Project
//
// This program is free software; you can redistribute it and/or modify
// it under the terms of the Alternate Route Library Open Source License as 
// published by the Washington State Department of Transportation,
// Bridge and Structures Office.
//
// This program is distributed in the hope that it will be useful,
// but is distributed AS IS, WITHOUT ANY WARRANTY; without even the
// implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR 
// PURPOSE.  See the Alternate Route Library Open Source License for more details.
//
// You should have received a copy of the Alternate Route Library Open Source License
// along with this program; if not, write to the Washington State
// Department of Transportation, Bridge and Structures Office,
// P.O. Box 47340, Olympia, WA 98503, USA or e-mail
// Bridge_Support@wsdot.wa.gov
///////////////////////////////////////////////////////////////////////

#pragma once

#include <memory>
#include <Unknwn.h>

namespace WBFL
{
   namespace Geometry
   {
      class Shape;
   };
};

/// @brief Implemented by COM shapes that are a wrapper around a WBFL::Geometry::Shape
///
/// This is a C++ interface. It isn't in the type library because it can only be used within a process, by code that is built
/// with the same compiler. Use geomUtil::GetNativeShape, instead of this interface, to get the native shape of any COM shape.
///
/// A COM shape that is a collection of other shapes implements ICompositeShape instead. Its native shape is made from its parts.
struct __declspec(uuid("7C1E6A52-3D0B-4B7E-9A64-5F0C2E8B1D93")) __declspec(novtable) INativeShape : public IUnknown
{
   /// @brief Creates a copy of the native shape, with its actual type, position, and rotation
   virtual std::shared_ptr<WBFL::Geometry::Shape> CreateNativeShape() = 0;
};

/// @brief The interface ID by name, for projects that are built with _ATL_NO_UUIDOF
inline constexpr IID IID_INativeShape = __uuidof(INativeShape);
