///////////////////////////////////////////////////////////////////////
// LRFD - Utility library to support equations, methods, and procedures
//        from the AASHTO LRFD Bridge Design Specification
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

#include <Lrfd\LrfdExp.h>
#include <System\Flags.h>

namespace WBFL
{
   namespace LRFD
   {
      /// @brief How a distribution factor was computed. DFResult::ControllingMethod is a set of these:
      /// one of the methods, plus the overrides and corrections that were applied.
      enum class DFMethod : Int16
      {
         SpecEqn                 = 0x0001, ///< Equation from the specification
         LeverRule               = 0x0002, ///< Lever rule
         RigidMethod             = 0x0004, ///< Rigid method
         LanesDivBeams           = 0x0008, ///< Number of lanes divided by number of beams
         SpecialOverride         = 0x0010, ///< Special override for the method in question
         InteriorOverride        = 0x0020, ///< The interior factor is used because it is larger than the exterior factor
         MomentOverride          = 0x0040, ///< The moment factor is used in place of the shear factor
         EOverride               = 0x0080, ///< The e factor is multiplied by the interior factor to get the exterior factor
         SOverDMethod            = 0x0100, ///< The factor was computed using S/D. Always with SpecEqn.
         LanesBeamsOverride      = 0x0200, ///< The lanes/beams method was used because the factor was smaller than lanes/beams
         MultilaneFactorOverride = 0x0400, ///< The multi-lane factor is always used, without enveloping (TxDOT U beams)
         MomentSkewCorrection    = 0x1000, ///< The skew correction for moment was applied
         ShearSkewCorrection     = 0x2000  ///< The skew correction for shear was applied
      };

      /// @brief Indicates what to do with range of applicability:
      enum class RangeOfApplicabilityAction 
      { 
         Enforce,            ///< Computation fails if any parameter outside of ROA
         Ignore,             ///< Ignore ROA and compute abiding by any parameters in range
         IgnoreUseLeverRule  ///< Compute g using lever rule if any parameters outside of ROA
      };

      // There are some range of applicability issues that must be computed bridge-wide. These constants represent those and may be OR'd
      // A value of zero means there is no issue
      constexpr int LLDF_BWROA_EXCESSIVE_CURVATURE = 0x0001; // Bridge curvature exceeds ROA
      constexpr int LLDF_BWROA_DIFFERENT_STIFFNESS = 0x0002; // Stiffness of beams are too different
      constexpr int LLDF_BWROA_NOT_PARALLEL        = 0x0004; // Beams are not parallel

      /// @brief Standard interface for all live load distribution factor calculators.
      class LRFDCLASS ILiveLoadDistributionFactor
      {
      public:

         /// @brief Simple class to indicate whether an equation method was used
         /// Previous version or'd all data into Method data member - this put too much strain on reporting classes to determine what actually happened
         struct WasUsed
         {
            bool bWasUsed;

            WasUsed() : bWasUsed(false)
            {;}
         };

         /// @brief Results of distribution factors computed by the LRFD equations
         struct EqnMethod : public WasUsed
         {
            Float64 mg; // Result for basic equation
            Float64 e; // Correction factor for exterior girders (1.0 if interior girder)
            Float64 C;  // C value used in S/D comp. Ignore for other equation methods
            Float64 K;  // K ""             ""                 ""                 ""
            Float64 D;  // D ""             ""                 ""                 "" 
            Float64 m; // multiple presence factor

            EqnMethod() : e(1.0), mg(0.0), C(0.0), K(0.0), D(0.0), m(-1)
            {;}
         };

         /// @brief Results of distribution factors computed by the lever rule
         struct LeverRuleMethod : public WasUsed
         {
            Float64 mg;
            std::vector<Float64> AxleLocations;
            Float64 Sleft; // Girder spacing to left/right of girder
            Float64 Sright;
            Float64 m; // multiple presence factor
            Float64 de; // Used only for exterior girders
            IndexType nLanesUsed; // number of live load lanes actually used
            GirderIndexType Nb; // number of beams (girders)
            bool  bWasExterior; // true if an exterior beam was analyzed

            LeverRuleMethod(): mg(-1.0), Sleft(0.0), Sright(0.0), m(-1), de(0.0), nLanesUsed(-1), Nb(0), bWasExterior(false)
            {;}
         };

         /// @brief Results of distribution factors computed by the rigid method
         struct RigidMethod : public WasUsed
         {
            Float64 mg;
            Float64 Nl;
            Float64 Nb;
            Float64 Xext;
            std::vector<Float64> e;
            std::vector<Float64> x;
            Float64 m; // multiple presence factor

            RigidMethod(): mg(-1.0), Nl(0), Nb(0), Xext(0.0), m(-1)
            {;}
         };

         /// @brief Results of distribution factors computed by the number of lanes and beams method
         struct LanesBeamsMethod : public WasUsed
         {
            Float64 mg;
            IndexType Nl;
            GirderIndexType Nb;
            Float64 m; // multiple presence factor

            LanesBeamsMethod(): mg(-1.0), Nl(0), Nb(0), m(-1)
            {;}
         };

         /// @brief Detailed results from distribution factor calculation
         struct DFResult
         {
            Float64 mg;                    // the answer
            Float64 SkewCorrectionFactor; 
            WBFL::System::FlagSet<DFMethod> ControllingMethod; // how it was computed
            EqnMethod       EqnData;
            LeverRuleMethod LeverRuleData;
            RigidMethod     RigidData;
            LanesBeamsMethod LanesBeamsData;

            DFResult(): mg(-1.0), SkewCorrectionFactor(1.0)
            {;}

            Float64 GetMultiplePresenceFactor() const
            {
               Float64 m;
               if (ControllingMethod.IsAnySet({ DFMethod::SpecEqn, DFMethod::SpecialOverride }))
               {
                  m = EqnData.m;
               }
               else if (ControllingMethod.IsSet(DFMethod::LeverRule))
               {
                  m = LeverRuleData.m;
               }
               else if (ControllingMethod.IsSet(DFMethod::RigidMethod))
               {
                  m = RigidData.m;
               }
               else if (ControllingMethod.IsSet(DFMethod::LanesDivBeams))
               {
                  m = LanesBeamsData.m;
               }
               else
               {
                  CHECK(false);
                  m = -1;
               }
               CHECK(0 < m);
               return m;
            }
         };

         enum class Location {IntGirder,ExtGirder};
         enum class DfSide {LeftSide, RightSide}; // side looking up station
         enum class NumLoadedLanes {One,TwoOrMore};
         enum class DeckType {Concrete,SteelGrid,FilledGrid,WoodPlank,
                        StressLaminated,SpikeLaminated,GlueLaminated};

         virtual ~ILiveLoadDistributionFactor() = default;

         virtual Float64 MomentDF(Location loc,NumLoadedLanes numLanes,LimitState ls) const = 0;
         virtual Float64 ShearDF(Location loc,NumLoadedLanes numLanes,LimitState ls) const = 0;
         virtual Float64 ReactionDF(Location loc,NumLoadedLanes numLanes,LimitState ls) const = 0;

         virtual DFResult MomentDFEx(Location loc,NumLoadedLanes numLanes,LimitState ls) const = 0;
         virtual DFResult ShearDFEx(Location loc,NumLoadedLanes numLanes,LimitState ls) const = 0;
         virtual DFResult ReactionDFEx(Location loc,NumLoadedLanes numLanes,LimitState ls) const = 0;

         // ------- use these when overriding equations to get lever rule results with correct skew factors
         virtual ILiveLoadDistributionFactor::DFResult DistributeMomentByLeverRule(Location loc,NumLoadedLanes numLanes,bool applyMpf) const = 0;
         virtual ILiveLoadDistributionFactor::DFResult DistributeShearByLeverRule(Location loc,NumLoadedLanes numLanes, bool applyMpf) const = 0;
         virtual ILiveLoadDistributionFactor::DFResult DistributeReactionByLeverRule(Location loc,NumLoadedLanes numLanes, bool applyMpf) const = 0;

         // ------- use these to deal with how range of applicability is to be treated. Bridge Wide values are determined by clients -------------------
         // Bridge-wide range of applicability issues (constants: LLDF_BWROA_*) that are computed by outside sources
         // Return value of zero means that there are no issues
         virtual void SetRangeOfApplicability(RangeOfApplicabilityAction action,Int32 bridgeWideRangeOfApplicability) = 0;
         virtual RangeOfApplicabilityAction GetRangeOfApplicabilityAction() const = 0;
         virtual Int32 GetBridgeWideRangeOfApplicabilityIssue() const = 0;
      };
   };
};
