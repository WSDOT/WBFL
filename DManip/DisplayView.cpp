///////////////////////////////////////////////////////////////////////
// DManip - Direct Manipulation Framework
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

#include "pch.h"
#include <System\Logger.h>
#include <DManip/DisplayView.h>
#include <DManip/DisplayMgrImpl.h>
#include <DManip/MappingImpl.h>
#include <DManip/TaskFactory.h>
#include <Colors.h>
#include <math.h>
#include <exception>

#include <ShellScalingApi.h> // needed for Per Monitor DPI information

#if defined _DEBUG
#include "Helpers.h"
#endif

// function to determine percent difference
static bool PassedPD(Float64 datum, Float64 test, Float64 minPD, Float64 Tolerance)
{
   PRECONDITION(datum>=0.0);
   PRECONDITION(test>=0.0);
   PRECONDITION(minPD>0.0);
   PRECONDITION(Tolerance>0.0);

   if (Tolerance < datum)
   {
      Float64 pd = fabs(datum-test)/datum;

      return pd<minPD;
   }
   else
   {
      return fabs(datum-test)<Tolerance;
   }
}


/////////////////////////////////////////////////////////////////////////////
// CDisplayView

IMPLEMENT_DYNCREATE(CDisplayView, CScrollView)

CDisplayView::CDisplayView()
:CDisplay(this)
{
   m_pDispMgr = WBFL::DManip::DisplayMgr::Create();

   auto task_factory = std::make_shared<WBFL::DManip::TaskFactory>();
   m_pDispMgr->SetTaskFactory(task_factory);

   // create mappings for screen and printer
   m_pPrinterMapping = std::make_shared<WBFL::DManip::Mapping>();
   m_pPrinterCoordinateMap = std::dynamic_pointer_cast<WBFL::DManip::iCoordinateMap>(m_pPrinterMapping);

   m_pScreenMapping = std::make_shared<WBFL::DManip::Mapping>();
   m_pScreenCoordinateMap = std::dynamic_pointer_cast<WBFL::DManip::iCoordinateMap>(m_pScreenMapping);

   // default to screen at first
   m_IsPrinting = false;
   m_pMapping       = m_pScreenMapping;
   m_pCoordinateMap = m_pScreenCoordinateMap;
}

CDisplayView::~CDisplayView()
{
   m_pDispMgr->ClearDisplayLists(); // causes this display view to unregister from the display lists
#if defined _DEBUG
   m_pDispMgr.reset(); // must force display manager to release otherwise the records wont be empty
   CHECK(CircularRefDebugger::GetRecordCount((Uint64)this) == 0); // if this fires, there is a circular referenee problem and objects aren't destroyed 
#endif
}

LRESULT CDisplayView::WindowProc(UINT message, WPARAM wParam, LPARAM lParam)
{
   try
   {
      return CScrollView::WindowProc(message, wParam, lParam);
   }
   catch (CException*)
   {
      if (OnWindowProcException(message, std::current_exception())) return 0;
      throw; // MFC's AfxCallWndProc handles these
   }
   catch (...) // conformance: a window-procedure guard; the application presents the failure (DisplayView.h)
   {
      // The name is also in EAF's EAFUIBoundary.cpp (DManip doesn't link EAF)
      static const UINT msgException = ::RegisterWindowMessage(_T("WBFL.WindowProcException"));

      std::exception_ptr ex = std::current_exception();
      if (OnWindowProcException(message, ex)) return 0;

      HWND hTop = ::GetAncestor(m_hWnd, GA_ROOT);
      if (msgException == 0 || hTop == nullptr || hTop == m_hWnd || ::SendMessage(hTop, msgException, (WPARAM)message, (LPARAM)&ex) == FALSE)
      {
         throw; // nothing took it
      }

      if (message == WM_PAINT)
      {
         ::ValidateRect(m_hWnd, nullptr); // so the failure isn't repeated again and again
      }
      return message == WM_CREATE ? -1 : 0;
   }
}

BEGIN_MESSAGE_MAP(CDisplayView, CScrollView)
	//{{AFX_MSG_MAP(CDisplayView)
	ON_WM_CREATE()
	ON_WM_LBUTTONDOWN()
	ON_WM_LBUTTONUP()
	ON_WM_LBUTTONDBLCLK()
	ON_WM_RBUTTONDOWN()
	ON_WM_RBUTTONUP()
	ON_WM_RBUTTONDBLCLK()
	ON_WM_MOUSEMOVE()
   ON_WM_MOUSEWHEEL()
   ON_WM_KEYDOWN()
   ON_WM_DESTROY()
	ON_WM_PAINT()
   ON_WM_CONTEXTMENU()
	//}}AFX_MSG_MAP
   ON_NOTIFY_EX_RANGE(TTN_NEEDTEXT,0,0xFFFF,OnNeedToolTipText)
   ON_WM_SIZE()
END_MESSAGE_MAP()

/////////////////////////////////////////////////////////////////////////////
// CDisplayView drawing

void CDisplayView::OnInitialUpdate()
{
   CScrollView::OnInitialUpdate();

   // set up initial mapping for logical size
   CRect rect;
   GetClientRect(&rect);
   CSize size = rect.Size();
   SetScrollSizes(MM_TEXT,size,CScrollView::sizeDefault,CScrollView::sizeDefault);

   SetLogicalViewRect(MM_TEXT, rect);
}

INT_PTR CDisplayView::OnToolHitTest(CPoint point,TOOLINFO* pTI) const
{
   INT_PTR retval = CView::OnToolHitTest(point,pTI);
   if ( retval < 0 )
   {
      // NOTE: MFC defines this as a const method. There is nothing we
      // can do about that. In order to get this method to work we need
      // to cast away constness. Be very careful to make sure constness is
      // preserved when working with this method.
      CDisplayView* pMe = const_cast<CDisplayView*>(this);

      CDManipClientDC dc(pMe);
      CPoint logPoint(point);
      dc.DPtoLP(&logPoint);
      retval = pMe->m_pDispMgr->OnToolHitTest(logPoint,pTI);

      if ( 0 < retval )
      {
         CPoint tl(pTI->rect.left,pTI->rect.top);
         CPoint br(pTI->rect.right,pTI->rect.bottom);

         dc.LPtoDP(&tl);
         dc.LPtoDP(&br);

         pTI->rect.left = tl.x;
         pTI->rect.top  = tl.y;

         pTI->rect.right = br.x;
         pTI->rect.bottom = br.y;
      }
   }
   return retval;
}

void CDisplayView::OnDraw(CDC* pDC)
{
   int nBkMode = pDC->SetBkMode(TRANSPARENT);
#if defined(_DEBUG)
//   m_pDispMgr->DrawGravityWells(pDC);
#endif 

   // Delegate
   m_pDispMgr->DrawDisplayObjects(pDC);

   pDC->SetBkMode(nBkMode);

//#if defined _DEBUG
//   CPen redPen(PS_SOLID,3,RGB(0,0,255));
//   CPen* pOldPen = pDC->SelectObject(&redPen);
//   // Draw coordinate axes
//   Float64 xmin = -1000;
//   Float64 xmax =  1000;
//   Float64 ymin = -1000;
//   Float64 ymax =  1000;
//
//   LONG lx1,ly1;
//   LONG lx2,ly2;
//   m_pCoordinateMap->WPtoLP(0,ymin,&lx1,&ly1);
//   m_pCoordinateMap->WPtoLP(0,ymax,&lx2,&ly2);
//   pDC->MoveTo(lx1,ly1);
//   pDC->LineTo(lx2,ly2);
//
//   m_pCoordinateMap->WPtoLP(xmin,0,&lx1,&ly1);
//   m_pCoordinateMap->WPtoLP(xmax,0,&lx2,&ly2);
//   pDC->MoveTo(lx1,ly1);
//   pDC->LineTo(lx2,ly2);
//
//   m_pCoordinateMap->WPtoLP(0,0,&lx1,&ly1);
//   pDC->SetTextAlign(TA_BASELINE | TA_LEFT);
//   pDC->TextOut(lx1,ly1,"Origin");
//
//   pDC->SelectObject(pOldPen);
//#endif
}

/////////////////////////////////////////////////////////////////////////////
// CDisplayView diagnostics

#ifdef _DEBUG
void CDisplayView::AssertValid() const
{
	CScrollView::AssertValid();
}

void CDisplayView::Dump(CDumpContext& dc) const
{
	CScrollView::Dump(dc);
}
#endif //_DEBUG

/////////////////////////////////////////////////////////////////////////////
// CDisplayView message handlers
int CDisplayView::OnCreate(LPCREATESTRUCT lpCreateStruct)
{
   if (CScrollView::OnCreate(lpCreateStruct) == -1)
		return -1;

   m_pDispMgr->SetDisplay(this);

   return 0;
}

void CDisplayView::OnLButtonDown(UINT nFlags, CPoint point) 
{
   // Convert the point to logical coordinates
   CPoint logPoint = point;
   CDManipClientDC dc(this);
   dc.DPtoLP(&logPoint);

   if ( !m_pDispMgr->OnLButtonDown(nFlags,logPoint) )
      HandleLButtonDown(nFlags,logPoint);

	CScrollView::OnLButtonDown(nFlags, point);
}

void CDisplayView::OnLButtonUp(UINT nFlags, CPoint point) 
{
   // Convert the point to logical coordinates
   CPoint logPoint = point;
   CDManipClientDC dc(this);
   dc.DPtoLP(&logPoint);

   if ( !m_pDispMgr->OnLButtonUp(nFlags,logPoint) )
      HandleLButtonUp(nFlags,logPoint);

	CScrollView::OnLButtonUp(nFlags, point);
}

void CDisplayView::OnLButtonDblClk(UINT nFlags, CPoint point) 
{
   // Convert the point to logical coordinates
   CPoint logPoint = point;
   CDManipClientDC dc(this);
   dc.DPtoLP(&logPoint);

   if ( !m_pDispMgr->OnLButtonDblClk(nFlags,logPoint) )
      HandleLButtonDblClk(nFlags,logPoint);

	CScrollView::OnLButtonDblClk(nFlags, point);
}

void CDisplayView::OnRButtonDown(UINT nFlags, CPoint point) 
{
   // Convert the point to logical coordinates
   CPoint logPoint = point;
   CDManipClientDC dc(this);
   dc.DPtoLP(&logPoint);

   if ( !m_pDispMgr->OnRButtonDown(nFlags,logPoint) )
      HandleRButtonDown(nFlags,logPoint);

	CScrollView::OnRButtonDown(nFlags, point);
}

void CDisplayView::OnRButtonUp(UINT nFlags, CPoint point) 
{
   // Convert the point to logical coordinates
   CPoint logPoint = point;
   CDManipClientDC dc(this);
   dc.DPtoLP(&logPoint);

   if ( !m_pDispMgr->OnRButtonUp(nFlags,logPoint) )
      HandleRButtonUp(nFlags,logPoint);

	CScrollView::OnRButtonUp(nFlags, point);
}

void CDisplayView::OnRButtonDblClk(UINT nFlags, CPoint point) 
{
   // Convert the point to logical coordinates
   CPoint logPoint = point;
   CDManipClientDC dc(this);
   dc.DPtoLP(&logPoint);

   if ( !m_pDispMgr->OnRButtonDblClk(nFlags,logPoint) )
      HandleRButtonDblClk(nFlags,logPoint);

	CScrollView::OnRButtonDblClk(nFlags, point);
}

void CDisplayView::OnMouseMove(UINT nFlags, CPoint point)
{
   // Convert the point to logical coordinates
   CPoint logPoint = point;
   CDManipClientDC dc(this);
   dc.DPtoLP(&logPoint);

   if ( !m_pDispMgr->OnMouseMove(nFlags,logPoint) )
      HandleMouseMove(nFlags,logPoint);

	CScrollView::OnMouseMove(nFlags, point);
}

BOOL CDisplayView::OnMouseWheel(UINT nFlags, short zDelta, CPoint point)
{
   // Convert the point to logical coordinates
   CPoint logPoint = point;
   CDManipClientDC dc(this);
   dc.DPtoLP(&logPoint);

   if ( !m_pDispMgr->OnMouseWheel(nFlags,zDelta,logPoint) )
      HandleMouseWheel(nFlags,zDelta,logPoint);

	return CScrollView::OnMouseWheel(nFlags, zDelta, point);
}

void CDisplayView::OnKeyDown(UINT nChar, UINT nRepCnt, UINT nFlags)
{
   CDManipClientDC dc(this);
   if ( !m_pDispMgr->OnKeyDown(nChar,nRepCnt,nFlags) )
      HandleKeyDown(nChar,nRepCnt,nFlags);

	CScrollView::OnKeyDown(nChar,nRepCnt,nFlags);
}

void CDisplayView::OnContextMenu(CWnd* pWnd,CPoint screenPoint)
{
   if ( !m_pDispMgr->OnContextMenu(pWnd,screenPoint) )
      HandleContextMenu(pWnd,screenPoint);

	CScrollView::OnContextMenu(pWnd, screenPoint);
}

BOOL CDisplayView::OnNeedToolTipText(UINT id,NMHDR* pNMHDR,LRESULT* pResult)
{
   return m_pDispMgr->OnNeedToolTipText(id,pNMHDR,pResult);
}

DROPEFFECT CDisplayView::OnDragEnter(COleDataObject* pDataObject, DWORD dwKeyState, CPoint point) 
{
   // Convert the point to logical coordinates
   CPoint logPoint = point;
   CDManipClientDC dc(this);
   dc.DPtoLP(&logPoint);

   DROPEFFECT de = m_pDispMgr->OnDragEnter(pDataObject,dwKeyState,logPoint);

   if ( de == DROPEFFECT_NONE )
	   de = CScrollView::OnDragEnter(pDataObject, dwKeyState, point);

   return de;
}

void CDisplayView::OnDragLeave() 
{
   m_pDispMgr->OnDragLeave();
   CScrollView::OnDragLeave();
}

DROPEFFECT CDisplayView::OnDragOver(COleDataObject* pDataObject, DWORD dwKeyState, CPoint point) 
{
   // Convert the point to logical coordinates
   CPoint logPoint = point;
   CDManipClientDC dc(this);
   dc.DPtoLP(&logPoint);

   DROPEFFECT de = m_pDispMgr->OnDragOver(pDataObject,dwKeyState,logPoint);

   if ( de == DROPEFFECT_NONE )
      de = CScrollView::OnDragOver(pDataObject,dwKeyState,point);

   return de;
}

BOOL CDisplayView::OnDrop(COleDataObject* pDataObject, DROPEFFECT dropEffect, CPoint point) 
{
   // Convert the point to logical coordinates
   CPoint logPoint = point;
   CDManipClientDC dc(this);
   dc.DPtoLP(&logPoint);

   BOOL bDropped = m_pDispMgr->OnDrop(pDataObject,dropEffect,logPoint);

   if ( !bDropped )
      bDropped = CScrollView::OnDrop(pDataObject,dropEffect,point);

   return bDropped;
}

DROPEFFECT CDisplayView::OnDragScroll( DWORD dwKeyState, CPoint point )
{
   // Convert the point to logical coordinates
   CPoint logPoint = point;
   CDManipClientDC dc(this);
   dc.DPtoLP(&logPoint);

   DROPEFFECT de = m_pDispMgr->OnDragScroll(dwKeyState,logPoint);
   if ( de == DROPEFFECT_NONE )
      de = CScrollView::OnDragScroll(dwKeyState,point);

   return de;
}

void CDisplayView::OnSize(UINT nType, int cx, int cy)
{
   CScrollView::OnSize(nType, cx, cy);

   auto rect = GetAdjustedWorldViewRect();
   CDisplay::CenterOnPoint(rect.Center(), false);
}

void CDisplayView::ActivateCenterOnPointTask()
{
   auto task = m_pDispMgr->GetTaskFactory()->CreateCenterOnPointTask(this);
   m_pDispMgr->SetTask(task);
}

void CDisplayView::ActivateZoomTask()
{
   auto task = m_pDispMgr->GetTaskFactory()->CreateZoomTask(this, nullptr, GREEN);
   m_pDispMgr->SetTask(task);
}


void CDisplayView::Zoom(Float64 factor, bool reDraw)
{
   if (factor<=0.0)
   {
      ATLASSERT(false);
      return;
   }
   
   // need to zoom from adjusted space so we are centered properly
   auto rect = GetAdjustedWorldViewRect();
   auto wid = rect.Width();
   auto hgt = rect.Height();

   Float64 new_wid = wid/factor;
   Float64 new_hgt = hgt/factor;

   Float64 wneed = (new_wid - wid)/2.0;
   Float64 hneed = (new_hgt - hgt)/2.0;

   rect.Inflate(wneed, hneed);

   SetWorldViewRect(rect);

   auto view_rect = GetAdjustedLogicalViewRect();
   SetScrollSizes(MM_TEXT, view_rect.Size(), CScrollView::sizeDefault, CScrollView::sizeDefault);

   if (reDraw)
      Invalidate();
}

void CDisplayView::ScaleToFit(bool reDraw)
{
   // create fresh dc for mapper in GetBoundingBox if we are not printing
   CDManipClientDC dc2(this);

   // bounding box computation is iterative. Iterate until box size on consecutive iterations
   // is within 2 percent
   Float64 pd_tolerance = 0.002;
   IndexType max_iter = 10;

   // Tricky: Things get weird if the windows is shrunken to far.
   // we can run into numerical problems with the mapper if the extents become too large. Modify
   // current world origin and extents to reasonable values so we are more likely to converge on a good solution
   m_pMapping->SetWorldOrg(0.0, 0.0);
   m_pMapping->SetWorldExt(1.0, 1.0);

   Float64 orig_width = 0.0;
   Float64 orig_height = 0.0;

   for (IndexType it = 0; it<max_iter; it++)
   {
      auto rect = m_pDispMgr->GetBoundingBox(false);
      CDisplay::Zoom(rect,false);

      auto wid = rect.Width();
      auto hgt = rect.Height();

      // test if we passed tolerance
      if (it+1 == max_iter ||
          PassedPD(wid, orig_width,  pd_tolerance, 1.0e-4) &&
          PassedPD(hgt, orig_height, pd_tolerance, 1.0e-4) )
      {
         WBFL_LOG(_T("WBFL.DManip"), Trace, _T("Found bounding rect after {} iterations"), it);
         break;
      }
      else 
      {
         orig_width  = wid;
         orig_height = hgt;
      }
   }

   if (reDraw)
   {
      Invalidate();
   }
}

CRect CDisplayView::GetAdjustedLogicalViewRect()
{
   auto [lex, ley] = m_pMapping->GetAdjustedLogicalExt();
   auto [lox, loy] = m_pMapping->GetLogicalOrg();

   CRect rect(lox, loy, lox+lex, loy+ley);
   rect.NormalizeRect();
   return rect;
}

WBFL::Geometry::Rect2d CDisplayView::GetAdjustedWorldViewRect()
{
   const auto& org = m_pMapping->GetWorldOrg();
   auto ext = m_pMapping->GetAdjustedWorldExt();
   WBFL::Geometry::Rect2d wrect(org, ext);
   return wrect;
}

void CDisplayView::SetMappingMode(WBFL::DManip::MapMode mm, bool reDraw)
{
   m_pMapping->SetMappingMode(mm);

   if (reDraw)
      Invalidate();
}

WBFL::DManip::MapMode CDisplayView::GetMappingMode()
{
   return m_pMapping->GetMappingMode();
}

void CDisplayView::SetLogicalViewRect(int mapMode, CRect rect)
{
   SetMapMode(mapMode);
   
   // assume that bottom of rect is always origin
   m_pMapping->SetLogicalOrg(rect.left, rect.bottom);
   m_pMapping->SetLogicalExt(rect.right-rect.left, rect.top-rect.bottom);
}

RECT CDisplayView::GetLogicalViewRect()
{
   POINT org = m_pMapping->GetLogicalOrg();
   SIZE ext = m_pMapping->GetLogicalExt();

   RECT rect;
   rect.left = org.x;
   rect.bottom = org.y;
   rect.right = rect.left + ext.cx;
   rect.top   = rect.bottom + ext.cy;

   return rect;
}


void CDisplayView::OnPrepareDC(CDC* pDC, CPrintInfo* pInfo)
{
   CScrollView::OnPrepareDC(pDC,pInfo);

   pDC->SetMapMode(GetMapMode());
   m_pMapping->PrepareDC(pDC);
}

void CDisplayView::OnDestroy()
{
   CScrollView::OnDestroy();
}

void CDisplayView::OnEndPrinting(CDC* pDC, CPrintInfo* pInfo) 
{
	CScrollView::OnEndPrinting(pDC, pInfo);

   // clean up print DC. 
   m_IsPrinting = false;
   m_pMapping->CleanUpPrintDC(pDC);

   // restore mapping to screen
   m_pMapping       = m_pScreenMapping;
   m_pCoordinateMap = m_pScreenCoordinateMap;


   Invalidate();
}

void CDisplayView::OnBeginPrinting(CDC* pDC, CPrintInfo* pInfo,CRect rcDraw)
{
   m_IsPrinting = true;
   m_PrintingRect = rcDraw;

   CRgn clip;
   clip.CreateRectRgnIndirect(&rcDraw);
   pDC->SelectClipRgn(&clip);

   OnBeginPrinting(pDC,pInfo);
}

void CDisplayView::OnBeginPrinting(CDC* pDC, CPrintInfo* pInfo) 
{
   // Set up printer mapping to scale to the current clip box or to the 
   // physical extents of the printer of none has been defined
   // Get logical extents of device rect
   CRect box;
   pDC->GetClipBox(&box);
   if (!box.IsRectEmpty())
   {
      pDC->DPtoLP(&box);
   }
   else
   {
      // no clip box or drawing rect has been specified
      // draw to the full extents of the printer
      LONG dex = pDC->GetDeviceCaps(PHYSICALWIDTH);
      LONG dey = pDC->GetDeviceCaps(PHYSICALHEIGHT);
      LONG dox = pDC->GetDeviceCaps(PHYSICALOFFSETX);
      LONG doy = pDC->GetDeviceCaps(PHYSICALOFFSETY);

      box.left   = dox;
      box.top    = doy;
      box.right  = dex - 2*dox;
      box.bottom = dey - 2*doy;

      pDC->DPtoLP(&box);
   }

   m_IsPrinting = true;
   m_PrintingRect = box;

   m_pPrinterMapping->SetLogicalOrg(box.left, box.bottom);
   m_pPrinterMapping->SetLogicalExt(box.right-box.left, 
                             box.top-box.bottom);
	
   // set world extents and center so that center of screen is at center of view
   const auto& worg = m_pMapping->GetWorldOrg();
   const auto& wext = m_pMapping->GetWorldExt();
   auto mode = m_pMapping->GetMappingMode();

   m_pPrinterMapping->SetWorldOrg(worg);
   m_pPrinterMapping->SetWorldExt(wext);
   m_pPrinterMapping->SetMappingMode(mode);

   auto [c, angle] = m_pMapping->GetRotation();
   m_pPrinterMapping->SetRotation(c, angle);

   auto ext = m_pMapping->GetAdjustedWorldExt();

   auto wc = worg + ext / 2;  // center of screen - adjusted world

   // set mapping to printer - to be set back in OnEndPrinting
   m_pMapping       = m_pPrinterMapping;
   m_pCoordinateMap = m_pPrinterCoordinateMap;

   CDisplay::CenterOnPoint(wc);

	CScrollView::OnBeginPrinting(pDC, pInfo);
}

void CDisplayView::OnPaint() 
{
	CPaintDC dc(this); // device context for painting
	
	OnPrepareDC(&dc);
	OnDraw(&dc);
   OnCleanUpDC(&dc);
}

void CDisplayView::HandleLButtonDown(UINT nFlags, CPoint logPoint)
{
   // Do nothing
}

void CDisplayView::HandleLButtonUp(UINT nFlags, CPoint logPoint)
{
   // Do nothing
}

void CDisplayView::HandleLButtonDblClk(UINT nFlags, CPoint logPoint)
{
   // Do nothing
}

void CDisplayView::HandleRButtonDown(UINT nFlags, CPoint logPoint)
{
   // Do nothing
}

void CDisplayView::HandleRButtonUp(UINT nFlags, CPoint logPoint)
{
   // Do nothing
}

void CDisplayView::HandleRButtonDblClk(UINT nFlags, CPoint logPoint)
{
   // Do nothing
}

void CDisplayView::HandleMouseMove(UINT nFlags, CPoint logPoint)
{
   // Do nothing
}

void CDisplayView::HandleMouseWheel(UINT nFlags, short zDelta, CPoint logPoint)
{
   // Do nothing
}

void CDisplayView::HandleKeyDown(UINT nChar, UINT nRepCnt, UINT nFlags)
{
   // Do nothing
}

void CDisplayView::HandleContextMenu(CWnd* pWnd,CPoint logPoint)
{
   // Do nothing
}
