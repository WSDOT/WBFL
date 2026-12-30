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
#include <GenericBridgeModel/GenericBridgeModel.h>
#include <LRFD/StrandPool.h>
#include <LRFD/RebarPool.h>
#include <Units/Units.h>
#include <Units/System.h>

namespace GenericBridgeUnitTests
{
   // The native library (GenericBridgeModel) gives exactly the results of the COM library it replaces
   TEST_CLASS(TestNativeModel)
   {
      static CComPtr<IDblArray> Array(const std::vector<Float64>& values)
      {
         CComPtr<IDblArray> depths;
         Assert::AreEqual(S_OK, depths.CoCreateInstance(CLSID_DblArray));
         for (auto value : values)
            depths->Add(value);
         return depths;
      }

      static void Compare(IHaunchDepthFunction* com, const WBFL::GenericBridge::HaunchDepthFunction& native)
      {
         for (int i = -40; i <= 400; i++)
         {
            const Float64 location = 0.9137 * i;
            Float64 depth;
            Assert::AreEqual(S_OK, com->GetHaunchDepth(location, &depth));
            Assert::AreEqual(depth, native.GetHaunchDepth(location));
         }
      }

   public:
      TEST_METHOD(HaunchDepths)
      {
         const std::vector<std::vector<Float64>> layouts{ {}, { 0.31 }, { 0.31, 0.17 }, { 0.31, 0.13, 0.22 }, { 0.1, 0.3, 0.2, 0.37 }, { 0.1, 0.3, 0.2, 0.37, 0.11, 0.07 } };
         for (const auto& depths : layouts)
         {
            CComPtr<ISimpleHaunchDepthFunction> simple;
            Assert::AreEqual(S_OK, simple.CoCreateInstance(CLSID_SimpleHaunchDepthFunction));
            simple->Initialize(-1.37, 143.21, Array(depths));
            Compare(simple, WBFL::GenericBridge::SimpleHaunchDepthFunction(-1.37, 143.21, depths));
         }

         CComPtr<ICompositeHaunchDepthFunction> composite;
         Assert::AreEqual(S_OK, composite.CoCreateInstance(CLSID_CompositeHaunchDepthFunction));
         composite->Initialize(-7.31, 60.7, Array(layouts[1]));
         WBFL::GenericBridge::CompositeHaunchDepthFunction native(-7.31, 60.7, layouts[1]);
         for (size_t i = 2; i < layouts.size(); i++)
         {
            composite->AddLayout(60.7 + i, Array(layouts[i]));
            native.AddLayout(60.7 + i, layouts[i]);
         }
         Compare(composite, native);
      }

      TEST_METHOD(Strands)
      {
         using PsStrand = WBFL::Materials::PsStrand;
         const auto* pool = WBFL::LRFD::StrandPool::GetInstance();
         int nStrands = 0;
         for (auto grade : { PsStrand::Grade::Gr1725, PsStrand::Grade::Gr1860, PsStrand::Grade::Gr2070 })
         {
            for (auto type : { PsStrand::Type::LowRelaxation, PsStrand::Type::StressRelieved })
            {
               for (int size = (int)PsStrand::Size::D635; size <= (int)PsStrand::Size::D1575; size *= 2)
               {
                  const auto* strand = pool->FindStrand(grade, type, PsStrand::Coating::None, (PsStrand::Size)size);
                  if (strand == nullptr) continue; // not made in this size
                  nStrands++;

                  CComPtr<IPrestressingStrand> com;
                  Assert::AreEqual(S_OK, com.CoCreateInstance(CLSID_PrestressingStrand));
                  com->put_Grade((StrandGrade)grade);
                  com->put_Type((StrandMaterialType)type);
                  com->put_Coating(::None);
                  com->put_Size((StrandSize)size);
                  com->put_InstallationStage(2);
                  com->put_RemovalStage(5);
                  WBFL::GenericBridge::PrestressingStrand native(*strand, 2, 5);

                  Float64 value;
                  com->get_NominalDiameter(&value);
                  Assert::AreEqual(value, native.GetNominalDiameter());
                  com->get_NominalArea(&value);
                  Assert::AreEqual(value, native.GetNominalArea());
                  com->get_UltimateStrength(&value);
                  Assert::AreEqual(value, native.GetUltimateStrength());
                  com->get_YieldStrength(&value);
                  Assert::AreEqual(value, native.GetYieldStrength());
                  com->get_ModulusE(&value);
                  Assert::AreEqual(value, native.GetModulusOfElasticity());

                  CComQIPtr<IMaterial> material(com);
                  for (StageIndexType stageIdx = 0; stageIdx < 8; stageIdx++)
                  {
                     material->get_E(stageIdx, &value);
                     Assert::AreEqual(value, native.GetE(stageIdx));
                     if (stageIdx == 5) continue; // the COM strand still has weight, but no stiffness, in the stage it is removed
                     material->get_Density(stageIdx, &value);
                     Assert::AreEqual(value, native.GetDensity(stageIdx));
                  }
               }
            }
         }
         Assert::IsTrue(20 < nStrands);
      }

      // The COM factory has its own table of bars, and converts units with the unit server
      TEST_METHOD(Rebars)
      {
         using Bar = WBFL::Materials::Rebar;
         struct Material { Bar::Type type; Bar::Grade grade; MaterialSpec comSpec; RebarGrade comGrade; };
         const Material materials[] = {
            { Bar::Type::A615, Bar::Grade40, msA615, Grade40 }, { Bar::Type::A615, Bar::Grade60, msA615, Grade60 },
            { Bar::Type::A615, Bar::Grade75, msA615, Grade75 }, { Bar::Type::A615, Bar::Grade80, msA615, Grade80 },
            { Bar::Type::A706, Bar::Grade60, msA706, Grade60 }, { Bar::Type::A706, Bar::Grade80, msA706, Grade80 },
            { Bar::Type::A1035, Bar::Grade100, msA1035, Grade100 } };
         const std::pair<Bar::Size, BarSize> sizes[] = {
            { Bar::Size::bs3, bs3 }, { Bar::Size::bs4, bs4 }, { Bar::Size::bs5, bs5 }, { Bar::Size::bs6, bs6 }, { Bar::Size::bs7, bs7 }, { Bar::Size::bs8, bs8 },
            { Bar::Size::bs9, bs9 }, { Bar::Size::bs10, bs10 }, { Bar::Size::bs11, bs11 }, { Bar::Size::bs14, bs14 }, { Bar::Size::bs18, bs18 } };

         CComPtr<IUnitServer> server;
         Assert::AreEqual(S_OK, server.CoCreateInstance(CLSID_UnitServer));
         Assert::AreEqual(S_OK, server->SetSystemUnits(CComBSTR("kg"), CComBSTR("m"), CComBSTR("sec"), CComBSTR("C"), CComBSTR("rad")));
         CComPtr<IUnitConvert> convert;
         server->get_UnitConvert(&convert);
         CComPtr<IRebarFactory> factory;
         Assert::AreEqual(S_OK, factory.CoCreateInstance(CLSID_RebarFactory));

         for (const auto& m : materials)
         {
            for (const auto& [size, comSize] : sizes)
            {
               const auto* bar = WBFL::LRFD::RebarPool::GetInstance()->GetRebar(m.type, m.grade, size);
               if (bar == nullptr) continue; // the pool doesn't have the bars that aren't made
               CComPtr<IRebar> com;
               Assert::AreEqual(S_OK, factory->CreateRebar(m.comSpec, m.comGrade, comSize, convert, 3, &com));
               WBFL::GenericBridge::Rebar native(*bar, 3);

               CComBSTR name;
               com->get_Name(&name);
               Assert::AreEqual((LPCWSTR)name, native.GetName().substr(0, name.Length()).c_str());

               Float64 value;
               com->get_NominalDiameter(&value);
               Assert::AreEqual(value, native.GetNominalDiameter());
               com->get_NominalArea(&value);
               Assert::AreEqual(value, native.GetNominalArea());
               com->get_UltimateStrength(&value);
               Assert::AreEqual(value, native.GetUltimateStrength());
               com->get_YieldStrength(&value);
               Assert::AreEqual(value, native.GetYieldStrength());

               CComQIPtr<IMaterial> material(com);
               for (StageIndexType stageIdx = 0; stageIdx < 6; stageIdx++)
               {
                  material->get_E(stageIdx, &value);
                  Assert::AreEqual(value, native.GetE(stageIdx));
                  // the COM factory gives the weight per volume, everything else has the mass per volume
                  material->get_Density(stageIdx, &value);
                  Assert::AreEqual(value, native.GetDensity(stageIdx) * ::WBFL::Units::System::GetGravitationalAcceleration(), 0.001 * value);
               }
            }
         }
      }

      TEST_METHOD(RebarRows)
      {
         using namespace WBFL::GenericBridge;
         const std::pair<RebarRowOrientation, RowArrangement> arrangements[] = { { rroLeft, RowArrangement::AnchorAtLeft }, { rroHCenter, RowArrangement::HorizontallyCentered },
            { rroRight, RowArrangement::AnchorAtRight }, { rroUp, RowArrangement::AnchorAtBottom }, { rroVCenter, RowArrangement::VerticallyCentered }, { rroDown, RowArrangement::AnchorAtTop } };

         CComPtr<IRebar> comRebar;
         Assert::AreEqual(S_OK, comRebar.CoCreateInstance(CLSID_Rebar));
         comRebar->put_InstallationStage(2);
         RebarRow::Bars bars;
         bars.Rebar = std::make_shared<WBFL::GenericBridge::Rebar>(*WBFL::LRFD::RebarPool::GetInstance()->GetRebar(WBFL::Materials::Rebar::Type::A615, WBFL::Materials::Rebar::Grade60, WBFL::Materials::Rebar::Size::bs5), 2);
         bars.Count = 5;
         bars.Spacing = 0.137;
         bars.LeftHook = WBFL::GenericBridge::HookType::Hook90;
         bars.RightHook = WBFL::GenericBridge::HookType::Hook180;

         CComPtr<IRebarLayout> com;
         Assert::AreEqual(S_OK, com.CoCreateInstance(CLSID_RebarLayout));
         WBFL::GenericBridge::RebarLayout native;
         Float64 start = 1.37;
         for (const auto& [orientation, arrangement] : arrangements)
         {
            start += 3.1;
            const Float64 end = start + 23.7;
            const WBFL::Geometry::Point2d startAnchor(0.33, -0.71), endAnchor(0.41, -1.93);
            CComPtr<IPoint2d> comStart, comEnd;
            comStart.CoCreateInstance(CLSID_Point2d);
            comStart->Move(startAnchor.X(), startAnchor.Y());
            comEnd.CoCreateInstance(CLSID_Point2d);
            comEnd->Move(endAnchor.X(), endAnchor.Y());

            CComPtr<IFixedLengthRebarLayoutItem> item;
            item.CoCreateInstance(CLSID_FixedLengthRebarLayoutItem);
            item->put_Start(start);
            item->put_End(end);
            CComPtr<IRebarRowPattern> pattern;
            pattern.CoCreateInstance(CLSID_RebarRowPattern);
            pattern->putref_Rebar(comRebar);
            pattern->put_AnchorPoint(etStart, comStart);
            pattern->put_AnchorPoint(etEnd, comEnd);
            pattern->put_Count(bars.Count);
            pattern->put_Spacing(bars.Spacing);
            pattern->put_Orientation(orientation);
            pattern->put_Hook(qcbLeft, ht90);
            pattern->put_Hook(qcbRight, ht180);
            item->AddRebarPattern(pattern);
            com->Add(item);

            bars.Arrangement = arrangement;
            native.AddRow(std::make_shared<StraightRebarRow>(start, end, startAnchor, endAnchor, bars));

            CComPtr<IPoint2dCollection> comProfile;
            pattern->get_Profile(0, &comProfile);
            const auto profile = native.GetRows().back()->GetProfile();
            for (IndexType i = 0; i < 2; i++)
            {
               CComPtr<IPoint2d> point;
               comProfile->get_Item(i, &point);
               Float64 x, y;
               point->Location(&x, &y);
               // the COM pattern calculates the end again from the start and the length
               Assert::AreEqual(x, profile[i].X(), 1.0e-13);
               Assert::AreEqual(y, profile[i].Y());
            }
         }

         for (StageIndexType stageIdx : { (StageIndexType)1, (StageIndexType)2, INVALID_INDEX })
         {
            for (int i = 0; i <= 60; i++)
            {
               const Float64 location = 0.853 * i;
               CComPtr<IRebarSection> comSection;
               Assert::AreEqual(S_OK, com->CreateRebarSection(location, stageIdx, &comSection));
               const auto section = stageIdx == INVALID_INDEX ? native.CreateSection(location) : native.CreateSection(location, stageIdx);
               IndexType count;
               comSection->get_Count(&count);
               Assert::AreEqual((size_t)count, section.size());
               for (IndexType barIdx = 0; barIdx < count; barIdx++)
               {
                  CComPtr<IRebarSectionItem> item;
                  comSection->get_Item(barIdx, &item);
                  CComPtr<IPoint2d> point;
                  item->get_Location(&point);
                  Float64 x, y;
                  point->Location(&x, &y);
                  Assert::AreEqual(x, section[barIdx].Location.X(), 1.0e-13); // the length is calculated once more in COM
                  Assert::AreEqual(y, section[barIdx].Location.Y(), 1.0e-13);
                  item->get_LeftExtension(&x);
                  Assert::AreEqual(x, section[barIdx].LeftExtension);
                  item->get_RightExtension(&x);
                  Assert::AreEqual(x, section[barIdx].RightExtension, 1.0e-13);
                  ::HookType left, right;
                  item->get_LeftHook(&left);
                  item->get_RightHook(&right);
                  Assert::IsTrue(left == ht90 && section[barIdx].LeftHook == WBFL::GenericBridge::HookType::Hook90);
                  Assert::IsTrue(right == ht180 && section[barIdx].RightHook == WBFL::GenericBridge::HookType::Hook180);
               }
            }
         }
      }
   };
}
