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

namespace GenericBridgeToolsUnitTests
{
   // Stand-ins for the parts of the bridge that the strand model asks for its geometry. They live as long as the test,
   // so they don't count references. Everything the strand model doesn't use returns E_NOTIMPL.

   // A segment with a rectangular section and no precamber
   class RectangularSegment : public ISuperstructureMemberSegment
   {
   public:
      Float64 m_Height = 4.0;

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
      STDMETHOD(ComputePrecamber)(Float64, Float64* pPrecamber) override { *pPrecamber = 0.0; return S_OK; }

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
      STDMETHOD(get_SpanLength)(Float64*) override { return E_NOTIMPL; }
      STDMETHOD(get_LeftEndDistance)(Float64*) override { return E_NOTIMPL; }
      STDMETHOD(get_RightEndDistance)(Float64*) override { return E_NOTIMPL; }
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
