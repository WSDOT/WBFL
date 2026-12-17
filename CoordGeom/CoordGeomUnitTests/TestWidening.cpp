#include "pch.h"
#include "CppUnitTest.h"
#include <System/ExpectThrow.h>


using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using namespace WBFL::COGO;

using WBFL::System::ExpectThrow;
using WBFL::System::XProgrammingError;

namespace CoordGeomUnitTests
{
	TEST_CLASS(TestWidening)
	{
	public:
		
		TEST_METHOD(Test)
		{
         auto alignment = Alignment::Create();
         auto profile = Profile::Create();
         auto surface = Surface::Create();
         profile->AddSurface(0, surface);
         alignment->AddProfile(0, profile);

         auto template1 = surface->CreateSurfaceTemplate(100.00);
         template1->UpdateSegmentParameters(0, 10, 0.02, SurfaceTemplateSegment::SlopeType::Horizontal);
         template1->UpdateSegmentParameters(1, 10, -0.02, SurfaceTemplateSegment::SlopeType::Horizontal);

         auto template2 = surface->CreateSurfaceTemplate(600.00);
         template2->UpdateSegmentParameters(0, 10, 0.02, SurfaceTemplateSegment::SlopeType::Horizontal);
         template2->UpdateSegmentParameters(1, 10, -0.02, SurfaceTemplateSegment::SlopeType::Horizontal);

         auto widening = Widening::Create(100, 200, 500, 600, 10.0, 0, 1);

         surface->AddWidening(widening);

         // before widening
         Assert::IsTrue(IsEqual(widening->GetWidening(0.0, 0), 0.0));
         Assert::IsTrue(IsEqual(widening->GetWidening(0.0, 1), 0.0));

         // half way through entry widening transition
         Assert::IsTrue(IsEqual(widening->GetWidening(150.0, 0), 5.0));
         Assert::IsTrue(IsEqual(widening->GetWidening(150.0, 1), 5.0));

         // full widening
         Assert::IsTrue(IsEqual(widening->GetWidening(400.0, 0), 10.0));
         Assert::IsTrue(IsEqual(widening->GetWidening(400.0, 1), 10.0));

         // half way through exit widening transition
         Assert::IsTrue(IsEqual(widening->GetWidening(550.0, 0), 5.0));
         Assert::IsTrue(IsEqual(widening->GetWidening(550.0, 1), 5.0));

         // after widening
         Assert::IsTrue(IsEqual(widening->GetWidening(700.0, 0), 0.0));
         Assert::IsTrue(IsEqual(widening->GetWidening(700.0, 1), 0.0));
      }

      TEST_METHOD(CopyAndAbruptWidening)
      {
         // no transitions
         auto widening = Widening::Create(10.0, 10.0, 30.0, 30.0, 5.0, 1, 2);
         auto copy = Widening::Create(*widening);
         widening->SetWidening(6.0);
         Assert::AreEqual(5.0, copy->GetWidening());
         Assert::IsTrue(copy->GetBeginFullWidening() == Station(10.0));
         Assert::IsTrue(copy->GetEndFullWidening() == Station(30.0));
         Assert::AreEqual((IndexType)1, copy->GetSegment(0));
         Assert::AreEqual((IndexType)2, copy->GetSegment(1));
         ExpectThrow<XProgrammingError>([&] {copy->GetSegment(2); });
         Assert::IsNull(copy->GetSurface().get());
         Assert::AreEqual(0.0, copy->GetWidening(5.0, 1), 1e-9);
         Assert::AreEqual(5.0, copy->GetWidening(10.0, 1), 1e-9);
         Assert::AreEqual(5.0, copy->GetWidening(20.0, 2), 1e-9);
         Assert::AreEqual(5.0, copy->GetWidening(30.0, 1), 1e-9);
         Assert::AreEqual(0.0, copy->GetWidening(31.0, 1), 1e-9);
      }
	};
}
