///////////////////////////////////////////////////////////////////////
// PGSuper - Prestressed Girder SUPERstructure Design and Analysis
// Copyright © 1999-2026  Washington State Department of Transportation
//                        Bridge and Structures Office
//
// This program is free software; you can redistribute it and/or modify
// it under the terms of the Alternate Route Open Source License as 
// published by the Washington State Department of Transportation, 
// Bridge and Structures Office.
//
// This program is distributed in the hope that it will be useful, but 
// distribution is AS IS, WITHOUT ANY WARRANTY; without even the implied 
// warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See 
// the Alternate Route Open Source License for more details.
//
// You should have received a copy of the Alternate Route Open Source 
// License along with this program; if not, write to the Washington 
// State Department of Transportation, Bridge and Structures Office, 
// P.O. Box  47340, Olympia, WA 98503, USA or e-mail 
// Bridge_Support@wsdot.wa.gov
///////////////////////////////////////////////////////////////////////

#include <Reporter\ReporterLib.h>
#include <Reporter\CDRatio.h>
#include <MathEx.h>

rptRcSymbol rptCDRatio::m_RcSymbolInfinity(rptRcSymbol::infinity);
WBFL::System::NumericFormatTool rptCDRatio::m_FormatTool(WBFL::System::NumericFormatTool::Format::Fixed,0,2);

rptCDRatio::rptCDRatio():
rptRcString(_T("Undef"))
{
}

rptReportContent* rptCDRatio::CreateClone() const
{
   return new rptCDRatio( *this );
}

rptReportContent& rptCDRatio::SetValue(Float64 cdr,bool passed)
{
   if (cdr == CDR_INF) return m_RcSymbolInfinity;
   if (cdr == CDR_NA) return rptRcString::SetValue(_T("N/A"));
   if (cdr == CDR_SKIP) return rptRcString::SetValue(_T("-"));
   if (CDR_LARGE <= cdr) return rptRcString::SetValue(_T("10+"));
   return rptRcString::SetValue(RatioAsString(cdr, passed).c_str());
}

rptReportContent& rptCDRatio::SetValue(Float64 capacity, Float64 demand, bool passed)
{
   if (!IsEqual(capacity,0.0) && IsEqual(demand,0.0)) return m_RcSymbolInfinity;
   return rptRcString::SetValue(AsString(capacity,demand,passed).c_str());
}

std::_tstring rptCDRatio::AsString(Float64 capacity, Float64 demand, bool passed) const
{
   if (Sign(capacity) != Sign(demand)) return _T("-"); // Cannot have negative c/d
   if (IsEqual(capacity,0.0)) return _T("0.00"); // c/d for c==0.0 makes no sense, the caller should have caught it
   if (IsEqual(demand,0.0)) return _T("inf");

   Float64 cd = capacity/demand;
   if (CDR_LARGE < cd) return _T("10+");
   return RatioAsString(cd, passed);
}

std::_tstring rptCDRatio::RatioAsString(Float64 cdr, bool passed)
{
   std::_tstring strCDR = m_FormatTool.AsString(cdr);
   if (strCDR == _T("1.00") && !passed) return _T("0.99"); // a ratio that fails can't look like one that passes
   return strCDR;
}
