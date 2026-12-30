///////////////////////////////////////////////////////////////////////
// GraphManagerAgent - Provides Graph manager as an Agent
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

#include <Graphing/GraphBuilder.h>

// {FBA71046-0C05-4946-83DD-4C71A973C18D}
DEFINE_GUID(IID_IEAFGraphManager,
0xfba71046, 0xc05, 0x4946, 0x83, 0xdd, 0x4c, 0x71, 0xa9, 0x73, 0xc1, 0x8d);
/// @brief Registry of the application's graphs. An extension agent uses this to add its own graphs
/// to the Graphs menu/view.
class IEAFGraphManager
{
public:
   /// @brief Controls whether registered graphs are listed alphabetically (true) or in registration order (false)
   virtual void SortByName(bool bSort) = 0;

   /// @brief Adds a new graph, copying pRptBuilder. The name of a graph is its identity.
   /// @return false if there is already a graph with this name. Nothing is added then. Choose another name and add it again.
   [[nodiscard]] virtual bool AddGraphBuilder(const WBFL::Graphing::GraphBuilder& pRptBuilder) = 0;
   /// @brief Adds a new graph, taking ownership of pGraphBuilder. 
   /// @return false if there is already a graph with this name. pGraphBuilder is unchanged then: give it another name (SetName) and add it again.
   [[nodiscard]] virtual bool AddGraphBuilder(std::unique_ptr<WBFL::Graphing::GraphBuilder>&& pGraphBuilder) = 0;

   /// @brief Number of registered graphs
   virtual IndexType GetGraphBuilderCount() const = 0;

   /// @brief Looks up a registered graph by index. The index must be less than GetGraphBuilderCount() (precondition).
   virtual WBFL::Graphing::GraphBuilder& GetGraphBuilder(IndexType index) = 0;
   /// @brief Looks up a registered graph by name - including graphs registered by other agents/extension agents.
   /// A graph with this name must be registered (precondition).
   virtual WBFL::Graphing::GraphBuilder& GetGraphBuilder(LPCTSTR strGraphName) = 0;
   /// @copydoc IEAFGraphManager::GetGraphBuilder(LPCTSTR)
   virtual WBFL::Graphing::GraphBuilder& GetGraphBuilder(const std::_tstring& strGraphName) = 0;

   /// @brief Unregisters and returns a graph by name. Returns nullptr if no graph with this name is registered.
   virtual std::unique_ptr<WBFL::Graphing::GraphBuilder> RemoveGraphBuilder(LPCTSTR strGraphName) = 0;
   /// @copydoc IEAFGraphManager::RemoveGraphBuilder(LPCTSTR)
   virtual std::unique_ptr<WBFL::Graphing::GraphBuilder> RemoveGraphBuilder(const std::_tstring& strGraphName) = 0;

   /// @brief Names of all registered graphs
   virtual std::vector<std::_tstring> GetGraphNames() const = 0;
   /// @brief The menu bitmap of a registered graph. A graph with this name must be registered (precondition).
   virtual const CBitmap* GetMenuBitmap(LPCTSTR strGraphName) = 0;
   /// @copydoc IEAFGraphManager::GetMenuBitmap(LPCTSTR)
   virtual const CBitmap* GetMenuBitmap(const std::_tstring& strGraphName) = 0;
};
