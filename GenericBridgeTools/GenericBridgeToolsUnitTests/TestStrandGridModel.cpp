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
#include <GenericBridgeModel/GenericBridgeModel.h>

namespace Native = WBFL::GenericBridge;

namespace GenericBridgeToolsUnitTests
{
   // Stand-ins for the parts of the bridge that the strand model asks for its geometry. They live as long as the test,
   // so they don't count references. Everything the strand model doesn't use returns E_NOTIMPL.

   // A segment with a rectangular section, 100 long
   class RectangularSegment : public ISuperstructureMemberSegment
   {
   public:
      Float64 m_Height = 4.0;
      Float64 m_Precamber = 0.0; // at the middle

      STDMETHOD_(ULONG, AddRef)() override { return 2; }
      STDMETHOD_(ULONG, Release)() override { return 1; }
      STDMETHOD(QueryInterface)(REFIID riid, void** ppv) override
      {
         bool is_supported = (riid == IID_IUnknown || riid == IID_ISegment || riid == IID_ISuperstructureMemberSegment);
         *ppv = is_supported ? static_cast<ISuperstructureMemberSegment*>(this) : nullptr;
         return is_supported ? S_OK : E_NOINTERFACE;
      }
      STDMETHOD(get_GirderShape)(Float64, SectionBias, SectionCoordinateSystemType, IShape** ppShape) override
      {
         CComPtr<IRectangle> rectangle;
         HRESULT hr = rectangle.CoCreateInstance(CLSID_Rect);
         if (FAILED(hr)) return hr;
         rectangle->put_Width(2.0);
         rectangle->put_Height(m_Height);
         return rectangle.QueryInterface(ppShape);
      }
      STDMETHOD(ComputePrecamber)(Float64 Xs, Float64* pPrecamber) override { *pPrecamber = 4 * m_Precamber * (Xs / 100.0) * (1 - Xs / 100.0); return S_OK; }

      // not used by the strand model
      STDMETHOD(get_Length)(Float64*) override { return E_NOTIMPL; }
      STDMETHOD(GetVolumeAndSurfaceArea)(Float64*, Float64*) override { return E_NOTIMPL; }
      STDMETHOD(get_InternalSurfaceAreaOfVoids)(Float64*) override { return E_NOTIMPL; }
      STDMETHOD(get_Section)(StageIndexType, Float64, SectionBias, SectionCoordinateSystemType, ISection**) override { return E_NOTIMPL; }
      STDMETHOD(get_PrevSegment)(ISegment**) override { return E_NOTIMPL; }
      STDMETHOD(get_NextSegment)(ISegment**) override { return E_NOTIMPL; }
      STDMETHOD(putref_PrevSegment)(ISegment*) override { return E_NOTIMPL; }
      STDMETHOD(putref_NextSegment)(ISegment*) override { return E_NOTIMPL; }
      STDMETHOD(get_SuperstructureMember)(ISuperstructureMember**) override { return E_NOTIMPL; }
      STDMETHOD(get_GirderLine)(IGirderLine**) override { return E_NOTIMPL; }
      STDMETHOD(get_LayoutLength)(Float64*) override { return E_NOTIMPL; }
      STDMETHOD(get_Profile)(VARIANT_BOOL, IShape**) override { return E_NOTIMPL; }
      STDMETHOD(put_Orientation)(Float64) override { return E_NOTIMPL; }
      STDMETHOD(get_Orientation)(Float64*) override { return E_NOTIMPL; }
      STDMETHOD(SetHaunchDepthFunction)(IHaunchDepthFunction*) override { return E_NOTIMPL; }
      STDMETHOD(ComputeHaunchDepth)(Float64, Float64*) override { return E_NOTIMPL; }
      STDMETHOD(put_Fillet)(Float64) override { return E_NOTIMPL; }
      STDMETHOD(get_Fillet)(Float64*) override { return E_NOTIMPL; }
      STDMETHOD(put_FilletShape)(FilletShape) override { return E_NOTIMPL; }
      STDMETHOD(get_FilletShape)(FilletShape*) override { return E_NOTIMPL; }
      STDMETHOD(put_Precamber)(Float64) override { return E_NOTIMPL; }
      STDMETHOD(get_Precamber)(Float64*) override { return E_NOTIMPL; }
      STDMETHOD(putref_SuperstructureMember)(ISuperstructureMember*) override { return E_NOTIMPL; }
      STDMETHOD(putref_GirderLine)(IGirderLine*) override { return E_NOTIMPL; }
   };

   class StraightGirder : public IPrecastGirder
   {
   public:
      STDMETHOD_(ULONG, AddRef)() override { return 2; }
      STDMETHOD_(ULONG, Release)() override { return 1; }
      STDMETHOD(QueryInterface)(REFIID riid, void** ppv) override
      {
         bool is_supported = (riid == IID_IUnknown || riid == IID_IPrecastGirder);
         *ppv = is_supported ? static_cast<IPrecastGirder*>(this) : nullptr;
         return is_supported ? S_OK : E_NOINTERFACE;
      }
      STDMETHOD(get_GirderLength)(Float64* length) override { *length = 100.0; return S_OK; }

      // not used by the strand model
      STDMETHOD(Initialize)(ISuperstructureMemberSegment*) override { return E_NOTIMPL; }
      STDMETHOD(get_SpanLength)(Float64* length) override { *length = 95.0; return S_OK; }
      STDMETHOD(get_LeftEndDistance)(Float64* distance) override { *distance = 2.0; return S_OK; }
      STDMETHOD(get_RightEndDistance)(Float64* distance) override { *distance = 3.0; return S_OK; }
      STDMETHOD(get_LeftBearingOffset)(Float64*) override { return E_NOTIMPL; }
      STDMETHOD(get_RightBearingOffset)(Float64*) override { return E_NOTIMPL; }
      STDMETHOD(GetEndPoints)(IPoint2d**, IPoint2d**, IPoint2d**, IPoint2d**, IPoint2d**, IPoint2d**) override { return E_NOTIMPL; }
      STDMETHOD(putref_StrandModel)(IStrandModel*) override { return E_NOTIMPL; }
      STDMETHOD(get_StrandModel)(IStrandModel**) override { return E_NOTIMPL; }
      STDMETHOD(putref_Tendons)(ITendonCollection*) override { return E_NOTIMPL; }
      STDMETHOD(get_Tendons)(ITendonCollection**) override { return E_NOTIMPL; }
      STDMETHOD(get_SuperstructureMemberSegment)(ISuperstructureMemberSegment**) override { return E_NOTIMPL; }
      STDMETHOD(get_RebarLayout)(IRebarLayout**) override { return E_NOTIMPL; }
      STDMETHOD(get_ClosureJointRebarLayout)(IRebarLayout**) override { return E_NOTIMPL; }
   };

   TEST_CLASS(TestStrandGridModel)
   {
      RectangularSegment m_Segment;
      StraightGirder m_Girder;
      CComPtr<IStrandGridModel> m_Model;

      static void AddGridPoint(IStrandGrid* pGrid, Float64 x, Float64 y)
      {
         CComPtr<IPoint2d> point;
         Assert::AreEqual(S_OK, point.CoCreateInstance(CLSID_Point2d));
         point->Move(x, y);
         Assert::AreEqual(S_OK, pGrid->AddGridPoint(point));
      }

      // Two grid points: a pair of strands at +/-0.5 and a single strand on the centerline
      static void AddGridPoints(IStrandGrid* pGrid)
      {
         AddGridPoint(pGrid, 0.5, -3.75);
         AddGridPoint(pGrid, 0.0, -3.50);
      }

      static CComPtr<IIndexArray> CreateFill(IndexType first, IndexType second)
      {
         CComPtr<IIndexArray> fill;
         Assert::AreEqual(S_OK, fill.CoCreateInstance(CLSID_IndexArray));
         fill->Add(first);
         fill->Add(second);
         return fill;
      }

      void AssertPosition(IPoint2dCollection* pPoints, IndexType idx, Float64 x, Float64 y)
      {
         CComPtr<IPoint2d> point;
         Assert::AreEqual(S_OK, pPoints->get_Item(idx, &point));
         Float64 px, py;
         point->Location(&px, &py);
         Assert::AreEqual(x, px, 1.0e-9);
         Assert::AreEqual(y, py, 1.0e-9);
      }

      static void AssertCount(IPoint2dCollection* pPoints, IndexType expected)
      {
         IndexType count;
         pPoints->get_Count(&count);
         Assert::IsTrue(expected == count);
      }

   public:
      TEST_METHOD_INITIALIZE(CreateModel)
      {
         Assert::AreEqual(S_OK, m_Model.CoCreateInstance(CLSID_StrandGridModel));

         for (EndType endType : { etStart, etEnd })
         {
            CComPtr<IStrandGrid> straight, temporary, harpedEnd, harpedHP;
            m_Model->get_StraightStrandGrid(endType, &straight);
            m_Model->get_TemporaryStrandGrid(endType, &temporary);
            m_Model->get_HarpedStrandGridEnd(endType, &harpedEnd);
            m_Model->get_HarpedStrandGridHP(endType, &harpedHP);
            for (IStrandGrid* pGrid : { straight.p, temporary.p, harpedEnd.p, harpedHP.p }) AddGridPoints(pGrid);
         }

         Assert::AreEqual(S_OK, m_Model->Initialize(&m_Segment, &m_Girder));

         for (StrandType type : { Straight, Harped, Temporary })
         {
            Assert::AreEqual(S_OK, m_Model->putref_StrandFill(type, CreateFill(2, 0)));
         }
      }

      TEST_METHOD(PositionsWithTheCurrentFill)
      {
         for (StrandType type : { Straight, Harped, Temporary })
         {
            CComPtr<IPoint2dCollection> points;
            Assert::AreEqual(S_OK, m_Model->GetStrandPositions(type, 0.0, &points));
            AssertCount(points, 2);
            AssertPosition(points, 0, -0.5, -3.75);
            AssertPosition(points, 1, 0.5, -3.75);
         }

         // the straight strands don't move along the girder
         CComPtr<IPoint2dCollection> points;
         Assert::AreEqual(S_OK, m_Model->GetStrandPositions(Straight, 50.0, &points));
         AssertCount(points, 2);
         AssertPosition(points, 0, -0.5, -3.75);
         AssertPosition(points, 1, 0.5, -3.75);
      }

      TEST_METHOD(PositionsWithAnotherFill)
      {
         CComPtr<IPoint2dCollection> points;
         Assert::AreEqual(S_OK, m_Model->GetStrandPositionsEx(Straight, 50.0, CreateFill(2, 1), &points));
         AssertCount(points, 3);
         AssertPosition(points, 0, -0.5, -3.75);
         AssertPosition(points, 1, 0.5, -3.75);
         AssertPosition(points, 2, 0.0, -3.50);

         // the fill of the model itself hasn't changed
         StrandIndexType count;
         m_Model->GetStrandCount(Straight, &count);
         Assert::IsTrue(2 == count);
      }

      // The same girder in the native library
      static std::unique_ptr<Native::GirderSegment> CreateNativeSegment(Float64 precamber)
      {
         WBFL::Geometry::PrecastBeam beam;
         beam.SetW1(10); beam.SetW2(0); beam.SetW3(0); beam.SetW4(0); beam.SetW5(10);
         beam.SetD1(0.5); beam.SetD2(0); beam.SetD3(0); beam.SetD4(0); beam.SetD5(0); beam.SetD6(0.5);
         beam.SetHeight(4); beam.SetT1(1); beam.SetT2(1); beam.SetC1(0);
         auto material = std::make_shared<Native::StagedMaterial>();
         material->SetE(0, 1.0);
         material->SetDensity(0, 1.0);
         auto segment = std::make_unique<Native::PrismaticSegment>(Native::SegmentLayout{ 100.0, 0.0, 0.0 }, Native::FlangedGirderSection(beam), material);
         segment->SetPrecamber(precamber);
         return segment;
      }

      static std::vector<WBFL::Geometry::Point2d> Pair(Float64 y) { return { { -0.5, y }, { 0.5, y } }; }

      void AssertSameStrands(StrandType type, const Native::StrandPath& path, const Native::GirderSegment& segment, Float64 Xs)
      {
         CComPtr<IPoint2dCollection> points;
         Assert::AreEqual(S_OK, m_Model->GetStrandPositions(type, Xs, &points));
         const auto strands = path.GetStrands(segment, Xs);
         AssertCount(points, strands.size());
         for (IndexType i = 0; i < strands.size(); i++) AssertPosition(points, i, strands[i].X(), strands[i].Y());
      }

      // Brice, Seguirant, Mizumori and Khaleghi, "Fabrication and design of precambered precast, prestressed concrete bridge girders",
      // PCI Journal, May-June 2020: straight strands follow the profile of the girder
      TEST_METHOD(NativeStraightStrandsWithPrecamber)
      {
         m_Model->put_StraightStrandProfileType(FollowGirder);
         const Native::StrandPath path({ { 0.0, Pair(-3.75) }, { 100.0, Pair(-3.75) } }, Native::StrandPath::Alignment::FollowsGirder);
         for (Float64 precamber : { 0.0, 1.5, -0.8 })
         {
            m_Segment.m_Precamber = precamber;
            const auto segment = CreateNativeSegment(precamber);
            for (Float64 Xs = 0.0; Xs <= 100.0; Xs += 4.0) AssertSameStrands(Straight, path, *segment, Xs);
         }
      }

      // Harped strands are straight between the harping points
      TEST_METHOD(NativeHarpedStrandsWithPrecamber)
      {
         using Points = Native::HarpingPoints;
         m_Model->put_EndHarpingPointReference(hprEndOfGirder);
         m_Model->put_EndHarpingPointMeasure(hpmAbsoluteDistance);
         m_Model->SetEndHarpingPoints(0.0, 0.0);
         m_Model->put_HarpingPointMeasure(hpmFractionOfSpanLength);

         // the strands are higher at the ends
         for (EndType endType : { etStart, etEnd })
         {
            CComPtr<IStrandGrid> grid;
            m_Model->get_HarpedStrandGridEnd(endType, &grid);
            CComQIPtr<IStrandGridFiller>(grid)->SetStrandAdjustment(0.0, 3.0);
         }

         const std::pair<HarpPointReference, Points::Reference> references[]{ { hprEndOfGirder, Points::Reference::EndOfGirder }, { hprCenterOfGirder, Points::Reference::CenterOfGirder }, { hprBearing, Points::Reference::Bearing } };
         for (const auto& [com_reference, reference] : references)
         {
            m_Model->put_HarpingPointReference(com_reference);
            m_Model->SetHarpingPoints(0.4, 0.3);
            const auto [hp1, hp2] = Points{ 0.4, 0.3, reference, Points::Measure::FractionOfSpanLength }.GetLocations(100.0, 2.0, 3.0);
            Float64 com_hp1, com_hp2;
            Assert::AreEqual(S_OK, m_Model->GetHarpingPointLocations(&com_hp1, &com_hp2));
            Assert::AreEqual(com_hp1, hp1, 1.0e-9);
            Assert::AreEqual(com_hp2, hp2, 1.0e-9);

            const Native::StrandPath path({ { 0.0, Pair(-0.75) }, { hp1, Pair(-3.75) }, { hp2, Pair(-3.75) }, { 100.0, Pair(-0.75) } }, Native::StrandPath::Alignment::Straight);
            for (Float64 precamber : { 0.0, 1.5, -0.8 })
            {
               m_Segment.m_Precamber = precamber;
               const auto segment = CreateNativeSegment(precamber);
               Native::GirderStrands strands(*segment);
               strands.SetStrands(Native::StrandType::Harped, path);
               for (Float64 Xs = 0.0; Xs <= 100.0; Xs += 4.0)
               {
                  AssertSameStrands(Harped, path, *segment, Xs);
                  if (hp1 < Xs && Xs < hp2) continue; // COM has no slope between the harping points
                  Float64 max, average; // run per rise
                  m_Model->ComputeMaxHarpedStrandSlope(Xs, &max);
                  m_Model->ComputeAvgHarpedStrandSlope(Xs, &average);
                  if (Xs == 0.0) continue; // the native slope is level before the first section
                  Assert::AreEqual(1 / max, strands.GetMaxSlope(Native::StrandType::Harped, Xs), 1.0e-9);
                  Assert::AreEqual(1 / average, strands.GetAverageSlope(Native::StrandType::Harped, Xs), 1.0e-9);
               }
            }
         }
      }

#if defined _DEBUG && !defined __SANITIZE_ADDRESS__ // needs the C run time's debug heap
      // Each request for the positions of the current fill gets a copy of the fill, which was never released.
      TEST_METHOD(PositionsDoNotLeak)
      {
         for (StrandType type : { Straight, Harped, Temporary })
         {
            {
               CComPtr<IPoint2dCollection> points; // the first request fills the caches
               m_Model->GetStrandPositions(type, 0.0, &points);
            }

            _CrtMemState before, after;
            _CrtMemCheckpoint(&before);
            for (int i = 0; i < 100; i++)
            {
               CComPtr<IPoint2dCollection> points;
               m_Model->GetStrandPositions(type, 0.0, &points);
            }
            _CrtMemCheckpoint(&after);
            Assert::AreEqual(before.lCounts[_NORMAL_BLOCK], after.lCounts[_NORMAL_BLOCK]);
         }
      }
#endif
   };
}
