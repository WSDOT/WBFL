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
#pragma once

// A girder line with lengths only, so a segment can be tested without a bridge.
// The end of the segment is 1 from the pier at both ends.
class ATL_NO_VTABLE CFakeGirderLine : public CComObjectRootEx<CComSingleThreadModel>, public IGirderLine
{
public:
   static CComPtr<IGirderLine> Create(Float64 length)
   {
      auto* line = new CComObjectNoLock<CFakeGirderLine>; // the tests have no ATL module to lock
      line->m_Length = length;
      return CComPtr<IGirderLine>(line);
   }

   BEGIN_COM_MAP(CFakeGirderLine)
      COM_INTERFACE_ENTRY(IGirderLine)
   END_COM_MAP()

   STDMETHOD(get_GirderLength)(Float64* pLength) override { *pLength = m_Length; return S_OK; }
   STDMETHOD(get_SpanLength)(Float64* pLength) override { *pLength = m_Length; return S_OK; }
   STDMETHOD(get_LayoutLength)(Float64* pLength) override { *pLength = m_Length + 2.0; return S_OK; }
   STDMETHOD(get_BearingOffset)(EndType, Float64* pOffset) override { *pOffset = 1.0; return S_OK; }
   STDMETHOD(get_EndDistance)(EndType, Float64* pDistance) override { *pDistance = 0.0; return S_OK; }

   STDMETHOD(get_ID)(IDType*) override { return E_NOTIMPL; }
   STDMETHOD(get_StartPier)(IPierLine**) override { return E_NOTIMPL; }
   STDMETHOD(get_EndPier)(IPierLine**) override { return E_NOTIMPL; }
   STDMETHOD(get_PierPoint)(EndType, IPoint2d**) override { return E_NOTIMPL; }
   STDMETHOD(get_BearingPoint)(EndType, IPoint2d**) override { return E_NOTIMPL; }
   STDMETHOD(get_EndPoint)(EndType, IPoint2d**) override { return E_NOTIMPL; }
   STDMETHOD(GetEndPoints)(IPoint2d**, IPoint2d**, IPoint2d**, IPoint2d**, IPoint2d**, IPoint2d**) override { return E_NOTIMPL; }
   STDMETHOD(get_Path)(IPath**) override { return E_NOTIMPL; }
   STDMETHOD(get_Direction)(IDirection**) override { return E_NOTIMPL; }

private:
   Float64 m_Length = 0;
};
