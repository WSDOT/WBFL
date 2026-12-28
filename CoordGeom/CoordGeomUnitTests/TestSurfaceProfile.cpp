#include "pch.h"
#include "CppUnitTest.h"
#include <System/ExpectThrow.h>


using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using namespace WBFL::COGO;

using WBFL::System::ExpectThrow;
using WBFL::System::XProgrammingError;

namespace CoordGeomUnitTests
{
	TEST_CLASS(TestSurfaceProfile)
	{
	public:
		
		TEST_METHOD(Test)
		{
         auto alignment = Alignment::Create();
         auto profile = Profile::Create();
         Float64 station1 = 0.0;
         Float64 station2 = 100.0;
         Float64 elev1 = 10.0;
         Float64 elev2 = 20.0;
         auto segment = ProfileSegment::Create(ProfilePoint(station1, elev1), ProfilePoint(station2, elev2));
         profile->AddProfileElement(segment); // uphill profile with a 10 ft rise over 100 ft
         auto surface = Surface::Create(4, 2, 2);
         profile->AddSurface(0, surface);
         alignment->AddProfile(0, profile);

         auto surface_template = surface->CreateSurfaceTemplate(station1);
         surface_template->UpdateSegmentParameters(0, 10, 0.04, SurfaceTemplateSegment::SlopeType::Horizontal);
         surface_template->UpdateSegmentParameters(1, 10, 0.02, SurfaceTemplateSegment::SlopeType::Horizontal);
         surface_template->UpdateSegmentParameters(2, 10, -0.02, SurfaceTemplateSegment::SlopeType::Horizontal);
         surface_template->UpdateSegmentParameters(3, 10, -0.04, SurfaceTemplateSegment::SlopeType::Horizontal);

         surface_template = surface->CreateSurfaceTemplate(station2);
         surface_template->UpdateSegmentParameters(0, 10, 0.04, SurfaceTemplateSegment::SlopeType::Horizontal);
         surface_template->UpdateSegmentParameters(1, 10, 0.02, SurfaceTemplateSegment::SlopeType::Horizontal);
         surface_template->UpdateSegmentParameters(2, 10, -0.02, SurfaceTemplateSegment::SlopeType::Horizontal);
         surface_template->UpdateSegmentParameters(3, 10, -0.04, SurfaceTemplateSegment::SlopeType::Horizontal);

         // cut with a 45 degree right skew
         Float64 cut_station = (station1 + station2) / 2;
         auto surface_profile = surface->CreateSurfaceProfileSectionCut(cut_station, M_PI / 4, true);
         Assert::IsTrue(surface_profile->GetSurface() == surface);
         Assert::IsTrue(surface_profile->GetSkewAngle() == Angle(M_PI / 4));
         Assert::IsTrue(surface_profile->GetDirection() == Direction(M_PI / 4));

         auto surface_point = surface_profile->GetSurfacePoint(0);
         Assert::IsTrue(surface_point->GetSurface() == surface);
         Assert::IsTrue(surface_point->GetStation() == Station(70.0));
         Assert::IsTrue(IsEqual(surface_point->GetNormalOffset(), -20.0));
         Assert::IsTrue(IsEqual(surface_point->GetCutlineOffset(), -28.284271247461902));
         Assert::IsTrue(IsEqual(surface_point->GetElevation(), 16.4));
         Assert::IsTrue(surface_point->GetPoint() == WBFL::Geometry::Point3d(70, 20, 16.4));

         surface_point = surface_profile->GetSurfacePoint(4);
         Assert::IsTrue(surface_point->GetSurface() == surface);
         Assert::IsTrue(surface_point->GetStation() == Station(30.0));
         Assert::IsTrue(IsEqual(surface_point->GetNormalOffset(), 20.0));
         Assert::IsTrue(IsEqual(surface_point->GetCutlineOffset(), 28.284271247461902));
         Assert::IsTrue(IsEqual(surface_point->GetElevation(), 12.4));
         Assert::IsTrue(surface_point->GetPoint() == WBFL::Geometry::Point3d(30, -20, 12.4));

         // cut with a 45 degree left skew
         surface_profile = surface->CreateSurfaceProfileSectionCut(cut_station, -M_PI / 4, true);
         Assert::IsTrue(surface_profile->GetSurface() == surface);
         Assert::IsTrue(surface_profile->GetSkewAngle() == Angle(-M_PI / 4));
         Assert::IsTrue(surface_profile->GetDirection() == Direction(3 * M_PI / 4));

         surface_point = surface_profile->GetSurfacePoint(0);
         Assert::IsTrue(surface_point->GetSurface() == surface);
         Assert::IsTrue(surface_point->GetStation() == Station(30.0));
         Assert::IsTrue(IsEqual(surface_point->GetNormalOffset(), -20.0));
         Assert::IsTrue(IsEqual(surface_point->GetCutlineOffset(), -28.284271247461902));
         Assert::IsTrue(IsEqual(surface_point->GetElevation(), 12.4));
         Assert::IsTrue(surface_point->GetPoint() == WBFL::Geometry::Point3d(30, 20, 12.4));

         surface_point = surface_profile->GetSurfacePoint(4);
         Assert::IsTrue(surface_point->GetSurface() == surface);
         Assert::IsTrue(surface_point->GetStation() == Station(70.0));
         Assert::IsTrue(IsEqual(surface_point->GetNormalOffset(), 20.0));
         Assert::IsTrue(IsEqual(surface_point->GetCutlineOffset(), 28.284271247461902));
         Assert::IsTrue(IsEqual(surface_point->GetElevation(), 16.4));
         Assert::IsTrue(surface_point->GetPoint() == WBFL::Geometry::Point3d(70, -20, 16.4));
      }

      TEST_METHOD(SeveralTemplates)
      {
         // A surface with more than two templates. Each ridge line must give one surface point, in ridge point order,
         // also when the cut line crosses a template station
         auto alignment = Alignment::Create();
         auto profile = Profile::Create();
         auto segment = ProfileSegment::Create(ProfilePoint(0.0, 10.0), ProfilePoint(100.0, 20.0));
         profile->AddProfileElement(segment);
         auto surface = Surface::Create(4, 2, 2);
         profile->AddSurface(0, surface);
         alignment->AddProfile(0, profile);

         for (Float64 station : {0.0, 50.0, 100.0})
         {
            auto surface_template = surface->CreateSurfaceTemplate(station);
            surface_template->UpdateSegmentParameters(0, 10, 0.04, SurfaceTemplateSegment::SlopeType::Horizontal);
            surface_template->UpdateSegmentParameters(1, 10, 0.02, SurfaceTemplateSegment::SlopeType::Horizontal);
            surface_template->UpdateSegmentParameters(2, 10, -0.02, SurfaceTemplateSegment::SlopeType::Horizontal);
            surface_template->UpdateSegmentParameters(3, 10, -0.04, SurfaceTemplateSegment::SlopeType::Horizontal);
         }

         // the cut at station 40 crosses the template at station 50, at station 50 it crosses it at the alignment
         for (Float64 cut_station : {40.0, 50.0, 60.0})
         {
            for (Float64 skew : {M_PI / 4, -M_PI / 4})
            {
               auto surface_profile = surface->CreateSurfaceProfileSectionCut(cut_station, skew, true);
               Assert::AreEqual((IndexType)5, surface_profile->GetSurfacePointCount());
               for (IndexType i = 0; i < 5; i++)
               {
                  auto surface_point = surface_profile->GetSurfacePoint(i);
                  Float64 normal_offset = 10.0 * i - 20.0;
                  Assert::IsTrue(IsEqual(surface_point->GetNormalOffset(), normal_offset));
                  Assert::IsTrue(IsEqual(surface_point->GetCutlineOffset(), normal_offset * sqrt(2.0)));
                  Float64 station = cut_station + (0 < skew ? -normal_offset : normal_offset);
                  Assert::IsTrue(surface_point->GetStation() == Station(station));
               }
            }
         }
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

      TEST_METHOD(ElevationsAndSlopes)
      {
         auto alignment = CreateAlignment();
         auto surface = AddSurface(alignment, { 0, 100, 200 });
         auto profile = surface->CreateSurfaceProfileSectionCut(50.0, 0.0, false);
         Assert::IsTrue(profile->GetStation() == Station(50.0));
         Assert::AreEqual((IndexType)5, profile->GetSurfacePointCount());
         std::shared_ptr<const SurfaceProfile> const_profile = profile;
         Assert::IsTrue(const_profile->GetSurfacePoint(0)->GetLocation() == WBFL::Geometry::Point2d(50, 20));
         Assert::AreEqual(99.4, const_profile->GetSurfacePoint(0)->GetElevation(), 1e-9);

         Assert::AreEqual(0.6, profile->GetSurfacePointElevationChange(0, 2), 1e-9);
         Assert::AreEqual(-0.4, profile->GetSurfacePointElevationChange(3, 4), 1e-9);
         Assert::AreEqual(0.0, profile->GetElevationChange(2, 0), 1e-9);
         Assert::AreEqual(-0.4, profile->GetElevationChange(2, 15), 1e-9);
         Assert::AreEqual(-0.4, profile->GetElevationChange(2, -15), 1e-9);
         Assert::AreEqual(-0.6, profile->GetElevationChange(2, 100), 1e-9); // beyond the edge
         Assert::AreEqual(-0.02, profile->GetSlope(2, 5), 1e-9);
         Assert::AreEqual(-0.04, profile->GetSlope(2, 15), 1e-9);
         Assert::AreEqual(0.04, profile->GetSlope(2, -15), 1e-9);
         Assert::AreEqual(0.0, profile->GetSlope(2, 25), 1e-9);
         Assert::AreEqual(0.0, profile->GetSlope(2, -25), 1e-9);
         Assert::AreEqual(0.04, profile->GetSegmentSlope(0), 1e-9);
         Assert::AreEqual(-20.0, profile->GetSurfacePointOffset(0), 1e-9);
         auto [offset, elevation] = profile->GetSurfacePointOffsetAndElevation(3);
         Assert::AreEqual(10.0, offset, 1e-9);
         Assert::AreEqual(99.8, elevation, 1e-9);
         ExpectThrow<XProgrammingError>([&] {profile->GetSurfacePoint(5); });
      }

      TEST_METHOD(CutAlongTheAlignment)
      {
         // the cut line is parallel to the ridge lines, so the points are at the ends of the surface
         using namespace WBFL::Geometry;
         auto alignment = CreateAlignment();
         auto surface = AddSurface(alignment, { 0, 100, 200 });
         auto profile = surface->CreateSurfaceProfileSectionCut(50.0, M_PI / 2, false);
         Assert::AreEqual((IndexType)5, profile->GetSurfacePointCount());
         Assert::IsTrue(profile->GetSurfacePoint(0)->GetLocation() == Point2d(0, 0));
         Assert::IsTrue(profile->GetSegmentSlope(0) == Float64_Max); // the points are at the same place

         auto bent = Alignment::Create();
         bent->AddPathElement(PathSegment::Create(0, 0, 100, 0));
         bent->AddPathElement(PathSegment::Create(100, 0, 100, 100));
         surface = AddSurface(bent, { 0, 75, 200 });
         profile = surface->CreateSurfaceProfileSectionCut(150.0, M_PI / 2, false);
         Assert::IsTrue(profile->GetSurfacePoint(0)->GetLocation() == Point2d(100, 100));

      }

      // The surface is the same at all stations, before and after its only template
      TEST_METHOD(SurfaceWithOneTemplate)
      {
         auto alignment = CreateAlignment();
         auto surface = AddSurface(alignment, { 100 });
         for (const Float64 station : { 50.0, 100.0, 250.0 })
         {
            auto profile = surface->CreateSurfaceProfileSectionCut(station, M_PI / 4, false);
            Assert::AreEqual((IndexType)5, profile->GetSurfacePointCount());
            Assert::AreEqual(-20.0 * sqrt(2.0), profile->GetSurfacePointOffset(0), 1e-9);
            Assert::AreEqual(99.4, profile->GetSurfacePoint(0)->GetElevation(), 1e-9);
            Assert::AreEqual(100.0, profile->GetSurfacePoint(2)->GetElevation(), 1e-9);
         }
      }
	};
}
