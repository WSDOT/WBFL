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
#include <Reporter\UnitValue.h>
#include <Units\PhysicalT.h>
#include <Units\Convert.h>
#include <MathEx.h>

namespace WBFL::Reporter
{

/// Template class that implements the UnitValue abstract interface.
template <class T>
class UnitValueT : public UnitValue
{
public:
   UnitValueT(Float64 value,               ///< unit value in system units
                   const T* pUnitOfMeasure,     ///< pointer to unit of measure
                   Float64 zeroTolerance = 0.,  ///< tolerance for zeroness
                   bool bShowUnitTag = true) :  ///< indicates if the unit tag is to be included in with the output string
   UnitValue( bShowUnitTag ),
   m_Value( value ),
   m_pUnitOfMeasure( pUnitOfMeasure ),
   m_ZeroTolerance( zeroTolerance )
   {
   }

   UnitValueT(const T* pUnitOfMeasure = nullptr, ///< pointer to unit of measure
                   Float64 zeroTolerance = 0.,  ///< tolerance for zeroness
                   bool bShowUnitTag = true) :  ///< indicates if the unit tag is to be included in with the output string
   UnitValue( bShowUnitTag ),
   m_Value( 0.00 ),
   m_pUnitOfMeasure( pUnitOfMeasure ),
   m_ZeroTolerance( zeroTolerance )
   {
   }

   /// Creates a clone
   virtual ReportContent* CreateClone() const override
   {
      return new UnitValueT( *this );
   }

   /// Assigns a new value and returns a reference to this
   virtual ReportContent& SetValue(Float64 value) override
   {
      m_Value = value;
      return *this;
   }

   /// Returns the value.
   ///
   /// \param bConvert If true, the returned value is converted into the specifed unit of measure

   virtual Float64 GetValue(bool bConvert = false) const
   {
      if (bConvert) PRECONDITION_NOT_NULL(m_pUnitOfMeasure);
      Float64 value = bConvert ? WBFL::Units::ConvertFromSysUnits( m_Value, *m_pUnitOfMeasure ) : m_Value;

      if ( IsZero( value, m_ZeroTolerance ) )
         value = 0.;

      return value;
   }

   /// Sets the unit of measure
   void SetUnitOfMeasure(const T* pUnitOfMeasure)
   {
      m_pUnitOfMeasure = pUnitOfMeasure;
   }

   /// Returns the unit tag for the output unit of measure.
   virtual const std::_tstring& GetUnitTag() const override
   {
      PRECONDITION_NOT_NULL(m_pUnitOfMeasure);
      return m_pUnitOfMeasure->UnitTag();
   }

   /// Sets the zero-tolerance value.
   ///
   /// Any value with absolute value of less than this tolerance will be returned through GetValue as zero and AsString will also return a zero value.
   void SetZeroTolerance(Float64 z)
   {
      m_ZeroTolerance = z;
   }

   /// Returns the zero-tolerance.
   Float64 GetZeroTolerance() const
   {
      return m_ZeroTolerance;
   }

private:
   Float64 m_Value;
   const T* m_pUnitOfMeasure;
   Float64 m_ZeroTolerance;
};

#define DECLARE_RC_UNIT_VALUE(u,t) \
   REPORTERTPL WBFL::Reporter::UnitValueT<u>; \
   using t = WBFL::Reporter::UnitValueT<u>;

DECLARE_RC_UNIT_VALUE( WBFL::Units::Mass,           MassUnitValue           );
DECLARE_RC_UNIT_VALUE( WBFL::Units::MassPerLength,  MassPerLengthUnitValue  );
DECLARE_RC_UNIT_VALUE( WBFL::Units::Length,         LengthUnitValue         );
DECLARE_RC_UNIT_VALUE( WBFL::Units::Time,           TimeUnitValue           );
DECLARE_RC_UNIT_VALUE( WBFL::Units::Temperature,    TemperatureUnitValue    );
DECLARE_RC_UNIT_VALUE( WBFL::Units::Angle,          AngleUnitValue          );
DECLARE_RC_UNIT_VALUE( WBFL::Units::Length2,        Length2UnitValue        );
DECLARE_RC_UNIT_VALUE( WBFL::Units::Length3,        Length3UnitValue        );
DECLARE_RC_UNIT_VALUE( WBFL::Units::Length4,        Length4UnitValue        );
DECLARE_RC_UNIT_VALUE( WBFL::Units::Pressure,       PressureUnitValue       );
DECLARE_RC_UNIT_VALUE( WBFL::Units::Density,        DensityUnitValue        );
DECLARE_RC_UNIT_VALUE( WBFL::Units::UnitWeight,     UnitWeightUnitValue     );
DECLARE_RC_UNIT_VALUE( WBFL::Units::Force,          ForceUnitValue          );
DECLARE_RC_UNIT_VALUE( WBFL::Units::ForcePerLength, ForcePerLengthUnitValue );
DECLARE_RC_UNIT_VALUE( WBFL::Units::MomentPerAngle, MomentPerAngleUnitValue );
DECLARE_RC_UNIT_VALUE( WBFL::Units::Moment,         MomentUnitValue         );
DECLARE_RC_UNIT_VALUE( WBFL::Units::PerLength,      PerLengthUnitValue      );
DECLARE_RC_UNIT_VALUE( WBFL::Units::ForceLength2,   ForceLength2UnitValue   );
DECLARE_RC_UNIT_VALUE( WBFL::Units::Velocity,       VelocityUnitValue       );

using StressUnitValue = PressureUnitValue;
using AreaUnitValue = Length2UnitValue;
using VolumeUnitValue = Length3UnitValue;
using AreaPerLengthUnitValue = LengthUnitValue;

} // namespace WBFL::Reporter

