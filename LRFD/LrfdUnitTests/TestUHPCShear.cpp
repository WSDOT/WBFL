#include "pch.h"
#include "CppUnitTest.h"

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using namespace WBFL::LRFD;

namespace LrfdUnitTests
{
	TEST_CLASS(TestUHPCShear)
	{
	public:
		
      TEST_METHOD(Case1)
      {
         // Test case based on FHWA Prestressed Concrete Design Example
         UHPCShearData data;
         data.Mu = 1402.3 * 12;
         data.Nu = 0;
         data.Vu = 377.3;
         data.Vp = 0;
         data.Aps = 10;
         data.fpo = 189;
         data.ft = 0.85 * 1.2;
         data.Ac = 362.61;
         data.Eps = 28500;
         data.Es = 29000;
         data.Ec = 6933;
         data.AvS = 0.20 / 6;
         data.bv = 3.5;
         data.dv = 4.24 * 12;
         data.fy = 60.0;
         data.ftloc = 1.2;
         data.etloc = 0.004;
         data.etcr = 0.001;
         data.gamma_u = 1.0;

         Assert::IsTrue(UHPCShear::ComputeShearResistanceParameters(&data) == UHPCShear::Result::Solved);

         Assert::AreEqual(60.0, data.fv);

         Float64 theta = WBFL::Units::ConvertFromSysUnits(data.Theta, WBFL::Units::Measure::Degree); // convert to degrees
         Assert::AreEqual(30.352111, theta, 0.00001); // FHWA Example 30.35

         Assert::AreEqual(-0.0004223, data.es, 0.00001);
         Assert::AreEqual(-0.0016554, data.e2, 0.00001);
         Assert::AreEqual(0.0025557, data.ev, 0.00001);

         // Test zero reinforcement case
         data.AvS = 0;

         Assert::IsTrue(UHPCShear::ComputeShearResistanceParameters(&data) == UHPCShear::Result::Solved);

         Assert::AreEqual(0.0,data.fv);

         theta = WBFL::Units::ConvertFromSysUnits(data.Theta, WBFL::Units::Measure::Degree); // convert to degrees
         Assert::AreEqual(27.138661, theta, 0.00001); // FHWA Example 30.35

         Assert::AreEqual(-0.0004223, data.es, 0.00001);
         Assert::AreEqual(-0.0013178, data.e2, 0.00001);
         Assert::AreEqual(0.0028933, data.ev, 0.00001);
      }


      TEST_METHOD(Case2)
      {
         // Test case based on FHWA Reinforced Concrete Example
         UHPCShearData data;
         data.Mu = 100.4 * 12;
         data.Nu = 0;
         data.Vu = 61.4;
         data.Vp = 0;
         data.Aps = 0;
         data.As = 14.04;
         data.fpo = 0;
         data.ft = 0.85 * 1.2;
         data.Ac = 139.32;
         data.Eps = 28500;
         data.Es = 29000;
         data.Ec = 6933;
         data.AvS = 2 * 0.20 / 6;
         data.bv = 12;
         data.dv = 1.64 * 12;
         data.fy = 60.0;
         data.ftloc = 1.2;
         data.etloc = 0.003;
         data.etcr = 0.001;
         data.gamma_u = 1.0;

         Assert::IsTrue(UHPCShear::ComputeShearResistanceParameters(&data) == UHPCShear::Result::Solved);

         // Note FHWA example has some rounding that we don't do here

         Assert::AreEqual(52.385648, data.fv, 0.00001); // FHWA Example 54.2

         Float64 theta = WBFL::Units::ConvertFromSysUnits(data.Theta, WBFL::Units::Measure::Degree); // convert to degrees
         Assert::AreEqual(32.436509, theta, 0.00001); // FHWA Example 31.72

         Assert::AreEqual(0.0000893, data.es, 0.00001);
         Assert::AreEqual(-0.00115, data.e2, 0.00001);
         Assert::AreEqual(0.001806, data.ev, 0.00001);

         // Test zero reinforcement case
         data.AvS = 0;

         Assert::IsTrue(UHPCShear::ComputeShearResistanceParameters(&data) == UHPCShear::Result::Solved);

         Assert::AreEqual(0.0, data.fv, 0.00001);

         theta = WBFL::Units::ConvertFromSysUnits(data.Theta, WBFL::Units::Measure::Degree); // convert to degrees
         Assert::AreEqual(30.604793, theta, 0.00001); // FHWA Example 30.35

         Assert::AreEqual(0.0000893, data.es, 0.00001);
         Assert::AreEqual(-0.0009896, data.e2, 0.00001);
         Assert::AreEqual(0.0019658, data.ev, 0.00001);
      }

      UHPCShearData GetData()
      {
         UHPCShearData data; // same as Case1
         data.Mu = 1402.3 * 12;
         data.Nu = 0;
         data.Vu = 377.3;
         data.Vp = 0;
         data.Aps = 10;
         data.fpo = 189;
         data.ft = 0.85 * 1.2;
         data.Ac = 362.61;
         data.Eps = 28500;
         data.Es = 29000;
         data.Ec = 6933;
         data.AvS = 0.20 / 6;
         data.bv = 3.5;
         data.dv = 4.24 * 12;
         data.fy = 60.0;
         data.ftloc = 1.2;
         data.etloc = 0.004;
         data.etcr = 0.001;
         data.gamma_u = 1.0;
         return data;
      }

      void CheckNotSolved(UHPCShearData data)
      {
         try
         {
            [[maybe_unused]] auto result = UHPCShear::ComputeShearResistanceParameters(&data);
         }
         catch (const XShear& e)
         {
            Assert::IsTrue(e.GetReasonCode() == XShear::Reason::MaxIterExceeded);
            Assert::AreEqual(0.0, data.fv);
            Assert::AreEqual(0.0, data.Theta);
            Assert::AreEqual(29000.0, data.Es); // the input isn't changed
            return;
         }
         Assert::Fail(_T("XShear wasn't thrown"));
      }

      TEST_METHOD(NoSolution)
      {
         // no angle satisfies GS Eq. 1.7.3.4.1-1: es = -0.00042 is less than etloc, and es/2 is more
         auto data = GetData();
         data.etloc = -0.0003;
         CheckNotSolved(data);
      }

      TEST_METHOD(HeavyReinforcement)
      {
         // The reinforcement doesn't yield. Check that the solution satisfies the equations of GS 1.7.3.4.1
         for (Float64 AvS : { 0.1, 0.3, 0.5, 2.0 })
         {
            auto data = GetData();
            data.AvS = AvS;
            Assert::IsTrue(UHPCShear::ComputeShearResistanceParameters(&data) == UHPCShear::Result::Solved);
            Assert::IsTrue(0 < data.fv && data.fv < data.fy);

            const Float64 cot2 = pow(1 / tan(data.Theta), 2);
            const Float64 rho = AvS / data.bv;
            Assert::AreEqual(data.etloc, data.es / 2 * (1 + cot2) + 2 * data.ftloc / data.Ec * pow(cot2, 2) + 2 * rho * data.fv / data.Ec * cot2 * (1 + cot2), 1.0e-6);
            const Float64 e2 = -2 * data.ftloc / data.Ec * cot2 - 2 * rho * data.fv / data.Ec * (1 + cot2);
            Assert::AreEqual(e2, data.e2, 1.0e-9);
            Assert::AreEqual(data.etloc - data.es / 2 + e2, data.ev, 1.0e-9);
            Assert::AreEqual(data.Es * data.ev, data.fv, 0.01);
         }
      }

		TEST_METHOD(Fractured)
		{
			UHPCShearData data;
			data.Mu = 100.4 * 12 * 100; // far more than the section can take
			data.Vu = 61.4;
			data.As = 14.04;
			data.ft = 0.85 * 1.2;
			data.Ac = 139.32;
			data.Eps = 28500;
			data.Es = 29000;
			data.Ec = 6933;
			data.AvS = 2 * 0.20 / 6;
			data.bv = 12;
			data.dv = 1.64 * 12;
			data.fy = 60.0;
			data.ftloc = 1.2;
			data.etloc = 0.003;
			data.etcr = 0.001;
			data.gamma_u = 1.0;
			data.fv = data.Theta = -1.0;

			Assert::IsTrue(UHPCShear::ComputeShearResistanceParameters(&data) == UHPCShear::Result::Fractured);
			Assert::IsTrue(data.gamma_u * data.etloc < data.es);
			Assert::AreEqual(0.0, data.fv);
			Assert::AreEqual(0.0, data.Theta);
		}
	};
}
