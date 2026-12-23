#pragma once

#include <WBFLGenericBridge.h>
#include <WBFLGeometry.h>

namespace StabilityUnitTests
{
   // Provides a rectangular girder with one row of #5 bars at the top, for the higher tension stress limit
   class BondedReinforcement : public WBFL::Stability::IAlternateTensStressDataProvider
   {
   public:
      BondedReinforcement(Float64 width, Float64 height, Float64 fy, IndexType nBars) : m_Width(width), m_Height(height), m_Fy(fy), m_nBars(nBars) {}

      HRESULT GetGirderShape(Float64 /*Xs*/, IShape** ppShape) override
      {
         CComPtr<IRectangle> rect;
         HRESULT hr = rect.CoCreateInstance(CLSID_Rect);
         if (FAILED(hr)) return hr;
         rect->put_Width(m_Width);
         rect->put_Height(m_Height);
         return rect->QueryInterface(ppShape);
      }

      HRESULT CreateRebarSection(Float64 /*Xs*/, IRebarSection** ppSection) override
      {
         CComPtr<IRebarSection> section;
         HRESULT hr = section.CoCreateInstance(CLSID_RebarSection);
         if (FAILED(hr)) return hr;
         for (IndexType i = 0; i < m_nBars; i++)
         {
            CComPtr<IRebar> rebar;
            rebar.CoCreateInstance(CLSID_Rebar);
            rebar->Init(CComBSTR("#5"), 200.0e9, 7850.0, 1.5 * m_Fy, m_Fy, 0.0159, 0.0002, 0);
            CComPtr<IPoint2d> point; // from the top center of the girder
            point.CoCreateInstance(CLSID_Point2d);
            point->Move(m_Width * ((i + 0.5) / m_nBars - 0.5), -0.05);
            CComPtr<IRebarSectionItem> item;
            item.CoCreateInstance(CLSID_RebarSectionItem);
            item->Init(point, 10.0, 10.0, htNone, htNone, rebar);
            section->Add(item);
         }
         return section.CopyTo(ppSection);
      }

   private:
      Float64 m_Width, m_Height, m_Fy;
      IndexType m_nBars;
   };
}
