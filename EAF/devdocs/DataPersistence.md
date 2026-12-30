Data Persistence {#WBFL_EAF_DataPersistence}
================================================
EAF reads and writes documents with the native structured-storage classes in the WBFL System
library: `WBFL::System::StructuredLoadXml`/`StructuredSaveXml` on a `WBFL::System::FileStream`. Every
persistence interface in EAF takes the native `WBFL::System::IStructuredLoad`/`IStructuredSave`. EAF
doesn't use WBFLTools' COM structured storage; code that still does gets a COM view of the native
object from WBFLTools (see "Code that still persists through COM" below).

## How a document is opened and saved
`CEAFDocument::OpenTheDocument` opens the file and then calls, in order:
1. `OpenDocumentRootNode` - reads the root unit (its name is `GetRootNodeName()`, by default the
   application name without spaces). It throws if the unit isn't there, or if its version is newer
   than `GetRootNodeVersion()`.
2. `LoadTheDocument` - the document's own data. `CEAFBrokerDocument` implements it by calling
   `Broker::Load`, which gives every agent its data (below).
3. `DocPluginManager::LoadPluginData` - the document plug-ins' data, if the document type supports
   plug-ins (`GetDocumentPluginCATID()` isn't `CLSID_NULL`).
4. `CloseDocumentRootNode`.

`SaveTheDocument` makes the same four calls with the save versions (`WriteTheDocument`,
`SavePluginData`). A document class that isn't a broker document overrides `LoadTheDocument` and
`WriteTheDocument`:
~~~
virtual bool WriteTheDocument(WBFL::System::IStructuredSave* pStrSave);
virtual WBFL::EAF::Broker::LoadResult LoadTheDocument(WBFL::System::IStructuredLoad* pStrLoad);
~~~

## Load results
Loading returns a `WBFL::EAF::Broker::LoadResult`:
- `Error` - the data couldn't be loaded. The document doesn't open.
- `Success` - the data was loaded.
- `Modified` - the data was loaded, but it was changed while loading (for example, it was updated
  from an older format). The document opens marked as modified, so the user is asked to save it.

`Broker::Load` returns the "largest" result of its agents (`Modified` beats `Success`) and stops at the
first agent that returns `Error`. A file with no data for any loaded agent - an empty `Broker` unit, or
data only for agents that aren't installed - loads with `Success`.

## Reporting errors
When a document can't be opened or saved, EAF calls `HandleOpenDocumentError` or
`HandleSaveDocumentError` with a `CEAFDocument::PersistenceError` (`FileNotFound`, `CantOpen`,
`InvalidFormat`, `BadVersion`, `BadWrite`, `AlreadyReported`, `Unknown`). The default handlers show a
message; a document class overrides them to show its own.

`LoadTheDocument` returning `Error` and `WriteTheDocument` returning `false` are reported as
`Unknown`. To report a specific error, throw the native exception with a reason; EAF catches it and
maps it with `CEAFDocument::GetPersistenceError`:

| Thrown | Reported as |
|---|---|
| `XStructuredLoad` `InvalidFileFormat` or `EndOfFile` | `InvalidFormat` |
| `XStructuredLoad` `BadVersion` | `BadVersion` |
| `XStructuredSave` `BadWrite` | `BadWrite` |
| `XStructuredLoad` `UserDefined` | `AlreadyReported` |
| any other reason | `Unknown` |

Use `UserDefined` when your code has already shown the user a message: the handlers show nothing more
for `AlreadyReported`.
~~~
WBFL::EAF::Broker::LoadResult CMyDoc::LoadTheDocument(WBFL::System::IStructuredLoad* pStrLoad)
{
   if (!pStrLoad->BeginUnit(_T("MyDocument")))
      throw WBFL::System::XStructuredLoad(WBFL::System::XStructuredLoad::InvalidFileFormat, _T(__FILE__), __LINE__);
   ...
}
~~~

## Agent data
An Agent persists its own data into the project file by implementing `WBFL::EAF::IAgentPersist`
(`Include\EAF\Agent.h`):
~~~
class EAFCLASS IAgentPersist
{
public:
   virtual WBFL::EAF::Broker::LoadResult Load(WBFL::System::IStructuredLoad* pStrLoad) = 0;
   virtual void Save(WBFL::System::IStructuredSave* pStrSave) = 0;
};
~~~
`Save` returns nothing. If your data can't be saved, throw, for example `WBFL::System::XStructuredSave`: nothing is saved then, and
the user's file stays as it was. The functions of `IStructuredSave` throw by themselves if they can't write.

`IStructuredLoad`/`IStructuredSave` (`Include\System\IStructuredLoad.h`/`IStructuredSave.h`) are the
native, typed structured-storage interfaces. Reading and writing a property is a direct,
type-overloaded call:
~~~
WBFL::EAF::Broker::LoadResult CMyAgent::Load(WBFL::System::IStructuredLoad* pStrLoad)
{
   if (!pStrLoad->BeginUnit(_T("MyAgentData")))
      return WBFL::EAF::Broker::LoadResult::Error;

   std::_tstring answer;
   if (!pStrLoad->Property(_T("Answer"), &answer))
      return WBFL::EAF::Broker::LoadResult::Error;
   m_Answer = answer.c_str();

   if (!pStrLoad->EndUnit())
      return WBFL::EAF::Broker::LoadResult::Error;

   return WBFL::EAF::Broker::LoadResult::Success;
}

void CMyAgent::Save(WBFL::System::IStructuredSave* pStrSave)
{
   pStrSave->BeginUnit(_T("MyAgentData"), 1.0);
   pStrSave->Property(_T("Answer"), m_Answer);
   pStrSave->EndUnit();
}
~~~
`Property` has overloads for `LPCTSTR`/`std::_tstring`, `Float64`, the signed/unsigned integer
widths, `LONG`/`ULONG`, and `bool`. `BeginUnit`/`EndUnit` nest arbitrarily; `GetVersion` (plus
`GetParentVersion`/`GetParentUnit`/`GetTopVersion`) let a reader branch on the version a unit was
written with, the same version-gating pattern described in general terms in
`WBFLTools\devdocs\StructuredStorage.md`. A real example of this in practice: a beam-factory-style
component persists its dimension set as a named, versioned sub-unit inside its parent library entry,
and only wraps the dimensions in that sub-unit at all once the *parent's* schema version reaches the
value where that sub-unit was introduced - schema evolution gated on the containing object's version,
not just the sub-unit's own.

**Where persistence code actually lives.** `IAgentPersist` on the agent itself is one legitimate
place to put persistence logic (see `PGSuper\ExtensionAgentExample\ExampleExtensionAgent.cpp` for a
small, self-contained example), but real-world extensions just as often push project-specific
persistence down into their own value classes' own `Load`/`Save` methods instead, called from
wherever the agent (or another value class) already holds the same `IStructuredLoad`/
`IStructuredSave` pointer - there's no requirement that all of an agent's persisted data flow through
its own `IAgentPersist::Load`/`Save` bodies directly.

## Raw-unit passthrough
`IStructuredLoad::GetUnit()` returns the current unit as a raw XML string, verbatim, without needing
to understand its schema; `IStructuredSave::PutUnit(xml)` writes such a string back out unchanged.
This is what makes the following guarantee work, and it's worth understanding even though ordinary
`IAgentPersist` implementations never call `GetUnit`/`PutUnit` themselves:

`WBFL::EAF::Broker::Save` (`WBFL\EAF\Broker.cpp`) wraps every agent's data in its own `"Agent"` unit,
tagged with that agent's CLSID:
~~~
pStrSave->BeginUnit(_T("Agent"), 1.0);
pStrSave->Property(_T("CLSID"), strCLSID);
persist->Save(pStrSave); // the agent's own IAgentPersist::Save
pStrSave->EndUnit();
~~~
On load, `Broker::Load` reads the CLSID out of each `"Agent"` unit and looks for a currently-loaded
agent implementing `IAgentPersist` with that CLSID. If one isn't found - because, for example, a
third party's extension agent DLL isn't installed on this machine - the unit isn't discarded: the
Broker calls `GetUnit()` to capture the whole thing verbatim and holds onto it. The next time the
project is saved, every such captured unit is written back out unchanged via `PutUnit`. This is what
lets a project file round-trip losslessly through an installation that doesn't have a given extension
agent's DLL at all - the data is preserved exactly, ready to be picked up correctly whenever that
agent is available again.

The same applies to document plug-ins (below). `Broker::SetSaveMissingAgentDataFlag(false)` and
`DocPluginManager::SetSaveMissingPluginDataFlag(FALSE)` turn it off, so the kept data is dropped on
the next save.

## Plug-in data
A document plug-in persists its data by implementing `WBFL::EAF::IPluginPersist`
(`Include\EAF\EAFPluginPersist.h`):
~~~
class IPluginPersist
{
public:
   virtual void Save(WBFL::System::IStructuredSave* pStrSave) = 0;
   virtual void Load(WBFL::System::IStructuredLoad* pStrLoad) = 0;
};
~~~
`DocPluginManager` writes a `"Plugins"` unit holding one `"Plugin"` unit per plug-in, tagged with the
plug-in's CLSID, just as the Broker does for agents. A file without a `"Plugins"` unit loads normally.
A plug-in that can't save or load its data throws (`XStructuredSave`, or `THROW_LOAD(InvalidFileFormat, pStrLoad)`). This stops
the save or load, and the document tells the user why. Data for a
plug-in that isn't installed is kept and saved again, as for agents, even when no plug-in is loaded
at all.

## Code that still persists through COM
Some applications' data classes still persist through WBFLTools' COM `IStructuredLoad`/
`IStructuredSave`. They get a COM object that reads or writes through EAF's native object from the
WBFLTools persistence shim, `WBFL::Tools::WrapAsCom` (`Include\WBFLTools\StructuredStorageShim.h`),
and turn their HRESULTs into the exceptions above with `WBFL::Tools::ThrowIfLoadFailed`/
`ThrowIfSaveFailed`. See the WBFLTools devdocs' Structured Storage page. EAF itself never uses the shim.
