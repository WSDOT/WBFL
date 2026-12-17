#include "pch.h"
#include "CppUnitTest.h"
#include <System/ExpectThrow.h>


using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using namespace WBFL::COGO;

using WBFL::System::ExpectThrow;
using WBFL::System::XProgrammingError;

namespace CoordGeomUnitTests
{
	TEST_CLASS(TestSurface)
	{
	public:
		
		TEST_METHOD(BasicSurface)
      {
         auto alignment = Alignment::Create();
         auto profile = Profile::Create();
         Float64 elev = 100.0;
         auto segment = ProfileSegment::Create(ProfilePoint(0.0, elev), ProfilePoint(100.0, elev));
         profile->AddProfileElement(segment); // flat profile at elevation 100
         auto surface = Surface::Create(4, 2, 2);
         profile->AddSurface(0, surface);
         alignment->AddProfile(0, profile);

         Assert::IsTrue(surface->GetSurfaceTemplateSegmentCount() == 4);

         auto surface_template = surface->CreateSurfaceTemplate(0.00); // Template at Station 0+00
         surface_template->UpdateSegmentParameters(0, 10, 0.04, SurfaceTemplateSegment::SlopeType::Horizontal);
         surface_template->UpdateSegmentParameters(1, 10, 0.02, SurfaceTemplateSegment::SlopeType::Horizontal);
         surface_template->UpdateSegmentParameters(2, 10, -0.02, SurfaceTemplateSegment::SlopeType::Horizontal);
         surface_template->UpdateSegmentParameters(3, 10, -0.04, SurfaceTemplateSegment::SlopeType::Horizontal);

         surface_template = surface->CreateSurfaceTemplate(50.00); // Template at Station 0+50
         surface_template->UpdateSegmentParameters(0, 10, 0.04, SurfaceTemplateSegment::SlopeType::Horizontal);
         surface_template->UpdateSegmentParameters(1, 10, 0.02, SurfaceTemplateSegment::SlopeType::Horizontal);
         surface_template->UpdateSegmentParameters(2, 10, -0.02, SurfaceTemplateSegment::SlopeType::Horizontal);
         surface_template->UpdateSegmentParameters(3, 10, -0.04, SurfaceTemplateSegment::SlopeType::Horizontal);

         surface_template = surface->CreateSurfaceTemplate(100.00); // Template at Station 1+00
         surface_template->UpdateSegmentParameters(0, 10, 0.04, SurfaceTemplateSegment::SlopeType::Horizontal);
         surface_template->UpdateSegmentParameters(1, 10, 0.02, SurfaceTemplateSegment::SlopeType::Horizontal);
         surface_template->UpdateSegmentParameters(2, 10, -0.02, SurfaceTemplateSegment::SlopeType::Horizontal);
         surface_template->UpdateSegmentParameters(3, 10, -0.04, SurfaceTemplateSegment::SlopeType::Horizontal);

         std::shared_ptr<SurfaceTemplate> st1, st2;
         std::tie(st1, st2) = surface->GetBoundingTemplates(25.0);
         Assert::IsTrue(st1->GetStation() == Station(0.00));
         Assert::IsTrue(st2->GetStation() == Station(50.00));

         std::tie(st1, st2) = surface->GetBoundingTemplates(75.0);
         Assert::IsTrue(st1->GetStation() == Station(50.00));
         Assert::IsTrue(st2->GetStation() == Station(100.00));

         std::tie(st1, st2) = surface->GetBoundingTemplates(-50);
         Assert::IsTrue(st1->GetStation() == Station(0.00));
         Assert::IsTrue(st2->GetStation() == Station(0.00));

         std::tie(st1, st2) = surface->GetBoundingTemplates(200);
         Assert::IsTrue(st1->GetStation() == Station(100.00));
         Assert::IsTrue(st2->GetStation() == Station(100.00));

         Assert::IsTrue(surface->ContainsStation(0.0) == true);
         Assert::IsTrue(surface->ContainsStation(50.0) == true);
         Assert::IsTrue(surface->ContainsStation(100.0) == true);
         Assert::IsTrue(surface->ContainsStation(-100.0) == false);
         Assert::IsTrue(surface->ContainsStation(500.0) == false);

         Station s1, s2;
         std::tie(s1, s2) = surface->GetStationRange();
         Assert::IsTrue(s1 == Station(0.0));
         Assert::IsTrue(s2 == Station(100.0));
      }

      TEST_METHOD(WidenedSurface)
      {
         auto alignment = Alignment::Create();
         auto profile = Profile::Create();
         Float64 elev = 100.0;
         auto segment = ProfileSegment::Create(ProfilePoint(0.0, elev), ProfilePoint(100.0, elev));
         profile->AddProfileElement(segment); // flat profile at elevation 100
         auto surface = Surface::Create(4, 2, 2);
         profile->AddSurface(0, surface);
         alignment->AddProfile(0, profile);

         auto surface_template = surface->CreateSurfaceTemplate(0.00); // Template at Station 0+00
         surface_template->UpdateSegmentParameters(0, 10, 0.04, SurfaceTemplateSegment::SlopeType::Horizontal);
         surface_template->UpdateSegmentParameters(1, 10, 0.02, SurfaceTemplateSegment::SlopeType::Horizontal);
         surface_template->UpdateSegmentParameters(2, 10, -0.02, SurfaceTemplateSegment::SlopeType::Horizontal);
         surface_template->UpdateSegmentParameters(3, 10, -0.04, SurfaceTemplateSegment::SlopeType::Horizontal);

         surface_template = surface->CreateSurfaceTemplate(100.00); // Template at Station 1+00
         surface_template->UpdateSegmentParameters(0, 10, 0.04, SurfaceTemplateSegment::SlopeType::Horizontal);
         surface_template->UpdateSegmentParameters(1, 10, 0.02, SurfaceTemplateSegment::SlopeType::Horizontal);
         surface_template->UpdateSegmentParameters(2, 10, -0.02, SurfaceTemplateSegment::SlopeType::Horizontal);
         surface_template->UpdateSegmentParameters(3, 10, -0.04, SurfaceTemplateSegment::SlopeType::Horizontal);

         auto widening = Widening::Create();
         surface->AddWidening(widening);
         widening->SetSegment(0, 0);
         widening->SetSegment(1, 3);
         widening->SetWidening(10.0);
         widening->SetBeginTransition(10.0);
         widening->SetBeginFullWidening(40.0);
         widening->SetEndFullWidening(60.0);
         widening->SetEndTransition(90.0);

         auto template_cut = surface->CreateSurfaceTemplateSectionCut(-50.0, false);
         Assert::IsTrue(IsEqual(template_cut->GetSegment(0).GetWidth(), 10.0));
         Assert::IsTrue(IsEqual(template_cut->GetSegment(1).GetWidth(), 10.0));
         Assert::IsTrue(IsEqual(template_cut->GetSegment(2).GetWidth(), 10.0));
         Assert::IsTrue(IsEqual(template_cut->GetSegment(3).GetWidth(), 10.0));

         template_cut = surface->CreateSurfaceTemplateSectionCut(25.0, false);
         Assert::IsTrue(IsEqual(template_cut->GetSegment(0).GetWidth(), 15.0));
         Assert::IsTrue(IsEqual(template_cut->GetSegment(1).GetWidth(), 10.0));
         Assert::IsTrue(IsEqual(template_cut->GetSegment(2).GetWidth(), 10.0));
         Assert::IsTrue(IsEqual(template_cut->GetSegment(3).GetWidth(), 15.0));

         template_cut = surface->CreateSurfaceTemplateSectionCut(50.0, false);
         Assert::IsTrue(IsEqual(template_cut->GetSegment(0).GetWidth(), 20.0));
         Assert::IsTrue(IsEqual(template_cut->GetSegment(1).GetWidth(), 10.0));
         Assert::IsTrue(IsEqual(template_cut->GetSegment(2).GetWidth(), 10.0));
         Assert::IsTrue(IsEqual(template_cut->GetSegment(3).GetWidth(), 20.0));

         template_cut = surface->CreateSurfaceTemplateSectionCut(75.0, false);
         Assert::IsTrue(IsEqual(template_cut->GetSegment(0).GetWidth(), 15.0));
         Assert::IsTrue(IsEqual(template_cut->GetSegment(1).GetWidth(), 10.0));
         Assert::IsTrue(IsEqual(template_cut->GetSegment(2).GetWidth(), 10.0));
         Assert::IsTrue(IsEqual(template_cut->GetSegment(3).GetWidth(), 15.0));

         template_cut = surface->CreateSurfaceTemplateSectionCut(150.0, false);
         Assert::IsTrue(IsEqual(template_cut->GetSegment(0).GetWidth(), 10.0));
         Assert::IsTrue(IsEqual(template_cut->GetSegment(1).GetWidth(), 10.0));
         Assert::IsTrue(IsEqual(template_cut->GetSegment(2).GetWidth(), 10.0));
         Assert::IsTrue(IsEqual(template_cut->GetSegment(3).GetWidth(), 10.0));

         widening->SetSegment(0, 1);
         widening->SetSegment(1, 2);

         template_cut = surface->CreateSurfaceTemplateSectionCut(25.0, false);
         Assert::IsTrue(IsEqual(template_cut->GetSegment(0).GetWidth(), 10.0));
         Assert::IsTrue(IsEqual(template_cut->GetSegment(1).GetWidth(), 15.0));
         Assert::IsTrue(IsEqual(template_cut->GetSegment(2).GetWidth(), 15.0));
         Assert::IsTrue(IsEqual(template_cut->GetSegment(3).GetWidth(), 10.0));

         template_cut = surface->CreateSurfaceTemplateSectionCut(50.0, false);
         Assert::IsTrue(IsEqual(template_cut->GetSegment(0).GetWidth(), 10.0));
         Assert::IsTrue(IsEqual(template_cut->GetSegment(1).GetWidth(), 20.0));
         Assert::IsTrue(IsEqual(template_cut->GetSegment(2).GetWidth(), 20.0));
         Assert::IsTrue(IsEqual(template_cut->GetSegment(3).GetWidth(), 10.0));

         template_cut = surface->CreateSurfaceTemplateSectionCut(75.0, false);
         Assert::IsTrue(IsEqual(template_cut->GetSegment(0).GetWidth(), 10.0));
         Assert::IsTrue(IsEqual(template_cut->GetSegment(1).GetWidth(), 15.0));
         Assert::IsTrue(IsEqual(template_cut->GetSegment(2).GetWidth(), 15.0));
         Assert::IsTrue(IsEqual(template_cut->GetSegment(3).GetWidth(), 10.0));

         widening->SetWidening(-10);
         template_cut = surface->CreateSurfaceTemplateSectionCut(25.0, false);
         Assert::IsTrue(IsEqual(template_cut->GetSegment(0).GetWidth(), 10.0));
         Assert::IsTrue(IsEqual(template_cut->GetSegment(1).GetWidth(), 5.0));
         Assert::IsTrue(IsEqual(template_cut->GetSegment(2).GetWidth(), 5.0));
         Assert::IsTrue(IsEqual(template_cut->GetSegment(3).GetWidth(), 10.0));

         template_cut = surface->CreateSurfaceTemplateSectionCut(50.0, false);
         Assert::IsTrue(IsEqual(template_cut->GetSegment(0).GetWidth(), 10.0));
         Assert::IsTrue(IsEqual(template_cut->GetSegment(1).GetWidth(), 0.0));
         Assert::IsTrue(IsEqual(template_cut->GetSegment(2).GetWidth(), 0.0));
         Assert::IsTrue(IsEqual(template_cut->GetSegment(3).GetWidth(), 10.0));

         template_cut = surface->CreateSurfaceTemplateSectionCut(75.0, false);
         Assert::IsTrue(IsEqual(template_cut->GetSegment(0).GetWidth(), 10.0));
         Assert::IsTrue(IsEqual(template_cut->GetSegment(1).GetWidth(), 5.0));
         Assert::IsTrue(IsEqual(template_cut->GetSegment(2).GetWidth(), 5.0));
         Assert::IsTrue(IsEqual(template_cut->GetSegment(3).GetWidth(), 10.0));
      }

      TEST_METHOD(SuperelevatedSurface)
      {
         auto alignment = Alignment::Create();
         auto profile = Profile::Create();
         Float64 elev = 100.0;
         auto segment = ProfileSegment::Create(ProfilePoint(0.0, elev), ProfilePoint(100.0, elev));
         profile->AddProfileElement(segment); // flat profile at elevation 100
         auto surface = Surface::Create(4, 2, 2);
         profile->AddSurface(0, surface);
         alignment->AddProfile(0, profile);

         auto surface_template1 = surface->CreateSurfaceTemplate(0.00); // Template at Station 0+00
         surface_template1->UpdateSegmentParameters(0, 10, 0.04, SurfaceTemplateSegment::SlopeType::Horizontal);
         surface_template1->UpdateSegmentParameters(1, 10, 0.02, SurfaceTemplateSegment::SlopeType::Horizontal);
         surface_template1->UpdateSegmentParameters(2, 10, -0.02, SurfaceTemplateSegment::SlopeType::Horizontal);
         surface_template1->UpdateSegmentParameters(3, 10, -0.04, SurfaceTemplateSegment::SlopeType::Horizontal);

         auto surface_template2 = surface->CreateSurfaceTemplate(100.00); // Template at Station 1+00
         surface_template2->UpdateSegmentParameters(0, 10, 0.04, SurfaceTemplateSegment::SlopeType::Horizontal);
         surface_template2->UpdateSegmentParameters(1, 10, 0.02, SurfaceTemplateSegment::SlopeType::Horizontal);
         surface_template2->UpdateSegmentParameters(2, 10, -0.02, SurfaceTemplateSegment::SlopeType::Horizontal);
         surface_template2->UpdateSegmentParameters(3, 10, -0.04, SurfaceTemplateSegment::SlopeType::Horizontal);

         auto superelevation = Superelevation::Create(0.0, 40, 60, 100, 0.06, 2); // pivot about center
         surface->AddSuperelevation(superelevation);

         auto template_cut = surface->CreateSurfaceTemplateSectionCut(50.0, true);
         Assert::IsTrue(IsEqual(template_cut->GetSegmentSlope(0), 0.06));
         Assert::IsTrue(IsEqual(template_cut->GetSegmentSlope(1), 0.06));
         Assert::IsTrue(IsEqual(template_cut->GetSegmentSlope(2), 0.06));
         Assert::IsTrue(IsEqual(template_cut->GetSegmentSlope(3), 0.06));

         Assert::IsTrue(IsEqual(template_cut->GetRidgePointElevation(0), 98.8));
         Assert::IsTrue(IsEqual(template_cut->GetRidgePointElevation(1), 99.4));
         Assert::IsTrue(IsEqual(template_cut->GetRidgePointElevation(2), 100.0));
         Assert::IsTrue(IsEqual(template_cut->GetRidgePointElevation(3), 100.6));
         Assert::IsTrue(IsEqual(template_cut->GetRidgePointElevation(4), 101.2));

         // pivot about left edge
         superelevation->SetPivotPoint(0);
         template_cut = surface->CreateSurfaceTemplateSectionCut(50.0, true);
         Assert::IsTrue(IsEqual(template_cut->GetRidgePointElevation(0), 99.4));
         Assert::IsTrue(IsEqual(template_cut->GetRidgePointElevation(1), 100.0));
         Assert::IsTrue(IsEqual(template_cut->GetRidgePointElevation(2), 100.6));
         Assert::IsTrue(IsEqual(template_cut->GetRidgePointElevation(3), 101.2));
         Assert::IsTrue(IsEqual(template_cut->GetRidgePointElevation(4), 101.8));

         // pivot about right edge
         superelevation->SetPivotPoint(4);
         template_cut = surface->CreateSurfaceTemplateSectionCut(50.0, true);
         Assert::IsTrue(IsEqual(template_cut->GetRidgePointElevation(0), 97.0));
         Assert::IsTrue(IsEqual(template_cut->GetRidgePointElevation(1), 97.6));
         Assert::IsTrue(IsEqual(template_cut->GetRidgePointElevation(2), 98.2));
         Assert::IsTrue(IsEqual(template_cut->GetRidgePointElevation(3), 98.8));
         Assert::IsTrue(IsEqual(template_cut->GetRidgePointElevation(4), 99.4));

         // Fix the slope of the outside so it isn't changed by superelevation
         surface_template1->UpdateSegmentParameters(0, 10, 0.04, SurfaceTemplateSegment::SlopeType::FixedHorizontal);
         surface_template2->UpdateSegmentParameters(0, 10, 0.04, SurfaceTemplateSegment::SlopeType::FixedHorizontal);
         surface_template1->UpdateSegmentParameters(3, 10, -0.04, SurfaceTemplateSegment::SlopeType::FixedHorizontal);
         surface_template2->UpdateSegmentParameters(3, 10, -0.04, SurfaceTemplateSegment::SlopeType::FixedHorizontal);
         superelevation->SetPivotPoint(2); // pivot about center
         template_cut = surface->CreateSurfaceTemplateSectionCut(50.0, true);
         Assert::IsTrue(IsEqual(template_cut->GetSegmentSlope(0), 0.04));
         Assert::IsTrue(IsEqual(template_cut->GetSegmentSlope(1), 0.06));
         Assert::IsTrue(IsEqual(template_cut->GetSegmentSlope(2), 0.06));
         Assert::IsTrue(IsEqual(template_cut->GetSegmentSlope(3), -0.04));

         Assert::IsTrue(IsEqual(template_cut->GetRidgePointElevation(0), 99.0));
         Assert::IsTrue(IsEqual(template_cut->GetRidgePointElevation(1), 99.4));
         Assert::IsTrue(IsEqual(template_cut->GetRidgePointElevation(2), 100.0));
         Assert::IsTrue(IsEqual(template_cut->GetRidgePointElevation(3), 100.6));
         Assert::IsTrue(IsEqual(template_cut->GetRidgePointElevation(4), 100.2));

         superelevation->SetPivotPoint(0); // pivot about left edge
         template_cut = surface->CreateSurfaceTemplateSectionCut(50.0, true);
         Assert::IsTrue(IsEqual(template_cut->GetSegmentSlope(0), 0.04));
         Assert::IsTrue(IsEqual(template_cut->GetSegmentSlope(1), 0.06));
         Assert::IsTrue(IsEqual(template_cut->GetSegmentSlope(2), 0.06));
         Assert::IsTrue(IsEqual(template_cut->GetSegmentSlope(3), -0.04));

         Assert::IsTrue(IsEqual(template_cut->GetRidgePointElevation(0), 99.4));
         Assert::IsTrue(IsEqual(template_cut->GetRidgePointElevation(1), 99.8));
         Assert::IsTrue(IsEqual(template_cut->GetRidgePointElevation(2), 100.4));
         Assert::IsTrue(IsEqual(template_cut->GetRidgePointElevation(3), 101.0));
         Assert::IsTrue(IsEqual(template_cut->GetRidgePointElevation(4), 100.6));

         superelevation->SetPivotPoint(4); // pivot about right edge
         template_cut = surface->CreateSurfaceTemplateSectionCut(50.0, true);
         Assert::IsTrue(IsEqual(template_cut->GetSegmentSlope(0), 0.04));
         Assert::IsTrue(IsEqual(template_cut->GetSegmentSlope(1), 0.06));
         Assert::IsTrue(IsEqual(template_cut->GetSegmentSlope(2), 0.06));
         Assert::IsTrue(IsEqual(template_cut->GetSegmentSlope(3), -0.04));

         Assert::IsTrue(IsEqual(template_cut->GetRidgePointElevation(0), 98.2));
         Assert::IsTrue(IsEqual(template_cut->GetRidgePointElevation(1), 98.6));
         Assert::IsTrue(IsEqual(template_cut->GetRidgePointElevation(2), 99.2));
         Assert::IsTrue(IsEqual(template_cut->GetRidgePointElevation(3), 99.8));
         Assert::IsTrue(IsEqual(template_cut->GetRidgePointElevation(4), 99.4));
      }

      // flat profile at elevation 100, 40 ft wide surface with a crown at the alignment
      static std::shared_ptr<Surface> AddSurface(std::shared_ptr<Alignment> alignment, const std::vector<Float64>& stations)
      {
         auto profile = Profile::Create();
         alignment->AddProfile(0, profile);
         profile->AddProfileElement(ProfileSegment::Create(ProfilePoint(0.0, 100.0), ProfilePoint(300.0, 100.0)));
         auto surface = Surface::Create(4, 2, 2);
         profile->AddSurface(5, surface);
         for (auto station : stations)
         {
            auto surface_template = surface->CreateSurfaceTemplate(station);
            surface_template->UpdateSegmentParameters(0, 10, 0.04, SurfaceTemplateSegment::SlopeType::Horizontal);
            surface_template->UpdateSegmentParameters(1, 10, 0.02, SurfaceTemplateSegment::SlopeType::Horizontal);
            surface_template->UpdateSegmentParameters(2, 10, -0.02, SurfaceTemplateSegment::SlopeType::Horizontal);
            surface_template->UpdateSegmentParameters(3, 10, -0.04, SurfaceTemplateSegment::SlopeType::Horizontal);
         }
         return surface;
      }

      static std::shared_ptr<Alignment> CreateAlignment()
      {
         auto alignment = Alignment::Create();
         alignment->AddPathElement(PathSegment::Create(0, 0, 300, 0));
         return alignment;
      }

      TEST_METHOD(Copies)
      {
         auto alignment = CreateAlignment();
         alignment->AddStationEquation(100, 500);
         auto surface = AddSurface(alignment, { 0, 90 });
         surface->CreateSurfaceTemplate(Station(1, 550.0)); // normalized 150
         surface->AddSuperelevation(Superelevation::Create(Station(1, 520.0), Station(1, 530.0), Station(1, 540.0), Station(1, 545.0), 0.08, 2));
         surface->AddSuperelevation(Superelevation::Create(10.0, 20.0, 30.0, 40.0, 0.06, 2));
         surface->AddWidening(Widening::Create(Station(1, 520.0), Station(1, 530.0), Station(1, 540.0), Station(1, 545.0), 4, 0, 3));
         surface->AddWidening(Widening::Create(10.0, 20.0, 30.0, 40.0, 2, 0, 3));

         auto check = [](std::shared_ptr<const Surface> copy, std::shared_ptr<const Surface> original)
         {
            Assert::IsFalse(copy == original);
            Assert::AreEqual((IndexType)4, copy->GetSurfaceTemplateSegmentCount());
            Assert::AreEqual((IndexType)2, copy->GetAlignmentPoint());
            Assert::AreEqual((IndexType)2, copy->GetProfileGradePoint());
            Assert::IsTrue(copy->GetStationRange() == original->GetStationRange());
            for (auto station : { 25.0, 60.0 })
            {
               auto cut1 = copy->CreateSurfaceTemplateSectionCut(station, true);
               auto cut2 = original->CreateSurfaceTemplateSectionCut(station, true);
               for (IndexType i = 0; i < 4; i++) Assert::IsTrue(cut1->GetSegmentParameters(i) == cut2->GetSegmentParameters(i));
            }
            Assert::IsTrue(copy->FindSuperelevation(25.0)->GetSurface() == copy);
            Assert::IsTrue(copy->FindSuperelevation(25.0) != original->FindSuperelevation(25.0));
            Assert::AreEqual(0.06, copy->FindSuperelevation(25.0)->GetRate());
            Assert::IsTrue(copy->FindWidening(25.0)->GetSurface() == copy);
            Assert::AreEqual(2.0, copy->FindWidening(25.0)->GetWidening());
            Assert::IsNull(copy->FindWidening(60.0).get());
         };

         auto profile = alignment->FindProfile(0);
         auto new_alignment = Alignment::Create(*alignment);
         auto new_profile = new_alignment->FindProfile(0);
         Assert::IsTrue(new_profile->GetAlignment() == new_alignment);
         Assert::IsTrue(new_profile->GetProfileElement(0)->GetProfile() == new_profile);
         check(new_profile->FindSurface(5), surface);
         Assert::AreEqual(0.08, new_profile->FindSurface(5)->FindSuperelevation(Station(1, 535.0))->GetRate());

         // without an alignment there aren't any station equations, so everything must be normalized
         auto simple = CreateAlignment();
         auto simple_surface = AddSurface(simple, { 100, 0 });
         simple_surface->AddSuperelevation(Superelevation::Create(10.0, 20.0, 30.0, 40.0, 0.06, 2));
         simple_surface->AddWidening(Widening::Create(10.0, 20.0, 30.0, 40.0, 2, 0, 3));
         check(Surface::Create(*simple_surface), simple_surface);
         check(Profile::Create(*simple->FindProfile(0))->FindSurface(5), simple_surface);

         simple_surface->ClearSuperelevations();
         simple_surface->ClearWidenings();
         Assert::IsNull(simple_surface->FindSuperelevation(25.0).get());
         Assert::IsNull(simple_surface->FindWidening(25.0).get());
      }

      TEST_METHOD(BoundaryLines)
      {
         using namespace WBFL::Geometry;
         auto alignment = CreateAlignment();
         auto surface = AddSurface(alignment, { 50, 150 });
         auto line = surface->GetStartBoundaryLine();
         Assert::IsTrue(line.GetStartPoint() == Point2d(50, -20) || line.GetStartPoint() == Point2d(50, 20));
         Assert::AreEqual(40.0, line.Length(), 1e-9);
         line = surface->GetEndBoundaryLine();
         Assert::AreEqual(150.0, line.GetEndPoint().X(), 1e-9);
         surface->ClearSurfaceTemplates();
         ExpectThrow<XProgrammingError>([&] {surface->GetStartBoundaryLine(); });
         ExpectThrow<XProgrammingError>([&] {surface->GetEndBoundaryLine(); });
         ExpectThrow<XProgrammingError>([&] {surface->GetBoundingTemplates(75.0); });
      }

      TEST_METHOD(FixedSlopes)
      {
         auto alignment = CreateAlignment();
         auto surface = AddSurface(alignment, { 0, 100 });
         const auto& templates = surface->GetSurfaceTemplates();
         templates[0]->UpdateSegmentParameters(0, 10, 0.5, SurfaceTemplateSegment::SlopeType::FixedHorizontal);
         templates[1]->UpdateSegmentParameters(0, 10, 4, SurfaceTemplateSegment::SlopeType::FixedVertical); // 1 over 4
         auto cut = surface->CreateSurfaceTemplateSectionCut(50.0, true);
         Assert::IsTrue(cut->GetSegmentParameters(0) == std::make_tuple(10.0, 0.375, SurfaceTemplateSegment::SlopeType::FixedHorizontal));
         Assert::AreEqual(0.25, templates[1]->GetSegmentSlope(0), 1e-9);

         // and the other way around, with a wall
         templates[0]->UpdateSegmentParameters(0, 10, 0, SurfaceTemplateSegment::SlopeType::FixedVertical);
         templates[1]->UpdateSegmentParameters(0, 10, 0.5, SurfaceTemplateSegment::SlopeType::FixedHorizontal);
         cut = surface->CreateSurfaceTemplateSectionCut(0.0, true);
         Assert::IsTrue(Float64_Max == templates[0]->GetSegmentSlope(0));

         // one slope changes with superelevation and the other doesn't
         templates[0]->UpdateSegmentParameters(0, 10, 0.04, SurfaceTemplateSegment::SlopeType::Horizontal);
         auto e = ExpectThrow<XCoordGeom>([&] {surface->CreateSurfaceTemplateSectionCut(50.0, true); });
         Assert::IsTrue(e.GetReasonCode() == XCoordGeom::Reason::SurfaceSlopeMismatch);
      }
   };
}
