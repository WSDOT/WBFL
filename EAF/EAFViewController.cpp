///////////////////////////////////////////////////////////////////////
// EAF - Extensible Application Framework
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
#include <EAF\EAFViewController.h>
#include "EAFViewController.h"

CEAFViewController::CEAFViewController(CMDIChildWnd* pFrame, const std::weak_ptr<const void>& frameLifetime) :
   m_pFrame(pFrame), m_FrameLifetime(frameLifetime)
{
}

CEAFViewController::~CEAFViewController()
{
}

//////////////////////////////////////////
// IEAFViewController
bool CEAFViewController::IsOpen() const
{
   // MFC deletes the frame object when its window is destroyed. m_pFrame must not be
   // used once that has happened, so check that the frame object still exists first.
   return !m_FrameLifetime.expired() && m_pFrame != nullptr && m_pFrame->GetSafeHwnd() != nullptr;
}

void CEAFViewController::Close()
{
   if (IsOpen())
   {
      m_pFrame->DestroyWindow();
   }
}

void CEAFViewController::Minimize()
{
   if (IsOpen())
   {
      m_pFrame->ShowWindow(SW_RESTORE);
      m_pFrame->ShowWindow(SW_MINIMIZE);
   }
}

void CEAFViewController::Maximize()
{
   if (IsOpen())
   {
      m_pFrame->ShowWindow(SW_RESTORE);
      m_pFrame->ShowWindow(SW_MAXIMIZE);
   }
}

void CEAFViewController::Restore()
{
   if (IsOpen())
   {
      m_pFrame->ShowWindow(SW_RESTORE);
   }
}
