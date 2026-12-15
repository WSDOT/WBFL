///////////////////////////////////////////////////////////////////////
// EAF - Extensible Application Framework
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

#include <EAF\EAFExp.h>
#include <System\Logger.h>
#include <exception>
#include <functional>
#include <map>
#include <memory>
#include <string>
#include <string_view>
#include <type_traits>
#include <typeinfo>
#include <vector>

namespace WBFL
{
   namespace EAF
   {
      /// @brief An event sink that can discard everything it has computed. When a sink throws from an event
      /// (a bug: sinks are noexcept and only invalidate), EventSinkManager::Fire calls InvalidateAll so that
      /// nothing stale is used. Agents that receive events implement it.
      class IInvalidateAll
      {
      public:
         virtual ~IInvalidateAll() = default;

         /// Discards every cached result and marks everything stale. Must not fail.
         virtual void InvalidateAll() noexcept = 0;
      };

      namespace Detail
      {
         /// Logs a sink that threw from an event (Error). Never throws.
         EAFFUNC void LogEventSinkFailure(std::_tstring_view category, std::_tstring_view eventName, const char* sinkType, const std::exception_ptr& ex, bool bInvalidated) noexcept;

         /// Logs, at Debug, that an event was fired. Never throws.
         EAFFUNC void LogEventFired(std::_tstring_view category, std::_tstring_view eventName, IndexType sinkCount) noexcept;

         /// Throws XShutDown (CorruptState) for a sink that threw from an event and can't discard its results.
         [[noreturn]] EAFFUNC void ThrowEventSinkNotRecovered(std::_tstring_view eventName, const char* sinkType, const std::exception_ptr& ex);
      };

      /// @brief Agents that callback to event sinks inherit from this template class for event sink management capabilities
      /// @tparam T Callback interface pointer
      /// 
      /// Refer to the implementation of CEAFDocProxyAgent and CProxyIEAFDisplayUnitsEventSink<IEAFDisplayUnitsEventSink> for an example
      /// defining an event sink callback interface, using this event sink manager class, and invoking methods on the event sink callback interface.
      template <typename T>
      class EventSinkManager
      {
      public:
         /// @brief Registers an event sink to receive callback events
         /// @param eventSink 
         /// @return A cookie value used to identify this specific connection. Use this cookie to unregister.
         IDType RegisterEventSink(std::weak_ptr<T> eventSink)
         {
            auto cookie = m_Cookie++;
            m_EventSinks.insert(std::make_pair(cookie, eventSink));
            return cookie;
         };

         /// @brief Unregisters the event sink so it no longer is called
         /// @param cookie Cookie value identifying the event sink, as returned from the RegisterEventSink method
         /// @return true if successful
         bool UnregisterEventSink(IDType cookie)
         {
            auto found = m_EventSinks.find(cookie);
            if (found == m_EventSinks.end())
               return false;

            m_EventSinks.erase(found);
            return true;
         };
         /// @brief Calls every registered event sink that still exists, the same way: f(sink, args...).
         ///
         ///    Fire(_T("UnitsChanged"), &IEAFDisplayUnitsEventSink::OnUnitsChanged, newUnitsMode);
         ///    Fire(_T("BridgeChanged"), [&](IBridgeDescriptionEventSink& sink) { sink.OnBridgeChanged(pHint); });
         ///
         /// The live sinks are copied first, so a sink may register or unregister sinks while it's called.
         /// Sinks are noexcept and only invalidate (devdocs "Error Handling", "Events"). If one throws anyway (a bug),
         /// the failure is logged at Error with the sink's type, the sink's InvalidateAll() is called if it implements
         /// IInvalidateAll, and the other sinks are still called. A return value from the sink is ignored.
         ///
         /// Throws XShutDown (CorruptState) after calling every sink if a sink threw and doesn't implement
         /// IInvalidateAll: its results may be stale and nothing can discard them, so the program can't go on safely.
         /// Throws std::bad_alloc if the sinks can't be copied.
         /// @param eventName the event's name for the log
         /// @param f a member function of T, or a function taking T& and then args
         template <class F, class... Args>
         void Fire(std::_tstring_view eventName, F&& f, const Args&... args)
         {
            std::vector<std::shared_ptr<T>> sinks;
            sinks.reserve(m_EventSinks.size());
            for (const auto& [id, weakSink] : m_EventSinks)
            {
               if (auto sink = weakSink.lock())
               {
                  sinks.push_back(std::move(sink));
               }
            }

            std::exception_ptr notRecovered;
            const char* notRecoveredType = nullptr;
            for (const auto& sink : sinks)
            {
               try
               {
                  std::invoke(f, *sink, args...);
               }
               catch (...) // conformance: a sink that throws is logged and invalidated; the other sinks still get the event
               {
                  const char* sinkType = typeid(*sink).name();
                  IInvalidateAll* invalidate = nullptr;
                  if constexpr (std::is_polymorphic_v<T>)
                  {
                     invalidate = dynamic_cast<IInvalidateAll*>(sink.get());
                  }

                  Detail::LogEventSinkFailure(m_EventLogCategory, eventName, sinkType, std::current_exception(), invalidate != nullptr);

                  if (invalidate)
                  {
                     invalidate->InvalidateAll();
                  }
                  else if (!notRecovered)
                  {
                     notRecovered = std::current_exception();
                     notRecoveredType = sinkType;
                  }
               }
            }

            Detail::LogEventFired(m_EventLogCategory, eventName, sinks.size());

            if (notRecovered)
            {
               Detail::ThrowEventSinkNotRecovered(eventName, notRecoveredType, notRecovered);
            }
         }

         /// @brief Sets the category events are logged in ("EAF.Events" unless set; PGSuper uses "PGS.Events").
         void SetEventLogCategory(std::_tstring category)
         {
            m_EventLogCategory = std::move(category);
         }

      protected:
         std::_tstring m_EventLogCategory{ _T("EAF.Events") };
         IDType m_Cookie = 0; 

         // Registering callbacks can create circular references. To prevent this, this class holds weak_ptr to the event sink object.
         std::map<IDType,std::weak_ptr<T>> m_EventSinks;
      };
   };
};