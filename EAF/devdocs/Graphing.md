Graphing {#WBFL_EAF_Graphing}
================================
An Agent integrates with the graphing system via `WBFL::EAF::IAgentGraphingIntegration`,
registering and unregistering in `IntegrateWithGraphing`.

`IEAFGraphManager::AddGraphBuilder` (`Include\EAF\EAFGraphManager.h`) registers a new
`WBFL::Graphing::GraphBuilder`-derived graph, by value or by taking ownership of a `unique_ptr`:
~~~
GET_IFACE(IEAFGraphManager, pGraphMgr);
bool bAdded = pGraphMgr->AddGraphBuilder(std::make_unique<CMyGraphBuilder>());
~~~
The name of a graph is its identity. `AddGraphBuilder` returns `false` if there is already a graph with this name, for example from
another extension. Nothing is added then, and you still have the builder. Give it another name and add it again:
~~~
if (!pGraphMgr->AddGraphBuilder(std::move(pBuilder)))
{
   pBuilder->SetName(_T("My Graph (My Extension)"));
   VERIFY(pGraphMgr->AddGraphBuilder(std::move(pBuilder)));
}
~~~

`RemoveGraphBuilder` unregisters a graph by name and hands ownership back to the caller.
