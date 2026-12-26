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
#include "MomentCapacitySolverImpl.h"
#include "SolverLog.h"
#include "TrialStrains.h"
#include <RCSection/XRCSection.h>

using namespace WBFL::RCSection;
using namespace WBFL::RCSection::SolverLog;

namespace
{
   LPCTSTR GetName(MomentCapacitySolver::SolutionMethod method)
   {
      using SolutionMethod = MomentCapacitySolver::SolutionMethod;
      if (method == SolutionMethod::FixedCurvature) return _T("fixed curvature");
      if (method == SolutionMethod::FixedCompressionStrain) return _T("fixed compression strain");
      return method == SolutionMethod::FixedTensionStrain ? _T("fixed tension strain") : _T("fixed strain");
   }

   bool IsZeroCapacity(const CapacityLimit& limit)
   {
      return IsZero(limit.Fz) && IsZero(limit.Mx) && IsZero(limit.My);
   }
}

void MomentCapacitySolverImpl::SetSection(const std::shared_ptr<const IGeneralSection>& section)
{
   m_bUpdateLimits = true;
   m_GeneralSolver.SetSection(section);
}

const std::shared_ptr<const IGeneralSection>& MomentCapacitySolverImpl::GetSection() const
{
   return m_GeneralSolver.GetSection();
}

void MomentCapacitySolverImpl::SetSlices(IndexType nSlices)
{
   m_GeneralSolver.SetSlices(nSlices);
}

IndexType MomentCapacitySolverImpl::GetSlices() const
{
   return m_GeneralSolver.GetSlices();
}

void MomentCapacitySolverImpl::SetTolerance(Float64 tolerance)
{
   PRECONDITION(0 <= tolerance);
   m_AxialTolerance = tolerance;
}

Float64 MomentCapacitySolverImpl::GetTolerance() const
{
   return m_AxialTolerance;
}

void MomentCapacitySolverImpl::SetMaxIterations(IndexType maxIter)
{
   PRECONDITION(0 < maxIter);
   m_MaxIter = maxIter;
}

IndexType MomentCapacitySolverImpl::GetMaxIterations() const
{
   return m_MaxIter;
}

std::unique_ptr<MomentCapacitySolution> MomentCapacitySolverImpl::Solve(Float64 Fz, Float64 angle, Float64 k_or_ec, Float64 strainLocation, MomentCapacitySolver::SolutionMethod solutionMethod) const
{
   PRECONDITION_NOT_NULL(GetSection());

   WBFL_LOG(Category, Trace, _T("moment capacity, {}: Fz = {:.4f} kip, direction {:.3f} deg, fixed value {:.8g} (system units), strain location {:.4f} in"),
      GetName(solutionMethod), Kip(Fz), Degrees(angle), k_or_ec, Inch(strainLocation));

   // the forces and strains that bound the solution
   const auto& tension_limit = GetTensionLimit();
   const auto& compression_limit = GetCompressionLimit();

   const TrialStrains strains(*GetSection(), angle, k_or_ec, strainLocation, solutionMethod);

   if (IsZero(strains.GetDepth()))
   {
      THROW_RCSECTION(NoDepth, { {_T("angle"), angle} }); // the strain can't vary over the section
   }

   if (IsZeroCapacity(tension_limit) || IsZeroCapacity(compression_limit))
   {
      WBFL_LOG(Category, Trace, _T("the section has no tension or no compression capacity, so it has no moment capacity"));
      return std::make_unique<MomentCapacitySolution>();
   }

   // If the axial force is equal to the tension or compression capacity, the section is uniformly strained
   if (IsEqual(Fz, compression_limit.Fz))
   {
      return CreateSolution(strains, WBFL::Geometry::Plane3d(compression_limit.eo), 0.0, std::make_unique<GeneralSectionSolution>(*m_CompressionSolution));
   }

   if (IsEqual(Fz, tension_limit.Fz))
   {
      return CreateSolution(strains, WBFL::Geometry::Plane3d(tension_limit.eo), 0.0, std::make_unique<GeneralSectionSolution>(*m_TensionSolution));
   }

   if (!InRange(compression_limit.Fz, Fz, tension_limit.Fz))
   {
      THROW_RCSECTION(AxialForceExceedsCapacity, { {_T("Fz"), Fz}, {_T("compression capacity"), compression_limit.Fz}, {_T("tension capacity"), tension_limit.Fz} });
   }

   return AnalyzeSection(strains, Fz);
}

WBFL::Geometry::Point2d MomentCapacitySolverImpl::GetPlasticCentroid() const
{
   const auto& compression_limit = GetCompressionLimit();
   if (IsZero(compression_limit.Fz))
   {
      THROW_RCSECTION(NoCompressionCapacity);
   }

   const Float64 x = -compression_limit.My / compression_limit.Fz;
   const Float64 y = compression_limit.Mx / compression_limit.Fz;
   return WBFL::Geometry::Point2d(IsZero(x) ? 0 : x, IsZero(y) ? 0 : y);
}

void MomentCapacitySolverImpl::UpdateLimits() const
{
   if (!m_bUpdateLimits)
   {
      return; // the limits are up to date
   }

   const auto& section = GetSection();
   PRECONDITION_NOT_NULL(section);

   // The compression strain can't be more than the least of the materials' compression limits, but the tension strain
   // goes to the greatest of the tension limits because concrete cracks and the reinforcement carries on
   // Some materials don't have a limit (confined concrete in tension). They don't have a say in the range of strains.
   constexpr Float64 unlimited_strain = 1.0; // used if none of the materials has a limit
   std::optional<Float64> compression_strain;
   std::optional<Float64> tension_strain;
   const IndexType nShapes = section->GetShapeCount();
   for (IndexType shapeIdx = 0; shapeIdx < nShapes; shapeIdx++)
   {
      const auto material = section->GetForegroundMaterial(shapeIdx);
      if (material == nullptr)
      {
         continue; // shape is a void
      }

      const auto [min_strain, max_strain] = material->GetStrainLimits();
      if (-Float64_Max < min_strain) compression_strain = Max(min_strain, compression_strain.value_or(min_strain));
      if (max_strain < Float64_Max) tension_strain = Max(max_strain, tension_strain.value_or(max_strain));
   }

   // the strain is uniform so one slice is all that's needed
   GeneralSectionSolver solver;
   solver.SetSlices(1);
   solver.SetSection(section);

   auto get_limit = [&solver](Float64 strain, std::unique_ptr<GeneralSectionSolution>& solution)
   {
      solution = solver.Solve(WBFL::Geometry::Plane3d(strain));
      return CapacityLimit{ solution->GetFz(), solution->GetMx(), solution->GetMy(), strain };
   };

   m_CompressionCapacityLimit = get_limit(compression_strain.value_or(-unlimited_strain), m_CompressionSolution);
   m_TensionCapacityLimit = get_limit(tension_strain.value_or(unlimited_strain), m_TensionSolution);

   m_bUpdateLimits = false;
}

const CapacityLimit& MomentCapacitySolverImpl::GetCompressionLimit() const
{
   UpdateLimits();
   return m_CompressionCapacityLimit;
}

const CapacityLimit& MomentCapacitySolverImpl::GetTensionLimit() const
{
   UpdateLimits();
   return m_TensionCapacityLimit;
}

MomentCapacitySolverImpl::Trial MomentCapacitySolverImpl::AnalyzeTrial(const TrialStrains& strains, Float64 trial, Float64 Fz) const
{
   Trial result;
   result.Value = trial;
   result.StrainPlane = strains.GetStrainPlane(trial);
   result.Solution = m_GeneralSolver.Solve(result.StrainPlane);
   result.Error = result.Solution->GetFz() - Fz;
   return result;
}

MomentCapacitySolverImpl::Bracket MomentCapacitySolverImpl::FindBracket(const TrialStrains& strains, Float64 Fz) const
{
   auto bracket = (strains.GetSolutionMethod() == MomentCapacitySolver::SolutionMethod::FixedStrain) ? FindCurvatureBracket(strains, Fz) : FindStrainBracket(strains, Fz);
   if (!bracket)
   {
      THROW_RCSECTION(NeutralAxisNotBounded, { {_T("method"), GetName(strains.GetSolutionMethod())}, {_T("fixed value"), strains.GetFixedValue()}, {_T("Fz"), Fz}, {_T("angle"), strains.GetAngle()} });
   }

   WBFL_LOG(Category, Trace, _T("the solution is between trial values {:.8g} and {:.8g} (system units), where the out of balance force is {:.4f} kip and {:.4f} kip"),
      bracket->Lower.Value, bracket->Upper.Value, Kip(bracket->Lower.Error), Kip(bracket->Upper.Error));
   return std::move(*bracket);
}

bool MomentCapacitySolverImpl::HasInternalForce(const Trial& trial) const
{
   constexpr Float64 negligible = 0.001; // fraction of the greatest force the section can have
   return negligible * fabs(GetCompressionLimit().Fz) < fabs(trial.Solution->GetCompressionResultant()) || negligible * fabs(GetTensionLimit().Fz) < fabs(trial.Solution->GetTensionResultant());
}

std::optional<MomentCapacitySolverImpl::Bracket> MomentCapacitySolverImpl::FindStrainBracket(const TrialStrains& strains, Float64 Fz) const
{
   // Start with the range of strains the materials can have, and widen it until the solution is in it
   const auto method = strains.GetSolutionMethod();
   Float64 lower = (method == MomentCapacitySolver::SolutionMethod::FixedCompressionStrain) ? strains.GetFixedValue() : GetCompressionLimit().eo;
   Float64 upper = (method == MomentCapacitySolver::SolutionMethod::FixedTensionStrain) ? strains.GetFixedValue() : GetTensionLimit().eo;
   const Float64 first_lower = lower;
   const Float64 first_upper = upper;
   for (IndexType iter = 0; iter < m_MaxIter; iter++)
   {
      Bracket bracket{ AnalyzeTrial(strains, lower, Fz), AnalyzeTrial(strains, upper, Fz) };
      if (IsZero(Fz) && HasInternalForce(bracket.Lower) != HasInternalForce(bracket.Upper))
      {
         // The parts of the section with stress get thinner as the curvature increases. Without reinforcement, all forces can vanish
         // if the materials only have tension stress in a range of strains (UHPC). That isn't equilibrium. Look for it before that point.
         return FindBracketBeforeForcesVanish(strains, HasInternalForce(bracket.Lower) ? first_lower : first_upper, std::move(bracket));
      }

      if (bracket.Lower.Error * bracket.Upper.Error <= 0)
      {
         return bracket;
      }

      lower -= (upper - lower) / 2;
      upper += (upper - lower) / 2;
   }

   return std::nullopt;
}

MomentCapacitySolverImpl::Bracket MomentCapacitySolverImpl::FindBracketBeforeForcesVanish(const TrialStrains& strains, Float64 start, Bracket&& bracket) const
{
   // Go from the start, where there are forces, to the end that doesn't have any. There can be equilibrium in a small range of
   // curvatures only, so each step is a little greater than the one before it.
   const bool bLowerHasForce = HasInternalForce(bracket.Lower);
   const Float64 range = (bLowerHasForce ? bracket.Upper.Value : bracket.Lower.Value) - start;
   auto previous = AnalyzeTrial(strains, start, 0.0);
   constexpr Float64 first = 1.0e-5; // fraction of the range
   constexpr Float64 growth = 1.1;
   for (Float64 step = first; step < 1.0; step *= growth)
   {
      auto next = AnalyzeTrial(strains, start + step * range, 0.0);
      if (!HasInternalForce(next))
      {
         break;
      }

      if (previous.Error * next.Error <= 0)
      {
         return bLowerHasForce ? Bracket{ std::move(previous), std::move(next) } : Bracket{ std::move(next), std::move(previous) };
      }
      previous = std::move(next);
   }

   return std::move(bracket); // there isn't equilibrium
}

std::optional<MomentCapacitySolverImpl::Bracket> MomentCapacitySolverImpl::FindCurvatureBracket(const TrialStrains& strains, Float64 Fz) const
{
   // The strain is known somewhere in the depth of the section and the curvature is varied. The axial force doesn't
   // steadily increase or decrease with curvature, because some materials (UHPC) lose their stress past a strain limit.
   // There can be more than one curvature in equilibrium, and a wide range can have all of them inside with
   // the same sign of the out of balance force at both ends. Start from zero and go up in steps to find the first one.
   // Curvatures with compression on the compression side of the neutral axis come first.
   const Float64 max_curvature = (GetTensionLimit().eo - GetCompressionLimit().eo) / strains.GetDepth(); // full range of strain over the depth of the section
   constexpr int first = -12; // the first step is max_curvature/2^12
   constexpr int last = 8; // go well past the strain limits, the section can be in equilibrium there too

   for (auto direction : { 1.0, -1.0 })
   {
      auto lower = AnalyzeTrial(strains, 0.0, Fz);
      for (int step = first; step <= last; step++)
      {
         auto upper = AnalyzeTrial(strains, direction * std::ldexp(max_curvature, step), Fz);
         if (IsZero(Fz) && !HasInternalForce(upper))
         {
            break; // the forces have vanished without being in equilibrium
         }

         if (lower.Error * upper.Error <= 0)
         {
            return Bracket{ std::move(lower), std::move(upper) };
         }
         lower = std::move(upper);
      }
   }

   return std::nullopt;
}

std::unique_ptr<MomentCapacitySolution> MomentCapacitySolverImpl::AnalyzeSection(const TrialStrains& strains, Float64 Fz) const
{
   // solve with method of false position (aka regula falsi method)
   // http://en.wikipedia.org/wiki/False_position_method
   // http://mathworld.wolfram.com/MethodofFalsePosition.html

   auto [lower, upper] = FindBracket(strains, Fz);
   if (IsZero(Fz) && (!HasInternalForce(lower) || !HasInternalForce(upper)))
   {
      WBFL_LOG(Category, Trace, _T("the internal forces vanish without being in equilibrium, so the section has no moment capacity"));
      return std::make_unique<MomentCapacitySolution>();
   }

   int side = 0;
   IndexType iter = 0;
   std::optional<Trial> trial;
   for (iter = 0; iter < m_MaxIter; iter++)
   {
      if ((!trial || IsZero(trial->Error, m_AxialTolerance)) && IsZero(lower.Error, m_AxialTolerance) && IsZero(upper.Error, m_AxialTolerance))
      {
         break; // converged
      }

      trial = AnalyzeTrial(strains, (upper.Error * lower.Value - lower.Error * upper.Value) / (upper.Error - lower.Error), Fz);
      WBFL_LOG(Category, Trace, _T("iteration {}: trial value {:.8g} (system units), curvature {:.8g} 1/in, out of balance force {:.6f} kip"),
         iter + 1, trial->Value, PerInch(strains.GetCurvature(trial->Value)), Kip(trial->Error));

      // the trial replaces the end with the same sign. If that's the same end twice in a row, halve
      // the error of the other end so it gets its turn (the Illinois algorithm)
      if (0 < trial->Error * upper.Error)
      {
         upper.Value = trial->Value;
         upper.Error = trial->Error;
         if (side == -1) lower.Error /= 2;
         side = -1;
      }
      else if (0 < lower.Error * trial->Error)
      {
         lower.Value = trial->Value;
         lower.Error = trial->Error;
         if (side == 1) upper.Error /= 2;
         side = 1;
      }
      else
      {
         break; // exact
      }

      // The stress of some materials jumps at a strain limit, and the area of the slices can change a little when a cut goes past
      // a corner of a shape. If the equilibrium is at a jump, the ends meet there but the force is never within the tolerance.
      // A small jump is accepted, on the side that's closer to equilibrium. That's as close as it gets.
      constexpr Float64 same_value = 1.0e-9;
      constexpr Float64 small_jump = 1.0e-4; // fraction of the greatest force the section can have
      if (fabs(upper.Value - lower.Value) <= same_value * (fabs(upper.Value) + fabs(lower.Value)))
      {
         auto lower_side = AnalyzeTrial(strains, lower.Value, Fz);
         auto upper_side = AnalyzeTrial(strains, upper.Value, Fz);
         trial = std::move(fabs(lower_side.Error) < fabs(upper_side.Error) ? lower_side : upper_side);
         if (small_jump * Max(fabs(GetCompressionLimit().Fz), fabs(GetTensionLimit().Fz)) < fabs(trial->Error))
         {
            iter = m_MaxIter; // the ends can't get closer
            break;
         }
         WBFL_LOG(Category, Trace, _T("the solution is at a jump of the internal force, which is out of balance by {:.6f} kip"), Kip(trial->Error));
         break;
      }
   }

   if (m_MaxIter <= iter)
   {
      THROW_RCSECTION(NotConverged, { {_T("analysis"), GetName(strains.GetSolutionMethod())}, {_T("fixed value"), strains.GetFixedValue()}, {_T("Fz"), Fz}, {_T("angle"), strains.GetAngle()}, {_T("iterations"), iter}, {_T("tolerance"), m_AxialTolerance}, {_T("error"), trial->Error} });
   }

   auto& solution = trial ? *trial : upper;
   return CreateSolution(strains, solution.StrainPlane, strains.GetCurvature(solution.Value), std::move(solution.Solution));
}

std::unique_ptr<MomentCapacitySolution> MomentCapacitySolverImpl::CreateSolution(const TrialStrains& strains, const WBFL::Geometry::Plane3d& strainPlane, Float64 curvature, std::unique_ptr<GeneralSectionSolution>&& solution) const
{
   // The curvature of the primary shape is due to its initial strain and the incremental strain
   const auto& section = GetSection();
   const IndexType primaryShapeIdx = section->GetPrimaryShapeIndex();
   curvature /= section->GetElongationLength(primaryShapeIdx);
   if (const auto initial_strain = section->GetInitialStrain(primaryShapeIdx))
   {
      curvature += strains.GetCurvature(*initial_strain);
   }

   if (!strains.IsCompressionTopOrLeft()) curvature = -curvature; // see MomentCapacitySolution::GetCurvature

   WBFL_LOG(Category, Trace, _T("solution: Fz = {:.4f} kip, Mx = {:.4f} kip-ft, My = {:.4f} kip-ft, curvature {:.8g} 1/in{}"),
      Kip(solution->GetFz()), KipFeet(solution->GetMx()), KipFeet(solution->GetMy()), PerInch(curvature), solution->ExceededStrainLimits() ? _T(", a strain limit is exceeded") : _T(""));

   auto capacity_solution = std::make_unique<MomentCapacitySolution>();
   capacity_solution->InitSolution(strainPlane, strains.GetExtremeCompressionPoint(), strains.GetExtremeTensionPoint(), curvature, std::move(solution));
   return capacity_solution;
}
