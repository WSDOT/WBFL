Component Object Model {#WBFL_EAF_COM}
======================
The EAF provides a component object model similar to Microsoft COM. For many years the Microsoft COM API was used in this library. However, elevated privileges were required for developers to register components with Component Categories. The WSDOT Information Technology Division determined this to be an unacceptable security vulnerability. For this reason, an equivalent replacement was developed.

## EAF is not COM
Despite the similarity, EAF's components aren't Microsoft COM objects. Agents and plug-ins are
ordinary C++ classes in DLLs that EAF loads itself (see below); nothing is registered with Windows,
and nothing goes through `CoCreateInstance`. CLSIDs, CATIDs and interface IDs are used only as keys:
to name a component in a manifest, to tag its data in a file, or to look up an interface in the
Broker.

The rule for EAF is:
- **EAF defines no COM objects.** Its interfaces are plain C++ classes with no `IUnknown`; where an
  interface has an IID, it is only the interface's key in the Broker. Objects are shared with `std::shared_ptr` and narrowed with `std::dynamic_pointer_cast` (see, for
  example, @ref WBFL_EAF_ViewControllers).
- **EAF uses no WBFL COM library.** Documents are read and written with the native structured storage
  (@ref WBFL_EAF_DataPersistence), not WBFLTools; the display-unit helpers are in UnitServer, not EAF.
  EAF doesn't use ATL.
- **EAF may use COM published by others**: Windows (`OleInitialize`, the shell, GUID formatting), the
  IE WebBrowser control and Microsoft Edge WebView2, including the host callback interfaces those
  require, such as `IDocHostUIHandler` for the browser control. These have no CLSID of EAF's own,
  can't be created by anyone else and aren't visible to EAF's clients.

Applications built on EAF may still use WBFL's COM libraries themselves.

## Component registration
ComponentObject creation information is registered with the ComponentManager which serves as both a registry of Component Category information and Component Object information.

## Initializing the Component Manager
The EAF framework loads manifest files into the ComponentManager, which in turn defines the component registration information. The ComponentManager loads each DLL implementing a ComponentModule, as defined in the manifest file. When the DLL loads, the ComponentModule is initialized with its Object Entry Map. The Object Entry Map defines a mapping between a CLSID and a C++ class type. 

## Instantiating Component Objects
The ComponentManager serves as a centralized object factory. When your application needs to create an instance of a ComponentObject, it calls one of the ComponentManager::CreateComponent methods. The ComponentManager finds the DLL that implements the component and calls its "create_class_object" method. The create_class_object method is implemented on the ComponentModuleMgr class and is automatically
part of your DLL when linking to the WBFLEAF.lib library. There are rare instances when the "create_class_object" method isn't available. In those cases, a DLL can implement the alternative EAFGetClassObject method.

## Component Categories
Some objects, like the Agents, can be registered with a Component Category. When the Broker object loads all of the agents for an application, it is provided a Category Identifier (CATID), and it creates instances of all objects registered as being a member of that category.

## Manifest File Recommendations

### Creating a manifest file
The recommended method of creating a manifest file is programmatically. Initialize the ComponentManager with component records and use the ComponentManager::Save function. Manifest files should be named `<Type>.Manifest.<Application>` where Type is the type of manifest (such as Application, Extensions, Plugins) and Application is the name of the application (such as BridgeLink, PGSuper, BEToolbox). Manifest entries should specify either the DLL name, without path, or the fully qualified path to the DLL. Relative paths should not be used.

### Search path for manifest files and DLLs
At start-up, CEAFApp::InitInstance calls CEAFApp::LoadManifest for `Manifest.<Application>`, where the application name is GetManifestApplicationName() (by default the CWinApp m_pszAppName). LoadManifest looks in each search directory for every file whose name ends with that text and loads it with ComponentManager::Load, which loads one manifest file (a relative file name is taken from the application's folder). The search directories (CEAFApp::GetSearchDirectories) start with the application's folder (folder of the EXE), followed by the directories defined on the application search path.

The application search path is defined as an environment variable named `<APPLICATION>_PATH`, where `<APPLICATION>` is the name of the application taken from the m_pszAppName variable on the CWinApp derived class, in upper case. This environment variable contains one or more semicolon-separated paths.

## Examples
The best examples are the Agents and Beams in the PGSuper project.