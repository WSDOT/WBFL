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

#include <RCSection\RCSectionLib.h>
#include <RCSection\CircularColumn.h>
#include <algorithm>

using namespace WBFL::RCSection;

namespace
{
   // Computes one point (moment, axial force) for a depth to the neutral axis. Tension is positive.
   std::pair<Float64, Float64> ComputeInteractionPoint(const CircularColumn& column, Float64 c)
   {
      // This is from an old FORTRAN routine. The concrete is divided into strips and the ring of reinforcement
      // into arcs, one for each degree of half of the column.
      const Float64 r1 = column.GetDiameter() / 2;
      const Float64 r2 = r1 - column.GetCover(); // radius of the ring of reinforcement
      const Float64 fy = column.GetFy();
      const Float64 Es = column.GetEs();
      const Float64 fc = column.GetStressBlockFactor()->GetIntensityFactor() * column.GetFc();
      const Float64 a = column.GetStressBlockFactor()->GetDepthFactor() * c; // depth of the stress block
      const Float64 As = column.GetAs() / 360; // area of one arc

      Float64 P = 0; // compression is positive here
      Float64 M = 0;
      for (int i = 1; i <= 180; i++)
      {
         const Float64 angle1 = (i - 1) * M_PI / 180; // top of the strip
         const Float64 angle2 = i * M_PI / 180; // bottom of the strip
         const Float64 y1 = r1 * cos(angle1) + r1; // depths, from the compression face
         const Float64 y2 = r1 * cos(angle2) + r1;

         // steel, at the middle of the arc
         const Float64 ys = r2 * cos((i - 0.5) * M_PI / 180) + r1;
         const Float64 es = (1 - ys / c) * 0.003;
         Float64 fs = fabs(es) < fy / Es ? es * Es : std::copysign(fy, es);
         if (ys <= a) fs -= fc; // displaced concrete
         const Float64 Fs = As * fs;

         // concrete
         Float64 Fc = 0;
         if (y2 < a)
         {
            const Float64 half_width = (r1 * sin(angle2) + r1 * sin(angle1)) / 2;
            Fc = half_width * fabs(y2 - y1) * fc;
         }

         P += Fs + Fc;
         M += Fs * (r1 - ys) + Fc * (r1 - (y2 + y1) / 2);
      }

      return { 2 * M, -2 * P }; // both halves of the column
   }

   Float64 ComputeResistanceFactor(Float64 et, Float64 ecl, Float64 etl)
   {
      if (etl <= ecl) return et < etl ? 0.75 : 0.90; // no transition
      return std::clamp(0.75 + 0.15 * (et - ecl) / (etl - ecl), 0.75, 0.9);
   }
}

CircularColumn::CircularColumn(Float64 diameter, Float64 cover, Float64 As, Float64 fc, Float64 fy, Float64 Es) :
   m_Diameter(diameter), m_Cover(cover), m_As(As), m_Fc(fc), m_Fy(fy), m_Es(Es)
{
}

void CircularColumn::SetDiameter(Float64 diameter)
{
   m_Diameter = diameter;
}

Float64 CircularColumn::GetDiameter() const
{
   return m_Diameter;
}

void CircularColumn::SetCover(Float64 cover)
{
   m_Cover = cover;
}

Float64 CircularColumn::GetCover() const
{
   return m_Cover;
}

void CircularColumn::SetAs(Float64 As)
{
   m_As = As;
}

Float64 CircularColumn::GetAs() const
{
   return m_As;
}

void CircularColumn::SetFc(Float64 fc)
{
   m_Fc = fc;
}

Float64 CircularColumn::GetFc() const
{
   return m_Fc;
}

void CircularColumn::SetFy(Float64 fy)
{
   m_Fy = fy;
}

Float64 CircularColumn::GetFy() const
{
   return m_Fy;
}

void CircularColumn::SetEs(Float64 Es)
{
   m_Es = Es;
}

Float64 CircularColumn::GetEs() const
{
   return m_Es;
}

void CircularColumn::SetStressBlockFactor(const std::shared_ptr<const StressBlockFactor>& stressBlockFactor)
{
   PRECONDITION_NOT_NULL(stressBlockFactor);
   m_StressBlockFactor = stressBlockFactor;
}

const std::shared_ptr<const StressBlockFactor>& CircularColumn::GetStressBlockFactor() const
{
   return m_StressBlockFactor;
}

std::vector<std::pair<Float64, Float64>> CircularColumn::ComputeInteraction(IndexType nSteps) const
{
   nSteps = Max((IndexType)1, nSteps);
   std::vector<std::pair<Float64, Float64>> results;
   for (IndexType i = 1; i <= nSteps; i++)
   {
      results.emplace_back(ComputeInteractionPoint(*this, i * (2 * m_Diameter / nSteps)));
   }
   return results;
}

void CircularColumn::ComputeInteraction(IndexType nSteps, Float64 ecl, Float64 etl, std::vector<std::pair<Float64, Float64>>& unfactored, std::vector<std::pair<Float64, Float64>>& factored) const
{
   nSteps = Max((IndexType)1, nSteps);
   for (IndexType i = 1; i <= nSteps; i++)
   {
      const Float64 c = i * (2 * m_Diameter / nSteps); // depth to the neutral axis
      const auto [M, P] = ComputeInteractionPoint(*this, c);
      unfactored.emplace_back(M, P);

      const Float64 et = 0.003 * ((m_Diameter - m_Cover) / c - 1);
      const Float64 phi = ComputeResistanceFactor(et, ecl, etl);
      factored.emplace_back(phi * M, phi * P);
   }
}
