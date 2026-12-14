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
#include <EAF\EAFDocTemplate.h>
#include <map>

namespace WBFL
{
   namespace EAF
   {
	  // Manages the secondary document templates used for creating views
	  class EAFCLASS DocTemplateRegistrar  
	  {
	  public:
		 DocTemplateRegistrar() = default;
		  virtual ~DocTemplateRegistrar();

		 long AddDocTemplate(CEAFDocTemplate* pNewDocTemplate);
		 CEAFDocTemplate* FindDocTemplate(long key); // nullptr if no template is registered with this key
		 void RemoveDocTemplate(long key);

	  private:
		 long m_Key = 1;
		 using TemplateContainer = std::map<long,CEAFDocTemplate*>;
		 TemplateContainer m_Templates;
	  };
   };
};
