///////////////////////////////////////////////////////////////////////
// Graphing - Line graph plotting and graph management library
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

// Unused code that was in the Graphing library.

// From Graphing/GraphTool.cpp, a static member of GraphTool
void GraphTool::DrawRect(HDC hDC, const PointMapper& mapper, const Rect& rect,
                           COLORREF borderColor, 
                           bool doFill, COLORREF fillColor)
{
   HBRUSH brush     = ::CreateSolidBrush( fillColor );
   HBRUSH old_brush = (HBRUSH)::SelectObject( hDC, brush );

   HPEN pen     = ::CreatePen( PS_SOLID, 1, borderColor);
   HPEN old_pen = (HPEN)::SelectObject( hDC, pen );

   const int num_points=5;
   POINT device_points[num_points]; // closed rect
   LONG  dx,dy;

   Point top_left = rect.TopLeft();
   Point bottom_right = rect.BottomRight();

   mapper.WPtoDP(top_left.X(),top_left.Y(),&dx,&dy);
   device_points[0].x = dx;
   device_points[0].y = dy;
   mapper.WPtoDP(top_left.X(),bottom_right.Y(),&dx,&dy);
   device_points[1].x = dx;
   device_points[1].y = dy;
   mapper.WPtoDP(bottom_right.X(),bottom_right.Y(),&dx,&dy);
   device_points[2].x = dx;
   device_points[2].y = dy;
   mapper.WPtoDP(bottom_right.X(),top_left.Y(),&dx,&dy);
   device_points[3].x = dx;
   device_points[3].y = dy;

   device_points[4] = device_points[0]; // <<<< Force closure

   if (doFill)
   {
      // ALTERNATE is the Windows default, I will set it here
      // anyway just incase someone decides to change the default.
      ::SetPolyFillMode(hDC,ALTERNATE);
      ::Polygon(hDC,device_points,num_points);
   }
   else
   {
      ::Polyline(hDC,device_points,num_points);
   }

   // Cleanup
   ::SelectObject( hDC, old_brush );
   ::DeleteObject( brush );
   ::SelectObject( hDC, old_pen );
   ::DeleteObject( pen );
}

// From Graphing/Label.cpp, members of Label
#if defined _DEBUG
bool Label::AssertValid() const
{
   return true;
}

void Label::Dump(WBFL::Debug::LogContext& os) const
{
   os << "Dump for Label" << WBFL::Debug::endl;
}
#endif // _DEBUG

// From Graphing/Graphing.cpp, left by the project wizard. The library is a DLL.
int _tmain(int argc, TCHAR* argv[], TCHAR* envp[])
{
	int nRetCode = 0;

	// initialize MFC and print and error on failure
	if (!AfxWinInit(::GetModuleHandle(nullptr), nullptr, ::GetCommandLine(), 0))
	{
		// TODO: change error code to suit your needs
		_tprintf(_T("Fatal Error: MFC initialization failed\n"));
		nRetCode = 1;
	}
	else
	{
		// TODO: code your application's behavior here.
	}

	return nRetCode;
}
