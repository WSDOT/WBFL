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

#include <Lrfd\LrfdLib.h>
#include <Lrfd\SpecificationContext.h>
#include "SpecificationSettings.h"
#include <algorithm>
#include <atomic>
#include <mutex>
#include <vector>

using namespace WBFL::LRFD;

namespace
{
   // The settings of the open projects. The last ones are the current ones, and the first ones are those of the program.
   class OpenSettings
   {
   public:
      SpecificationSettings& GetCurrent() const { return *m_pCurrent.load(std::memory_order_acquire); } // called very often, so without a lock

      std::shared_ptr<SpecificationSettings> ShareCurrent()
      {
         std::scoped_lock lock(m_Mutex);
         return m_Settings.back();
      }

      void MakeCurrent(const std::shared_ptr<SpecificationSettings>& pSettings)
      {
         std::scoped_lock lock(m_Mutex);
         m_Settings.reserve(m_Settings.size() + 1); // nothing has changed if this throws
         std::erase(m_Settings, pSettings);
         m_Settings.push_back(pSettings);
         Update();
      }

      void Remove(const std::shared_ptr<SpecificationSettings>& pSettings)
      {
         std::scoped_lock lock(m_Mutex);
         std::erase(m_Settings, pSettings);
         Update();
      }

   private:
      std::mutex m_Mutex;
      std::vector<std::shared_ptr<SpecificationSettings>> m_Settings{ std::make_shared<SpecificationSettings>() };
      std::atomic<SpecificationSettings*> m_pCurrent{ m_Settings.back().get() };

      void Update() { m_pCurrent.store(m_Settings.back().get(), std::memory_order_release); }
   };

   OpenSettings& GetOpenSettings()
   {
      static OpenSettings settings; // in a function, because other static objects may ask for the edition when they are created
      return settings;
   }
}

SpecificationSettings& SpecificationSettings::GetCurrent()
{
   return GetOpenSettings().GetCurrent();
}

std::shared_ptr<SpecificationSettings> SpecificationSettings::ShareCurrent()
{
   return GetOpenSettings().ShareCurrent();
}

SpecificationContext::SpecificationContext() :
   m_pSettings(std::make_shared<SpecificationSettings>())
{
   MakeCurrent();
}

SpecificationContext::~SpecificationContext()
{
   GetOpenSettings().Remove(m_pSettings);
}

void SpecificationContext::MakeCurrent()
{
   GetOpenSettings().MakeCurrent(m_pSettings);
}
