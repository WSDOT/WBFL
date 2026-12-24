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
#include <Reporter\SectionUnitValue.h>
#include <System\SectionValue.h>
#include <Units\PhysicalT.h>
#include <Units\Convert.h>
#include <MathEx.h>

namespace WBFL::Reporter
{

/// Template class that implements the SectionUnitValue abstract interface.
template <class T>
class SectionUnitValueT : public SectionUnitValue
{
public:
   SectionUnitValueT(const WBFL::System::SectionValue& value,  ///< unit value in system units
                      const T* pUnitOfMeasure,       ///< pointer to unit of measure
                      Float64 zeroTolerance = 0.,    ///< tolerance for zeroness
                      bool bShowUnitTag = true) :    ///< indicates if the unit tag is to be included in with the output string
   SectionUnitValue( bShowUnitTag ),
   m_Value( value ),
   m_pUnitOfMeasure( pUnitOfMeasure ),
   m_ZeroTolerance( zeroTolerance )
   {
   }

   SectionUnitValueT(const T* pUnitOfMeasure,       ///< pointer to unit of measure
                      Float64 zeroTolerance = 0.,    ///< tolerance for zeroness
                      bool bShowUnitTag = true) :    ///< indicates if the unit tag is to be included in with the output string
   SectionUnitValue( bShowUnitTag ),
   m_Value( 0.00 ),
   m_pUnitOfMeasure( pUnitOfMeasure ),
   m_ZeroTolerance( zeroTolerance )
   {
   }

   /// Creates a clone
   virtual ReportContent* CreateClone() const override
   {
      return new SectionUnitValueT( *this );
   }

   /// Assings a new section value and returns a reference to this
   virtual ReportContent& SetValue(const WBFL::System::SectionValue& value) override
   {
      m_Value = value;
      return *this;
   }

   /// Returns the section value.
   ///
   /// \param bConvert If true, the returned value is converted into the specifed unit of measure
   virtual WBFL::System::SectionValue GetValue(bool bConvert = false) const override
   {
      return WBFL::System::SectionValue( GetLeftValue(bConvert), GetRightValue(bConvert) );
   }

   /// Returns the left section value.
   ///
   /// \param bConvert If true, the returned value is converted into the specifed unit of measure
   virtual Float64 GetLeftValue(bool bConvert = false) const override
   {
      return GetValue( m_Value.Left(), bConvert );
   }

   /// Returns the right section value.
   ///
   /// \param bConvert If true, the returned value is converted into the specifed unit of measure
   virtual Float64 GetRightValue(bool bConvert = false) const override
   {
      return GetValue( m_Value.Right(), bConvert );
   }

   /// Returns the unit tag for the output unit of measure.
   virtual const std::_tstring& GetUnitTag() const override
   {
      PRECONDITION_NOT_NULL(m_pUnitOfMeasure);
      return m_pUnitOfMeasure->UnitTag();
   }

private:
   WBFL::System::SectionValue m_Value;
   const T* m_pUnitOfMeasure;
   Float64 m_ZeroTolerance;

   Float64 GetValue(Float64 v,bool bConvert = false) const
   {
      if (bConvert) PRECONDITION_NOT_NULL(m_pUnitOfMeasure);
      Float64 value = bConvert ? WBFL::Units::ConvertFromSysUnits(v, *m_pUnitOfMeasure) : v;

      if ( IsZero( value, m_ZeroTolerance ) )
         value = 0.;

      return value;
   }
};

#define DECLARE_RC_SECTION_VALUE(u,t) \
   REPORTERTPL WBFL::Reporter::SectionUnitValueT<u>; \
   using t = WBFL::Reporter::SectionUnitValueT<u>;

DECLARE_RC_SECTION_VALUE( WBFL::Units::Mass,           MassSectionValue           );
DECLARE_RC_SECTION_VALUE( WBFL::Units::MassPerLength,  MassPerLengthSectionValue  );
DECLARE_RC_SECTION_VALUE( WBFL::Units::Length,         LengthSectionValue         );
DECLARE_RC_SECTION_VALUE( WBFL::Units::Time,           TimeSectionValue           );
DECLARE_RC_SECTION_VALUE( WBFL::Units::Temperature,    TemperatureSectionValue    );
DECLARE_RC_SECTION_VALUE( WBFL::Units::Angle,          AngleSectionValue          );
DECLARE_RC_SECTION_VALUE( WBFL::Units::Length2,        Length2SectionValue        );
DECLARE_RC_SECTION_VALUE( WBFL::Units::Length3,        Length3SectionValue        );
DECLARE_RC_SECTION_VALUE( WBFL::Units::Length4,        Length4SectionValue        );
DECLARE_RC_SECTION_VALUE( WBFL::Units::Pressure,       PressureSectionValue       );
DECLARE_RC_SECTION_VALUE( WBFL::Units::Density,        DensitySectionValue        );
DECLARE_RC_SECTION_VALUE( WBFL::Units::Force,          ForceSectionValue          );
DECLARE_RC_SECTION_VALUE( WBFL::Units::ForcePerLength, ForcePerLengthSectionValue );
DECLARE_RC_SECTION_VALUE( WBFL::Units::MomentPerAngle, MomentPerAngleSectionValue );
DECLARE_RC_SECTION_VALUE( WBFL::Units::Moment,         MomentSectionValue         );
DECLARE_RC_SECTION_VALUE( WBFL::Units::SqrtPressure,   SqrtPressureSectionValue          );

using StressSectionValue = PressureSectionValue;
using AreaSectionValue = Length2SectionValue;
using VolumeSectionValue = Length3SectionValue;

} // namespace WBFL::Reporter

