#include "pch.h"
#include "CppUnitTest.h"
#include <System/ExpectThrow.h>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using namespace WBFL::Graphing;
using WBFL::System::ExpectThrow;
using WBFL::System::XProgrammingError;

namespace GraphingUnitTests
{
	TEST_CLASS(TestPointMapper)
	{
	public:
		
		TEST_METHOD(Anisotropic)
		{
			PointMapper mapper;
			mapper.SetMappingMode(PointMapper::MapMode::Anisotropic);
			mapper.SetWorldExt(5280, 5280);
			mapper.SetWorldOrg(0, 0);
			mapper.SetDeviceExt(100, 200);
			mapper.SetDeviceOrg(0, 200);
			LONG dx, dy;
			mapper.WPtoDP(0.0, 0.0, &dx, &dy);
			Assert::AreEqual((LONG)0, dx);
			Assert::AreEqual((LONG)200, dy);

			mapper.WPtoDP(5280.0, 5280.0, &dx, &dy);
			Assert::AreEqual((LONG)100, dx);
			Assert::AreEqual((LONG)0, dy);

			mapper.WPtoDP(5280.0, 0.0, &dx, &dy);
			Assert::AreEqual((LONG)100, dx);
			Assert::AreEqual((LONG)200, dy);
		}

		TEST_METHOD(Isotropic)
		{
			PointMapper mapper;
			mapper.SetMappingMode(PointMapper::MapMode::Isotropic);
			mapper.SetWorldExt(5280, 5280);
			mapper.SetWorldOrg(0, 0);
			mapper.SetDeviceExt(100, 200);
			mapper.SetDeviceOrg(0, 200);
			LONG dx, dy;
			mapper.WPtoDP(0.0, 0.0, &dx, &dy);
			Assert::AreEqual((LONG)0, dx);
			Assert::AreEqual((LONG)200, dy);

			mapper.WPtoDP(5280.0, 5280.0, &dx, &dy);
			Assert::AreEqual((LONG)100, dx);
			Assert::AreEqual((LONG)100, dy);

			mapper.WPtoDP(5280.0, 0.0, &dx, &dy);
			Assert::AreEqual((LONG)100, dx);
			Assert::AreEqual((LONG)200, dy);
		}

		TEST_METHOD(Rounding)
		{
			// rounding is the same on both sides of zero
			PointMapper mapper;
			mapper.SetWorldExt(100, 100);
			mapper.SetDeviceExt(100, 100);
			auto dx = [&mapper](Float64 wx) {LONG x, y; mapper.WPtoDP(Point(wx, 0), &x, &y); return x; };
			Assert::AreEqual(1L, dx(1.2));
			Assert::AreEqual(2L, dx(1.8));
			Assert::AreEqual(1L, dx(1.5));
			Assert::AreEqual(-1L, dx(-1.2));
			Assert::AreEqual(-2L, dx(-1.8));
			Assert::AreEqual(-1L, dx(-1.0));
		}

		TEST_METHOD(Properties)
		{
			PointMapper mapper;
			Float64 x, y;
			LONG dx, dy;
			mapper.SetWorldExt(Size(200, 100));
			mapper.GetWorldExt(&x, &y); Assert::AreEqual(200.0, x); Assert::AreEqual(100.0, y);
			Assert::AreEqual(200.0, mapper.GetWorldExt().Dx());
			mapper.SetWorldOrg(Point(5, 6));
			mapper.GetWorldOrg(&x, &y); Assert::AreEqual(5.0, x); Assert::AreEqual(6.0, y);
			Assert::IsTrue(Point(5, 6) == mapper.GetWorldOrg());
			mapper.SetDeviceExt(400, 300);
			mapper.GetDeviceExt(&dx, &dy); Assert::AreEqual(400L, dx); Assert::AreEqual(300L, dy);
			mapper.SetDeviceOrg(7, 8);
			mapper.GetDeviceOrg(&dx, &dy); Assert::AreEqual(7L, dx); Assert::AreEqual(8L, dy);
			mapper.SetPixelDensity(2, 3);
			mapper.GetPixelDensity(&x, &y); Assert::AreEqual(2.0, x); Assert::AreEqual(3.0, y);
			Assert::AreEqual(200.0 * 2 / 400, mapper.GetScaleX());
			Assert::AreEqual(100.0 * 3 / 300, mapper.GetScaleY());

			mapper.SetMappingMode(PointMapper::MapMode::Isotropic);
			Assert::IsTrue(PointMapper::MapMode::Isotropic == mapper.GetMappingMode());
			mapper.GetAdjustedDeviceExt(&dx, &dy); Assert::AreEqual(400L, dx); Assert::AreEqual(200L, dy);
			mapper.SetDeviceExt(-400, 100); // limited by the height, keeps the direction
			mapper.GetAdjustedDeviceExt(&dx, &dy); Assert::AreEqual(-200L, dx); Assert::AreEqual(100L, dy);
		}

		TEST_METHOD(DeviceToWorld)
		{
			PointMapper mapper;
			mapper.SetWorldExt(200, 100);
			mapper.SetWorldOrg(10, 20);
			mapper.SetDeviceExt(400, 400);
			mapper.SetDeviceOrg(200, 200);
			Assert::IsTrue(Point(10, 20) == mapper.DPtoWP(200, 200));
			Assert::IsTrue(Point(60, -5) == mapper.DPtoWP(300, 300));
		}

		TEST_METHOD(ZeroExtents)
		{
			PointMapper mapper;
			mapper.SetWorldExt(0, 0);
			mapper.SetDeviceOrg(3, 4);
			LONG dx, dy;
			mapper.WPtoDP(50, 60, &dx, &dy);
			Assert::AreEqual(3L, dx); Assert::AreEqual(4L, dy);

			mapper.SetDeviceExt(0, 0);
			Assert::IsTrue(Point(0, 0) == mapper.DPtoWP(1, 1));
			Assert::AreEqual(0.0, mapper.GetScaleX());
			Assert::AreEqual(0.0, mapper.GetScaleY());
		}

		TEST_METHOD(BestFitScale)
		{
			// one pixel per world unit, so the scale is world extent / device extent
			PointMapper mapper;
			mapper.AddScale(0.5); // the order they are added doesn't matter
			mapper.AddScale(0.1);
			mapper.AddScale(0.2);
			mapper.AddScale(0.2);
			mapper.SetDeviceExt(100, 100);
			mapper.SetMappingModeModifier(PointMapper::MapModeModifier::BestFitX);
			Assert::IsTrue(PointMapper::MapModeModifier::BestFitX == mapper.GetMappingModeModifier());

			auto scale = [&mapper](Float64 ext) {mapper.SetWorldExt(ext, 100000); return mapper.GetScaleX(); };
			Assert::AreEqual(20.0, scale(1500), 0.5); // 15 -> 20
			Assert::AreEqual(50.0, scale(3000), 0.5); // 30 -> 50
			Assert::AreEqual(100.0, scale(7000), 2.0); // 70 -> 100, a scale of 50 is too big for the device
			Assert::AreEqual(0.1, scale(10), 0.001); // exact match of a power of 10
			Assert::AreEqual(1.0, scale(100), 0.001);
			Assert::AreEqual(0.02, scale(1.5), 0.002); // 0.015 -> 0.02

			mapper.SetMappingModeModifier(PointMapper::MapModeModifier::BestFitY);
			mapper.SetWorldExt(100000, 1500);
			Assert::AreEqual(20.0, mapper.GetScaleY(), 0.5);

			// a scale that is added is used right away
			mapper.AddScale(0.15);
			Assert::AreEqual(15.0, mapper.GetScaleY(), 0.5);

			// without a device or world there isn't a scale
			mapper.SetDeviceExt(0, 0);
			Assert::AreEqual(0.0, mapper.GetScaleY());
			mapper.SetMappingModeModifier(PointMapper::MapModeModifier::BestFitX);
			Assert::AreEqual(0.0, mapper.GetScaleX());
		}

		TEST_METHOD(BestFitScale_Isotropic)
		{
			PointMapper mapper;
			mapper.AddScale(0.1);
			mapper.AddScale(0.2);
			mapper.AddScale(0.5);
			mapper.SetWorldExt(3000, 1500);
			mapper.SetDeviceExt(100, 100);
			mapper.SetMappingMode(PointMapper::MapMode::Isotropic);
			mapper.SetMappingModeModifier(PointMapper::MapModeModifier::BestFitXY);
			LONG dx, dy;
			mapper.GetAdjustedDeviceExt(&dx, &dy); // 30 -> 50
			Assert::AreEqual(60L, dx); Assert::AreEqual(30L, dy);

			mapper.SetWorldExt(0, 1500); // only has a height
			mapper.GetAdjustedDeviceExt(&dx, &dy); // 15 -> 20
			Assert::AreEqual(0L, dx); Assert::AreEqual(75L, dy);

			mapper.SetDeviceExt(0, 0);
			mapper.GetAdjustedDeviceExt(&dx, &dy);
			Assert::AreEqual(0L, dx); Assert::AreEqual(0L, dy);
		}

		TEST_METHOD(BestFitScale_Preconditions)
		{
			PointMapper mapper;
			mapper.AddScale(0.1);
			mapper.ClearScales();
			ExpectThrow<XProgrammingError>([&] {mapper.SetMappingModeModifier(PointMapper::MapModeModifier::BestFitX); });
			ExpectThrow<XProgrammingError>([&] {mapper.AddScale(0.09); });
			ExpectThrow<XProgrammingError>([&] {mapper.AddScale(1.0); });
		}
	};
}
