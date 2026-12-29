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

#include "pch.h"
#include "../TensionStressModel.h"
#include <GeomModel/CompositeShape.h>
#include <GeomModel/Polygon.h>
#include <LRFD/RebarPool.h>
#include <RCSection/GeneralSectionSolution.h>
#include <vector>

using namespace WBFL::GenericBridge;
using namespace WBFL::GenericBridgeTools;
using WBFL::Geometry::CompositeShape;
using WBFL::System::XProgrammingError;

// Tests of the tension force and the reinforcement for the higher tension stress limit. Tension forces are compared with closed form solutions.

namespace GenericBridgeModelUnitTests
{
   namespace
   {
      constexpr Float64 W = 1.0;
      constexpr Float64 H = 1.8;
      constexpr Float64 fs = 200.0e6; // stress limit of the bars
      constexpr Float64 S = 6.0e6;

      const WBFL::Materials::Rebar& GetBar()
      {
         using MyRebar = WBFL::Materials::Rebar;
         return *WBFL::LRFD::RebarPool::GetInstance()->GetRebar(MyRebar::Type::A615, MyRebar::Grade60, MyRebar::Size::bs5);
      }
      const Float64 Ab = GetBar().GetNominalArea(); // area of each of the 4 bars of the section

      std::shared_ptr<WBFL::Geometry::Shape> CreatePolygon(const std::vector<std::pair<Float64, Float64>>& points)
      {
         auto polygon = std::make_shared<WBFL::Geometry::Polygon>();
         for (const auto& [x, y] : points) polygon->AddPoint(x, y);
         return polygon;
      }

      std::shared_ptr<WBFL::Geometry::Shape> CreateRectangle(Float64 w, Float64 h) { return CreatePolygon({ { -w / 2, -h / 2 }, { -w / 2, h / 2 }, { w / 2, h / 2 }, { w / 2, -h / 2 } }); }

      // four bars, 0.05 below the top
      RebarSection CreateBars(Float64 extension = 10.0, Float64 y = -0.05)
      {
         const auto rebar = std::make_shared<Rebar>(GetBar(), 0);
         RebarSection bars;
         for (int i = 0; i < 4; i++) bars.push_back({ { W * ((i + 0.5) / 4 - 0.5), y }, extension, extension, HookType::None, HookType::None, rebar });
         return bars;
      }

      // Stresses are given for three corners. The fourth one is on the same plane.
      void Analyze(AlternativeTensileStressRequirements& r, Float64 topLeft, Float64 topRight, Float64 bottomLeft)
      {
         if (!r.shape) r.shape = CreateRectangle(W, H);
         r.rebarSection = CreateBars();
         r.fy = GetBar().GetYieldStrength();
         r.fsMax = fs;
         r.fc = 48.0e6;
         r.density = 2400.0;
         r.Ytg = H / 2;
         r.pntTopLeft.Move(-W / 2, H / 2, topLeft);
         r.pntTopRight.Move(W / 2, H / 2, topRight);
         r.pntBottomLeft.Move(-W / 2, -H / 2, bottomLeft);
         r.pntBottomRight.Move(W / 2, -H / 2, topRight + bottomLeft - topLeft);
         r = CalculateAlternativeTensileStressRequirements(r);
      }

      void Check(const AlternativeTensileStressRequirements& r, Float64 T, Float64 area)
      {
         Assert::AreEqual(T, r.T, 1.0e-9 * S);
         Assert::AreEqual(area, r.AreaTension, 1.0e-9);
         Assert::AreEqual(T / fs, r.AsRequired, 1.0e-12);
         Assert::IsTrue(r.tensionArea != nullptr);
         Assert::IsTrue(r.tensionForceSolution != nullptr);

         Float64 slice_area = 0;
         Float64 slice_force = 0;
         for (IndexType i = 0; i < r.tensionForceSolution->GetSliceCount(); i++)
         {
            const auto* slice = r.tensionForceSolution->GetSlice(i);
            slice_area += slice->GetArea();
            slice_force += slice->GetArea() * slice->GetForegroundStress();
         }
         Assert::AreEqual(area, slice_area, 1.0e-9);
         Assert::AreEqual(T, slice_force, 1.0e-9 * S);
      }

      void CheckNoTensionArea(const AlternativeTensileStressRequirements& r)
      {
         Assert::AreEqual(0.0, r.T);
         Assert::AreEqual(0.0, r.AreaTension);
         Assert::IsTrue(r.tensionArea == nullptr);
         Assert::IsTrue(r.tensionForceSolution == nullptr);
         Assert::IsTrue(r.bIsAdequateRebar);
      }
   }

   TEST_CLASS(TestAlternativeTensileStress)
   {
   public:
      TEST_METHOD(TensionAtTop)
      {
         AlternativeTensileStressRequirements r;
         Analyze(r, S, S, -2 * S); // the neutral axis is at the third point
         Check(r, S * W * H / 6, W * H / 3);
         Assert::AreEqual(-H / 3, r.Yna, 1.0e-12);
         Assert::AreEqual(0.0, r.NAslope);
         Assert::AreEqual(4 * Ab, r.AsProvided, 1.0e-12);
         Assert::IsFalse(r.bIsAdequateRebar);
      }

      TEST_METHOD(TensionAtBottom)
      {
         AlternativeTensileStressRequirements r;
         Analyze(r, -2 * S, -2 * S, S);
         Check(r, S * W * H / 6, W * H / 3);
         Assert::AreEqual(-2 * H / 3, r.Yna, 1.0e-12);
         Assert::AreEqual(0.0, r.AsProvided); // the bars are in compression
      }

      TEST_METHOD(TensionInTheWholeSection)
      {
         AlternativeTensileStressRequirements r;
         Analyze(r, S, S, S);
         Check(r, S * W * H, W * H);
         Analyze(r, 3 * S, 2 * S, 2 * S); // 3, 2, 2 and 1 at the corners
         Check(r, 2 * S * W * H, W * H);
         Assert::AreEqual(4 * Ab, r.AsProvided, 1.0e-12);
      }

      TEST_METHOD(BiaxialBending)
      {
         AlternativeTensileStressRequirements r;
         Analyze(r, S, 0.0, 0.0); // the neutral axis is a diagonal, and one third of the stress is at the centroid of the triangle
         Check(r, S / 3 * W * H / 2, W * H / 2);
         Assert::AreEqual(H / W, r.NAslope, 1.0e-9);
         Assert::AreEqual(-H / 2, r.Yna, 1.0e-9);
         Analyze(r, 0.0, S, -S);
         Check(r, S / 3 * W * H / 2, W * H / 2);
         Assert::AreEqual(-H / W, r.NAslope, 1.0e-9);
      }

      TEST_METHOD(BendingAboutTheVerticalAxis)
      {
         AlternativeTensileStressRequirements r;
         Analyze(r, S, -S, S);
         Check(r, S / 2 * W * H / 2, W * H / 2);
         Assert::AreEqual(2 * Ab, r.AsProvided, 1.0e-12); // bars on the left side
         Analyze(r, -2 * S, S, -2 * S);
         Check(r, S / 2 * W * H / 3, W * H / 3);
         Assert::AreEqual(Float64_Max, r.NAslope);
      }

      TEST_METHOD(SectionWithVoid)
      {
         auto box = std::make_shared<CompositeShape>();
         box->AddShape(*CreateRectangle(W, H));
         box->AddShape(*CreateRectangle(W / 2, H / 2), CompositeShape::ShapeType::Void);
         AlternativeTensileStressRequirements r;
         r.shape = box;
         Analyze(r, S, S, 3 * S);
         Check(r, 2 * S * 0.75 * W * H, 0.75 * W * H);
         Analyze(r, S, S, -S); // half of the box, without half of the void
         Check(r, S / 2 * W * H / 2 - S / 4 * W * H / 8, 0.75 * W * H / 2);
      }

      TEST_METHOD(ResultsOfEarlierAnalysisAreCleared)
      {
         AlternativeTensileStressRequirements r;
         Analyze(r, S, S, -S);
         Assert::IsTrue(r.tensionForceSolution != nullptr);
         Analyze(r, -S, -S, -S);
         CheckNoTensionArea(r);
         Assert::AreEqual(-1.0, r.AsRequired);
         Analyze(r, 0.0, 0.0, 0.0);
         CheckNoTensionArea(r);
         Assert::AreEqual(0.0, r.Yna);
      }

      TEST_METHOD(TensionOnlyInACornerThatIsChamfered)
      {
         AlternativeTensileStressRequirements r;
         constexpr Float64 c = 0.2;
         r.shape = CreatePolygon({ { -W / 2, -H / 2 }, { -W / 2, H / 2 - c }, { -W / 2 + c, H / 2 }, { W / 2, H / 2 }, { W / 2, -H / 2 } });
         Analyze(r, S, -9 * S, -17 * S); // zero at 0.1 from the corner
         CheckNoTensionArea(r);
         Assert::AreEqual(0.0, r.AsRequired);
      }

      TEST_METHOD(BarsNearTheFaceInTensionAlwaysCount)
      {
         // the neutral axis is 0.02 below the top, so the bars are in compression
         AlternativeTensileStressRequirements r;
         constexpr Float64 bottom = -S * (H - 0.02) / 0.02;
         Analyze(r, S, S, bottom);
         Assert::AreEqual(0.0, r.AsProvided);
         r.MaxCoverToUseHigherTensionStressLimit = 0.05;
         r = CalculateAlternativeTensileStressRequirements(r);
         Assert::AreEqual(4 * Ab, r.AsProvided, 1.0e-12);

         // the same at the bottom
         Analyze(r, bottom, bottom, S);
         Assert::AreEqual(0.0, r.AsProvided); // the bars are at the top
         r.rebarSection = CreateBars(10.0, 0.05 - H);
         r = CalculateAlternativeTensileStressRequirements(r);
         Assert::AreEqual(4 * Ab, r.AsProvided, 1.0e-12);
         r.MaxCoverToUseHigherTensionStressLimit = 0.04; // the cover is 0.042
         r = CalculateAlternativeTensileStressRequirements(r);
         Assert::AreEqual(0.0, r.AsProvided);
      }

      TEST_METHOD(BarsThatAreNotDevelopedCountPartially)
      {
         AlternativeTensileStressRequirements r;
         Analyze(r, S, S, S);
         r.rebarSection = CreateBars(0.1);
         r = CalculateAlternativeTensileStressRequirements(r);
         const Float64 As = r.AsProvided;
         Assert::IsTrue(0.0 < As);
         Assert::IsTrue(As < 4 * Ab);
         r.rebarSection = CreateBars(0.05); // half of the length
         r = CalculateAlternativeTensileStressRequirements(r);
         Assert::AreEqual(As / 2, r.AsProvided, 1.0e-12);
         r.bAdjustForDevelopmentLength = false;
         r = CalculateAlternativeTensileStressRequirements(r);
         Assert::AreEqual(4 * Ab, r.AsProvided, 1.0e-12);
      }

      TEST_METHOD(StressLimitOfTheBars)
      {
         AlternativeTensileStressInput input;
         input.fy = 420.0e6;
         input.fsMax = 200.0e6;
         Assert::AreEqual(200.0e6, input.GetAllowableBarStress());
         input.bLimitBarStress = false;
         Assert::AreEqual(210.0e6, input.GetAllowableBarStress());
         input.bLimitBarStress = true;
         input.fsMax = 220.0e6;
         Assert::AreEqual(210.0e6, input.GetAllowableBarStress());
         input.fy = 0.0;
         WBFL::System::ExpectThrow<XProgrammingError>([&] { input.GetAllowableBarStress(); });
      }

      TEST_METHOD(RequiredConcreteStrengthOfALimit)
      {
         constexpr Float64 Never = ConcreteTensionStressLimit::NoStrengthIsEnough;
         ConcreteTensionStressLimit limit{ 2.0, std::nullopt };
         Assert::AreEqual(4.0, limit.CalculateRequiredConcreteStrength(4.0)); // 4 = 2*sqrt(4)
         Assert::AreEqual(0.0, limit.CalculateRequiredConcreteStrength(0.0));
         Assert::AreEqual(0.0, limit.CalculateRequiredConcreteStrength(-4.0)); // compression
         limit.MaxStress = 4.0;
         Assert::AreEqual(4.0, limit.CalculateRequiredConcreteStrength(4.0)); // equal to the maximum
         Assert::AreEqual(Never, limit.CalculateRequiredConcreteStrength(4.1));
         Assert::AreEqual(0.0, limit.CalculateRequiredConcreteStrength(-4.1));
         limit = { 0.0, std::nullopt }; // tension isn't permitted
         Assert::AreEqual(Never, limit.CalculateRequiredConcreteStrength(1.0));
         Assert::AreEqual(0.0, limit.CalculateRequiredConcreteStrength(0.0));
      }

      TEST_METHOD(RequiredConcreteStrength_IsForTheLimitThatAppliesToTheSection)
      {
         const ConcreteTensionStressLimit limit{ 2.0, 3.0 }, higherLimit{ 4.0, std::nullopt };
         AlternativeTensileStressRequirements r;
         Analyze(r, S, S, -S);
         r.AsRequired = r.AsProvided; // enough
         r.bIsAdequateRebar = true;
         Assert::IsTrue(r.CanUseHigherTensionStressLimit());
         Assert::AreEqual(1.0, r.CalculateRequiredConcreteStrength(4.0, limit, higherLimit)); // 4 = 4*sqrt(1). the maximum doesn't apply
         r.bIsAdequateRebar = false;
         Assert::IsFalse(r.CanUseHigherTensionStressLimit());
         Assert::AreEqual(1.0, r.CalculateRequiredConcreteStrength(2.0, limit, higherLimit)); // 2 = 2*sqrt(1)
         Assert::AreEqual(ConcreteTensionStressLimit::NoStrengthIsEnough, r.CalculateRequiredConcreteStrength(4.0, limit, higherLimit));
      }

      TEST_METHOD(HigherLimitIsNotUsedInCompression)
      {
         AlternativeTensileStressRequirements r;
         Analyze(r, -S, -S, -S);
         Assert::IsTrue(r.bIsAdequateRebar); // none is needed
         Assert::IsFalse(r.CanUseHigherTensionStressLimit());
         Assert::IsFalse(AlternativeTensileStressRequirements().CanUseHigherTensionStressLimit()); // not calculated
      }

      TEST_METHOD(TensionNeedsAShape)
      {
         AlternativeTensileStressRequirements r;
         Analyze(r, -S, -S, -S);
         r.shape = nullptr;
         r = CalculateAlternativeTensileStressRequirements(r); // there isn't tension
         r.pntTopLeft.Move(-W / 2, H / 2, S);
         WBFL::System::ExpectThrow<XProgrammingError>([&] { CalculateAlternativeTensileStressRequirements(r); });
      }

      TEST_METHOD(Material)
      {
         TensionStressModel material;
         Assert::AreEqual(S, material.ComputeStress(S).first);
         Assert::AreEqual(0.0, material.ComputeStress(-S).first);
         Assert::IsTrue(material.ComputeStress(-S).second);
         const auto [min, max] = material.GetStrainLimits();
         Assert::AreEqual(-Float64_Max, min);
         Assert::AreEqual(Float64_Max, max);
         const auto clone = material.Clone();
         Assert::AreEqual(material.GetName(), clone->GetName());
         Assert::AreEqual(1.0, clone->GetModulusOfElasticity());
         Assert::AreEqual(Float64_Max, clone->GetYieldStrain());
         Assert::AreEqual(Float64_Max, clone->GetStrainAtPeakStress());
      }
   };
}
