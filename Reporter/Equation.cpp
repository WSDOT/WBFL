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

#include <Reporter\Equation.h>
#include <Reporter\ContentVisitor.h>
#include <sstream>

using namespace WBFL::Reporter;

Equation::Equation(const std::_tstring& fileName, const std::_tstring& laTeX, Equation::DisplayType dsp) :
ReportContent(),
m_FileName( fileName ),
m_LaTeX(laTeX),
m_mathDisplay(dsp)
{
}

void Equation::Accept( ContentVisitor& rVisitor )
{
   rVisitor.VisitEquation( this );
}

ReportContent* Equation::CreateClone() const
{
   return new Equation( *this );
}

const std::_tstring& Equation::GetFileName() const
{
   return m_FileName;
}

void Equation::SetFileName(const std::_tstring& fileName)
{
   m_FileName = fileName;
}

const std::_tstring& Equation::GetLaTeX() const
{
    return m_LaTeX;
}

void Equation::SetLaTeX(const std::_tstring& LaTeX)
{
    m_LaTeX = LaTeX;
}

void Equation::SetMathDisplay(Equation::DisplayType dsp)
{
    m_mathDisplay = dsp;
}

Equation::DisplayType Equation::GetMathDisplay() const
{
    return m_mathDisplay;
}
