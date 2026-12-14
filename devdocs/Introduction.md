# Washington Bridge Foundation Libraries (WBFL) {#WBFL_Introduction}

The Washington Bridge Foundation Libraries (WBFL) provide a foundation upon which to build bridge engineering software.

These pages are the introduction to the WBFL and the information that applies to all of its libraries. Each library has its own documentation, linked below; a library without a link has no developer documentation yet.

## General information

\subpage WBFL_Implementor_Notes covers the conventions every library follows: error handling, naming lookups (Find and Get), logging, unit testing, and the C++ idioms used throughout.

## Engineering Services Layer
The Engineering Services Layer (ESL) provides libraries for building engineering applications.
* \ref WBFL_CoordGeom "CoordGeom" - Coordinate geometry modeling
* \ref WBFL_EngTools "EngTools" - Engineering tools such as Mohr's circle and biaxial strain plane modeling
* \ref WBFL_FEA2D "FEA2D" - 2D, plane frame, finite element analysis
* GenericBridge - Generic bridge modeling
* GenericBridgeTools - Tools for manipulating and extracting data from a generic bridge model
* \ref WBFL_GeomModel "GeomModel" - Modeling of geometric shapes such as girder cross sections
* LBAM - Longitudinal Bridge Analysis Model, high level modeling of plane frame bridges for dead and live load analysis
* Loading - Bridge load modeling and management
* \ref WBFL_LRFD "LRFD" - Support procedures for the AASHTO LRFD Bridge Design Specifications
* \ref WBFL_Materials "Materials" - Modeling of engineering materials such as concrete and steel
* \ref WBFL_Math "Math" - Math routines including equation modeling, root finding, and numerical integration
* \ref WBFL_RCSection "RCSection" - Nominal flexural capacity calculations for reinforced concrete elements (uniaxial and biaxial analysis)
* \ref WBFL_RoarkBeams "Roark" - Closed form beam equations for moment, shear, and deflection based on Roark's Formulas for Stress and Strain
* \ref WBFL_Stability "Stability" - Stability analysis of precast concrete girders

## Application Services Layer
The Application Services Layer (ASL) provides libraries for building applications.
* \ref WBFL_DManip "DManip" - Direct manipulation framework for graphical user interfaces
* \ref WBFL_EAF "EAF" - Engineering Application Framework: data persistence, reporting, graphing, plug-ins, extensions, the Agent/Broker architecture, and more
* \ref WBFL_Graphing "Graphing" - Graphing and plotting, and the graph manager
* LibraryFw - A general library system
* MfcTools - Extensions to the Microsoft Foundation Class (MFC) library
* \ref WBFL_Reporter "Reporter" - Report content definition
* \ref WBFL_Reporting "ReportManager" - Report management
* \ref WBFL_System "System" - Common services such as object persistence, string manipulation, debugging and diagnostics
* \ref WBFL_Units "Units" - Definition of units of measure
* \ref WBFL_Types "WBFLTypes" - System independent data type definitions

## COM Libraries
These COM libraries remain because other code still depends on them. New code uses the native libraries above: CoordGeom instead of COGO, GeomModel instead of Geometry, RCSection instead of RCCapacity, Units instead of UnitServer, and the C++ standard library instead of WBFLTools' containers. Each COM library is removed once nothing depends on it.
* \ref WBFL_COGO "COGO" - Coordinate geometry modeling
* \ref WBFL_Geometry "Geometry" - Geometric primitives such as points, lines, and shapes
* \ref WBFL_RCCapacity "RCCapacity" - Nominal flexural capacity calculations for reinforced concrete elements (uniaxial and biaxial analysis)
* \ref WBFL_UnitServer "UnitServer" - Management of a system of units (SI/US) and indirect display units
* \ref WBFL_Tools "WBFLTools" - Miscellaneous tools such as object persistence, progress monitors, and generic containers

## Getting Started

These instructions will get you a copy of the project up and running on your local machine for development and testing purposes.

### Prerequisites

You will need to download and install the following projects before you can build the WBFL
* [Boost libraries](http://www.boost.org)
* [Code Synthesis XSD 3.3](https://codesynthesis.com/products/xsd/)

Define BOOSTDIR and XSDDIR environment variables for the location where the boost and code synthesis libraries are installed.

Clone the repository into **drive letter**:/ARP/ and create an environment variable ARPDIR to this folder.

#### Objective Grid
WBFL forms the basis of the BridgeLink application suite. If your intent is to build the BridgeLink suite, you will need the Stingray ObjectiveGrid library from Preforce software. If you do not have ObjectiveGrid,
you can still build the BridgeLink suite by following these steps:

1. Open WBFL/Include/WBFLGrid.h and uncomment the `#define _NOGRID macro`
2. Create a C:/Program Files/Preforce/Stingray Stuido 2021.1/Src folder
3. Copy the dummy props file WBFL/SS-X64-PropSheet16.props into that folder.

This will permit you to build the code. The substitute grid code does not simulate grid functionality. Dialogs and windows that use ObjectiveGrid are likely to crash the application when using the substitute code.

The no-grid option is not well maintained. If you find that some methods are missing, please stub them out and submit a pull request.

### Building the documentation

Run `BuildDocumentation.bat` in the WBFL folder. It builds these pages and every library's documentation, each into its `devdocs/API/html` folder. Doxygen must be on the PATH. The documentation isn't part of the WBFL solution build.

Each project's `Doxyfile.dox` holds only its own settings (name, inputs, tag file, the projects it links to); the settings they share are in `WBFL/devdocs/Doxygen`. A library links to another through the other's tag file, so a library that starts using another library adds that library's tag file to its `TAGFILES`.

## Authors
This project is jointly developed by the Washington State and Texas Departments of Transportation

* **Richard Brice, PE** - [WSDOT](https://github.com/RickBrice)
* **Richard Pickings, PE** - [BridgeSight Inc](http://www.bridgesight.com) for TxDOT

## License

This project is licensed under the [Alternate Route Library Open Source License](http://www.wsdot.wa.gov/eesc/bridge/alternateroute/arlosl.htm)
