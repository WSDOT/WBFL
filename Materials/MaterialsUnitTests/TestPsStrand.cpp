#include "pch.h"
#include "CppUnitTest.h"
#include <functional>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using namespace WBFL::Materials;

namespace MaterialsUnitTests
{
	TEST_CLASS(TestPsStrand)
	{
	public:
		
		TEST_METHOD(Test)
		{
			PsStrand strand(_T("TestStrand"), PsStrand::Grade::Gr1725, PsStrand::Type::LowRelaxation, PsStrand::Coating::None, PsStrand::Size::D635, 270, 265, 28500, 0.5, 0.153);
			Assert::AreEqual(_T("TestStrand"), strand.GetName().c_str());
			Assert::IsTrue(PsStrand::Grade::Gr1725 == strand.GetGrade());
			Assert::IsTrue(PsStrand::Type::LowRelaxation == strand.GetType());
			Assert::IsTrue(PsStrand::Coating::None == strand.GetCoating());
			Assert::IsTrue(PsStrand::Size::D635 == strand.GetSize());
			Assert::AreEqual(270., strand.GetUltimateStrength());
			Assert::AreEqual(265., strand.GetYieldStrength());
			Assert::AreEqual(28500., strand.GetE());
			Assert::AreEqual(0.5, strand.GetNominalDiameter());
			Assert::AreEqual(0.153, strand.GetNominalArea());
		}

		TEST_METHOD(Grade)
		{
			Assert::AreEqual(_T("250"), PsStrand::GetGrade(PsStrand::Grade::Gr1725, true).c_str());
			Assert::AreEqual(_T("270"), PsStrand::GetGrade(PsStrand::Grade::Gr1860, true).c_str());
			Assert::AreEqual(_T("300"), PsStrand::GetGrade(PsStrand::Grade::Gr2070, true).c_str());

			Assert::AreEqual(_T("1725"), PsStrand::GetGrade(PsStrand::Grade::Gr1725, false).c_str());
			Assert::AreEqual(_T("1860"), PsStrand::GetGrade(PsStrand::Grade::Gr1860, false).c_str());
			Assert::AreEqual(_T("2070"), PsStrand::GetGrade(PsStrand::Grade::Gr2070, false).c_str());
		}

		TEST_METHOD(Type)
		{
			Assert::AreEqual(_T("Low Relaxation"), PsStrand::GetType(PsStrand::Type::LowRelaxation).c_str());
			Assert::AreEqual(_T("Stress Relieved"), PsStrand::GetType(PsStrand::Type::StressRelieved).c_str());
		}

		TEST_METHOD(Coating)
		{
			Assert::AreEqual(_T("None"), PsStrand::GetCoating(PsStrand::Coating::None).c_str());
			Assert::AreEqual(_T("Smooth"), PsStrand::GetCoating(PsStrand::Coating::SmoothEpoxy).c_str());
			Assert::AreEqual(_T("GritEpoxy"), PsStrand::GetCoating(PsStrand::Coating::GritEpoxy).c_str());
		}

		TEST_METHOD(Size)
		{
			Assert::AreEqual(_T("1/4\""), PsStrand::GetSize(PsStrand::Size::D635,true).c_str());
			Assert::AreEqual(_T("5/16\""), PsStrand::GetSize(PsStrand::Size::D794, true).c_str());
			Assert::AreEqual(_T("3/8\""), PsStrand::GetSize(PsStrand::Size::D953, true).c_str());
			Assert::AreEqual(_T("7/16\""), PsStrand::GetSize(PsStrand::Size::D1111, true).c_str());
			Assert::AreEqual(_T("1/2\""), PsStrand::GetSize(PsStrand::Size::D1270, true).c_str());
			Assert::AreEqual(_T("1/2\" Special (0.52\")"), PsStrand::GetSize(PsStrand::Size::D1320, true).c_str());
			Assert::AreEqual(_T("0.6\""), PsStrand::GetSize(PsStrand::Size::D1524, true).c_str());
			Assert::AreEqual(_T("0.62\""), PsStrand::GetSize(PsStrand::Size::D1575, true).c_str());
			Assert::AreEqual(_T("0.7\""), PsStrand::GetSize(PsStrand::Size::D1778, true).c_str());

			Assert::AreEqual(_T("6.35mm"), PsStrand::GetSize(PsStrand::Size::D635, false).c_str());
			Assert::AreEqual(_T("7.94mm"), PsStrand::GetSize(PsStrand::Size::D794, false).c_str());
			Assert::AreEqual(_T("9.53mm"), PsStrand::GetSize(PsStrand::Size::D953, false).c_str());
			Assert::AreEqual(_T("11.11mm"), PsStrand::GetSize(PsStrand::Size::D1111, false).c_str());
			Assert::AreEqual(_T("12.70mm"), PsStrand::GetSize(PsStrand::Size::D1270, false).c_str());
			Assert::AreEqual(_T("1/2\" Special (13.20mm)"), PsStrand::GetSize(PsStrand::Size::D1320, false).c_str());
			Assert::AreEqual(_T("15.24mm"), PsStrand::GetSize(PsStrand::Size::D1524, false).c_str());
			Assert::AreEqual(_T("15.75mm"), PsStrand::GetSize(PsStrand::Size::D1575, false).c_str());
			Assert::AreEqual(_T("17.78mm"), PsStrand::GetSize(PsStrand::Size::D1778, false).c_str());
		}
			TEST_METHOD(DefaultAndSetters)
		{
			PsStrand strand;
			Assert::AreEqual(_T("Unknown"), strand.GetName().c_str());
			Assert::IsTrue(PsStrand::Grade::Gr1725 == strand.GetGrade());
			Assert::IsTrue(PsStrand::Type::LowRelaxation == strand.GetType());
			Assert::IsTrue(PsStrand::Size::D1270 == strand.GetSize());
			Assert::IsTrue(PsStrand::Coating::None == strand.GetCoating());
			Assert::AreEqual(WBFL::Units::ConvertToSysUnits(12.70, WBFL::Units::Measure::Millimeter), strand.GetNominalDiameter());
			Assert::AreEqual(WBFL::Units::ConvertToSysUnits(98.71, WBFL::Units::Measure::Millimeter2), strand.GetNominalArea());
			Assert::AreEqual(WBFL::Units::ConvertToSysUnits(1725., WBFL::Units::Measure::MPa), strand.GetUltimateStrength());
			Assert::AreEqual(0.9 * strand.GetUltimateStrength(), strand.GetYieldStrength());
			Assert::AreEqual(WBFL::Units::ConvertToSysUnits(197000., WBFL::Units::Measure::MPa), strand.GetE());

			strand.SetName(_T("Strand"));
			strand.SetGrade(PsStrand::Grade::Gr1860);
			strand.SetType(PsStrand::Type::StressRelieved);
			strand.SetSize(PsStrand::Size::D1524);
			strand.SetCoating(PsStrand::Coating::GritEpoxy);
			strand.SetNominalDiameter(0.6);
			strand.SetNominalArea(0.217);
			strand.SetUltimateStrength(270);
			strand.SetYieldStrength(243);
			strand.SetE(28500);
			PsStrand expected(_T("Strand"), PsStrand::Grade::Gr1860, PsStrand::Type::StressRelieved, PsStrand::Coating::GritEpoxy, PsStrand::Size::D1524, 270, 243, 28500, 0.6, 0.217);
			Assert::IsTrue(expected == strand);
			Assert::IsFalse(expected != strand);
		}

		TEST_METHOD(Equality)
		{
			const PsStrand strand(_T("Strand"), PsStrand::Grade::Gr1860, PsStrand::Type::LowRelaxation, PsStrand::Coating::None, PsStrand::Size::D1524, 270, 243, 28500, 0.6, 0.217);
			// each property, changed alone, makes the strands different
			std::vector<std::function<void(PsStrand&)>> changes{
				[](PsStrand& s) { s.SetName(_T("Other")); },
				[](PsStrand& s) { s.SetGrade(PsStrand::Grade::Gr2070); },
				[](PsStrand& s) { s.SetType(PsStrand::Type::StressRelieved); },
				[](PsStrand& s) { s.SetSize(PsStrand::Size::D1270); },
				[](PsStrand& s) { s.SetCoating(PsStrand::Coating::SmoothEpoxy); },
				[](PsStrand& s) { s.SetNominalDiameter(0.5); },
				[](PsStrand& s) { s.SetNominalArea(0.153); },
				[](PsStrand& s) { s.SetUltimateStrength(250); },
				[](PsStrand& s) { s.SetYieldStrength(225); },
				[](PsStrand& s) { s.SetE(28000); },
			};
			for (auto& change : changes)
			{
				PsStrand other(strand);
				Assert::IsTrue(strand == other);
				change(other);
				Assert::IsFalse(strand == other);
				Assert::IsTrue(strand != other);
			}
		}
		TEST_METHOD(Assignment)
		{
			const PsStrand strand(_T("Strand"), PsStrand::Grade::Gr1860, PsStrand::Type::LowRelaxation, PsStrand::Coating::None, PsStrand::Size::D1524, 270, 243, 28500, 0.6, 0.217);
			PsStrand other;
			other = strand;
			Assert::IsTrue(strand == other);
		}
};
}
