///////////////////////////////////////////////////////////////////////
// Graphing - Line graph plotting and graph definition management library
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

#include "stdafx.h"
#include "GraphTool.h"
#include <MathEx.h>
#include <ShellScalingApi.h> // needed for Per Monitor DPI information


using namespace WBFL::Graphing;

//======================== OPERATORS  =======================================
//======================== OPERATIONS =======================================

void GraphTool::TextOutRotated(HDC hDC, LONG x, LONG y, LONG rotation, 
                                 LPCTSTR lpszText, LONG textlen, 
                                 LONG nPointSize, LPCTSTR lpszFacename)
{
   if (textlen<=0) return;

   HFONT new_font = CreateRotatedFont( hDC, rotation,nPointSize, lpszFacename);
   int old_bk = ::SetBkMode(hDC,TRANSPARENT);
   HGDIOBJ old_font = ::SelectObject(hDC, new_font);

   ::TextOut(hDC, x, y, lpszText, textlen);

   ::SelectObject(hDC, old_font);
   ::DeleteObject(new_font);
   ::SetBkMode(hDC,old_bk);
}

HFONT GraphTool::CreateRotatedFont(HDC hDC, LONG rotation, LONG nPointSize, LPCTSTR lpszFaceName)
{
   PRECONDITION_NOT_NULL(hDC);

   if (rotation>3600 || rotation<0) 
      rotation %= 3600; 

	LOGFONT logFont;
	memset(&logFont, 0, sizeof(LOGFONT));
	logFont.lfCharSet = DEFAULT_CHARSET;
	logFont.lfHeight = nPointSize;
   logFont.lfEscapement = rotation;
   logFont.lfOrientation= rotation;
	lstrcpyn(logFont.lfFaceName, lpszFaceName, sizeof(logFont.lfFaceName)/sizeof(logFont.lfFaceName[0]));

	// convert nPointSize to logical units based on DC
	POINT pt;
	pt.y = ::GetDeviceCaps(hDC, LOGPIXELSY) * logFont.lfHeight;
	pt.y /= 72;    // 72 points/inch
	::DPtoLP(hDC, &pt, 1);
	POINT ptOrg = { 0, 0 };
	::DPtoLP(hDC, &ptOrg, 1);
	logFont.lfHeight = -abs(pt.y - ptOrg.y);

   // scale font based on monitor DPI scale setting
   HWND hwnd = WindowFromDC(hDC);
   HMONITOR hMonitor = MonitorFromWindow(hwnd, MONITOR_DEFAULTTONEAREST);
   UINT Xdpi = USER_DEFAULT_SCREEN_DPI; // the font isn't scaled if the monitor's DPI isn't available
   UINT Ydpi = USER_DEFAULT_SCREEN_DPI;
   GetDpiForMonitor(hMonitor, MDT_DEFAULT, &Xdpi, &Ydpi);
   CHECK(Xdpi == Ydpi);

   logFont.lfHeight = MulDiv(logFont.lfHeight, Xdpi, USER_DEFAULT_SCREEN_DPI);

	HFONT font = CreateFontIndirect(&logFont);
	CHECK(font != nullptr);
	return font;
}


void GraphTool::CalculateNiceRange(const Float64 originalMin, const Float64 originalMax, bool bOffsetZero,
                        IndexType numberOfSegments,
                        Float64& niceMin, Float64& niceMax,
                        Float64& niceIncrement)
{
   PRECONDITION(0 < numberOfSegments);

   // this is a butt-ugly routine that was converted from fortran - excuse
   // the mess, but it works

   Float64 exponent, factor;

   const IndexType nscale = 9;
   const Float64 prturb = 1.1;
   const Float64 supply[nscale] = {25.0, 20.0, 15.0, 10.0, 5.0, 2.5, 2.0, 1.0, 0.5 };

   niceMin = originalMin;
   niceMax = originalMax;

//  may need to perturb values to make reasonable graph

   if (IsEqual(niceMin,niceMax))
   {
       if (IsZero(niceMin))
       {
           niceMax = 1.0;
       }
       else
       {
           niceMin = niceMin/prturb;
           niceMax = niceMax*prturb;
       }
   }

   if (niceMin > niceMax) // also occurs when equal negative values are perturbed
   {
       Float64 temp = niceMin;
       niceMin = niceMax;
       niceMax = temp;
   }

//     get down to business

   exponent = floor(log10((niceMax - niceMin)/numberOfSegments));
   factor = pow(10.0, exponent);

//     test each scale, from largest to smallest, and keep the smallest one that works.
//     the first scale is used if none of them work. this can only happen when there is one
//     segment and the range has a multiple of every scale in it (like zero)

   Float64 scale_fac = 0, adjusted_min = 0, adjusted_max = 0, need = 0;
   for (IndexType i = 0; i<nscale; i++)
   {
       Float64 test_scale = factor*supply[i];
       Float64 nmin = floor(niceMin/test_scale);
       Float64 nmax = ceil(niceMax/test_scale);

       if (i == 0 || nmax - nmin <= (Float64)numberOfSegments)
       {
           scale_fac = test_scale;
           adjusted_min = nmin*scale_fac;
           adjusted_max = nmax*scale_fac;
           need = nmax - nmin;
       }
   }

   // try to 'shrink' the outer bounds if the original max or min only
   // slightly intrudes into the nice range.

   const Float64 range_tol = (niceMax-niceMin)/300.; // could put this out to interface
                                                    // if very precise graphing were needed.

   if ( adjusted_max-scale_fac+range_tol > niceMax && need>1 )  // shrink upper range if original is
   {                                                            // only slightly above next band.
      adjusted_max -= scale_fac;
      need--;
   }

   if ( adjusted_min+scale_fac-range_tol < niceMin && need>1 )  // shrink lower range
   {
      adjusted_min += scale_fac;
      need--;
   }

// return adjusted max and min

   niceIncrement    = scale_fac;

   niceMin = adjusted_min;
   niceMax = adjusted_max;

   // if we don't want the range to start/end at zero, offset the value by one increment
   if ( bOffsetZero )
   {
      if ( IsZero(niceMin) && !IsZero(niceMax) )
         niceMin -= niceIncrement;

      if ( IsZero(niceMax) && !IsZero(niceMin) )
         niceMax += niceIncrement;
   }
}


std::pair<int, int> GraphTool::GetPowersOf10(Float64 log10Min, Float64 log10Max)
{
   const Float64 tol = 1.0e-9; // the log of a power of 10 isn't always a whole number
   return { (int)ceil(log10Min - tol), (int)floor(log10Max + tol) };
}
