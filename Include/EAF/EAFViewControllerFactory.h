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

#include <EAF\EAFExp.h>
#include <EAF\EAFViewController.h>
#include <memory>

// Base class for frame windows whose views can be controlled with a view controller.
// The frame derives from this class.
class EAFCLASS CEAFViewControllerFactory
{
public:
   CEAFViewControllerFactory();
   virtual ~CEAFViewControllerFactory();

   void Init(CMDIChildWnd* m_pFrame);

   // Returns the view controller object
   std::shared_ptr<IEAFViewController> GetViewController();

   // Returns a token that expires when this object (and so the frame that derives from it) is destroyed.
   // View controllers use it to know when they must no longer use the frame.
   std::weak_ptr<const void> GetFrameLifetime() const;

protected:
   // Creates the basic view controller
   // Subclasses should override this method to create view-specific controllers
   virtual std::shared_ptr<IEAFViewController> CreateViewController();

   CMDIChildWnd* m_pFrame;

private:
   std::shared_ptr<IEAFViewController> m_pViewController;
   std::shared_ptr<const void> m_FrameLifetime;
};
