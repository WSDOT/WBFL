#include "pch.h"
#include "CppUnitTest.h"


using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using namespace WBFL::COGO;

namespace CoordGeomUnitTests
{
	TEST_CLASS(TestProfileSegment)
	{
	public:
		
		TEST_METHOD(Test)
		{
         auto alignment = Alignment::Create();
         auto profile = Profile::Create();
         alignment->AddProfile(1, profile);

         auto segment = ProfileSegment::Create(ProfilePoint(100, 100), ProfilePoint(200, 200));
         profile->AddProfileElement(segment);

         Assert::IsTrue(IsEqual(segment->GetLength(), 100.0));

         Float64 grade, elevation;
         std::tie(grade, elevation) = segment->ComputeGradeAndElevation(150);
         Assert::IsTrue(IsEqual(grade, tan(M_PI / 4)));
         Assert::IsTrue(IsEqual(elevation, 150.0));
      }

      TEST_METHOD(CloneAndLocation)
      {
         auto segment = ProfileSegment::Create(ProfilePoint(0.0, 100.0), ProfilePoint(100.0, 110.0));
         auto clone = segment->Clone();
         segment->SetEndPoint(ProfilePoint(200.0, 110.0));
         auto [start, end] = segment->GetLocation();
         Assert::IsTrue(start == ProfilePoint(0.0, 100.0));
         Assert::IsTrue(end == ProfilePoint(200.0, 110.0));
         Assert::AreEqual(100.0, clone->GetLength(), 1e-9);

         ProfilePoint copy(start);
         copy = end;
         Assert::IsTrue(copy == end);
      }
	};
}
