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
#include <LRFD/StrandPool.h>

namespace Native = WBFL::GenericBridge;

namespace GenericBridgeUnitTests
{
   // The native tendons answer every question the same as the COM ones, for tendons that are made the way PGSplice makes them
   TEST_CLASS(TestNativeTendons)
   {
      using NativePoint = WBFL::Geometry::Point3d;
      using FlatEnd = Native::ParabolicTendonSegment::FlatEnd;

      static void Compare(const std::wstring& name, Float64 com, Float64 native)
      {
         auto message = name + L": COM " + std::to_wstring(com) + L", native " + std::to_wstring(native) + L", difference " + std::to_wstring((native - com) * 1.0e12) + L"e-12";
         Assert::IsTrue(fabs(native - com) <= 1.0e-10 * (std::max)(1.0, fabs(com)), message.c_str());
      }

      static CComPtr<IPoint3d> Point(const NativePoint& p)
      {
         CComPtr<IPoint3d> point;
         point.CoCreateInstance(CLSID_Point3d);
         point->Move(p.X(), p.Y(), p.Z());
         return point;
      }

      static void Compare(const std::wstring& name, IPoint3d* com, const NativePoint& native)
      {
         Float64 x, y, z;
         com->Location(&x, &y, &z);
         Compare(name + L" x", x, native.X());
         Compare(name + L" y", y, native.Y());
         Compare(name + L" z", z, native.Z());
      }

      struct Tendons
      {
         CComPtr<ITendon> Com;
         Native::Tendon Native;
         CComPtr<ILinearTendonSegment> LastLine;

         void AddLine(const NativePoint& start, const NativePoint& end)
         {
            CComPtr<ILinearTendonSegment> segment;
            segment.CoCreateInstance(CLSID_LinearTendonSegment);
            segment->put_Start(Point(start));
            segment->put_End(Point(end));
            Com->AddSegment(segment);
            segment->putref_PrevTendonSegment(LastLine);
            if (LastLine) LastLine->putref_NextTendonSegment(segment);
            LastLine = segment;
            Native.AddSegment(std::make_shared<Native::LinearTendonSegment>(start, end));
         }

         void AddParabola(const NativePoint& start, const NativePoint& end, FlatEnd flatEnd)
         {
            CComPtr<IParabolicTendonSegment> segment;
            segment.CoCreateInstance(CLSID_ParabolicTendonSegment);
            segment->put_Start(Point(start));
            segment->put_End(Point(end));
            segment->put_Slope(0.0);
            segment->put_SlopeEnd(flatEnd == FlatEnd::Start ? qcbLeft : qcbRight);
            Com->AddSegment(segment);
            Native.AddSegment(std::make_shared<Native::ParabolicTendonSegment>(start, end, flatEnd));
         }
      };

      static Tendons Create()
      {
         using PsStrand = WBFL::Materials::PsStrand;
         const auto* strand = WBFL::LRFD::StrandPool::GetInstance()->GetStrand(PsStrand::Grade::Gr1860, PsStrand::Type::LowRelaxation, PsStrand::Coating::None, PsStrand::Size::D1524);
         CComPtr<IPrestressingStrand> comStrand;
         comStrand.CoCreateInstance(CLSID_PrestressingStrand);
         comStrand->put_Grade((StrandGrade)PsStrand::Grade::Gr1860);
         comStrand->put_Type((StrandMaterialType)PsStrand::Type::LowRelaxation);
         comStrand->put_Size((StrandSize)PsStrand::Size::D1524);

         Tendons tendons{ nullptr, Native::Tendon({ 0.105, 0.098, 0.1 }, std::make_shared<Native::PrestressingStrand>(*strand, 0), 17, Native::Tendon::JackingEnd::Right), nullptr };
         tendons.Com.CoCreateInstance(CLSID_Tendon);
         tendons.Com->put_OutsideDiameter(0.105);
         tendons.Com->put_InsideDiameter(0.098);
         tendons.Com->put_NominalDiameter(0.1);
         tendons.Com->put_StrandCount(17);
         tendons.Com->putref_Material(comStrand);
         return tendons;
      }

      static void Compare(const Tendons& tendons)
      {
         const auto& [com, native, lastLine] = tendons;
         Float64 value;
         com->get_OutsideDuctArea(&value);
         Compare(L"outside area", value, native.GetOutsideDuctArea());
         com->get_InsideDuctArea(&value);
         Compare(L"inside area", value, native.GetInsideDuctArea());
         com->get_NominalDuctArea(&value);
         Compare(L"nominal area", value, native.GetNominalDuctArea());
         com->get_TendonArea(&value);
         Compare(L"tendon area", value, native.GetArea());
         com->get_Length(&value);
         Compare(L"length", value, native.GetLength());
         com->get_MinimumRadiusOfCurvature(&value);
         Compare(L"radius", value, native.GetMinimumRadiusOfCurvature());

         CComPtr<IPoint3d> start, end;
         com->get_Start(&start);
         Compare(L"start", start, native.GetStart());
         com->get_End(&end);
         Compare(L"end", end, native.GetEnd());

         CComPtr<IPoint3dCollection> points;
         com->get_Centerline(tmPath, &points);
         const auto centerline = native.GetCenterline();
         IndexType nPoints;
         points->get_Count(&nPoints);
         Assert::AreEqual((size_t)nPoints, centerline.size());
         for (IndexType i = 0; i < nPoints; i++)
         {
            CComPtr<IPoint3d> point;
            points->get_Item(i, &point);
            Compare(L"centerline", point, centerline[i]);
         }

         for (int i = 0; i <= 100; i++) // some are where two segments meet
         {
            const Float64 z = native.GetStart().Z() + (native.GetEnd().Z() - native.GetStart().Z()) * i / 100;
            CComPtr<IPoint3d> position;
            Assert::AreEqual(S_OK, com->get_CG(z, tmPath, &position));
            Compare(L"position", position, native.GetPosition(z));
            CComPtr<IVector3d> comSlope;
            Assert::AreEqual(S_OK, com->get_Slope(z, tmTendon, &comSlope));
            const auto slope = native.GetSlope(z);
            Float64 x, y, zSlope;
            comSlope->get_X(&x);
            comSlope->get_Y(&y);
            comSlope->get_Z(&zSlope);
            Compare(L"slope x", x, slope.X());
            Compare(L"slope y", y, slope.Y());
            Compare(L"slope z", zSlope, slope.Z());
         }
      }

   public:
      TEST_METHOD(LinearTendon)
      {
         auto tendons = Create();
         const std::vector<NativePoint> points{ { -0.2, -0.4, 0.3 }, { -0.21, -1.7, 15.3 }, { -0.21, -1.7, 24.3 }, { -0.16, -0.35, 41.7 }, { -0.2, -0.95, 50.3 } };
         for (size_t i = 1; i < points.size(); i++) tendons.AddLine(points[i - 1], points[i]);
         Compare(tendons);
      }

      TEST_METHOD(ParabolicTendon)
      {
         // two spans: down to the low point, up to an inflection point, over the pier, and back down and up
         auto tendons = Create();
         tendons.AddParabola({ -0.2, -0.6, 0.0 }, { -0.17, -1.8, 14.0 }, FlatEnd::End);
         tendons.AddParabola({ -0.17, -1.8, 14.0 }, { -0.19, -0.7, 31.5 }, FlatEnd::Start);
         tendons.AddParabola({ -0.19, -0.7, 31.5 }, { -0.2, -0.25, 35.0 }, FlatEnd::End);
         tendons.AddParabola({ -0.2, -0.25, 35.0 }, { -0.19, -0.66, 38.4 }, FlatEnd::Start);
         tendons.AddParabola({ -0.19, -0.66, 38.4 }, { -0.17, -1.75, 55.0 }, FlatEnd::End);
         tendons.AddParabola({ -0.17, -1.75, 55.0 }, { -0.2, -0.6, 70.0 }, FlatEnd::Start);
         Compare(tendons);
      }
   };
}
