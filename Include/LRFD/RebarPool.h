///////////////////////////////////////////////////////////////////////
// LRFD - Utility library to support equations, methods, and procedures
//        from the AASHTO LRFD Bridge Design Specification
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

#include <Lrfd\LrfdExp.h>
#include <Materials/Rebar.h>
#include <map>
#include <optional>
#include <source_location>
#include <System\SingletonKiller.h>
#include <System\IStructuredLoad.h>

namespace WBFL
{
   namespace LRFD
   {
      class RebarIter;

      ///@ brief Flyweight pool for mild steel reinforcement bars.  All of the bars described in AASHTO M31 are stored in this flyweight pool.
      class LRFDCLASS RebarPool
      {
      public:
         RebarPool(const RebarPool&) = delete;
         RebarPool& operator=(const RebarPool&) = delete;

         // Returns a pointer to an instance of the rebar pool.
         static const RebarPool* GetInstance();

         /// @brief Finds a bar by its lookup key; nullptr if no bar in the pool has this key
         const WBFL::Materials::Rebar* FindRebar(Int32 key) const;

         /// @brief Finds a bar by type, grade and size; nullptr if the pool has no such bar
         const WBFL::Materials::Rebar* FindRebar(WBFL::Materials::Rebar::Type type,
                                      WBFL::Materials::Rebar::Grade grade,
                                      WBFL::Materials::Rebar::Size size ) const;

         /// @brief Returns a bar by its lookup key. A bar with this key must be in the pool (precondition), so the result is never nullptr.
         const WBFL::Materials::Rebar* GetRebar(Int32 key) const;

         /// @brief Returns a bar by type, grade and size. The pool must have this bar (precondition), so the result is never nullptr.
         const WBFL::Materials::Rebar* GetRebar(WBFL::Materials::Rebar::Type type,
                                      WBFL::Materials::Rebar::Grade grade,
                                      WBFL::Materials::Rebar::Size size ) const;

         //------------------------------------------------------------------------
         // Returns the lookup key for pRebar.  If pRebar is not a member of
         // the rebar pool, returns -1
         Int32 GetRebarKey(const WBFL::Materials::Rebar* pRebar) const;

         /// @brief A bar as described by a key in an old file
         struct OldRebar
         {
            WBFL::Materials::Rebar::Grade Grade;
            WBFL::Materials::Rebar::Type Type;
            WBFL::Materials::Rebar::Size Size; ///< bsNone if the key means "no bar"
         };

         /// @brief Finds the bar for a key from an old file, when the pool only had A615 Grade 60 bars and the keys were the bar numbers.
         /// Returns nothing if there isn't a bar with that key. The keys 0 and -1 mean "no bar".
         static std::optional<OldRebar> FindOldRebar(Int32 oldKey) noexcept;

         /// @brief Reads a required key from an old file and returns the bar. Throws XStructuredLoad if the property is missing
         /// (MissingProperty) or if there isn't a bar with that key (BadValue), so a bar is never left out silently.
         static OldRebar ReadOldRebar(WBFL::System::IStructuredLoad* pLoad, LPCTSTR property, const std::source_location& where = std::source_location::current());

         static std::_tstring GetMaterialName(WBFL::Materials::Rebar::Type type,WBFL::Materials::Rebar::Grade grade);
         static std::_tstring GetBarSize(WBFL::Materials::Rebar::Size size);
         static WBFL::Materials::Rebar::Size GetBarSize(LPCTSTR strSize);

         static void GetBarSizeRange(WBFL::Materials::Rebar::Type type,WBFL::Materials::Rebar::Grade grade,WBFL::Materials::Rebar::Size& minSize,WBFL::Materials::Rebar::Size& maxSize);
         static void GetTransverseBarSizeRange(WBFL::Materials::Rebar::Type type,WBFL::Materials::Rebar::Grade grade,WBFL::Materials::Rebar::Size& minSize,WBFL::Materials::Rebar::Size& maxSize);


      private:
         RebarPool();
         virtual ~RebarPool() = default;

         static RebarPool* ms_pInstance;
         using Pool = std::map<Int32, std::shared_ptr<WBFL::Materials::Rebar>>;
         static Pool ms_Rebar;

         using Killer = WBFL::System::SingletonKiller<RebarPool>;
         friend Killer;
         static Killer ms_Killer;

         friend RebarIter;
      };

      /// @brief Iterates over the various rebar sizes stored in RebarPool.
      class LRFDCLASS RebarIter
      {
      public:
         RebarIter(WBFL::Materials::Rebar::Type type = WBFL::Materials::Rebar::Type::A615,WBFL::Materials::Rebar::Grade grade = WBFL::Materials::Rebar::Grade::Grade60,bool bTransverseBarsOnly=false);
         RebarIter(const RebarIter& rOther) = default;
         ~RebarIter() = default;
         RebarIter& operator=(const RebarIter& rOther) = default;

         //------------------------------------------------------------------------
         virtual void Begin();

         //------------------------------------------------------------------------
         virtual void End();

         //------------------------------------------------------------------------
         virtual void Next();

         //------------------------------------------------------------------------
         virtual void Move(Int32 pos);

         //------------------------------------------------------------------------
         virtual void MoveBy(Int32 dPos);

         //------------------------------------------------------------------------
         operator void*() const;

         //------------------------------------------------------------------------
         const WBFL::Materials::Rebar* GetCurrentRebar() const;

         //------------------------------------------------------------------------
         // Sets the grade of prestress steel for which the available sizes will
         // be iterated over. Sets the iterator to the first element in the
         // iteration sequence.
         void SetGrade(WBFL::Materials::Rebar::Grade grade);

         //------------------------------------------------------------------------
         // Returns the grade of prestress steel for which the available sizes
         // are being iterated over.
         WBFL::Materials::Rebar::Grade GetGrade() const;

         //------------------------------------------------------------------------
         // Sets the type of prestress steel for which the available sizes will
         // be iterated over. Sets the iterator to the first element in the
         // iteration sequence.
         void SetType(WBFL::Materials::Rebar::Type type);

         //------------------------------------------------------------------------
         // Returns the type of prestress steel for which the available sizes
         // are being iterated over.
         WBFL::Materials::Rebar::Type GetType() const;

      private:
         std::vector< const WBFL::Materials::Rebar* > m_Bars;
         std::vector< const WBFL::Materials::Rebar* >::iterator m_Begin;
         std::vector< const WBFL::Materials::Rebar* >::iterator m_End;
         std::vector< const WBFL::Materials::Rebar* >::iterator m_Current;
         WBFL::Materials::Rebar::Grade m_Grade;
         WBFL::Materials::Rebar::Type m_Type;
         bool m_bTransverseBarsOnly;
      };
   };
};
