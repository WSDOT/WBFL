#include "pch.h"
#include "CppUnitTest.h"

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using namespace WBFL::Materials;

namespace MaterialsUnitTests
{
	TEST_CLASS(TestRebarModel)
	{
	public:
		
		TEST_METHOD(Test)
		{
         RebarModel model;

         // elastic-plastic model
         model.SetProperties(60.0, 29000, 0.07);

         Float64 fy, fu, Es, esh, er;
         bool bIsStrainHardening;
         model.GetProperties(&fy, &fu, &Es, &esh, &er, &bIsStrainHardening);
         Assert::IsTrue(bIsStrainHardening == false);

         auto result = model.ComputeStress(0.001);
         Assert::IsTrue(IsEqual(result.first, 29.0) && result.second == true);

         result = model.ComputeStress(-0.001);
         Assert::IsTrue(IsEqual(result.first, -29.0) && result.second == true);

         result = model.ComputeStress(0.1);
         Assert::IsTrue(IsEqual(result.first, 60.0) && result.second == false);

         result = model.ComputeStress(-0.1);
         Assert::IsTrue(IsEqual(result.first, -60.0) && result.second == true);

         // strain-hardening model
         model.SetProperties(fy, fu, Es, esh, er);
         model.GetProperties(&fy, &fu, &Es, &esh, &er, &bIsStrainHardening);
         Assert::IsTrue(bIsStrainHardening == true);

         result = model.ComputeStress(0.001);
         Assert::IsTrue(IsEqual(result.first, 29.0) && result.second == true);

         result = model.ComputeStress(-0.001);
         Assert::IsTrue(IsEqual(result.first, -29.0) && result.second == true);

         result = model.ComputeStress(fy / Es + 0.001);
         Assert::IsTrue(IsEqual(result.first, 60.0) && result.second == true);

         result = model.ComputeStress(-(fy / Es + 0.001));
         Assert::IsTrue(IsEqual(result.first, -60.0) && result.second == true);

         result = model.ComputeStress(esh + 0.001);
         Assert::IsTrue(IsEqual(result.first, 60.930176) && result.second == true);

         result = model.ComputeStress(-(esh + 0.001));
         Assert::IsTrue(IsEqual(result.first, -60.930176) && result.second == true);

         result = model.ComputeStress(10.0);
         Assert::IsTrue(IsEqual(result.first, 90.0) && result.second == false);

         result = model.ComputeStress(-10.0);
         Assert::IsTrue(IsEqual(result.first, -90.0) && result.second == true);
      }
			TEST_METHOD(Properties)
		{
			RebarModel bilinear(_T("Bilinear"), 60.0, 29000.0, 0.05);
			Assert::AreEqual(_T("Bilinear"), bilinear.GetName().c_str());
			Assert::AreEqual(60.0 / 29000.0, bilinear.GetYieldStrain());
			Assert::AreEqual(29000.0, bilinear.GetModulusOfElasticity());
			Assert::IsTrue(std::make_pair(-10.0, 0.05) == bilinear.GetStrainLimits());
			Assert::AreEqual(0.05, bilinear.GetStrainAtPeakStress());

			RebarModel hardening(_T("Hardening"), 60.0, 90.0, 29000.0, 0.006, 0.07);
			Float64 fy, fu, Es, esh, er;
			bool bIsStrainHardening;
			hardening.GetProperties(&fy, &fu, &Es, &esh, &er, &bIsStrainHardening);
			Assert::IsTrue(bIsStrainHardening);
			Assert::AreEqual(90.0, fu);
			Assert::AreEqual(0.006, esh);
			Assert::AreEqual(0.07, er);

			auto clone = hardening.Clone();
			Assert::AreEqual(_T("Hardening"), clone->GetName().c_str());
			Assert::IsTrue(hardening.ComputeStress(0.03) == clone->ComputeStress(0.03));
		}
};
}
