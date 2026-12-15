///////////////////////////////////////////////////////////////////////
// System - WBFL low level system services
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

#include <System\SysExp.h>
#include <functional>
#include <memory>
#include <string>
#include <vector>

struct IStream;

#pragma warning(push)
#pragma warning(disable:4251) // std members of exported classes are private

namespace WBFL
{
   namespace System
   {
      /// Releases a COM stream; used by StreamPtr
      struct SYSCLASS StreamReleaser
      {
         void operator()(IStream* pStream) const;
      };

      /// An owned IStream
      using StreamPtr = std::unique_ptr<IStream, StreamReleaser>;

      /// Returns a memory stream holding bytes, positioned at the start
      SYSFUNC StreamPtr CreateMemoryStream(const std::string& bytes);

      /// Returns everything in a stream, from its start
      SYSFUNC std::string ReadAllBytes(IStream* pStream);

      /// Seeded mutation generator for file-loading robustness tests.
      ///
      /// Given a valid XML file (as written by StructuredSaveXml), it makes damaged copies: an element deleted,
      /// duplicated, moved, renamed or emptied; a value replaced by text, an empty string, a negative, zero or a huge
      /// number; a version made bad; an unknown element added; the file truncated; a wrong byte-order mark or a byte
      /// that isn't UTF-8. The same (seed, index) always makes the same mutation, so a failure can be reproduced.
      class SYSCLASS XmlMutator
      {
      public:
         struct Mutation
         {
            std::string Description; ///< What was changed, with the seed and index
            std::string Xml;         ///< The damaged file
         };

         /// xml is the valid file, as bytes (UTF-8)
         explicit XmlMutator(std::string xml);
         ~XmlMutator();
         XmlMutator(const XmlMutator&) = delete;
         XmlMutator& operator=(const XmlMutator&) = delete;

         /// The number of elements found in the file
         std::size_t GetElementCount() const;

         /// Returns mutation number index for seed
         Mutation Mutate(Uint32 seed, Uint32 index) const;

      private:
         struct Element;
         std::string m_Xml;
         std::unique_ptr<std::vector<Element>> m_pElements;
      };

      /// The outcome of CheckLoadRobustness
      struct LoadRobustnessResult
      {
         Uint32 Loaded = 0;                 ///< mutations the loader accepted
         Uint32 Rejected = 0;               ///< mutations the loader rejected with XStructuredLoad
         std::vector<std::string> Failures; ///< mutations that ended any other way: description and what was thrown
      };

      /// Runs count mutations of xml (indices 0 to count-1 for seed) through load, which reads the stream it is
      /// given the way the program does. Each must either load or be rejected with XStructuredLoad; anything else
      /// thrown is a failure. Run it in the AddressSanitizer configuration too, so a bad read or write is caught.
      SYSFUNC LoadRobustnessResult CheckLoadRobustness(const std::string& xml, Uint32 seed, Uint32 count, const std::function<void(IStream*)>& load);
   };
};

#pragma warning(pop)
