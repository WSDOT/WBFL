///////////////////////////////////////////////////////////////////////
// Graphing - Line graph plotting and graph definition management library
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

// GraphManager.h: interface for the CGraphManager class.
//
//////////////////////////////////////////////////////////////////////

#pragma once

#include <Graphing/GraphingExp.h>
#include <Graphing/GraphBuilder.h>

#include <map>
#include <vector>

#include <memory>

namespace WBFL
{
   namespace Graphing
   {
      /// Class to manage graph builders for an application
      class GRAPHINGCLASS GraphManager
      {
      public:
         GraphManager(bool bSortByName = true);
	      virtual ~GraphManager() = default;

         GraphManager(const GraphManager&) = delete; // no reason not to have these, just didn't have a real need to spend the time to write them
         GraphManager operator=(GraphManager&) = delete;

         /// Causes the list of graphs names to be sorted
         void SortByName(bool bSort);

         /// Returns true if graph names are sorted
         bool SortByName() const;

         /// Adds a graph builder to the manager. Makes a clone of the graph builder.
         /// Returns false if there is already a graph builder with this name. Nothing is added then.
         [[nodiscard]] bool AddGraphBuilder(const GraphBuilder& graphBuilder);

         /// Adds a graph builder to the manager.
         /// Returns false if there is already a graph builder with this name. pGraphBuilder is unchanged then.
         [[nodiscard]] bool AddGraphBuilder(std::unique_ptr<GraphBuilder>&& pGraphBuilder);

         /// Returns the number of builders
         IndexType GetGraphBuilderCount() const;

         /// Returns a graph builder by index. The index must be less than GetGraphBuilderCount() (precondition).
         GraphBuilder& GetGraphBuilder(IndexType index);

         /// Returns a graph builder by name. A graph builder with this name must exist (precondition).
         GraphBuilder& GetGraphBuilder(LPCTSTR strGraphName);

         /// Returns a graph builder by name. A graph builder with this name must exist (precondition).
         GraphBuilder& GetGraphBuilder(const std::_tstring& strGraphName);

         /// Removes a graph builder by index. The index must be less than GetGraphBuilderCount() (precondition).
         std::unique_ptr<GraphBuilder> RemoveGraphBuilder(IndexType index);

         /// Removes a graph builder by name. Returns nullptr if there is no graph builder with this name.
         std::unique_ptr<GraphBuilder> RemoveGraphBuilder(LPCTSTR strGraphName);

         /// Removes a graph builder by name. Returns nullptr if there is no graph builder with this name.
         std::unique_ptr<GraphBuilder> RemoveGraphBuilder(const std::_tstring& strGraphName);

         /// Clears all graph builders
         virtual void ClearAll();

         /// Returns a list of graph builder names
         std::vector<std::_tstring> GetGraphNames() const;

         /// Gets a bitmap that represents the graph. A graph builder with this name must exist (precondition).
         const CBitmap* GetMenuBitmap(LPCTSTR strGraphName);

         /// Gets a bitmap that represents the graph. A graph builder with this name must exist (precondition).
         const CBitmap* GetMenuBitmap(const std::_tstring& strGraphName);

      private:
         std::vector<std::unique_ptr<GraphBuilder>> m_GraphBuilders;
         bool m_bSort{true};
   
         void Sort();
      };
   }; // Graphing
}; // WBFL
