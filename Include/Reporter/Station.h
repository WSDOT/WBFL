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

#include <Reporter\ReporterExp.h>
#include <Reporter\ReportContent.h>
#include <Units\StationFormat.h>

namespace WBFL::Reporter
{

/// Report content for stations.
class REPORTERCLASS Station : public ReportContent
{
public:
   Station(
      Float64 station, ///< Station value
      const WBFL::Units::StationFormat* pFormat ///< Object used for unit conversion and formatting the value into a station string (e.g. 125+34.33)
   );

    /// Accepts a visitor and calls VisitStation(this)
   virtual void Accept( ContentVisitor& rVisitor ) override;

   /// Creates a clone
   virtual ReportContent* CreateClone() const override;

   /// Sets the station value and returns a reference to this
   ReportContent& SetStation(Float64 station);

   /// Returns the station value
   Float64 GetStation(
      bool bConvert = false ///< If true, the returned value is converted into the specified unit of measure
   ) const;

   /// Returns the station as a formatted text string
   std::_tstring AsString() const;

private:
   Station() = delete;
   Float64 m_Station;
   const WBFL::Units::StationFormat* m_pFormat;
};

} // namespace WBFL::Reporter

