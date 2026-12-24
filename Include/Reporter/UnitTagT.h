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

#include <System\Checks.h>
#include <Reporter\ReporterExp.h>
#include <Reporter\UnitTag.h>
#include <Units\PhysicalT.h>

namespace WBFL::Reporter
{

/// Report content for a unit tag.
///
/// This type of report content is useful in table headers where a single unit tag is written for an entire row or column of data.
template <class T>
class UnitTagT : public UnitTag
{
public:
   UnitTagT(const T* pUnitOfMeasure) :
      UnitTag(),
      m_pUnitOfMeasure( pUnitOfMeasure )
   {
   }

   /// Creates a clone
   virtual ReportContent* CreateClone() const override
   {
      return new UnitTagT<T>(*this);
   }

   /// Returns the unit tag string
   virtual const std::_tstring& AsString() const override
   {
      PRECONDITION_NOT_NULL(m_pUnitOfMeasure);
      return m_pUnitOfMeasure->UnitTag();
   }

private:
   const T* m_pUnitOfMeasure;
};

#define DECLARE_RC_UNIT_TAG(u,t) \
   REPORTERTPL WBFL::Reporter::UnitTagT<u>; \
   using t = WBFL::Reporter::UnitTagT<u>;

DECLARE_RC_UNIT_TAG( WBFL::Units::Mass,           MassUnitTag           );
DECLARE_RC_UNIT_TAG( WBFL::Units::MassPerLength,  MassPerLengthUnitTag  );
DECLARE_RC_UNIT_TAG( WBFL::Units::Length,         LengthUnitTag         );
DECLARE_RC_UNIT_TAG( WBFL::Units::Time,           TimeUnitTag           );
DECLARE_RC_UNIT_TAG( WBFL::Units::Temperature,    TemperatureUnitTag    );
DECLARE_RC_UNIT_TAG( WBFL::Units::Angle,          AngleUnitTag          );
DECLARE_RC_UNIT_TAG( WBFL::Units::Length2,        Length2UnitTag        );
DECLARE_RC_UNIT_TAG( WBFL::Units::Length3,        Length3UnitTag        );
DECLARE_RC_UNIT_TAG( WBFL::Units::Length4,        Length4UnitTag        );
DECLARE_RC_UNIT_TAG( WBFL::Units::Pressure,       PressureUnitTag       );
DECLARE_RC_UNIT_TAG( WBFL::Units::Density,        DensityUnitTag        );
DECLARE_RC_UNIT_TAG( WBFL::Units::Force,          ForceUnitTag          );
DECLARE_RC_UNIT_TAG( WBFL::Units::ForcePerLength, ForcePerLengthUnitTag );
DECLARE_RC_UNIT_TAG( WBFL::Units::MomentPerAngle, MomentPerAngleUnitTag );
DECLARE_RC_UNIT_TAG( WBFL::Units::Moment,         MomentUnitTag         );
DECLARE_RC_UNIT_TAG( WBFL::Units::PerLength,      PerLengthUnitTag      );

using StressUnitTag = PressureUnitTag;
using AreaUnitTag = Length2UnitTag;
using VolumeUnitTag = Length3UnitTag;
using AreaPerLengthUnitTag = LengthUnitTag;

} // namespace WBFL::Reporter

