///////////////////////////////////////////////////////////////////////
// GenericBridgeTools - Tools for manipulating the Generic Bridge Modeling library
// Copyright © 1999-2026  Washington State Department of Transportation
//                        Bridge and Structures Office
//
// This library is a part of the Washington Bridge Foundation Libraries
// and was developed as part of the Alternate Route Project
//
// This program is free software; you can redistribute it and/or modify
// it under the terms of the Alternate Route Open Source License as
// published by the Washington State Department of Transportation,
// Bridge and Structures Office.
//
// This program is distributed in the hope that it will be useful,
// but is distributed AS IS, WITHOUT ANY WARRANTY; without even the
// implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR
// PURPOSE.  See the Alternate Route Library Open Source License for more details.
//
// You should have received a copy of the Alternate Route Open Source License
// along with this program; if not, write to the Washington State
// Department of Transportation, Bridge and Structures Office,
// P.O. Box 47340, Olympia, WA 98503, USA or e-mail
// Bridge_Support@wsdot.wa.gov
///////////////////////////////////////////////////////////////////////
#include "pch.h"
#include <GeomModel/GeomModel.h>
#include <WBFLGeometry/NativeShape.h>

namespace GenericBridgeUnitTests
{
   // The COM shapes call the native ones, so they give the same results. Composite sections are calculated twice:
   // in ICompositeSectionEx and in WBFL::Geometry::Section. The port replaces the first by the second.
   TEST_CLASS(TestNativeGeometry)
   {
      // A girder with a slab on top, 300 above and 40 right of the origin, like a section in bridge coordinates.
      // The slab is transformed, and it displaces nothing.
      static CComPtr<IShape> Rect(Float64 x, Float64 y, Float64 width, Float64 height)
      {
         CComPtr<IRectangle> rect;
         rect.CoCreateInstance(CLSID_Rect);
         rect->put_Width(width);
         rect->put_Height(height);
         CComQIPtr<IXYPosition> position(rect);
         position->Offset(x, y);
         return CComQIPtr<IShape>(rect).p;
      }

      struct Part { CComPtr<IShape> shape; Float64 Efg, Ebg, Dfg, Dbg; bool structural; };

      static std::vector<Part> Parts()
      {
         return {
            { Rect(40.0, 300.0, 2.0, 6.0), 5000.0, 0.0, 0.16, 0.0, true },
            { Rect(40.5, 303.4, 8.0, 0.8), 4000.0, 0.0, 0.15, 0.0, true },
            { Rect(40.3, 299.0, 0.5, 0.5), 28500.0, 5000.0, 0.49, 0.16, true },
         };
      }

      static CComPtr<ISection> ComSection(const std::vector<Part>& parts)
      {
         CComPtr<ICompositeSectionEx> section;
         Assert::AreEqual(S_OK, section.CoCreateInstance(CLSID_CompositeSectionEx));
         for (const auto& part : parts)
            section->AddSection(part.shape, part.Efg, part.Ebg, part.Dfg, part.Dbg, part.structural ? VARIANT_TRUE : VARIANT_FALSE);
         return CComQIPtr<ISection>(section).p;
      }

      static WBFL::Geometry::Section NativeSection(const std::vector<Part>& parts)
      {
         using Type = WBFL::Geometry::SectionComponent::ComponentType;
         WBFL::Geometry::Section section;
         for (const auto& part : parts)
         {
            CComQIPtr<INativeShape> shape(part.shape);
            section.AddComponent(shape->CreateNativeShape(), part.Efg, part.Dfg, part.Ebg, part.Dbg, part.structural ? Type::Structural : Type::Nonstructural);
         }
         return section;
      }

      static void Compare(const wchar_t* name, Float64 com, Float64 native, Float64 size = 1.0)
      {
         auto message = std::wstring(name) + L": COM " + std::to_wstring(com) + L", native " + std::to_wstring(native) + L", difference " + std::to_wstring((native - com) * 1.0e12) + L"e-12";
         Logger::WriteMessage((message + L"\n").c_str());
         Assert::IsTrue(fabs(native - com) <= 1.0e-10 * (std::max)(size, fabs(com)), message.c_str());
      }

      static void CompareProperties(ISection* com, const WBFL::Geometry::Section& native)
      {
         CComPtr<IElasticProperties> comProperties;
         com->get_ElasticProperties(&comProperties);
         auto properties = native.GetElasticProperties();
         Float64 value;
         // the section is far from the origin, and the parallel axis terms round off there
         const Float64 size = properties.GetEA() * pow(properties.GetCentroid().Magnitude(), 2) * 1.0e-3;
         comProperties->get_EA(&value);
         Compare(L"EA", value, properties.GetEA());
         comProperties->get_EIxx(&value);
         Compare(L"EIxx", value, properties.GetEIxx(), size);
         comProperties->get_EIyy(&value);
         Compare(L"EIyy", value, properties.GetEIyy(), size);
         comProperties->get_EIxy(&value);
         Compare(L"EIxy", value, properties.GetEIxy(), size);
         CComPtr<IPoint2d> centroid;
         comProperties->get_Centroid(&centroid);
         Float64 x, y;
         centroid->Location(&x, &y);
         Compare(L"centroid x", x, properties.GetCentroid().X());
         Compare(L"centroid y", y, properties.GetCentroid().Y());
         comProperties->get_Xleft(&value);
         Compare(L"left", value, properties.GetXleft());
         comProperties->get_Xright(&value);
         Compare(L"right", value, properties.GetXright());
         comProperties->get_Ytop(&value);
         Compare(L"top", value, properties.GetYtop());
         comProperties->get_Ybottom(&value);
         Compare(L"bottom", value, properties.GetYbottom());

         CComPtr<IMassProperties> mass;
         com->get_MassProperties(&mass);
         mass->get_MassPerLength(&value);
         Compare(L"mass", value, native.GetMassProperties().GetMassPerLength());
      }

      static void CompareBoxes(ISection* com, const WBFL::Geometry::Rect2d& native)
      {
         CComPtr<IRect2d> box;
         com->get_BoundingBox(&box);
         Float64 value;
         box->get_Left(&value);
         Compare(L"box left", value, native.Left());
         box->get_Right(&value);
         Compare(L"box right", value, native.Right());
         box->get_Top(&value);
         Compare(L"box top", value, native.Top());
         box->get_Bottom(&value);
         Compare(L"box bottom", value, native.Bottom());
      }

   public:
      TEST_METHOD(CompositeSectionProperties)
      {
         CompareProperties(ComSection(Parts()), NativeSection(Parts()));
      }

      TEST_METHOD(CompositeSectionBoundingBox)
      {
         CompareBoxes(ComSection(Parts()), NativeSection(Parts()).GetBoundingBox(false));
      }

      TEST_METHOD(SectionWithAnUncuredFirstPart)
      {
         auto parts = Parts();
         parts[0].structural = false;
         CompareProperties(ComSection(parts), NativeSection(parts));
         CompareBoxes(ComSection(parts), NativeSection(parts).GetBoundingBox(false));
         auto box = NativeSection(parts).GetBoundingBox(true); // structural parts only: the slab and the bar
         Assert::AreEqual(36.5, box.Left(), TOLERANCE);
         Assert::AreEqual(298.75, box.Bottom(), TOLERANCE);
      }

      TEST_METHOD(CompositeSectionClippedByALine)
      {
         CComPtr<IPoint2d> p1, p2;
         p1.CoCreateInstance(CLSID_Point2d);
         p2.CoCreateInstance(CLSID_Point2d);
         p1->Move(30.0, 300.5);
         p2->Move(50.0, 301.5);
         CComPtr<ILine2d> line;
         line.CoCreateInstance(CLSID_Line2d);
         line->ThroughPoints(p1, p2);
         CComPtr<ISection> com;
         ComSection(Parts())->ClipWithLine(line, &com);
         namespace geom = WBFL::Geometry;
         auto native = NativeSection(Parts()).CreateClippedSection(geom::Line2d(geom::Point2d(30.0, 300.5), geom::Point2d(50.0, 301.5)), geom::Line2d::Side::Left);
         CompareProperties(com, *native);
      }
   };
}
