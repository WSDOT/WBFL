#include "pch.h"
#include "CppUnitTest.h"

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using namespace WBFL::Materials;

namespace MaterialsUnitTests
{
	TEST_CLASS(TestConcreteBase)
	{
	public:
		
		TEST_METHOD(Test)
		{
			Assert::AreEqual(_T("Normal Weight Concrete"), ConcreteBase::GetTypeName(ConcreteType::Normal, true).c_str());
			Assert::AreEqual(_T("Normal"), ConcreteBase::GetTypeName(ConcreteType::Normal, false).c_str());

			Assert::AreEqual(_T("All Lightweight Concrete"), ConcreteBase::GetTypeName(ConcreteType::AllLightweight, true).c_str());
			Assert::AreEqual(_T("AllLightweight"), ConcreteBase::GetTypeName(ConcreteType::AllLightweight, false).c_str());

			Assert::AreEqual(_T("Sand Lightweight Concrete"), ConcreteBase::GetTypeName(ConcreteType::SandLightweight, true).c_str());
			Assert::AreEqual(_T("SandLightweight"), ConcreteBase::GetTypeName(ConcreteType::SandLightweight, false).c_str());

			Assert::AreEqual(_T("PCI Ultra High Performance Concrete (PCI-UHPC)"), ConcreteBase::GetTypeName(ConcreteType::PCI_UHPC, true).c_str());
			Assert::AreEqual(_T("PCI-UHPC"), ConcreteBase::GetTypeName(ConcreteType::PCI_UHPC, false).c_str());

			Assert::AreEqual(_T("Ultra High Performance Concrete (UHPC)"), ConcreteBase::GetTypeName(ConcreteType::UHPC, true).c_str());
			Assert::AreEqual(_T("UHPC"), ConcreteBase::GetTypeName(ConcreteType::UHPC, false).c_str());
		}
			TEST_METHOD(CuringTypeName)
		{
			Assert::AreEqual(_T("Moist"), ConcreteBase::GetCuringType(CuringType::Moist).c_str());
			Assert::AreEqual(_T("Steam"), ConcreteBase::GetCuringType(CuringType::Steam).c_str());
		}

		TEST_METHOD(Properties)
		{
			// ConcreteBase is abstract; ACI209Concrete adds nothing to these properties
			ACI209Concrete concrete(_T("Concrete"));
			Assert::AreEqual(_T("Concrete"), concrete.GetName().c_str());
			Assert::IsTrue(ConcreteType::Normal == concrete.GetType());
			Assert::IsFalse(concrete.HasAggSplittingStrength());
			Assert::AreEqual(0.0, concrete.GetAggSplittingStrength());
			Assert::AreEqual(0.0, concrete.GetMaxAggregateSize());
			Assert::AreEqual(0.0, concrete.GetFiberLength());
			Assert::AreEqual(0.0, concrete.GetStrengthDensity());
			Assert::AreEqual(0.0, concrete.GetWeightDensity());
			Assert::AreEqual(0.0, concrete.GetRelativeHumidity());
			Assert::AreEqual(0.0, concrete.GetVSRatio());
			Assert::AreEqual(0.0, concrete.GetTimeAtCasting());
			Assert::AreEqual(0.0, concrete.GetAgeAtInitialLoading());
			Assert::AreEqual(0.0, concrete.GetCureTime());
			Assert::IsTrue(CuringType::Steam == concrete.GetCuringType());

			// the default constructor gives the same defaults, apart from the name
			ACI209Concrete unnamed;
			Assert::AreEqual(_T("Unknown"), unnamed.GetName().c_str());
			Assert::IsTrue(ConcreteType::Normal == unnamed.GetType());
			Assert::IsFalse(unnamed.HasAggSplittingStrength());
			Assert::AreEqual(0.0, unnamed.GetAggSplittingStrength());
			Assert::AreEqual(0.0, unnamed.GetMaxAggregateSize());
			Assert::AreEqual(0.0, unnamed.GetFiberLength());
			Assert::AreEqual(0.0, unnamed.GetStrengthDensity());
			Assert::AreEqual(0.0, unnamed.GetWeightDensity());
			Assert::AreEqual(0.0, unnamed.GetRelativeHumidity());
			Assert::AreEqual(0.0, unnamed.GetVSRatio());
			Assert::AreEqual(0.0, unnamed.GetTimeAtCasting());
			Assert::AreEqual(0.0, unnamed.GetAgeAtInitialLoading());
			Assert::AreEqual(0.0, unnamed.GetCureTime());
			Assert::IsTrue(CuringType::Steam == unnamed.GetCuringType());

			concrete.SetName(_T("Other"));
			concrete.SetType(ConcreteType::SandLightweight);
			concrete.HasAggSplittingStrength(true);
			concrete.SetAggSplittingStrength(0.5);
			concrete.SetMaxAggregateSize(0.75);
			concrete.SetFiberLength(0.5);
			concrete.SetStrengthDensity(0.145);
			concrete.SetWeightDensity(0.15);
			concrete.SetRelativeHumidity(75);
			concrete.SetVSRatio(3.0);
			concrete.SetTimeAtCasting(10);
			concrete.SetAgeAtInitialLoading(5);
			concrete.SetCureTime(3);
			concrete.SetCuringType(CuringType::Steam);
			Assert::AreEqual(_T("Other"), concrete.GetName().c_str());
			Assert::IsTrue(ConcreteType::SandLightweight == concrete.GetType());
			Assert::IsTrue(concrete.HasAggSplittingStrength());
			Assert::AreEqual(0.5, concrete.GetAggSplittingStrength());
			Assert::AreEqual(0.75, concrete.GetMaxAggregateSize());
			Assert::AreEqual(0.5, concrete.GetFiberLength());
			Assert::AreEqual(0.145, concrete.GetStrengthDensity());
			Assert::AreEqual(0.15, concrete.GetWeightDensity());
			Assert::AreEqual(75.0, concrete.GetRelativeHumidity());
			Assert::AreEqual(3.0, concrete.GetVSRatio());
			Assert::AreEqual(10.0, concrete.GetTimeAtCasting());
			Assert::AreEqual(5.0, concrete.GetAgeAtInitialLoading());
			Assert::AreEqual(3.0, concrete.GetCureTime());
			Assert::IsTrue(CuringType::Steam == concrete.GetCuringType());
			Assert::AreEqual(15.0, concrete.GetAge(25));

			ACI209Concrete copy(concrete);
			Assert::AreEqual(_T("Other"), copy.GetName().c_str());
			Assert::AreEqual(0.5, copy.GetAggSplittingStrength());
		}
};
}
