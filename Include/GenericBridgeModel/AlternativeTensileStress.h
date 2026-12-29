///////////////////////////////////////////////////////////////////////
// Copyright © 1999-2026  Washington State Department of Transportation
//                        Bridge and Structures Office
//
// This library is a part of the Washington Bridge Foundation Libraries
// and was developed as part of the Alternate Route Project
//
// This program is free software; you can redistribute it and/or modify
// it under the terms of the Alternate Route Open Source License as
// published by the Washington State Department of Transportation,
// Bridge and Structures Office.
//
// This program is distributed in the hope that it will be useful,
// but is distributed AS IS, WITHOUT ANY WARRANTY; without even the
// implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR
// PURPOSE.  See the Alternate Route Library Open Source License for more details.
//
// You should have received a copy of the Alternate Route Open Source License
// along with this program; if not, write to the Washington State
// Department of Transportation, Bridge and Structures Office,
// P.O. Box 47340, Olympia, WA 98503, USA or e-mail
// Bridge_Support@wsdot.wa.gov
///////////////////////////////////////////////////////////////////////

#pragma once

#include <GenericBridgeModel/RebarLayout.h>
#include <GeomModel/Primitives3d.h>
#include <GeomModel/Shape.h>
#include <Materials/MaterialTypes.h>
#include <RCSection/GeneralSectionSolution.h>
#include <memory>
#include <optional>

namespace WBFL
{
   namespace GenericBridgeTools
   {
      /// @brief A stressed girder section and its bonded reinforcement
      ///
      /// The shape and the four points are in centroid coordinates: (0,0) is at the centroid of the section, and Y is up.
      /// The bars are in girder section coordinates: (0,0) is at the top center of the girder.
      struct GENERICBRIDGEMODELCLASS AlternativeTensileStressInput
      {
         /// @name Reinforcement
         /// @{
         WBFL::GenericBridge::RebarSection rebarSection;
         Float64 fy{ 0.0 }; ///< yield strength of the bars
         bool bLimitBarStress{ true }; ///< if true, the stress in the bars cannot exceed fsMax
         Float64 fsMax{ 0.0 }; ///< maximum bar stress if bLimitBarStress is true
         bool bAdjustForDevelopmentLength{ true }; ///< if true, the area of a bar is reduced when it isn't fully developed. The properties of the concrete are only used for this.
         Float64 MaxCoverToUseHigherTensionStressLimit{ 0.0 }; ///< bars with this cover or less are always counted when their side of the girder is in tension. Zero if there isn't such a rule.
         /// @}

         /// @name Concrete
         /// @{
         WBFL::Materials::ConcreteType concreteType{ WBFL::Materials::ConcreteType::Normal };
         Float64 fc{ 0.0 };
         bool bHasFct{ false };
         Float64 Fct{ 0.0 };
         Float64 density{ 0.0 };
         /// @}

         std::shared_ptr<const WBFL::Geometry::Shape> shape; ///< the concrete section. Required if there is tension in it.
         Float64 Ytg{ 0.0 }; ///< elevation of the top of the girder in centroid coordinates

         /// @name Corners of the girder. The stress at the point is in Z, and tension is positive.
         /// @{
         WBFL::Geometry::Point3d pntTopLeft;
         WBFL::Geometry::Point3d pntTopRight;
         WBFL::Geometry::Point3d pntBottomLeft;
         WBFL::Geometry::Point3d pntBottomRight;
         /// @}

         /// @brief The stress in the bars that carry the tension force: half of the yield strength, with a limit if there is one
         Float64 GetAllowableBarStress() const;
      };

      /// @brief The tension stress limit of concrete as a function of its strength: Coefficient*sqrt(f'c), but not more than MaxStress if there is a maximum
      struct GENERICBRIDGEMODELCLASS ConcreteTensionStressLimit
      {
         Float64 Coefficient{ 0.0 }; ///< includes the concrete density modification factor, lambda
         std::optional<Float64> MaxStress;

         static constexpr Float64 NoStrengthIsEnough = -99999; ///< the required strength if the limit can't be satisfied with any strength

         /// @brief The concrete strength that makes the limit equal to the stress
         /// @param f stress in the concrete. Tension is positive.
         /// @return 0 if there isn't tension, and NoStrengthIsEnough if the stress is more than the maximum of the limit
         Float64 CalculateRequiredConcreteStrength(Float64 f) const;
      };

      /// @brief The tension force in the concrete of a section, and the reinforcement needed to carry it
      ///
      /// The concrete can have a higher tensile stress if there is enough reinforcement in the tension zone. See LRFD 5.9.2.3.1b and C5.9.2.3.1b.
      struct GENERICBRIDGEMODELCLASS AlternativeTensileStressRequirements : public AlternativeTensileStressInput
      {
         std::shared_ptr<const WBFL::Geometry::Shape> tensionArea; ///< the part of the shape in tension. nullptr if there is none.
         Float64 AreaTension{ 0.0 }; ///< area of the part in tension

         std::shared_ptr<const WBFL::RCSection::GeneralSectionSolution> tensionForceSolution; ///< slices of the tension area. nullptr if there is none.
         Float64 T{ 0.0 }; ///< tension force

         Float64 Yna{ 0.0 }; ///< elevation of the neutral axis at the center line of the girder, in girder section coordinates
         Float64 NAslope{ 0.0 }; ///< slope of the neutral axis. Float64_Max if it is vertical.

         Float64 AsProvided{ 0.0 }; ///< area of the bars in the tension zone
         Float64 AsRequired{ 0.0 }; ///< area of the bars needed to carry the tension force. -1 if the entire section is in compression.
         bool bIsAdequateRebar{ false }; ///< true if there are enough bars to use the higher tension stress limit

         /// @brief Returns true if the higher tension stress limit applies to this section
         ///
         /// This needs tension and enough reinforcement to carry it. When the entire section is in compression bIsAdequateRebar is true, because
         /// no reinforcement is needed, but the higher limit isn't used: it would be reported for sections that don't have any reinforcement.
         bool CanUseHigherTensionStressLimit() const;

         /// @brief The concrete strength needed at this section for a tension stress
         ///
         /// The strength is for the limit that applies to this section, so it agrees with the check of the stress. Don't use the lesser strength of
         /// the two limits: the strength for the higher limit isn't enough at a section that doesn't have sufficient reinforcement.
         ///
         /// The reinforcement is evaluated for the actual concrete strength. A different strength changes the development length of the bars, and
         /// this effect on the reinforcement provided isn't considered.
         /// @param f stress in the concrete. Tension is positive.
         /// @param limit limit without sufficient reinforcement
         /// @param higherLimit limit with sufficient reinforcement
         /// @return see ConcreteTensionStressLimit::CalculateRequiredConcreteStrength
         Float64 CalculateRequiredConcreteStrength(Float64 f, const ConcreteTensionStressLimit& limit, const ConcreteTensionStressLimit& higherLimit) const;
      };

      /// @brief Calculates the tension force in a section and compares the reinforcement in the tension zone with what is needed to carry it
      GENERICBRIDGEMODELFUNC AlternativeTensileStressRequirements CalculateAlternativeTensileStressRequirements(const AlternativeTensileStressInput& input);
   }; // GenericBridgeTools
}; // WBFL
