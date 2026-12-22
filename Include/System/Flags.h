///////////////////////////////////////////////////////////////////////
// System - WBFL low level system services
// Copyright © 1999-2026  Washington State Department of Transportation
//                        Bridge and Structures Office
//
// This library is a part of the Washington Bridge Foundation Libraries
// and was developed as part of the Alternate Route Project
//
// This library is free software; you can redistribute it and/or modify it under
// the terms of the Alternate Route Library Open Source License as published by 
// the Washington State Department of Transportation, Bridge and Structures Office.
//
// This program is distributed in the hope that it will be useful, but is distributed 
// AS IS, WITHOUT ANY WARRANTY; without even the implied warranty of MERCHANTABILITY 
// or FITNESS FOR A PARTICULAR PURPOSE. See the Alternate Route Library Open Source 
// License for more details.
//
// You should have received a copy of the Alternate Route Library Open Source License 
// along with this program; if not, write to the Washington State Department of 
// Transportation, Bridge and Structures Office, P.O. Box  47340, 
// Olympia, WA 98503, USA or e-mail Bridge_Support@wsdot.wa.gov
///////////////////////////////////////////////////////////////////////

#pragma once

#include <concepts>
#include <initializer_list>
#include <type_traits>

namespace WBFL
{
   namespace System
   {
      /// @brief A type that holds bit flags: an integer (but not bool) or an enumeration
      template <class T>
      concept FlagType = std::is_enum_v<T> || (std::integral<T> && !std::same_as<std::remove_cv_t<T>, bool>);

      /// @brief True if Mask can name bits of Flag. A scoped enumeration only goes with itself.
      template <class Mask, class Flag>
      concept FlagMaskFor = FlagType<Mask> && FlagType<Flag> &&
         (std::same_as<Mask, Flag> || (std::convertible_to<Mask, unsigned long long> && std::convertible_to<Flag, unsigned long long>));

      /// @cond
      namespace Internals
      {
         template <class T, bool = std::is_enum_v<T>>
         struct FlagInteger { using type = std::make_unsigned_t<T>; };

         template <class T>
         struct FlagInteger<T, true> { using type = std::make_unsigned_t<std::underlying_type_t<T>>; };

         /// The bits of value, without sign extension
         template <FlagType T>
         [[nodiscard]] constexpr unsigned long long FlagBits(T value) noexcept
         {
            return static_cast<typename FlagInteger<T>::type>(value);
         }
      }
      /// @endcond

      /// @name Bit flags kept in an integer
      /// For flags that have to be an integer (saved data, COM and Windows interfaces). For anything else use FlagSet.
      ///
      /// The flags and the mask may have different integer types: their bits are compared, so a sign bit is never extended.
      /// A function that changes the flags doesn't accept a mask type that is wider than the flags, because the extra bits would be lost.
      /// @{

      /// @brief Sets all the bits of mask in flags
      template <FlagType T, FlagMaskFor<T> M>
         requires (sizeof(M) <= sizeof(T))
      constexpr void SetFlags(T& flags, M mask) noexcept
      {
         flags = static_cast<T>(Internals::FlagBits(flags) | Internals::FlagBits(mask));
      }

      /// @brief Sets all the bits of mask in flags if bSet is true, clears them if it is false
      template <FlagType T, FlagMaskFor<T> M>
         requires (sizeof(M) <= sizeof(T))
      constexpr void SetFlags(T& flags, M mask, bool bSet) noexcept
      {
         flags = static_cast<T>(bSet ? (Internals::FlagBits(flags) | Internals::FlagBits(mask)) : (Internals::FlagBits(flags) & ~Internals::FlagBits(mask)));
      }

      /// @brief Clears all the bits of mask in flags
      template <FlagType T, FlagMaskFor<T> M>
         requires (sizeof(M) <= sizeof(T))
      constexpr void ClearFlags(T& flags, M mask) noexcept
      {
         flags = static_cast<T>(Internals::FlagBits(flags) & ~Internals::FlagBits(mask));
      }

      /// @brief Changes all the bits of mask in flags to their opposite
      template <FlagType T, FlagMaskFor<T> M>
         requires (sizeof(M) <= sizeof(T))
      constexpr void ToggleFlags(T& flags, M mask) noexcept
      {
         flags = static_cast<T>(Internals::FlagBits(flags) ^ Internals::FlagBits(mask));
      }

      /// @brief True if one or more bits of mask are set in flags. False if mask is zero.
      template <FlagType T, FlagMaskFor<T> M>
      [[nodiscard]] constexpr bool IsAnySet(T flags, M mask) noexcept
      {
         return (Internals::FlagBits(flags) & Internals::FlagBits(mask)) != 0;
      }

      /// @brief True if every bit of mask is set in flags. True if mask is zero.
      template <FlagType T, FlagMaskFor<T> M>
      [[nodiscard]] constexpr bool AreAllSet(T flags, M mask) noexcept
      {
         return (Internals::FlagBits(flags) & Internals::FlagBits(mask)) == Internals::FlagBits(mask);
      }

      /// @brief True if no bit of mask is set in flags. True if mask is zero.
      template <FlagType T, FlagMaskFor<T> M>
      [[nodiscard]] constexpr bool IsNoneSet(T flags, M mask) noexcept
      {
         return !IsAnySet(flags, mask);
      }
      /// @}

      /// @brief The older way to work with bit flags, kept for existing code. New code uses the functions above, or FlagSet.
      template <class T>
      class Flags
      {
      public:
         /// @brief Sets the bits defined by mask in flag
         static constexpr void Set(T* flag, T mask) noexcept { SetFlags(*flag, mask); }

         /// @brief Clears the bits defined by mask in flag
         static constexpr void Clear(T* flag, T mask) noexcept { ClearFlags(*flag, mask); }

         /// @brief Toggles the bits defined by mask in flag
         static constexpr void Toggle(T* flag, T mask) noexcept { ToggleFlags(*flag, mask); }

         /// @brief Clears all the bits in flag
         static constexpr void ClearAll(T* flag) noexcept { *flag = T{}; }

         /// @brief True if one or more of the bits defined by mask are set in flag (the same as IsAnySet)
         [[nodiscard]] static constexpr bool IsSet(T flag, T mask) noexcept { return IsAnySet(flag, mask); }

         /// @brief True if none of the bits defined by mask are set in flag (the same as IsNoneSet)
         [[nodiscard]] static constexpr bool IsClear(T flag, T mask) noexcept { return IsNoneSet(flag, mask); }
      };

      /// @brief A set of flags from one scoped enumeration, whose values are bits (0x01, 0x02, 0x04, ...).
      ///
      /// Flags of another enumeration, and plain integers, don't compile.
      ///
      /// ~~~
      /// enum class Side { Left = 0x01, Right = 0x02, Top = 0x04 };
      ///
      /// FlagSet<Side> sides{ Side::Left, Side::Top };
      /// sides.Set(Side::Right);
      /// if (sides.IsSet(Side::Top)) ...
      /// ~~~
      template <class Enum>
         requires (std::is_enum_v<Enum> && !std::convertible_to<Enum, std::underlying_type_t<Enum>>)
      class FlagSet
      {
      public:
         using EnumType = Enum;
         using IntegerType = std::underlying_type_t<Enum>;

         /// @brief An empty set
         constexpr FlagSet() noexcept = default;

         /// @brief A set with one flag. Not explicit, so a flag can be used wherever a set is expected.
         constexpr FlagSet(Enum flag) noexcept : m_Flags(static_cast<IntegerType>(flag)) {}

         /// @brief A set with all the listed flags
         constexpr FlagSet(std::initializer_list<Enum> flags) noexcept
         {
            for (Enum flag : flags) SetFlags(m_Flags, static_cast<IntegerType>(flag));
         }

         /// @brief Makes a set from the integer that ToInteger() returned, for example one read from a file.
         /// Bits that aren't a value of the enumeration are kept.
         [[nodiscard]] static constexpr FlagSet FromInteger(IntegerType flags) noexcept
         {
            FlagSet result;
            result.m_Flags = flags;
            return result;
         }

         /// @brief The flags as an integer, for saved data and interfaces that need one
         [[nodiscard]] constexpr IntegerType ToInteger() const noexcept { return m_Flags; }

         /// @brief Adds the flags to this set
         constexpr FlagSet& Set(FlagSet flags) noexcept { SetFlags(m_Flags, flags.m_Flags); return *this; }

         /// @brief Adds the flags to this set if bSet is true, removes them if it is false
         constexpr FlagSet& Set(FlagSet flags, bool bSet) noexcept { SetFlags(m_Flags, flags.m_Flags, bSet); return *this; }

         /// @brief Removes the flags from this set
         constexpr FlagSet& Clear(FlagSet flags) noexcept { ClearFlags(m_Flags, flags.m_Flags); return *this; }

         /// @brief Removes all the flags
         constexpr FlagSet& ClearAll() noexcept { m_Flags = 0; return *this; }

         /// @brief Adds the flags that aren't in this set and removes the ones that are
         constexpr FlagSet& Toggle(FlagSet flags) noexcept { ToggleFlags(m_Flags, flags.m_Flags); return *this; }

         /// @brief True if the flag is in this set. If the enumeration has a value with several bits, all of them must be set.
         [[nodiscard]] constexpr bool IsSet(Enum flag) const noexcept { return System::AreAllSet(m_Flags, static_cast<IntegerType>(flag)); }

         /// @brief True if one or more of the flags are in this set. False if flags is empty.
         [[nodiscard]] constexpr bool IsAnySet(FlagSet flags) const noexcept { return System::IsAnySet(m_Flags, flags.m_Flags); }

         /// @brief True if all the flags are in this set. True if flags is empty.
         [[nodiscard]] constexpr bool AreAllSet(FlagSet flags) const noexcept { return System::AreAllSet(m_Flags, flags.m_Flags); }

         /// @brief True if none of the flags are in this set. True if flags is empty.
         [[nodiscard]] constexpr bool IsNoneSet(FlagSet flags) const noexcept { return System::IsNoneSet(m_Flags, flags.m_Flags); }

         /// @brief True if this set has no flags
         [[nodiscard]] constexpr bool IsEmpty() const noexcept { return m_Flags == 0; }

         [[nodiscard]] friend constexpr bool operator==(FlagSet a, FlagSet b) noexcept = default;

      private:
         IntegerType m_Flags = 0;
      };
   };
};
