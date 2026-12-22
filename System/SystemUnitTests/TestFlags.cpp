#include "pch.h"
#include "CppUnitTest.h"
#include <System/Flags.h>
#include <cstdint>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;

using namespace WBFL::System;

namespace SystemUnitTests
{
	enum class Side : std::int16_t { Left = 0x01, Right = 0x02, Top = 0x04, Horizontal = 0x03 };
	enum class OtherFlags { A = 0x01 };
	enum PlainFlags { pfA = 0x01, pfB = 0x02 };

	template <class T, class M> concept CanSet = requires(T t, M m) { SetFlags(t, m); };
	template <class T, class M> concept CanTest = requires(T t, M m) { IsAnySet(t, m); };

	// what doesn't compile, on purpose
	static_assert(CanSet<std::int16_t, std::int16_t>);
	static_assert(!CanSet<std::int16_t, int>); // the mask's upper bits would be lost
	static_assert(CanTest<std::int16_t, int>); // but they can be tested
	static_assert(CanSet<unsigned long, PlainFlags>);
	static_assert(CanSet<Side, Side>);
	static_assert(!CanSet<Side, OtherFlags> && !CanTest<Side, OtherFlags>);
	static_assert(!CanSet<int, Side> && !CanTest<int, Side>);
	static_assert(!CanSet<bool, bool> && !CanTest<bool, bool>);
	static_assert(!std::is_convertible_v<int, FlagSet<Side>> && !std::is_constructible_v<FlagSet<Side>, OtherFlags>);
	static_assert(!std::is_convertible_v<FlagSet<Side>, int> && !std::is_convertible_v<FlagSet<Side>, bool>);
	static_assert(sizeof(FlagSet<Side>) == sizeof(Side) && std::is_trivially_copyable_v<FlagSet<Side>>);

	// everything works at compile time
	static_assert(FlagSet<Side>{ Side::Left, Side::Top }.ToInteger() == 0x05);

	TEST_CLASS(TestFlags)
	{
	public:

		TEST_METHOD(SetFlagsInInteger)
		{
			unsigned int flags = 0x01;
			SetFlags(flags, 0x06u);
			Assert::AreEqual(0x07u, flags);
			SetFlags(flags, 0x02u); // already set
			Assert::AreEqual(0x07u, flags);
			SetFlags(flags, 0u);
			Assert::AreEqual(0x07u, flags);

			SetFlags(flags, 0x0Cu, false);
			Assert::AreEqual(0x03u, flags);
			SetFlags(flags, 0x0Cu, true);
			Assert::AreEqual(0x0Fu, flags);
		}

		TEST_METHOD(ClearFlagsInInteger)
		{
			unsigned int flags = 0x0F;
			ClearFlags(flags, 0x06u);
			Assert::AreEqual(0x09u, flags);
			ClearFlags(flags, 0x06u); // already clear
			Assert::AreEqual(0x09u, flags);

			// a narrower mask must not clear the upper half
			std::uint64_t wide = 0xFFFFFFFFFFFFFFFFull;
			ClearFlags(wide, 0x01u);
			Assert::AreEqual(std::uint64_t(0xFFFFFFFFFFFFFFFEull), wide);
		}

		TEST_METHOD(ToggleFlagsInInteger)
		{
			unsigned int flags = 0x03;
			ToggleFlags(flags, 0x06u);
			Assert::AreEqual(0x05u, flags);
			ToggleFlags(flags, 0x06u);
			Assert::AreEqual(0x03u, flags);
		}

		TEST_METHOD(AnyAllNone)
		{
			// one bit
			Assert::IsTrue(IsAnySet(0x05, 0x04));
			Assert::IsTrue(AreAllSet(0x05, 0x04));
			Assert::IsFalse(IsNoneSet(0x05, 0x04));
			Assert::IsFalse(IsAnySet(0x05, 0x02));
			Assert::IsFalse(AreAllSet(0x05, 0x02));
			Assert::IsTrue(IsNoneSet(0x05, 0x02));

			// several bits, some of them set
			Assert::IsTrue(IsAnySet(0x05, 0x06));
			Assert::IsFalse(AreAllSet(0x05, 0x06));
			Assert::IsFalse(IsNoneSet(0x05, 0x06));

			// several bits, all set
			Assert::IsTrue(AreAllSet(0x07, 0x06));

			// an empty mask
			Assert::IsFalse(IsAnySet(0x05, 0));
			Assert::IsTrue(AreAllSet(0x05, 0));
			Assert::IsTrue(IsNoneSet(0x05, 0));
		}

		TEST_METHOD(SignedAndMixedTypes)
		{
			// the top bit of a signed type is a flag like any other
			std::int16_t flags = 0;
			SetFlags(flags, std::int16_t(-0x8000));
			Assert::IsTrue(IsAnySet(flags, 0x8000));
			Assert::IsFalse(IsAnySet(flags, 0x10000)); // no sign extension
			Assert::IsFalse(AreAllSet(flags, 0x18000));
			ClearFlags(flags, std::int16_t(-0x8000));
			Assert::IsTrue(flags == 0);

			std::int64_t wide = 0;
			SetFlags(wide, std::int64_t(1) << 40);
			Assert::IsTrue(IsAnySet(wide, std::int64_t(1) << 40));
			Assert::IsFalse(IsAnySet(wide, 0x01));

			unsigned long plain = pfA;
			SetFlags(plain, pfB);
			Assert::IsTrue(AreAllSet(plain, pfA | pfB));
		}

		TEST_METHOD(EnumClass)
		{
			Side side = Side::Left;
			SetFlags(side, Side::Right);
			Assert::IsTrue(side == Side::Horizontal);
			ClearFlags(side, Side::Left);
			Assert::IsTrue(side == Side::Right);
			ToggleFlags(side, Side::Horizontal);
			Assert::IsTrue(side == Side::Left);
			Assert::IsTrue(IsAnySet(side, Side::Horizontal));
			Assert::IsFalse(AreAllSet(side, Side::Horizontal));
			Assert::IsTrue(IsNoneSet(side, Side::Top));
		}

		TEST_METHOD(OlderFlagsClass)
		{
			unsigned int flags = 0x01;
			Flags<unsigned int>::Set(&flags, 0x06);
			Assert::AreEqual(0x07u, flags);
			Flags<unsigned int>::Clear(&flags, 0x02);
			Assert::AreEqual(0x05u, flags);
			Flags<unsigned int>::Toggle(&flags, 0x03);
			Assert::AreEqual(0x06u, flags);

			// IsSet is true if any of the bits are set
			Assert::IsTrue(Flags<unsigned int>::IsSet(flags, 0x03));
			Assert::IsFalse(Flags<unsigned int>::IsSet(flags, 0x01));
			Assert::IsFalse(Flags<unsigned int>::IsClear(flags, 0x03));
			Assert::IsTrue(Flags<unsigned int>::IsClear(flags, 0x01));

			Flags<unsigned int>::ClearAll(&flags);
			Assert::AreEqual(0u, flags);
		}

		TEST_METHOD(FlagSetConstruction)
		{
			FlagSet<Side> empty;
			Assert::IsTrue(empty.IsEmpty());
			Assert::IsTrue(empty == FlagSet<Side>{});

			FlagSet<Side> one = Side::Top;
			Assert::IsFalse(one.IsEmpty());
			Assert::IsTrue(one == Side::Top);

			FlagSet<Side> two{ Side::Left, Side::Top };
			Assert::IsTrue(two.IsSet(Side::Left));
			Assert::IsFalse(two.IsSet(Side::Right));
			Assert::IsTrue(two.IsSet(Side::Top));
			Assert::IsTrue(two != one);

			// assignment replaces what was there
			two = Side::Right;
			Assert::IsTrue(two == Side::Right);
			two = { Side::Left, Side::Top };
			Assert::IsTrue(two == FlagSet<Side>{ Side::Top, Side::Left });
		}

		TEST_METHOD(FlagSetInteger)
		{
			FlagSet<Side> sides{ Side::Left, Side::Top };
			Assert::IsTrue(sides.ToInteger() == 0x05);
			Assert::IsTrue(FlagSet<Side>::FromInteger(sides.ToInteger()) == sides);

			// unknown bits, for example from a newer file, aren't lost
			Assert::IsTrue(FlagSet<Side>::FromInteger(0x41).ToInteger() == 0x41);
		}

		TEST_METHOD(FlagSetChanges)
		{
			FlagSet<Side> sides;
			sides.Set(Side::Left).Set(Side::Top);
			Assert::IsTrue(sides == FlagSet<Side>{ Side::Left, Side::Top });

			sides.Clear(Side::Left);
			Assert::IsTrue(sides == Side::Top);
			sides.Clear(Side::Left); // not there
			Assert::IsTrue(sides == Side::Top);

			sides.Set({ Side::Left, Side::Right }, true);
			Assert::IsTrue(sides.ToInteger() == 0x07);
			sides.Set({ Side::Left, Side::Right }, false);
			Assert::IsTrue(sides == Side::Top);

			sides.Toggle({ Side::Top, Side::Right });
			Assert::IsTrue(sides == Side::Right);

			sides.ClearAll();
			Assert::IsTrue(sides.IsEmpty());
		}

		TEST_METHOD(FlagSetTests)
		{
			FlagSet<Side> sides{ Side::Left, Side::Top };
			Assert::IsTrue(sides.IsAnySet({ Side::Left, Side::Right }));
			Assert::IsFalse(sides.AreAllSet({ Side::Left, Side::Right }));
			Assert::IsTrue(sides.AreAllSet({ Side::Left, Side::Top }));
			Assert::IsFalse(sides.IsNoneSet({ Side::Left, Side::Right }));
			Assert::IsTrue(sides.IsNoneSet(Side::Right));

			// a value with several bits is set only if all of them are
			Assert::IsFalse(sides.IsSet(Side::Horizontal));
			sides.Set(Side::Right);
			Assert::IsTrue(sides.IsSet(Side::Horizontal));

			// an empty set of flags
			Assert::IsFalse(sides.IsAnySet({}));
			Assert::IsTrue(sides.AreAllSet({}));
			Assert::IsTrue(sides.IsNoneSet({}));
		}
	};
}
