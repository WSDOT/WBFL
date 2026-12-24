///////////////////////////////////////////////////////////////////////
// Reporter - Report Creation and Representation Library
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

// This is a master include file for the Reporting Package
#if defined(BUILDREPORTERLIB)
	#error Do not use this header file in the Reporting Package
   #error It is for external users only
#endif

#include <Reporter\Report.h>
#include <Reporter\ReportingUtils.h>
#include <Reporter\Chapter.h>
#include <Reporter\Paragraph.h>
#include <Reporter\Heading.h>
#include <Reporter\FlowControl.h>
#include <Reporter\FontToggle.h>
#include <Reporter\TextColor.h>
#include <Reporter\BackgroundColor.h>
#include <Reporter\LinkTarget.h>
#include <Reporter\Integer.h>
#include <Reporter\Scalar.h>
#include <Reporter\Percentage.h>
#include <Reporter\SectionScalar.h>
#include <Reporter\SectionUnitValue.h>
#include <Reporter\SectionUnitValueT.h>
#include <Reporter\Station.h>
#include <Reporter\Text.h>
#include <Reporter\TextLiteral.h>
#include <Reporter\Symbol.h>
#include <Reporter\Table.h>
#include <Reporter\UnitTag.h>
#include <Reporter\UnitTagT.h>
#include <Reporter\UnitValue.h>
#include <Reporter\UnitValueT.h>
#include <Reporter\UnsignedInteger.h>
#include <Reporter\Composite.h>
#include <Reporter\Image.h>
#include <Reporter\Equation.h>
#include <Reporter\DateTime.h>
#include <Reporter\PageLayout.h>
#include <Reporter\HtmlReportVisitor.h>
#include <Reporter\FormattedLengthUnitValue.h>
#include <Reporter\Style.h>
#include <Reporter\StyleManager.h>
#include <Reporter\NumberFormat.h>
#include <Reporter\ReportImages.h>
#include <Reporter\CDRatio.h>

