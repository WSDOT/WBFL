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

#pragma once

#include <Lrfd\LrfdExp.h>
#include <memory>

#pragma warning(push)
#pragma warning(disable:4251) // std members of exported classes; WBFL and its clients share the C++ run time DLL

namespace WBFL
{
   namespace LRFD
   {
      struct SpecificationSettings;

      /// @brief The specifications that a project uses: the edition and units of the LRFD Bridge Design Specifications (BDS) and the edition
      /// of the Manual for Bridge Evaluation (MBE).
      ///
      /// Each open project has one of these objects, usually as a member of the agent with the project's input. BDSManager and MBEManager get
      /// and set the editions of the current project. That is the last one that was opened or made current, on every thread.
      /// When the object is destroyed, the project before it is the current one again. So a project never gets the editions of another one.
      ///
      /// Without a project, BDSManager and MBEManager have settings that belong to the program. All of the settings begin with the latest
      /// editions and US units.
      ///
      /// Results of two projects can't be computed at the same time on different threads.
      class LRFDCLASS SpecificationContext
      {
      public:
         /// @brief Creates the settings of a project, with the latest editions and US units, and makes them the current ones
         SpecificationContext();

         SpecificationContext(const SpecificationContext&) = delete;

         ~SpecificationContext();

         SpecificationContext& operator=(const SpecificationContext&) = delete;

         /// @brief Makes these settings the current ones, for programs that go back and forth between open projects
         void MakeCurrent();

      private:
         std::shared_ptr<SpecificationSettings> m_pSettings;
      };
   };
};

#pragma warning(pop)
