///////////////////////////////////////////////////////////////////////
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
#include <GenericBridgeModel/GenericBridgeModel.h>
#include <LRFD/LrfdLib.h>
#include <LRFD/Rebar.h>
#include <LRFD/RebarPool.h>
#include <Units/Convert.h>

namespace Native = WBFL::GenericBridge;

namespace GenericBridgeUnitTests
{
   // The native piers answer every question the same as the COM ones, for every type of cross beam and pier.
   TEST_CLASS(TestNativePiers)
   {
      static void Compare(const std::wstring& name, Float64 com, Float64 native, Float64 tolerance = 1.0e-10)
      {
         auto message = name + L": COM " + std::to_wstring(com) + L", native " + std::to_wstring(native) + L", difference " + std::to_wstring((native - com) * 1.0e12) + L"e-12";
         Assert::IsTrue(fabs(native - com) <= tolerance * (std::max)(1.0, fabs(com)), message.c_str());
      }

      static void Compare(const std::wstring& name, IPoint2dCollection* com, const std::vector<WBFL::Geometry::Point2d>& native)
      {
         IndexType nPoints;
         com->get_Count(&nPoints);
         Assert::AreEqual((size_t)nPoints, native.size(), name.c_str());
         for (IndexType i = 0; i < nPoints; i++)
         {
            CComPtr<IPoint2d> point;
            com->get_Item(i, &point);
            Float64 x, y;
            point->Location(&x, &y);
            Compare(name + L" x" + std::to_wstring(i), x, native[i].X());
            Compare(name + L" y" + std::to_wstring(i), y, native[i].Y());
         }
      }

      /// @param tolerance for the moments of inertia
      static void Compare(const std::wstring& name, IShape* com, const WBFL::Geometry::Shape& native, Float64 tolerance = 1.0e-10)
      {
         CComPtr<IShapeProperties> properties;
         com->get_ShapeProperties(&properties);
         Float64 value;
         properties->get_Area(&value);
         Compare(name + L" area", value, native.GetProperties().GetArea());
         properties->get_Ixx(&value);
         Compare(name + L" Ixx", value, native.GetProperties().GetIxx(), tolerance);
         properties->get_Iyy(&value);
         Compare(name + L" Iyy", value, native.GetProperties().GetIyy(), tolerance);
         CComPtr<IPoint2d> centroid;
         properties->get_Centroid(&centroid);
         Float64 x, y;
         centroid->Location(&x, &y);
         Compare(name + L" centroid x", x, native.GetProperties().GetCentroid().X());
         Compare(name + L" centroid y", y, native.GetProperties().GetCentroid().Y());
      }

      static CComPtr<IPoint2dCollection> Points(const std::vector<WBFL::Geometry::Point2d>& values)
      {
         CComPtr<IPoint2dCollection> points;
         points.CoCreateInstance(CLSID_Point2dCollection);
         for (const auto& value : values)
         {
            CComPtr<IPoint2d> point;
            point.CoCreateInstance(CLSID_Point2d);
            point->Move(value.X(), value.Y());
            points->Add(point);
         }
         return points;
      }

      enum class Beam { Basic, Scalloped, Points, Arcs };

      struct Case
      {
         Beam CrossBeam;
         PierType Type;
         bool bTaperedEnds;
         bool bSlopedBottom; // basic cross beam only
         Float64 SkewAngle;
         ColumnIndexType RefColumn;
         Float64 Crown;
      };

      const std::vector<Float64> m_ColumnSpacing{ 11.3, 9.7 };
      const std::vector<Float64> m_BearingSpacing{ 6.1, 7.9, 6.7 };
      const Native::LeftRight m_Overhang{ 5.3, 6.1 };

      template <class T>
      static void SetDimensions(T* com, const Native::CrossBeam::Dimensions& dimensions)
      {
         com->put_HU(dimensions.UpperHeight);
         com->put_W2(dimensions.UpperWidth);
         com->put_W1(dimensions.LowerWidth);
         com->put_H1L(dimensions.EndHeight.Left);
         com->put_H1R(dimensions.EndHeight.Right);
         com->put_X1L(dimensions.EndTaper.Left);
         com->put_X1R(dimensions.EndTaper.Right);
      }

      std::pair<CComPtr<IPierEx>, Native::Pier> CreatePiers(const Case& c) const
      {
         Native::Pier native;
         native.SetType((Native::PierType)c.Type);
         native.SetSkewAngle(c.SkewAngle);
         native.SetCurbLineOffset({ -18.7, 21.3 });
         const std::vector<WBFL::Geometry::Point2d> deck{ { -40.0, 97.3 }, { c.Crown - 9.0, 99.1 }, { c.Crown, 99.6 }, { 45.0, 98.2 } };
         native.SetDeck(deck, 0.7);
         const Float64 refOffset = -7.7;
         native.SetColumnLayout(Native::ColumnLayout({ Native::Column::FromHeight(21.0, 3.0), Native::Column::FromBaseElevation(71.0, -2.0), Native::Column::FromHeight(25.0) },
            Native::TransverseLayout(m_ColumnSpacing, c.RefColumn, refOffset), m_Overhang));
         native.SetBearingLines({ { -1.3, Native::TransverseLayout(m_BearingSpacing, 2, 3.1) }, { 1.7, Native::TransverseLayout(m_BearingSpacing, 0, -9.3) } });

         CComPtr<IPierEx> com;
         Assert::AreEqual(S_OK, com.CoCreateInstance(CLSID_Pier));
         com->put_Type(c.Type);
         CComPtr<IAngle> skew;
         skew.CoCreateInstance(CLSID_Angle);
         skew->put_Value(c.SkewAngle);
         com->putref_SkewAngle(skew);
         com->put_CurbLineOffset(qcbLeft, -18.7);
         com->put_CurbLineOffset(qcbRight, 21.3);
         com->put_DeckThickness(0.7);
         com->putref_DeckProfile(Points(deck));

         CComPtr<IColumnLayout> columns;
         columns.CoCreateInstance(CLSID_ColumnLayout);
         columns->put_Uniform(VARIANT_FALSE);
         columns->put_ColumnCount(3);
         for (SpacingIndexType i = 0; i < 2; i++) columns->put_Spacing(i, m_ColumnSpacing[i]);
         columns->put_Overhang(qcbLeft, m_Overhang.Left);
         columns->put_Overhang(qcbRight, m_Overhang.Right);
         columns->SetReferenceColumn(c.RefColumn, refOffset);
         for (ColumnIndexType i = 0; i < 3; i++)
         {
            CComPtr<IColumn> column;
            columns->get_Column(i, &column);
            if (i == 1) column->put_BaseElevation(71.0); else column->put_Height(i == 0 ? 21.0 : 25.0);
            column->put_BaseOffset(i == 0 ? 3.0 : (i == 1 ? -2.0 : 0.0));
         }

         CComPtr<IBearingLayout> bearings;
         bearings.CoCreateInstance(CLSID_BearingLayout);
         bearings->put_BearingLineCount(2);
         for (IndexType line = 0; line < 2; line++)
         {
            bearings->put_BearingCount(line, 4);
            for (SpacingIndexType i = 0; i < 3; i++) bearings->put_Spacing(line, i, m_BearingSpacing[i]);
            bearings->put_BearingLineOffset(line, line == 0 ? -1.3 : 1.7);
            bearings->SetReferenceBearing(line, line == 0 ? 2 : 0, line == 0 ? 3.1 : -9.3);
         }

         Native::CrossBeam::Dimensions dimensions{ 1.1, 3.4, 5.2, { 3.1, 3.7 }, { 0.0, 0.0 } };
         if (c.bTaperedEnds) dimensions.EndTaper = { 0.9, 1.4 };

         switch (c.CrossBeam)
         {
         case Beam::Basic:
         {
            const Native::LeftRight height = c.bSlopedBottom ? Native::LeftRight{ 1.6, 1.2 } : Native::LeftRight{ 0.0, 0.0 };
            const Native::LeftRight end = c.bSlopedBottom ? Native::LeftRight{ 3.9, 4.3 } : Native::LeftRight{ 0.0, 0.0 };
            native.SetCrossBeam(std::make_shared<Native::BasicCrossBeam>(dimensions, height, end));

            CComPtr<IBasicCrossBeam> crossBeam;
            crossBeam.CoCreateInstance(CLSID_BasicCrossBeam);
            SetDimensions(crossBeam.p, dimensions);
            crossBeam->put_H2L(height.Left);
            crossBeam->put_H2R(height.Right);
            crossBeam->put_X2L(end.Left);
            crossBeam->put_X2R(end.Right);
            com->putref_CrossBeam(crossBeam);
            com->putref_ColumnLayout(columns);
            break;
         }
         case Beam::Scalloped:
         {
            native.SetCrossBeam(std::make_shared<Native::ScallopedCrossBeam>(dimensions, std::vector<Float64>{ 4.1, 4.4, 4.2 }, std::vector<Float64>{ 9.0, 17.0, 15.0, 11.0 }));

            CComPtr<IScallopedCrossBeam> crossBeam;
            crossBeam.CoCreateInstance(CLSID_ScallopedCrossBeam);
            SetDimensions(crossBeam.p, dimensions);
            crossBeam->put_RL(9.0);
            crossBeam->put_RR(11.0);
            crossBeam->put_ColumnScallopDepth(0, 4.1);
            crossBeam->put_ColumnScallopDepth(1, 4.4);
            crossBeam->put_ColumnScallopDepth(2, 4.2);
            crossBeam->put_ColumnScallopRadius(0, 17.0);
            crossBeam->put_ColumnScallopRadius(1, 15.0);
            com->putref_CrossBeam(crossBeam);
            com->putref_ColumnLayout(columns);
            break;
         }
         default:
         {
            using PointDefined = Native::PointDefinedCrossBeam;
            const std::vector<PointDefined::BottomPoint> points{ { 4.0, 4.3 }, { 13.0, 4.9 }, { 24.0, 4.5 } };
            std::vector<PointDefined::Line> lines(4);
            if (c.CrossBeam == Beam::Arcs)
            {
               lines[1] = { PointDefined::LineType::ArcUpward, 14.0 };
               lines[2] = { PointDefined::LineType::ArcDownward, 21.0 };
            }
            native.SetCrossBeam(std::make_shared<PointDefined>(dimensions, points, lines));

            CComPtr<IPointDefinedCrossBeam> crossBeam;
            crossBeam.CoCreateInstance(CLSID_PointDefinedCrossBeam);
            SetDimensions(crossBeam.p, dimensions);
            com->putref_CrossBeam(crossBeam);
            com->putref_ColumnLayout(columns);

            // XBeamRate and PGSuper calculate the elevations of the points themselves, including the corners
            const Float64 length = m_Overhang.Left + m_ColumnSpacing[0] + m_ColumnSpacing[1] + m_Overhang.Right - dimensions.EndTaper.Left - dimensions.EndTaper.Right;
            std::vector<WBFL::Geometry::Point2d> bottom;
            const auto addPoint = [&](Float64 Xxb, Float64 XxbDeck, Float64 depth)
            {
               Float64 Xp, Xcl, elevation;
               com->ConvertCrossBeamToPierCoordinate(Xxb, &Xp);
               com->ConvertCrossBeamToCurbLineCoordinate(XxbDeck, &Xcl);
               com->get_Elevation(Xcl, &elevation);
               bottom.emplace_back(Xp, elevation - 0.7 - dimensions.UpperHeight - depth);
            };
            addPoint(0.0, -dimensions.EndTaper.Left, dimensions.EndHeight.Left);
            for (const auto& point : points) addPoint(point.X, point.X, point.Depth);
            addPoint(length, length + dimensions.EndTaper.Right, dimensions.EndHeight.Right);
            crossBeam->SetPoints(Points(bottom));
            for (IndexType i = 0; i < lines.size(); i++)
               Assert::AreEqual(S_OK, crossBeam->SetTransition(i, (CrossBeamTransition)lines[i].Type, lines[i].Radius));
         }
         }
         com->putref_BearingLayout(bearings);
         return { com, native };
      }

      static std::vector<Case> Cases()
      {
         std::vector<Case> cases;
         for (auto beam : { Beam::Basic, Beam::Scalloped, Beam::Points, Beam::Arcs })
            for (auto type : { ptContinuous, ptIntegral, ptExpansion })
               for (bool bTaperedEnds : { false, true })
                  for (bool bSlopedBottom : { false, true })
                     for (Float64 crown : { -11.4, 2.0, 60.0 }) // above the sloped bottom, between columns, and outside of the cross beam.
                     {
                        if (bSlopedBottom && beam != Beam::Basic) continue;
                        if (crown == 60.0) cases.push_back({ beam, type, bTaperedEnds, bSlopedBottom, 0.0, 1, 40.0 });
                        else cases.push_back({ beam, type, bTaperedEnds, bSlopedBottom, crown < 0.0 ? 0.0 : 0.6, crown < 0.0 ? 0u : 2u, crown });
                     }
         return cases;
      }

   public:
      TEST_METHOD(Coordinates)
      {
         for (const auto& c : Cases())
         {
            const auto [com, native] = CreatePiers(c);
            const auto skewed = native.GetSkewedCurbLineOffset();
            Float64 value;
            com->get_CurbLineOffset(qcbLeft, clmPlaneOfPier, &value);
            Compare(L"left curb line", value, skewed.Left);
            com->get_CurbToCurbWidth(clmPlaneOfPier, &value);
            Compare(L"width", value, skewed.Right - skewed.Left);
            com->get_CurbLineElevation(qcbRight, &value);
            Compare(L"curb line elevation", value, native.GetDeckElevation(skewed.Right));
            for (Float64 x : { -3.0, 0.0, 14.0, 50.0 })
            {
               com->ConvertPierToCurbLineCoordinate(x, &value);
               Compare(L"pier to curb line", value, native.ConvertPierToCurbLine(x));
               com->ConvertCurbLineToPierCoordinate(x, &value);
               Compare(L"curb line to pier", value, native.ConvertCurbLineToPier(x));
               com->ConvertPierToCrossBeamCoordinate(x, &value);
               Compare(L"pier to cross beam", value, native.ConvertPierToCrossBeam(x));
               com->ConvertCrossBeamToPierCoordinate(x, &value);
               Compare(L"cross beam to pier", value, native.ConvertCrossBeamToPier(x));
               com->ConvertCrossBeamToCurbLineCoordinate(x, &value);
               Compare(L"cross beam to curb line", value, native.ConvertPierToCurbLine(native.ConvertCrossBeamToPier(x)));
               com->get_Elevation(x, &value);
               Compare(L"elevation", value, native.GetDeckElevation(native.ConvertCurbLineToPier(x)));
            }
         }
      }

      TEST_METHOD(ColumnsAndBearings)
      {
         for (const auto& c : Cases())
         {
            const auto [com, native] = CreatePiers(c);
            CComPtr<IColumnLayout> columns;
            com->get_ColumnLayout(&columns);
            Float64 value;
            for (ColumnIndexType i = 0; i < 3; i++)
            {
               columns->get_ColumnLocation(i, &value);
               Compare(L"column location", value, native.GetColumnLocation(i));
               columns->get_ColumnOffset(i, &value);
               Compare(L"column offset", value, native.GetColumnLayout().GetLayout().GetOffset(i));
               columns->get_TopColumnElevation(i, &value);
               Compare(L"top of column", value, native.GetTopOfColumnElevation(i));
               columns->get_BottomColumnElevation(i, &value);
               Compare(L"base of column", value, native.GetBaseOfColumnElevation(i));
               CComPtr<IColumn> column;
               columns->get_Column(i, &column);
               column->get_Height(&value);
               Compare(L"column height", value, native.GetColumnHeight(i));
               column->get_Length(&value);
               Compare(L"column length", value, native.GetColumnLength(i));
            }

            CComPtr<IBearingLayout> bearings;
            com->get_BearingLayout(&bearings);
            const Float64 taper = native.GetCrossBeam().GetDimensions().EndTaper.Left;
            for (IndexType line = 0; line < 2; line++)
            {
               for (IndexType i = 0; i < 4; i++)
               {
                  // COM measures bearings from the top corner of the lower cross beam. XBeamRate corrects the location, but the elevation of a
                  // cross beam with a tapered end is the elevation beside the bearing.
                  bearings->get_BearingLocation(line, i, &value);
                  Compare(L"bearing location", value - taper, native.GetBearingLocation(line, i));
                  bearings->get_BearingElevation(line, i, &value);
                  if (taper == 0.0) Compare(L"bearing elevation", value, native.GetBearingElevation(line, i));
               }
            }
         }
      }

      TEST_METHOD(CrossBeams)
      {
         for (const auto& c : Cases())
         {
            const auto [com, native] = CreatePiers(c);
            CComPtr<ICrossBeam> crossBeam;
            com->get_CrossBeam(&crossBeam);
            const auto& geometry = native.GetCrossBeamGeometry();

            Float64 value;
            crossBeam->get_Length(xblBottomXBeam, &value);
            Compare(L"bottom length", value, geometry.GetLength(Native::CrossBeamSurface::Bottom));
            if (c.Type != ptIntegral || !c.bTaperedEnds) // COM shortens the lower cross beam instead of extending the upper one. Its surfaces don't.
            {
               crossBeam->get_Length(xblTopUpperXBeam, &value);
               Compare(L"top length", value, geometry.GetLength(Native::CrossBeamSurface::Top));
               crossBeam->get_Length(xblTopLowerXBeam, &value);
               Compare(L"lower top length", value, geometry.GetLength(Native::CrossBeamSurface::LowerTop));
            }

            CComPtr<IPoint2dCollection> top, lowerTop, bottom;
            crossBeam->get_TopSurface(1, &top);
            Compare(L"top", top, geometry.GetSurface(Native::CrossBeamSurface::Top));
            crossBeam->get_TopSurface(0, &lowerTop);
            Compare(L"lower top", lowerTop, geometry.GetSurface(Native::CrossBeamSurface::LowerTop));
            crossBeam->get_BottomSurface(0, &bottom);
            if (!HasBentBottom(c)) Compare(L"bottom", bottom, geometry.GetSurface(Native::CrossBeamSurface::Bottom));

            const Float64 length = geometry.GetLength(Native::CrossBeamSurface::Bottom);
            for (int i = 0; i <= 40; i++)
            {
               const Float64 Xxb = length * i / 40;
               for (StageIndexType stage : { 0, 1 })
               {
                  const auto parts = native.GetStructuralParts(stage);
                  crossBeam->get_Depth(stage, Xxb, &value);
                  Compare(L"depth", value, geometry.GetDepth(Xxb, parts));
                  CComPtr<IShape> shape;
                  crossBeam->get_Shape(stage, Xxb, &shape);
                  Compare(L"shape", shape, *geometry.CreateSection(Xxb, parts));
               }
               crossBeam->get_FullDepth(Xxb, &value);
               Compare(L"full depth", value, geometry.GetDepth(Xxb, Native::CrossBeamParts::All));
               CComPtr<IShape> basicShape;
               crossBeam->get_BasicShape(Xxb, &basicShape);
               Compare(L"basic shape", basicShape, *geometry.CreateSection(Xxb, Native::CrossBeamParts::All));
            }

            if (HasBentBottom(c)) continue;
            for (StageIndexType stage : { 0, 1 })
            {
               CComPtr<IShape> profile;
               crossBeam->get_Profile(stage, &profile);
               // the moment of inertia about elevation 0 is 10000 times as large, so it loses four digits
               Compare(L"profile", profile, *geometry.CreateProfile(stage == 0 ? Native::CrossBeamParts::Lower : Native::CrossBeamParts::All), 1.0e-8);
            }
         }
      }

      TEST_METHOD(OffsetSurfaces)
      {
         for (const auto& c : Cases())
         {
            const auto [com, native] = CreatePiers(c);
            CComPtr<ICrossBeam> crossBeam;
            com->get_CrossBeam(&crossBeam);
            for (auto datum : { xbTop, xbTopLowerXBeam, xbBottom })
            {
               if (datum == xbBottom && HasBentBottom(c)) continue;
               for (Float64 offset : { 0.0, 0.23, 1.9, 3.3 })
               {
                  offset *= datum == xbBottom ? 1 : -1;
                  CComPtr<IPoint2dCollection> surface;
                  Surface(crossBeam, datum, offset, &surface);
                  Compare(L"surface " + std::to_wstring(datum) + L" at " + std::to_wstring(offset), surface, native.GetCrossBeamGeometry().CreateOffsetSurface((Native::CrossBeamSurface)datum, offset));
               }
            }
         }
      }

      TEST_METHOD(RebarRows)
      {
         using MyRebar = WBFL::Materials::Rebar;
         const auto* poolBar = WBFL::LRFD::RebarPool::GetInstance()->GetRebar(MyRebar::Type::A615, MyRebar::Grade60, MyRebar::Size::bs5);
         const Float64 db = poolBar->GetNominalDimension();

         for (const auto& c : Cases())
         {
            const auto [com, native] = CreatePiers(c);
            CComPtr<ICrossBeam> crossBeam;
            com->get_CrossBeam(&crossBeam);
            for (auto datum : { xbTop, xbTopLowerXBeam, xbBottom })
            {
               if (datum == xbBottom && HasBentBottom(c)) continue;
               for (auto hook : { htNone, ht90, ht180 })
               {
                  const Float64 start = hook == htNone ? 0.4 : 3.0;
                  const Float64 end = hook == ht90 ? 17.0 : 27.5;

                  CComPtr<IRebar> rebar;
                  rebar.CoCreateInstance(CLSID_Rebar);
                  rebar->Init(CComBSTR(poolBar->GetName().c_str()), 29000.0, 0.490, 90.0, 60.0, db, 0.2, 0);
                  CComPtr<IFixedLengthRebarLayoutItem> item;
                  item.CoCreateInstance(CLSID_FixedLengthRebarLayoutItem);
                  item->put_Start(start);
                  item->put_End(end);
                  CComPtr<ICrossBeamRebarPattern> pattern;
                  pattern.CoCreateInstance(CLSID_CrossBeamRebarPattern);
                  pattern->putref_Rebar(rebar);
                  pattern->putref_RebarLayoutItem(item);
                  pattern->putref_CrossBeam(crossBeam);
                  pattern->put_Datum(datum);
                  pattern->put_Cover(0.21);
                  pattern->put_Count(4);
                  pattern->put_Spacing(0.6);
                  pattern->put_Hook(qcbLeft, hook);
                  pattern->put_Hook(qcbRight, hook);

                  Native::RebarRow::Bars bars;
                  bars.Rebar = std::make_shared<Native::Rebar>(*poolBar, 0);
                  bars.Count = 4;
                  bars.Spacing = 0.6;
                  bars.LeftHook = bars.RightHook = Hook(hook);
                  const Native::CrossBeamRebarRow row(native, start, end, (Native::CrossBeamSurface)datum, 0.21, bars);

                  for (Float64 fraction : { 0.0, 0.13, 0.5, 0.77, 1.0 })
                  {
                     const Float64 distance = fraction * (end - start);
                     CComPtr<IPoint2d> point;
                     pattern->get_Location(distance, 3, &point);
                     Float64 x, y;
                     point->Location(&x, &y);
                     const auto location = row.GetBarLocation(start + distance, 3);
                     Compare(L"bar x", x, location.X());
                     Compare(L"bar y" + Text(c) + L" datum " + std::to_wstring(datum) + L" at " + std::to_wstring(start + distance), y, location.Y());
                  }

                  CComPtr<IPoint2dCollection> profile;
                  pattern->get_DisplayProfile(0, &profile);
                  profile->Offset(start, 0.0); // COM measures from the start of the bars
                  const Float64 extension = hook == htNone ? 0.0 : WBFL::LRFD::Rebar::GetHookExtension(MyRebar::Size::bs5, db, WBFL::LRFD::Rebar::Usage::Longitudinal, (WBFL::LRFD::Rebar::Hook)hook);
                  Compare(L"bar profile", profile, row.GetHookedProfile({ extension, extension }));
               }
            }
         }
      }

   private:
      // When a basic cross beam has tapered ends and no slopes, the bottom of the COM cross beam goes from the corner back out to the end of the
      // top before it goes to the other end. Its depth is right, but not its outline, and lines along the bottom are bent at the ends.
      static bool HasBentBottom(const Case& c)
      {
         return c.CrossBeam == Beam::Basic && c.bTaperedEnds && !c.bSlopedBottom;
      }

      static std::wstring Text(const Case& c)
      {
         return L" of cross beam " + std::to_wstring((int)c.CrossBeam) + L", pier type " + std::to_wstring(c.Type) + (c.bTaperedEnds ? L", tapered" : L"") + (c.bSlopedBottom ? L", sloped" : L"") + L", crown at " + std::to_wstring(c.Crown);
      }

      static Native::HookType Hook(HookType hook)
      {
         return hook == ht90 ? Native::HookType::Hook90 : (hook == ht180 ? Native::HookType::Hook180 : Native::HookType::None); // LRFD has no 135 degree hooks for longitudinal bars
      }

      static void Surface(ICrossBeam* crossBeam, CrossBeamRebarDatum datum, Float64 offset, IPoint2dCollection** surface)
      {
         Assert::AreEqual(S_OK, crossBeam->get_Surface(datum, offset, surface));
      }
   };
}
