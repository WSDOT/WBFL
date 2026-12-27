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

#include <EAF\EAFDisplayUnits.h>
#include <EAF\EventSinkManager.h>
#include <Units\IndirectMeasure.h>

//////////////////////////////////////////////////////////////////////////////
// CProxyIEAFDisplayUnitsEventSink
template <class T>
class CProxyIEAFDisplayUnitsEventSink : public WBFL::EAF::EventSinkManager<T>
{
public:

//IEAFDisplayUnitsEventSink : IUnknown
public:
   // Sinks only invalidate; Fire logs a sink that throws and still calls the others (EventSinkManager::Fire)
   void Fire_UnitsChanging()
   {
      this->Fire(_T("UnitsChanging"), &T::OnUnitsChanging);
   }

   void Fire_UnitsChanged(WBFL::EAF::UnitMode newUnitsMode)
   {
      this->Fire(_T("UnitsChanged"), &T::OnUnitsChanged, newUnitsMode);
   }
};

namespace WBFL::EAF
{
   /// The part of IEAFDisplayUnits that tells the units, for the agents of documents with and without windows. They have the unit mode and the units.
   class DisplayUnitsBase : public IEAFDisplayUnits
   {
   public:
      const WBFL::Units::StationFormat& GetStationFormat() override { return GetIndirectMeasure().StationFormat; }
      const WBFL::Units::ScalarData& GetScalarFormat() override { return GetIndirectMeasure().Scalar; }
      const WBFL::Units::ScalarData& GetPercentageFormat() override { return GetIndirectMeasure().Percentage; }
      const WBFL::Units::LengthData& GetComponentDimUnit() override { return GetIndirectMeasure().ComponentDim; }
      const WBFL::Units::LengthData& GetXSectionDimUnit() override { return GetIndirectMeasure().XSectionDim; }
      const WBFL::Units::LengthData& GetSpanLengthUnit() override { return GetIndirectMeasure().SpanLength; }
      const WBFL::Units::LengthData& GetAlignmentLengthUnit() override { return GetIndirectMeasure().AlignmentLength; }
      const WBFL::Units::LengthData& GetDeflectionUnit() override { return GetIndirectMeasure().Deflection; }
      const WBFL::Units::Length2Data& GetAreaUnit() override { return GetIndirectMeasure().Area; }
      const WBFL::Units::Length4Data& GetMomentOfInertiaUnit() override { return GetIndirectMeasure().MomentOfInertia; }
      const WBFL::Units::Length3Data& GetSectModulusUnit() override { return GetIndirectMeasure().SectModulus; }
      const WBFL::Units::PressureData& GetStressUnit() override { return GetIndirectMeasure().Stress; }
      const WBFL::Units::PressureData& GetModEUnit() override { return GetIndirectMeasure().ModE; }
      const WBFL::Units::ForceData& GetGeneralForceUnit() override { return GetIndirectMeasure().GeneralForce; }
      const WBFL::Units::ForceData& GetTonnageUnit() override { return GetIndirectMeasure().Tonnage; }
      const WBFL::Units::ForceData& GetShearUnit() override { return GetIndirectMeasure().Shear; }
      const WBFL::Units::MomentData& GetMomentUnit() override { return GetIndirectMeasure().Moment; }
      const WBFL::Units::MomentData& GetSmallMomentUnit() override { return GetIndirectMeasure().SmallMoment; }
      const WBFL::Units::AngleData& GetAngleUnit() override { return GetIndirectMeasure().Angle; }
      const WBFL::Units::AngleData& GetRadAngleUnit() override { return GetIndirectMeasure().RadAngle; }
      const WBFL::Units::DensityData& GetDensityUnit() override { return GetIndirectMeasure().Density; }
      const WBFL::Units::MassPerLengthData& GetMassPerLengthUnit() override { return GetIndirectMeasure().MassPerLength; }
      const WBFL::Units::ForcePerLengthData& GetForcePerLengthUnit() override { return GetIndirectMeasure().ForcePerLength; }
      const WBFL::Units::MomentPerAngleData& GetMomentPerAngleUnit() override { return GetIndirectMeasure().MomentPerAngle; }
      const WBFL::Units::TimeData& GetShortTimeUnit() override { return GetIndirectMeasure().Time; }
      const WBFL::Units::TimeData& GetWholeDaysUnit() override { return GetIndirectMeasure().Time2; }
      const WBFL::Units::TimeData& GetFractionalDaysUnit() override { return GetIndirectMeasure().Time3; }
      const WBFL::Units::AreaPerLengthData& GetAvOverSUnit() override { return GetIndirectMeasure().AvOverS; }
      const WBFL::Units::ForceLength2Data& GetStiffnessUnit() override { return GetIndirectMeasure().ForceLength2; }
      const WBFL::Units::SqrtPressureData& GetTensionCoefficientUnit() override { return GetIndirectMeasure().SqrtPressure; }
      const WBFL::Units::PerLengthData& GetPerLengthUnit() override { return GetIndirectMeasure().PerLength; }
      const WBFL::Units::PerLengthData& GetCurvatureUnit() override { return GetIndirectMeasure().Curvature; }
      const WBFL::Units::PressureData& GetSidewalkPressureUnit() override { return GetIndirectMeasure().SmallStress; }
      const WBFL::Units::PressureData& GetOverlayWeightUnit() override { return GetIndirectMeasure().SmallStress; }
      const WBFL::Units::PressureData& GetWindPressureUnit() override { return GetIndirectMeasure().WindPressure; }
      const WBFL::Units::TemperatureData& GetTemperatureUnit() override { return GetIndirectMeasure().Temperature; }
      const WBFL::Units::VelocityData& GetVelocityUnit() override { return GetIndirectMeasure().Velocity; }

   protected:
      virtual const WBFL::Units::IndirectMeasure& GetIndirectMeasure() const = 0;
   };
}
