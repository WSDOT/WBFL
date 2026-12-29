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

#include <GenericBridgeModel/GenericBridgeModelExp.h>
#include <GeomModel/Shape.h>
#include <GeomModel/Polygon.h>
#include <GeomModel/Plane3d.h>
#include <GeomModel/Primitives.h>
#include <memory>
#include <vector>

namespace WBFL
{
   namespace GenericBridge
   {
      /// @brief A side of the bridge, looking ahead on station
      enum class BridgeSide { Left, Right };

      /// @brief A left and a right part of a width. Both are positive, measured from the nominal centerline of the girder.
      struct LeftRight
      {
         Float64 Left;
         Float64 Right;
         Float64 Total() const { return Left + Right; }
      };

      /// @brief A level where the web of a girder changes width, such as where it meets a flange
      struct WebSection
      {
         Float64 Elevation; ///< from the top of the girder, negative downwards
         Float64 Width; ///< total width of all webs
         std::_tstring Description;
      };

      enum class SplittingDirection { Vertical, Horizontal };

      /// @brief Dimension of the girder that sets the length of the splitting zone at its ends
      struct SplittingZone
      {
         Float64 Dimension;
         SplittingDirection Direction;
      };

      /// @brief The cross section of a precast girder
      ///
      /// It is a beam shape that also answers questions about its webs, flanges and mating surfaces.
      ///
      /// This class doesn't know which types of girders exist. To add one, also outside of this library, derive from it, or from a
      /// derived class that is close to it, and supply what differs. Special abilities are separate interfaces: AsymmetricSection,
      /// JointedSection, FlangePoints and DeckedSection. Ask for them with a dynamic_cast.
      ///
      /// Horizontal locations are measured from the centerline of the girder, negative to the left.
      class GENERICBRIDGEMODELCLASS GirderSection
      {
      public:
         virtual ~GirderSection() = default;
         virtual std::unique_ptr<GirderSection> CreateClone() const = 0;

         /// @name Shape and position
         /// @{

         /// @brief The shape of the girder, with its voids
         const WBFL::Geometry::Shape& GetShape() const;

         /// @brief Creates the shape of the girder without its voids
         virtual std::unique_ptr<WBFL::Geometry::Shape> CreateSolidShape() const;

         virtual IndexType GetVoidCount() const;
         virtual std::unique_ptr<WBFL::Geometry::Shape> CreateVoidShape(IndexType voidIdx) const;

         virtual void Offset(Float64 dx, Float64 dy);
         void Move(WBFL::Geometry::Shape::LocatorPoint point, const WBFL::Geometry::Point2d& to);
         virtual void Rotate(const WBFL::Geometry::Point2d& center, Float64 angle);

         /// @brief The point the girder is positioned by, on its centerline at the top. It turns with the girder.
         virtual WBFL::Geometry::Point2d GetWorkPoint() const;
         /// @}

         /// @name Dimensions
         /// @{
         virtual Float64 GetNominalHeight() const = 0;
         virtual Float64 GetOverallHeight() const; ///< same as the nominal height, unless the top of the girder is sloped
         virtual LeftRight GetTopWidth() const = 0;
         virtual LeftRight GetBottomWidth() const = 0;
         virtual Float64 GetMinTopFlangeThickness() const = 0;
         virtual Float64 GetMinBottomFlangeThickness() const = 0; ///< zero if there isn't a bottom flange
         /// @}

         /// @name Webs
         /// @{
         virtual WebIndexType GetWebCount() const = 0;
         virtual Float64 GetWebLocation(WebIndexType webIdx) const = 0;
         virtual Float64 GetWebThickness(WebIndexType webIdx) const = 0;
         virtual Float64 GetWebSpacing(SpacingIndexType spaceIdx) const = 0; ///< zero if there is one web
         virtual Float64 GetMinWebThickness() const;
         virtual Float64 GetShearWidth() const; ///< the sum of the web thicknesses, unless a section defines something else

         /// @brief Plane through the middle of a web, with X horizontal, Y up and Z along the girder. The top center of the girder is at the origin.
         virtual WBFL::Geometry::Plane3d GetWebPlane(WebIndexType webIdx) const;

         /// @brief Web thickness for effective flange width calculations (box beams in LRFD 4.6.2.6.1 before 2008)
         virtual Float64 GetEffectiveWebThickness() const;

         /// @brief Distance from the centerline of the girder to the centerline of its exterior webs
         virtual Float64 GetExteriorWebDistance() const = 0;

         /// @brief The levels where the web can be critical for principal stresses, from top to bottom
         virtual std::vector<WebSection> GetWebSections() const = 0;

         /// @brief The parts of the bottom of the girder below the webs, where debonding of strands is limited. The top of the girder is at 0.
         /// @return empty if the section doesn't define them
         virtual std::vector<WBFL::Geometry::Rect2d> GetWebWidthProjectionsForDebonding() const = 0;
         /// @}

         /// @name Flanges
         /// @{
         virtual FlangeIndexType GetTopFlangeCount() const = 0;
         virtual Float64 GetTopFlangeLocation(FlangeIndexType flangeIdx) const = 0;
         virtual Float64 GetTopFlangeWidth(FlangeIndexType flangeIdx) const = 0;
         virtual Float64 GetTopFlangeThickness(FlangeIndexType flangeIdx) const = 0;
         virtual Float64 GetTopFlangeSpacing(SpacingIndexType spaceIdx) const = 0; ///< zero if there is one flange

         virtual FlangeIndexType GetBottomFlangeCount() const = 0;
         virtual Float64 GetBottomFlangeLocation(FlangeIndexType flangeIdx) const = 0;
         virtual Float64 GetBottomFlangeWidth(FlangeIndexType flangeIdx) const = 0;
         virtual Float64 GetBottomFlangeThickness(FlangeIndexType flangeIdx) const = 0;
         /// @}

         /// @name Mating surfaces: where the girder touches the deck
         /// @param girderOnly false to include the longitudinal joints
         /// @{
         virtual MatingSurfaceIndexType GetMatingSurfaceCount() const;
         virtual Float64 GetMatingSurfaceLocation(MatingSurfaceIndexType surfaceIdx, bool girderOnly) const;
         virtual Float64 GetMatingSurfaceWidth(MatingSurfaceIndexType surfaceIdx, bool girderOnly) const;

         /// @brief The top of a mating surface. Empty if it is flat.
         virtual std::vector<WBFL::Geometry::Point2d> GetMatingSurfaceProfile(MatingSurfaceIndexType surfaceIdx, bool girderOnly) const;
         /// @}

         virtual SplittingZone GetSplittingZone() const = 0;

         /// @brief Takes the depth that wears away off the top of the girder. The bottom stays in place.
         /// @return false if this section can't do it. Clip its shape instead.
         virtual bool RemoveSacrificialDepth(Float64 depth);

      protected:
         explicit GirderSection(std::shared_ptr<WBFL::Geometry::Shape> shape);

         /// @brief Copies get their own shape
         GirderSection(const GirderSection& other);
         GirderSection& operator=(const GirderSection& other);

         /// @brief The shape, to change it. The dimensions of a section change only through its own functions.
         WBFL::Geometry::Shape& ModifyShape();


         /// @brief The top of the girder on its centerline, turned with the girder. The bottom center (hook point) is the center of rotation.
         /// @param height height of the girder at the centerline
         WBFL::Geometry::Point2d GetTopCenter(Float64 height) const;

      private:
         std::shared_ptr<WBFL::Geometry::Shape> m_Shape;
         Float64 m_Rotation{ 0.0 };
      };

      /// @brief Gives a section class its typed beam shape and CreateClone
      /// @tparam Section the class that derives from this one
      /// @tparam Beam the beam shape, for example WBFL::Geometry::PrecastBeam
      /// @tparam Base GirderSection, or a class derived from it
      template <class Section, class Beam, class Base = GirderSection>
      class GirderSectionOf : public Base
      {
      public:
         /// @brief The beam shape, with its dimensions
         const Beam& GetBeam() const { return static_cast<const Beam&>(Base::GetShape()); }

         std::unique_ptr<GirderSection> CreateClone() const override { return std::make_unique<Section>(static_cast<const Section&>(*this)); }

      protected:
         /// @param beam the beam shape. The section gets its own copy.
         explicit GirderSectionOf(const Beam& beam) : Base(std::make_shared<Beam>(beam)) {}

         Beam& ModifyBeam() { return static_cast<Beam&>(Base::ModifyShape()); }
      };

      /// @brief A section that isn't symmetric about its vertical centerline
      class GENERICBRIDGEMODELCLASS AsymmetricSection
      {
      public:
         struct Heights { Float64 Min; Float64 Centerline; Float64 Max; };

         virtual ~AsymmetricSection() = default;
         virtual Heights GetHeights() const = 0;

         /// @brief Points on the top of the section where stresses are calculated, from left to right
         virtual std::vector<WBFL::Geometry::Point2d> GetTopStressPoints() const = 0;

         /// @brief Points on the bottom of the section where stresses are calculated, from left to right
         virtual std::vector<WBFL::Geometry::Point2d> GetBottomStressPoints() const = 0;

         /// @brief Returns true if stresses are calculated as if the section bends about its horizontal axis only
         virtual bool IgnoreBiaxialBending() const { return false; }
      };

      /// @brief A section that can be made solid, as it is in the end blocks of a girder
      class GENERICBRIDGEMODELCLASS FillableSection
      {
      public:
         virtual ~FillableSection() = default;

         /// @brief Fills the voids, or the space between the webs of a U-girder
         virtual void Fill() = 0;
      };

      /// @brief Width of a web at the top and bottom
      struct WebWidth { Float64 Top; Float64 Bottom; };

      /// @brief A section with a web that can be made wider, as it is in the end blocks of a girder
      class GENERICBRIDGEMODELCLASS WidenableWebSection
      {
      public:
         virtual ~WidenableWebSection() = default;
         virtual WebWidth GetWebWidth() const = 0;

         /// @brief Makes the web wider, into the fillets and flanges if it is wide enough. Flanges that are narrower than the web get its width.
         /// The height doesn't change. A width that is less than the width of the web has no effect.
         virtual void WidenWeb(const WebWidth& width) = 0;
      };

      /// @brief A section that can have another depth, as it does along a spliced girder
      class GENERICBRIDGEMODELCLASS VariableDepthSection
      {
      public:
         virtual ~VariableDepthSection() = default;

         /// @brief Changes the depth of the web and the bottom flange
         /// @param height height of the girder
         /// @param bottomFlangeDepth depth of the bottom flange at its edges, or zero to keep it as it is
         /// @throws XGenericBridge if the flanges don't fit in the height
         virtual void SetDepths(Float64 height, Float64 bottomFlangeDepth) = 0;
      };

      /// @brief A section with a longitudinal joint along the edges of its top flange
      class GENERICBRIDGEMODELCLASS JointedSection
      {
      public:
         virtual ~JointedSection() = default;

         /// @brief Sets the joints. A joint moves with the section.
         /// @param left the joint at the left edge, or null. The first point of the polygon is its top left corner and the last one its top right corner.
         /// @param right the joint at the right edge, or null. Its points are in the same order.
         virtual void SetJoints(std::shared_ptr<const WBFL::Geometry::Polygon> left, std::shared_ptr<const WBFL::Geometry::Polygon> right) = 0;

         virtual std::shared_ptr<const WBFL::Geometry::Polygon> GetLeftJoint() const = 0;
         virtual std::shared_ptr<const WBFL::Geometry::Polygon> GetRightJoint() const = 0;

         /// @brief The points of the edge of the top flange that a joint is cast against, from top to bottom
         virtual std::vector<WBFL::Geometry::Point2d> GetJointEdge(BridgeSide side) const = 0;

         /// @brief True if there is room for concrete in the keyway when the girder touches the next one
         virtual bool IsKeywayOpen() const = 0;
      };

      /// @brief A section that knows the corners of its flanges
      class GENERICBRIDGEMODELCLASS FlangePoints
      {
      public:
         struct TopFlange
         {
            WBFL::Geometry::Point2d LeftTop, LeftBottom;
            WBFL::Geometry::Point2d Centerline; ///< top of the flange on the centerline of the girder
            WBFL::Geometry::Point2d Center; ///< top of the flange where its slope changes (the crown)
            WBFL::Geometry::Point2d RightTop, RightBottom;
         };
         struct BottomFlange { WBFL::Geometry::Point2d LeftTop, LeftBottom, RightTop, RightBottom; };

         virtual ~FlangePoints() = default;
         virtual TopFlange GetTopFlangePoints() const = 0;
         virtual BottomFlange GetBottomFlangePoints() const = 0;
      };

      /// @brief A section with a top flange that is the deck of the bridge
      class GENERICBRIDGEMODELCLASS DeckedSection
      {
      public:
         virtual ~DeckedSection() = default;
         virtual LeftRight GetOverhangs() const = 0; ///< from the centerline of the web to the edges of the top flange
         virtual Float64 GetCrownLocation() const = 0; ///< from the left edge of the top flange
         virtual LeftRight GetCrownSlopes() const = 0; ///< slopes of the top flange left and right of the crown
         virtual Float64 GetMaxHeight() const = 0;
         virtual Float64 GetCenterlineHeight() const = 0;
         virtual WBFL::Geometry::Point2d GetBottomCenterPoint() const = 0;
         virtual void AddTopFlangeThickening(Float64 thickening) = 0;
      };
   }; // GenericBridge
}; // WBFL
