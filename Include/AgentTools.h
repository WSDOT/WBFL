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

#include <EAF/Agent.h>

#if defined _DEBUG
#include <System\Checks.h>
#include <exception>

namespace WBFL
{
   namespace EAF
   {
      /// In Debug builds, what GET_IFACE returns: the interface pointer, and a check that it gets used. A lookup
      /// that's never used costs a broker call for nothing, and usually means code was changed and the lookup was
      /// left behind. If the pointer goes out of scope unused, the check names the lookup and where it is, in
      /// the debugger's output window and the log (category WBFL.Checks), and breaks into an attached debugger:
      ///
      ///    F:\ARP\PGSuper\EngAgent\ShearCapacityEngineer.cpp(264): [Check] GET_IFACE(IStrandGeometry, pStrandGeometry) is used failed in pgsShearCapacityEngineer::ComputeFpc
      ///
      /// Double-click the line to go to the lookup. A lookup used on only some paths (an early return, a branch)
      /// is reported when the path that doesn't use it runs: move the lookup to where it's used. When it can't move
      /// (it's used in a condition that short-circuit evaluation may skip, as in `if (a && pBridge->HasTiltedGirders())`),
      /// use GET_IFACE_NOCHECK or GET_IFACE2_NOCHECK. Nothing is reported while an exception is unwinding the function.
      template <class T>
      class IFacePtr
      {
      public:
         IFacePtr() = default;
         explicit IFacePtr(std::shared_ptr<T> p) : m_ptr(p) {}
         explicit IFacePtr(T* lp) : m_ptr(lp) {}
         IFacePtr(std::shared_ptr<T> p, LPCTSTR lookup, LPCTSTR function, LPCTSTR file, Uint32 line) :
            m_ptr(p), m_Lookup(lookup), m_Function(function), m_File(file), m_Line(line) {}
         IFacePtr(const IFacePtr<T>& p) = default;
         ~IFacePtr()
         {
            if (!m_bUsed && std::uncaught_exceptions() <= m_UncaughtExceptions)
            {
               WBFL::Debug::Checks::CheckFailed(m_Lookup ? m_Lookup : _T("the interface pointer is used"), m_Function, m_File, m_Line);
            }
         }
         IFacePtr& operator=(const IFacePtr& p) = default;
         bool IsUsed() const { return m_bUsed; }
         IFacePtr& operator=(std::nullptr_t) { m_ptr.reset(); m_bUsed = true; return *this; }
         T* get() { m_bUsed = true; return m_ptr.get(); }
         T& operator*() { m_bUsed = true; return *m_ptr; }
         //operator T* () const noexcept { m_bUsed = true; return m_ptr.get(); } // prevent conversion to raw pointer
         T* operator->() const noexcept { m_bUsed = true; return m_ptr.get(); }
         operator std::shared_ptr<T>() { m_bUsed = true; return m_ptr; } // convert to a shared pointer
         operator std::weak_ptr<T>() { m_bUsed = true; return m_ptr; } // convert to a weak pointer
         bool operator==(const IFacePtr& p) const { m_bUsed = true; return m_ptr == p.m_ptr; } // comparison with other points
         bool operator!=(const IFacePtr& p) const { m_bUsed = true; return m_ptr != p.m_ptr; }
         bool operator==(std::nullptr_t) const { m_bUsed = true; return m_ptr == nullptr; } // comparison to nullptr
         bool operator!=(std::nullptr_t) const { m_bUsed = true; return m_ptr != nullptr; }
         explicit operator bool() const { m_bUsed = true; return m_ptr != nullptr; } // conversion to boolean
         
         // convert from type T to type U if U is derived from T
         template <typename U,typename = std::enable_if_t<std::is_convertible<T*,U*>::value>>
         operator std::shared_ptr<U>() { m_bUsed = true; return std::static_pointer_cast<U>(m_ptr); }

      private:
         std::shared_ptr<T> m_ptr;
         mutable bool m_bUsed = false;
         LPCTSTR m_Lookup = nullptr;   // "GET_IFACE(IBridge, pBridge) is used"
         LPCTSTR m_Function = nullptr;
         LPCTSTR m_File = nullptr;
         Uint32 m_Line = 0;
         int m_UncaughtExceptions = std::uncaught_exceptions(); // so a lookup isn't reported while an exception unwinds past it
      };
   };
};

#define WBFL_IFACE_CHECK_ARGS(_i_,_ptr_) _T("GET_IFACE(") _T(#_i_) _T(", ") _T(#_ptr_) _T(") is used"), WBFL_FUNCTION, _T(__FILE__), __LINE__

#define GET_IFACE(_i_,_ptr_) ASSERT(m_pBroker!=nullptr); auto _ptr_ = WBFL::EAF::IFacePtr<_i_>(m_pBroker->FindInterface<_i_>(IID_##_i_), WBFL_IFACE_CHECK_ARGS(_i_,_ptr_))
#define GET_IFACE_(_ns_,_i_,_ptr_) ASSERT(m_pBroker!=nullptr); auto _ptr_ = WBFL::EAF::IFacePtr<_ns_::_i_>(m_pBroker->FindInterface<_ns_::_i_>(##_ns_::IID_##_i_), WBFL_IFACE_CHECK_ARGS(_i_,_ptr_))
#define GET_IFACE_NOCHECK(_i_,_ptr_) ASSERT(m_pBroker!=nullptr); auto _ptr_ = m_pBroker->FindInterface<_i_>(IID_##_i_)
#define GET_IFACE2(_b_,_i_,_ptr_) auto _ptr_ = WBFL::EAF::IFacePtr<_i_>(_b_->FindInterface<_i_>(IID_##_i_), WBFL_IFACE_CHECK_ARGS(_i_,_ptr_))
#define GET_IFACE2_(_ns_,_b_,_i_,_ptr_) auto _ptr_ = WBFL::EAF::IFacePtr<_ns_::_i_>(_b_->FindInterface<_ns_::_i_>(##_ns_::IID_##_i_), WBFL_IFACE_CHECK_ARGS(_i_,_ptr_))
#define GET_IFACE2_NOCHECK(_b_,_i_,_ptr_) auto _ptr_ = _b_->FindInterface<_i_>(IID_##_i_)
#define ASSIGN_IFACE(_i_,_ptr_) ASSERT(m_pBroker!=nullptr); _ptr_ = m_pBroker->FindInterface<_i_>( IID_##_i_)
#define ASSIGN_IFACE2(_b_,_i_,_ptr_) _ptr_ = _b_->FindInterface<_i_>( IID_##_i_)

#else

#define GET_IFACE(_i_,_ptr_) ASSERT(m_pBroker!=nullptr); auto _ptr_ = std::shared_ptr<_i_>(m_pBroker->FindInterface<_i_>(IID_##_i_))
#define GET_IFACE_(_ns_,_i_,_ptr_) ASSERT(m_pBroker!=nullptr); auto _ptr_ = std::shared_ptr<_ns_::_i_>(m_pBroker->FindInterface<_ns_::_i_>(##_ns_::IID_##_i_))
#define GET_IFACE_NOCHECK(_i_,_ptr_) ASSERT(m_pBroker!=nullptr); auto _ptr_ = m_pBroker->FindInterface<_i_>(IID_##_i_)
#define GET_IFACE2(_b_,_i_,_ptr_) auto _ptr_ = std::shared_ptr<_i_>(_b_->FindInterface<_i_>(IID_##_i_))
#define GET_IFACE2_(_ns_,_b_,_i_,_ptr_) auto _ptr_ = std::shared_ptr<_ns_::_i_>(_b_->FindInterface<_ns_::_i_>(##_ns_::IID_##_i_))
#define GET_IFACE2_NOCHECK(_b_,_i_,_ptr_) auto _ptr_ = _b_->FindInterface<_i_>(IID_##_i_)
#define ASSIGN_IFACE(_i_,_ptr_) ASSERT(m_pBroker!=nullptr); _ptr_ = m_pBroker->FindInterface<_i_>( IID_##_i_)
#define ASSIGN_IFACE2(_b_,_i_,_ptr_) _ptr_ = _b_->FindInterface<_i_>( IID_##_i_)

#endif

#define REGISTER_INTERFACE(iface) m_pBroker->RegisterInterface(IID_##iface,std::dynamic_pointer_cast<WBFL::EAF::Agent>(shared_from_this()))

#define REGISTER_EVENT_SINK(iface) m_pBroker->RegisterEventSink<iface>(std::dynamic_pointer_cast<iface>(shared_from_this()))
#define UNREGISTER_EVENT_SINK(iface,cookie) m_pBroker->UnregisterEventSink<iface>(cookie)
