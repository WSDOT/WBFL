///////////////////////////////////////////////////////////////////////
// RCSection - Reinforced concrete section analysis modeling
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

#include <RCSection/RCSectionLib.h>
#include <RCSection/LayeredBeam.h>
#include <GeomModel/Primitives.h>
#include <GeomModel/ShapeProperties.h>
#include <Materials/PSPowerFormulaModel.h>
#include <Materials/RebarModel.h>
#include <Units/Units.h>

using namespace WBFL::RCSection;

namespace
{
   Float64 GetUltimateStrength(WBFL::Materials::StrandGrade grade)
   {
      using WBFL::Materials::StrandGrade;
      const Float64 fpu = (grade == StrandGrade::Grade250 ? 250.0 : (grade == StrandGrade::Grade270 ? 270.0 : 300.0));
      return WBFL::Units::ConvertToSysUnits(fpu, WBFL::Units::Measure::KSI);
   }
}

LayeredBeam::LayeredBeam(const WBFL::Geometry::Shape& beam, Float64 fc) :
   LayeredBeam(beam, fc, std::optional<Slab>())
{
}

LayeredBeam::LayeredBeam(const WBFL::Geometry::Shape& beam, Float64 fc, const Slab& slab) :
   LayeredBeam(beam, fc, std::optional<Slab>(slab))
{
}

LayeredBeam::LayeredBeam(const WBFL::Geometry::Shape& beam, Float64 fc, const std::optional<Slab>& slab) :
   m_Fc(fc),
   m_Slab(slab)
{
   PRECONDITION(0 < fc);
   if (m_Slab)
   {
      PRECONDITION(0 < m_Slab->Width);
      PRECONDITION(0 < m_Slab->Thickness);
      PRECONDITION(0 < m_Slab->Fc);
   }

   const auto properties = beam.GetProperties();
   PRECONDITIONX(0 < properties.GetArea(), _T("the beam doesn't have an area"));
   PRECONDITIONX(fabs(properties.GetIxy()) <= 1.0e-6 * (properties.GetIxx() + properties.GetIyy()), _T("the beam isn't symmetric about its vertical axis"));

   const Float64 hf = m_Slab ? m_Slab->Thickness : 0.0;
   auto shape = beam.CreateClone();
   shape->SetLocatorPoint(WBFL::Geometry::Shape::LocatorPoint::TopCenter, WBFL::Geometry::Point2d(0, -hf));
   m_Depth = hf + shape->GetBoundingBox().Height();
   m_Beam = std::move(shape);
}

void LayeredBeam::AddRebar(Float64 depth, Float64 area, Float64 Es, Float64 fy, Float64 developmentFactor)
{
   PRECONDITION(0 < Es);
   PRECONDITION(0 < fy);
   constexpr Float64 ruptureStrain = 0.11;
   AddLayer({ depth, area, std::make_shared<WBFL::Materials::RebarModel>(_T("Rebar"), fy, Es, ruptureStrain), fy, developmentFactor });
}

void LayeredBeam::AddStrand(Float64 depth, Float64 area, WBFL::Materials::StrandGrade grade, WBFL::Materials::StrandType type, Float64 fpe, Float64 developmentFactor)
{
   PRECONDITION(0 <= fpe);
   auto material = std::make_shared<WBFL::Materials::PSPowerFormulaModel>(_T("Strand"));
   material->SetStrandGrade(grade);
   material->SetStrandType(type);
   const Float64 initialStrain = fpe / material->GetModulusOfElasticity();
   AddLayer({ depth, area, std::move(material), GetUltimateStrength(grade), developmentFactor, initialStrain });
}

void LayeredBeam::AddLayer(const ReinforcementLayer& layer)
{
   PRECONDITION_RANGE(layer.Depth, 0.0, m_Depth);
   PRECONDITION(0 <= layer.Area);
   PRECONDITION_NOT_NULL(layer.Material);
   PRECONDITION(0 <= layer.Strength);
   PRECONDITION_RANGE(layer.DevelopmentFactor, 0.0, 1.0);
   m_Layers.push_back(layer);
}

IndexType LayeredBeam::GetLayerCount() const
{
   return m_Layers.size();
}

const ReinforcementLayer& LayeredBeam::GetLayer(IndexType layerIdx) const
{
   PRECONDITION_INDEX(layerIdx, m_Layers.size());
   return m_Layers[layerIdx];
}

const WBFL::Geometry::Shape& LayeredBeam::GetBeam() const
{
   return *m_Beam;
}

const std::optional<LayeredBeam::Slab>& LayeredBeam::GetSlab() const
{
   return m_Slab;
}

Float64 LayeredBeam::GetFc() const
{
   return m_Fc;
}

Float64 LayeredBeam::GetDepth() const
{
   return m_Depth;
}
