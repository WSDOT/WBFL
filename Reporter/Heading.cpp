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

#include <Reporter\ReporterLib.h>
#include <Reporter\Heading.h>
#include <Reporter\Text.h>
#include <Reporter\Integer.h>
#include <Reporter\UnsignedInteger.h>
#include <Reporter\DateTime.h>
#include <Reporter\LinkTarget.h>
#include <Reporter\Symbol.h>
#include <Reporter\Scalar.h>

using namespace WBFL::Reporter;


Heading::Heading(Uint8 hLevel)
	:m_headingLevel{ hLevel }
{
	PRECONDITION_RANGE(m_headingLevel, 1, 6);
}

Uint8 Heading::GetHeadingLevel() const
{
	return m_headingLevel;
}

void Heading::Accept(ParagraphVisitor& MyVisitor)
{
	MyVisitor.VisitHeading(this);
}

bool Heading::operator==(const Heading& other) const
{
	return m_headingLevel == other.m_headingLevel;
}

Paragraph* Heading::CreateClone() const
{
   return new Heading(*this);
}
