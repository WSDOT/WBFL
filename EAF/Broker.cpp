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

#include "stdafx.h"
#include <System\Logger.h>
#include <System\XStructuredLoad.h>
#include <EAF\Broker.h>
#include <EAF\Agent.h>
#include <EAF\ComponentManager.h>
#include <EAF\EAFUtilities.h>
#include <EAF\EAFExceptions.h>

#include <algorithm>
#include <mutex>
#include <vector>

using namespace WBFL::EAF;

namespace
{
   // The brokers of the open projects; the last one is the current one. The pointers are weak so that a broker that is never shut
   // down isn't kept alive by this list.
   std::mutex g_CurrentBrokersMutex;
   std::vector<std::weak_ptr<Broker>> g_CurrentBrokers;

   // Call with the mutex locked. Takes out pBroker, and the brokers that don't exist any more.
   void RemoveCurrentBroker(const Broker* pBroker)
   {
      std::erase_if(g_CurrentBrokers, [pBroker](const auto& other) { const auto p = other.lock(); return p == nullptr || p.get() == pBroker; });
   }
}

// The agent works without its help topics, so a map that can't be read doesn't stop the document from opening
void WBFL::EAF::LoadAgentDocumentationMap(const Agent& agent, IAgentDocumentationIntegration& documentation)
{
   try
   {
      documentation.LoadDocumentationMap();
   }
   catch (WBFL::EAF::XUnwind& e)
   {
      e.AddContextField({ _T("agent"), agent.GetName() });
      WBFL::System::Logger::Exception(_T("EAF.Documentation"), e, WBFL::System::LogSeverity::Warning);
   }
}

template <class T>
HRESULT Integrate(bool bIntegrating, bool bIntegrateWithUI, bool bIntegrateWithReporting, bool bIntegrateWithGraphing, bool bIntegrateWithDocumentation,
   typename T begin, typename T end)
{
   while (begin != end)
   {
      auto agent = (*begin).second;
      if (bIntegrateWithUI)
      {
         auto pUI = std::dynamic_pointer_cast<WBFL::EAF::IAgentUIIntegration>(agent);
         if (pUI)
         {
            std::_tstringstream os;
            os << _T("Agent: ") << agent->GetName() << _T(" - integrating with UI");
            WBFL::System::Logger::Debug(os.str());
            pUI->IntegrateWithUI(bIntegrating);
         }
      }

      if (bIntegrateWithReporting)
      {
         auto pUI = std::dynamic_pointer_cast<WBFL::EAF::IAgentReportingIntegration>(agent);
         if (pUI)
         {
            std::_tstringstream os;
            os << _T("Agent: ") << agent->GetName() << _T(" - integrating with Reporting");
            WBFL::System::Logger::Debug(os.str());
            pUI->IntegrateWithReporting(bIntegrating);
         }
      }

      if (bIntegrateWithGraphing)
      {
         auto pUI = std::dynamic_pointer_cast<WBFL::EAF::IAgentGraphingIntegration>(agent);
         if (pUI)
         {
            std::_tstringstream os;
            os << _T("Agent: ") << agent->GetName() << _T(" - integrating with Graphing");
            WBFL::System::Logger::Debug(os.str());
            pUI->IntegrateWithGraphing(bIntegrating);
         }
      }

      if (bIntegrateWithDocumentation && bIntegrating)
      {
         auto pUI = std::dynamic_pointer_cast<WBFL::EAF::IAgentDocumentationIntegration>(agent);
         if (pUI)
         {
            std::_tstringstream os;
            os << _T("Agent: ") << agent->GetName() << _T(" - integrating with Documentation");
            WBFL::System::Logger::Debug(os.str());
            LoadAgentDocumentationMap(*agent, *pUI);
         }
      }

      begin++;
   }

   return S_OK;
}

bool Broker::InterfaceItem::operator<(const InterfaceItem& other) const { return iid < other.iid; }
bool Broker::InterfaceItem::operator==(const InterfaceItem& other) const { return iid == other.iid ? true : false; }

bool Broker::Key::operator<(const Key& key) const
{
   if (first == key.first)
      return second < key.second;
   else if (first < key.first)
      return true;
   else
      return false;
}

void BrokerChecker::AddAgentChecker(std::shared_ptr<Agent> agent)
{
   std::_tstringstream os;
   os << _T("Adding Agent: ") << agent->GetName();
   WBFL::System::Logger::Debug(os.str());

   auto agent_checker = std::make_shared<AgentChecker>();
   agent->SetChecker(agent_checker);
   auto result = AgentCheckers.insert({ agent->GetName(),agent_checker });
   ASSERT(result.second);
   ASSERT(agent->GetChecker() == result.first->second);
}

void BrokerChecker::DumpState()
{
   for (auto& agent_checker : AgentCheckers)
   {
      WBFL_LOG(_T("EAF.Broker"), Debug, _T("Agent: {}"), agent_checker.first);
      WBFL_LOG(_T("EAF.Broker"), Debug, _T("   RegisterInterfaces: {}"), agent_checker.second->bRegisterInterfacesCalled);
      WBFL_LOG(_T("EAF.Broker"), Debug, _T("   Init: {}"), agent_checker.second->bInitCalled);
      WBFL_LOG(_T("EAF.Broker"), Debug, _T("   Reset: {}"), agent_checker.second->bResetCalled);
      WBFL_LOG(_T("EAF.Broker"), Debug, _T("   ShutDown: {}"), agent_checker.second->bShutDownCalled);
      WBFL_LOG(_T("EAF.Broker"), Debug, _T("   Destroyed: {}"), agent_checker.second->bDestroyed);
   }
}

bool BrokerChecker::CheckInitial()
{
   bool bResult = true;
   DumpState();

   for (auto& agent_checker : AgentCheckers)
   {
      bResult &= agent_checker.second->bRegisterInterfacesCalled;
      bResult &= agent_checker.second->bInitCalled;
   }

   return bResult;
}

bool BrokerChecker::CheckFinal()
{
   bool bResult = true;
   WBFL_LOG(_T("EAF.Broker"), Debug, _T("Broker Destroyed: {}"), bBrokerDestroyed);
   bResult &= bBrokerDestroyed;

   DumpState();

   for (auto& agent_checker : AgentCheckers)
   {
      bResult &= agent_checker.second->bRegisterInterfacesCalled;
      bResult &= agent_checker.second->bInitCalled;
      bResult &= agent_checker.second->bResetCalled;
      bResult &= agent_checker.second->bShutDownCalled;
      bResult &= agent_checker.second->bDestroyed;
   }

   return bResult;
}


Broker::Broker(std::shared_ptr<BrokerChecker> checker) : 
   m_Checker(checker), m_MostFrequentlyUsed(10)
{
}

Broker::~Broker()
{
   if (m_Checker)
      m_Checker->bBrokerDestroyed = true;
}

void Broker::MakeCurrent()
{
   {
      std::scoped_lock lock(g_CurrentBrokersMutex);
      RemoveCurrentBroker(this);
      g_CurrentBrokers.push_back(weak_from_this());
   }

   for (const auto* pAgents : { &m_Agents, &m_ExtensionAgents })
   {
      for (const auto& [key, agent] : *pAgents)
      {
         if (auto pCurrentProject = std::dynamic_pointer_cast<IAgentCurrentProject>(agent))
            pCurrentProject->MakeCurrent();
      }
   }
}

std::shared_ptr<Broker> Broker::GetCurrent()
{
   std::scoped_lock lock(g_CurrentBrokersMutex);
   for (auto i = g_CurrentBrokers.rbegin(); i != g_CurrentBrokers.rend(); i++)
   {
      if (auto pBroker = i->lock()) return pBroker;
   }
   return nullptr;
}

void Broker::Reset()
{
   WBFL::System::Logger::Debug(_T("Resetting Broker"));

   if (!m_bAgentsInitialized)
      return; // do nothing if the agents weren't initialized


   // reset in reverse order (Extension Agents, then regular Agents)
   for (auto& [key,agent] : m_ExtensionAgents)
   {
      std::_tstringstream os;
      os << _T("Resetting extension agent: ") << agent->GetName();
      WBFL::System::Logger::Debug(os.str());
      agent->Reset();
   }

   for (auto& [key, agent] : m_Agents)
   {
      std::_tstringstream os;
      os << _T("Resetting agent: ") << agent->GetName();
      WBFL::System::Logger::Debug(os.str());
      agent->Reset();
   }

   m_bAgentsInitialized = false;
}

void Broker::ShutDown()
{
   WBFL::System::Logger::Debug(_T("Shutting down broker"));

   Reset();

#if defined _DEBUG
   ListInterfaceUsage();
#endif // _DEBUG

   m_Interfaces.clear();
   m_MostFrequentlyUsed.clear();

   m_bAgentsInitialized = true;

   for (auto& [key, agent] : m_ExtensionAgents)
   {
      std::_tstringstream os;
      os << _T("Shutting down extension agent: ") << agent->GetName();
      WBFL::System::Logger::Debug(os.str());

      agent->ShutDown();

      // This breaks the circular reference between Broker and Agent 
      agent->SetBroker(nullptr);
   }

   for (auto& [key, agent] : m_Agents)
   {
      std::_tstringstream os;
      os << _T("Shutting down agent: ") << agent->GetName();
      WBFL::System::Logger::Debug(os.str());

      agent->ShutDown();

      // This breaks the circular reference between Broker and Agent 
      agent->SetBroker(nullptr);
   }

   ClearAgents();

   m_bAgentsInitialized = false;

   // last, because the agents may still use EAFGetBroker while they shut down
   std::scoped_lock lock(g_CurrentBrokersMutex);
   RemoveCurrentBroker(this);
}

std::pair<bool, AgentErrors> Broker::LoadAgents(const CATID& catid)
{
   std::_tstringstream os;
   os << _T("Loading agents for CATID : ") << EAFStringFromCATID(catid);
   WBFL::System::Logger::Debug(os.str());

   return LoadAgents(catid, m_Agents);
}

std::pair<bool, AgentErrors> Broker::LoadExtensionAgents(const CATID& catid)
{
   std::_tstringstream os;
   os << _T("Loading extension agents for CATID : ") << EAFStringFromCATID(catid);
   WBFL::System::Logger::Debug(os.str());

   return LoadAgents(catid, m_ExtensionAgents ,false);
}

std::pair<bool, AgentError> Broker::LoadAgent(const CLSID& clsid)
{
   std::_tstringstream os;
   os << _T("Loading agents for CLSID : ") << EAFStringFromCLSID(clsid);
   WBFL::System::Logger::Debug(os.str());

   return LoadAgent(clsid, m_Agents);
}

std::pair<bool, AgentError> Broker::LoadExtensionAgent(const CLSID& clsid)
{
   std::_tstringstream os;
   os << _T("Loading extension agents for CLSID : ") << EAFStringFromCLSID(clsid);
   WBFL::System::Logger::Debug(os.str());

   return LoadAgent(clsid, m_ExtensionAgents, false);
}

std::pair<bool, AgentError> Broker::AddAgent(std::shared_ptr<Agent> agent)
{
   std::_tstringstream os;
   os << _T("Adding agent : ") << agent->GetName();
   WBFL::System::Logger::Debug(os.str());

   return AddAgent(agent, m_Agents);
}

std::pair<bool, AgentError> Broker::AddExtensionAgent(std::shared_ptr<Agent> agent)
{
   std::_tstringstream os;
   os << _T("Adding extension agent : ") << agent->GetName();
   WBFL::System::Logger::Debug(os.str());

   return AddAgent(agent, m_ExtensionAgents);
}

bool Broker::RegisterInterface(const IID& iid, std::shared_ptr<Agent> agent)
{
   std::_tstringstream os;
   os << _T("Registering interface Agent: ") << agent->GetName() << _T(" IID: ") << EAFStringFromIID(iid);
   WBFL::System::Logger::Debug(os.str());

   InterfaceItem item(iid, agent);
   auto result = m_Interfaces.insert(item);
   CHECK(result.second); // if this fires, the interface was already registered
   return result.second;
}

bool Broker::InitAgents()
{
   WBFL::System::Logger::Debug(_T("Initalizing agents"));

   if (!InitAgents(m_Agents.begin(), m_Agents.end()))
      return false;

   m_bAgentsInitialized = false; // InitAgents sets this to true, reset it to false so the extension agents get initialized
   
   WBFL::System::Logger::Debug(_T("Initalizing extension agents"));
   if (!InitAgents(m_ExtensionAgents.begin(), m_ExtensionAgents.end()))
      return false;

   CHECK(m_bAgentsInitialized == true);

   return true;
}

void Broker::Integrate(bool bIntegrateWithUI, bool bIntegrateWithReporting, bool bIntegrateWithGraphing, bool bIntegrateWithDocumentation)
{
   m_bIntegrateWithUI = bIntegrateWithUI;
   m_bIntegrateWithReporting = bIntegrateWithReporting;
   m_bIntegrateWithGraphing = bIntegrateWithGraphing;

   ::Integrate(true, m_bIntegrateWithUI, m_bIntegrateWithReporting, m_bIntegrateWithGraphing, bIntegrateWithDocumentation, m_Agents.begin(), m_Agents.end());
   ::Integrate(true, m_bIntegrateWithUI, m_bIntegrateWithReporting, m_bIntegrateWithGraphing, bIntegrateWithDocumentation, m_ExtensionAgents.begin(), m_ExtensionAgents.end());
}

void Broker::RemoveIntegration()
{
   ::Integrate(false, m_bIntegrateWithUI, m_bIntegrateWithReporting, m_bIntegrateWithGraphing, false, m_ExtensionAgents.rbegin(), m_ExtensionAgents.rend());
   ::Integrate(false, m_bIntegrateWithUI, m_bIntegrateWithReporting, m_bIntegrateWithGraphing, false, m_Agents.rbegin(), m_Agents.rend());
}

WBFL::EAF::Broker::LoadResult Broker::Load(WBFL::System::IStructuredLoad* pStrLoad)
{
   if (!pStrLoad->BeginUnit(_T("Broker")))
   {
      // the data isn't saved in the current format
      // it was probably created using an old implementation of Broker
      return LoadOldFormat(pStrLoad);
   }

   // A file with no data for the loaded agents (none at all, or only data for agents that aren't
   // installed, which is kept so it can be saved again) loads successfully
   LoadResult max_result = WBFL::EAF::Broker::LoadResult::Success;

   // until we run out of "Agent" units
   while (pStrLoad->BeginUnit(_T("Agent")))
   {
      // get CLSID of the agent
      std::_tstring strFileCLSID;
      if (!pStrLoad->Property(_T("CLSID"), &strFileCLSID)) return LoadResult::Error;

      CString strUpperCLSID(strFileCLSID.c_str());
      strUpperCLSID.MakeUpper();
      auto strCLSID = TranslateCLSID(strUpperCLSID);

      CLSID clsid;
      if (FAILED(::CLSIDFromString(strCLSID.c_str(), &clsid))) return LoadResult::Error;

      // get the agent
      auto agent = FindAgent(clsid);
      if (agent)
      {
         auto persist = std::dynamic_pointer_cast<IAgentPersist>(agent);
         if (persist)
         {
            LoadResult load_result;
            try
            {
               load_result = persist->Load(pStrLoad);
            }
            catch (WBFL::System::XStructuredLoad& e)
            {
               // Loaders that use the COM interfaces don't know where they are in the file. The reader is still at the unit with the problem.
               const auto& context = e.GetContext();
               if (std::none_of(context.begin(), context.end(), [](const auto& field) { return field.Name == _T("units"); }))
               {
                  for (const auto& field : WBFL::System::XStructuredLoad::GetLocation(pStrLoad)) e.AddContextField(field);
               }
               throw;
            }
            if (max_result < load_result)
               max_result = load_result;

            if ( load_result == LoadResult::Error)
               return load_result;
         }
         else
         {
            // agent previously saved data, but it no longer implements the IAgentPersist interface?
         }
      }
      else
      {
         // agent not found...
         // this could be because it is a 3rd party agent and it isn't installed
         // skip to the next "Agent" unit by loading the entire unit of data
         m_MissingAgentData.push_back(pStrLoad->GetUnit());
      }

      pStrLoad->EndUnit(); // end of "Agent" unit
   };

   pStrLoad->EndUnit(); // Broker

   return max_result;
}

void Broker::Save(WBFL::System::IStructuredSave* pStrSave)
{
   pStrSave->BeginUnit(_T("Broker"), 1.0);
   SaveAgentData(pStrSave, m_Agents.begin(), m_Agents.end());

   SaveAgentData(pStrSave, m_ExtensionAgents.begin(), m_ExtensionAgents.end());

   if (m_bSaveMissingAgentData)
   {
      for (const auto& data : m_MissingAgentData)
      {
         pStrSave->PutUnit(data.c_str());
      }
   }

   pStrSave->EndUnit(); // Broker
}

void Broker::SetSaveMissingAgentDataFlag(bool bSet)
{
   m_bSaveMissingAgentData = bSet;
}

bool Broker::GetSaveMissingAgentDataFlag()
{
   return m_bSaveMissingAgentData;
}

void Broker::AddMappedCLSID(LPCTSTR oldCLSID, LPCTSTR newCLSID)
{
   m_CLSIDMap.insert(std::make_pair(oldCLSID, newCLSID));
}

IndexType Broker::GetAgentCount()
{
   return (IndexType)m_Agents.size();
}

std::shared_ptr<Agent> Broker::GetAgent(IndexType idx)
{
   IndexType i = 0;
   auto iter = m_Agents.begin();
   auto end = m_Agents.end();
   for (; iter != end && i != idx; iter++, i++)
   {
   }

   return iter->second;
}

IndexType Broker::GetExtensionAgentCount()
{
   return (IndexType)m_ExtensionAgents.size();
}

std::shared_ptr<Agent> Broker::GetExtensionAgent(IndexType idx)
{
   IndexType i = 0;
   auto iter = m_ExtensionAgents.begin();
   auto end = m_ExtensionAgents.end();
   for (; iter != end && i != idx; iter++, i++)
   {
   }

   return iter->second;
}

Broker::LoadResult Broker::LoadOldFormat(WBFL::System::IStructuredLoad* strLoad)
{
   LoadResult result = LoadResult::Error;

   Agents::iterator i(m_Agents.begin());
   Agents::iterator i_end(m_Agents.end());
   for (; i != i_end; i++)
   {
      auto pAgent = (*i).second;
      auto pPersist = std::dynamic_pointer_cast<IAgentPersist>(pAgent);
      if (pPersist)
      {
         result = pPersist->Load(strLoad);
         // When we had the old data format there was only one agent
         // that persisted data. Now we have extension agents that can also 
         // implement the IAgentPersist interface and will get called if they are loaded.
         // Since this is an old format file, there is no way they will
         // have data in the file....
         //
         // Load from the first agent supporting IAgentPersist and break out of the loop
         break;
      }
   }

   return result;
}

void Broker::ClearAgents()
{
   m_ExtensionAgents.clear();
   m_Agents.clear();

   // Stale caches the agents handed to the deleter are deleted before the broker is done
   m_Deleter.Drain();
}

WBFL::System::DeferredDeleter& Broker::GetDeferredDeleter() noexcept
{
   return m_Deleter;
}

// Returns true if the broker has an agent with this CLSID. Agents are identified by it, so the broker has only one of each.
// The key has the priority too, and an agent has that only after it is created.
template <class A>
static bool HasAgent(const A& agents, const CLSID& clsid)
{
   return std::any_of(agents.begin(), agents.end(), [&clsid](const auto& item) { return ::IsEqualCLSID(item.first.second, clsid); });
}

std::pair<bool, AgentErrors> Broker::LoadAgents(const CATID& catid, Agents& agents, bool bRequired)
{
   CWinApp* pApp = AfxGetApp();

   PRECONDITION(!m_bAgentsInitialized); // agents can't be loaded once InitAgents has run

   std::vector<AgentError> errors;
   auto components = WBFL::EAF::ComponentManager::GetInstance().GetComponents(catid);
   for (auto& component : components)
   {
      LPOLESTR pszCLSID;
      ::StringFromCLSID(component.clsid, &pszCLSID);
      CString strState = pApp->GetProfileString(_T("Extensions"), CString(pszCLSID), _T("Enabled"));

      if (HasAgent(m_Agents, component.clsid) || HasAgent(m_ExtensionAgents, component.clsid))
      {
         LogDuplicateComponent(component); // not an error, the agent is there
      }
      else if (strState.CompareNoCase(_T("Enabled")) == 0)
      {
         auto agent = WBFL::EAF::ComponentManager::GetInstance().CreateComponent<Agent>(component);
         if (agent)
         {
            IndexType priority_index = 999;
            auto priority = std::dynamic_pointer_cast<IAgentPriority>(agent);
            if (priority)
               priority_index = priority->GetPriority();

            agents.insert(std::make_pair(Key(priority_index, component.clsid), agent));

            if (!agent->SetBroker(std::dynamic_pointer_cast<Broker>(shared_from_this())))
            {
               std::_tostringstream os;
               os << _T("Error setting broker on agent: ") << agent->GetName();
               WBFL::System::Logger::Error(os.str());
               errors.push_back({ component,os.str() });

               if (bRequired) return { false, errors };
            }

            if (!agent->RegisterInterfaces())
            {
               std::_tostringstream os;
               os << _T("Error registering interfaces: Agent ") << agent->GetName();
               WBFL::System::Logger::Error(os.str());
               errors.push_back({ component,os.str() });

               if (bRequired) return { false, errors };
            }
         }
         else
         {
            WBFL::System::Logger::Error(_T("Could not create agent"));
            errors.push_back({ component,_T("Broker::LoadAgents - Could not create agent") });

            if (bRequired) return { false, errors };
         }
      }
      else
      {
         std::_tostringstream os;
         os << _T("Skipping agent because it is disabled: ") << component.name << _T(" ") << (LPCTSTR)CString(pszCLSID);
         WBFL::System::Logger::Debug(os.str());
      }
   }

   return { true,errors };
}

std::pair<bool, AgentError> Broker::LoadAgent(const CLSID& clsid, Agents& agents, bool bRequired)
{
   CWinApp* pApp = AfxGetApp();

   PRECONDITION(!m_bAgentsInitialized); // agents can't be loaded once InitAgents has run

   if (HasAgent(m_Agents, clsid) || HasAgent(m_ExtensionAgents, clsid))
   {
      LogDuplicateComponent(WBFL::EAF::ComponentManager::GetInstance().GetComponent(clsid));
      return { true,{ComponentInfo(),_T("")} }; // the agent is there
   }

   LPOLESTR pszCLSID;
   ::StringFromCLSID(clsid, &pszCLSID);
   CString strState = pApp->GetProfileString(_T("Extensions"), CString(pszCLSID), _T("Enabled"));

   if (strState.CompareNoCase(_T("Enabled")) == 0)
   {
      auto agent = WBFL::EAF::ComponentManager::GetInstance().CreateComponent<Agent>(clsid);
      if (agent)
      {
         IndexType priority_index = 999;
         auto priority = std::dynamic_pointer_cast<IAgentPriority>(agent);
         if (priority)
            priority_index = priority->GetPriority();

         const auto& component = WBFL::EAF::ComponentManager::GetInstance().GetComponent(clsid);
         agents.insert(std::make_pair(Key(priority_index, clsid), agent));

         if (!agent->SetBroker(std::dynamic_pointer_cast<Broker>(shared_from_this())) && bRequired)
         {
            std::_tostringstream os;
            os << _T("Error setting broker on agent: ") << agent->GetName();
            WBFL::System::Logger::Error(os.str());
            return { false, { component, os.str()} };
         }

         if (!agent->RegisterInterfaces() && bRequired)
         {
            std::_tostringstream os;
            os << _T("Error registering interfaces: Agent ") << agent->GetName();
            WBFL::System::Logger::Error(os.str());
            return { false, { component,os.str()} };
         }
      }
      else
      {
         WBFL::System::Logger::Error(_T("Could not create agent"));
         return { false,{ComponentInfo(),_T("Broker::LoadAgent - Could not create agent")} };
      }
   }
   else
   {
      std::_tostringstream os;
      os << _T("Skipping agent because it is disabled: ") << (LPCTSTR)CString(pszCLSID);
      WBFL::System::Logger::Debug(os.str());
   }

   return { true,{ComponentInfo(),_T("")} };
}

std::pair<bool, AgentError> Broker::AddAgent(std::shared_ptr<Agent> agent, Agents& agents)
{
   PRECONDITION(!m_bAgentsInitialized); // agents can't be loaded once InitAgents has run

   ComponentInfo component;
   component.name = agent->GetName();
   component.clsid = agent->GetCLSID();

   if (HasAgent(m_Agents, component.clsid) || HasAgent(m_ExtensionAgents, component.clsid))
   {
      LogDuplicateComponent(component);
      return { true, {component,_T("")} }; // the agent that was added first is used
   }

   if (!agent->SetBroker(std::dynamic_pointer_cast<Broker>(shared_from_this())))
   {
      std::_tostringstream os;
      os << _T("Error setting broker on agent: ") << agent->GetName();
      WBFL::System::Logger::Error(os.str());
      return { false,{component,os.str()}};
   }

   if (!agent->RegisterInterfaces())
   {
      std::_tostringstream os;
      os << _T("Error registering interfaces: Agent ") << agent->GetName();
      WBFL::System::Logger::Error(os.str());
      return { false,{component,os.str()}};
   }

   IndexType priority_index = 999;
   auto priority = std::dynamic_pointer_cast<IAgentPriority>(agent);
   if (priority)
      priority_index = priority->GetPriority();

   agents.insert(std::make_pair(Key(priority_index, agent->GetCLSID()), agent));

   return { true, {component,_T("")} };
}

bool Broker::InitAgents(Agents::iterator begin, Agents::iterator end)
{
   PRECONDITION(!m_bAgentsInitialized); // agents can't be loaded once InitAgents has run

   while (begin != end)
   {
      auto agent = (*begin).second;
      if (!agent->Init())
      {
         ASSERT(false);
         return false;
      }
      begin++;
   }

   m_bAgentsInitialized = true;
   return true;
}

void Broker::SaveAgentData(WBFL::System::IStructuredSave* pStrSave, Agents::iterator begin, Agents::iterator end)
{
   while (begin != end)
   {
      auto [key, agent](*begin);
      auto persist = std::dynamic_pointer_cast<IAgentPersist>(agent);
      if (persist)
      {
         // create a unit around each agent's data
         pStrSave->BeginUnit(_T("Agent"), 1.0);

         // capture the class id of the agent
         pStrSave->Property(_T("CLSID"), EAFStringFromCLSID(key.second).c_str());

         persist->Save(pStrSave); // agent to save its own data. Throws if it can't

         pStrSave->EndUnit(); // end of "Agent" unit
      }

      begin++;
   }
}

std::shared_ptr<Agent> Broker::FindAgent(const CLSID& clsid)
{
   for (auto& [key, agent] : m_Agents)
   {
      if (key.second == clsid)
      {
         return agent;
      }
   }

   for (auto& [key, agent] : m_ExtensionAgents)
   {
      if (key.second == clsid)
      {
         return agent;
      }
   }

   return nullptr;
}

std::_tstring Broker::TranslateCLSID(LPCTSTR strCLSID)
{
   auto found = m_CLSIDMap.find(strCLSID);
   if (found == m_CLSIDMap.end())
      return strCLSID;

   return found->second;
}


#if defined _DEBUG
void Broker::ListInterfaceUsage()
{
   WBFL_LOG(_T("EAF.Broker"), Debug, _T("Most frequently used interfaces"));
   for(auto& item : m_MostFrequentlyUsed)
   {
      OLECHAR szGUID[39];
      ::StringFromGUID2(item.iid, szGUID, 39);
      WBFL_LOG(_T("EAF.Broker"), Debug, _T("{}: IID = {} Usage Count = {}"), item.agent->GetName(), (LPCTSTR)CString(szGUID), *item.usage_count);

   }

   
   WBFL_LOG(_T("EAF.Broker"), Debug, _T("Total interface usage count"));

   // fill up a temporary vector so we can sort and report by CLSID
   std::vector<InterfaceItem> interfaces;
   for(auto& item : m_Interfaces)
   {
      interfaces.push_back(item);
   }

   std::sort(interfaces.begin(), interfaces.end(), [](const auto& a, const auto& b) {return a.agent->GetCLSID() < b.agent->GetCLSID(); });

   IndexType count = 0;
   for(auto& item : interfaces)
   {
      OLECHAR szGUID[39];
      ::StringFromGUID2(item.iid, szGUID, 39);

      WBFL_LOG(_T("EAF.Broker"), Debug, _T("{} IID = {} Usage Count = {}"), item.agent->GetName(), (LPCTSTR)CString(szGUID), *item.usage_count);

      count += (*item.usage_count);
   }
   WBFL_LOG(_T("EAF.Broker"), Debug, _T("Total count = {}"), count);
}
#endif // _DEBUG
