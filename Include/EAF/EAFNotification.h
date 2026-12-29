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

#pragma once

#include <EAF\NotificationService.h>

/*****************************************************************************
INTERFACE
   IEAFNotification

   Interface for telling the user something, or asking them

DESCRIPTION
   Agents get the notification service from their broker, so they don't need to
   know if there is an application with windows. In an application it shows
   message boxes, and in a document without windows it logs the messages
   (HeadlessDocument::SetNotificationService sets another one).

*****************************************************************************/
// {8E0F2B7D-51C4-4C0A-A3D6-6F0B1E94C2A7}
DEFINE_GUID(IID_IEAFNotification,
0x8e0f2b7d, 0x51c4, 0x4c0a, 0xa3, 0xd6, 0x6f, 0x0b, 0x1e, 0x94, 0xc2, 0xa7);
interface IEAFNotification
{
   virtual WBFL::EAF::INotificationService& GetNotificationService() const = 0;
};
