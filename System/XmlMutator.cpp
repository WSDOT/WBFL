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
// conformance-file: boundary (CheckLoadRobustness reports whatever a loader under test throws)

#include <System\SysLib.h>
#include <System\XmlMutator.h>
#include <System\XStructuredLoad.h>
#include <System\Checks.h>
#include <random>
#include <sstream>
#include <objidl.h>

using namespace WBFL::System;

void StreamReleaser::operator()(IStream* pStream) const
{
   if (pStream)
      pStream->Release();
}

StreamPtr WBFL::System::CreateMemoryStream(const std::string& bytes)
{
   IStream* pStream = nullptr;
   HRESULT hr = ::CreateStreamOnHGlobal(nullptr, TRUE, &pStream);
   CHECK(SUCCEEDED(hr) && pStream != nullptr);
   if (FAILED(hr) || pStream == nullptr)
      throw std::bad_alloc(); // conformance: a memory stream fails only when memory runs out // coverage: only if memory runs out

   StreamPtr stream(pStream);
   if (!bytes.empty())
   {
      ULONG written = 0;
      hr = stream->Write(bytes.data(), static_cast<ULONG>(bytes.size()), &written);
      if (FAILED(hr) || written != bytes.size())
         throw std::bad_alloc(); // conformance: a memory stream fails only when memory runs out // coverage: only if memory runs out
   }
   LARGE_INTEGER zero{};
   stream->Seek(zero, STREAM_SEEK_SET, nullptr);
   return stream;
}

std::string WBFL::System::ReadAllBytes(IStream* pStream)
{
   PRECONDITION_NOT_NULL(pStream);
   LARGE_INTEGER zero{};
   pStream->Seek(zero, STREAM_SEEK_SET, nullptr);
   std::string bytes;
   char buffer[4096];
   ULONG read = 0;
   while (SUCCEEDED(pStream->Read(buffer, sizeof(buffer), &read)) && 0 < read)
      bytes.append(buffer, read);
   return bytes;
}

struct XmlMutator::Element
{
   std::size_t Start;        // the '<' of the start tag
   std::size_t ContentStart; // just after the start tag (== End for an empty-element tag)
   std::size_t ContentEnd;   // the '<' of the end tag (== End for an empty-element tag)
   std::size_t End;          // just after the end tag
   std::string Name;
   bool HasChildren = false;
   std::size_t Parent = static_cast<std::size_t>(-1);
};

namespace
{
   bool IsNameChar(char c)
   {
      return c != ' ' && c != '\t' && c != '\r' && c != '\n' && c != '>' && c != '/' && c != '=';
   }
}

// Finds the elements of a simple XML file (no DTD); anything the scan doesn't understand ends it
XmlMutator::XmlMutator(std::string xml) :
   m_Xml(std::move(xml)), m_pElements(std::make_unique<std::vector<Element>>())
{
   std::vector<Element>& elements = *m_pElements;
   std::vector<std::size_t> open; // indices of the open elements
   std::size_t pos = 0;
   const std::size_t n = m_Xml.size();
   while ((pos = m_Xml.find('<', pos)) != std::string::npos)
   {
      if (m_Xml.compare(pos, 4, "<!--") == 0)
      {
         std::size_t e = m_Xml.find("-->", pos);
         if (e == std::string::npos) break;
         pos = e + 3;
      }
      else if (m_Xml.compare(pos, 9, "<![CDATA[") == 0)
      {
         std::size_t e = m_Xml.find("]]>", pos);
         if (e == std::string::npos) break;
         pos = e + 3;
      }
      else if (pos + 1 < n && (m_Xml[pos + 1] == '?' || m_Xml[pos + 1] == '!'))
      {
         std::size_t e = m_Xml.find('>', pos);
         if (e == std::string::npos) break;
         pos = e + 1;
      }
      else if (pos + 1 < n && m_Xml[pos + 1] == '/')
      {
         std::size_t e = m_Xml.find('>', pos);
         if (e == std::string::npos || open.empty()) break;
         Element& element = elements[open.back()];
         element.ContentEnd = pos;
         element.End = e + 1;
         open.pop_back();
         pos = e + 1;
      }
      else
      {
         std::size_t e = m_Xml.find('>', pos);
         if (e == std::string::npos) break;
         std::size_t nameEnd = pos + 1;
         while (nameEnd < e && IsNameChar(m_Xml[nameEnd]))
            nameEnd++;

         Element element;
         element.Start = pos;
         element.Name = m_Xml.substr(pos + 1, nameEnd - pos - 1);
         if (!open.empty())
         {
            element.Parent = open.back();
            elements[open.back()].HasChildren = true;
         }

         bool bEmptyTag = m_Xml[e - 1] == '/';
         element.ContentStart = e + 1;
         element.ContentEnd = e + 1;
         element.End = e + 1;
         elements.push_back(element);
         if (!bEmptyTag)
            open.push_back(elements.size() - 1);
         pos = e + 1;
      }
   }

   // An element is left open: the scanner didn't understand the file. Use none of its elements, because they refer
   // to each other by index.
   if (!open.empty())
      elements.clear();
}

XmlMutator::~XmlMutator() = default;

std::size_t XmlMutator::GetElementCount() const
{
   return m_pElements->size();
}

XmlMutator::Mutation XmlMutator::Mutate(Uint32 seed, Uint32 index) const
{
   static const char* replacements[] = {
      "abc", "", " ", "-1", "0", "99", "-2147483649", "4294967296", "18446744073709551616",
      "1e308", "1e999", "nan", "1.5", "NoSuchName", "&amp;&lt;", "\xC3\xA9" };

   std::seed_seq seq{ seed, index };
   std::mt19937 rng(seq);
   auto pick = [&rng](std::size_t count) { return std::uniform_int_distribution<std::size_t>(0, count - 1)(rng); };

   const std::vector<Element>& elements = *m_pElements;
   std::ostringstream what;
   what << "seed " << seed << " mutation " << index << ": ";

   Mutation m;
   m.Xml = m_Xml;

   enum Kind { Delete, Duplicate, Move, ReplaceText, Truncate, Encoding, AddUnknown, Rename, BadVersion, Empty, nKinds };
   Kind kind = static_cast<Kind>(pick(nKinds));
   if (elements.size() < 2 && kind != Truncate && kind != Encoding)
      kind = Truncate;

   // never the root element for the structural changes, so most mutations reach the loader
   auto pickElement = [&]() -> const Element& { return elements[1 + pick(elements.size() - 1)]; };

   switch (kind)
   {
   case Delete:
   {
      const Element& e = pickElement();
      m.Xml.erase(e.Start, e.End - e.Start);
      what << "deleted <" << e.Name << ">";
      break;
   }
   case Duplicate:
   {
      const Element& e = pickElement();
      m.Xml.insert(e.End, m_Xml.substr(e.Start, e.End - e.Start));
      what << "duplicated <" << e.Name << ">";
      break;
   }
   case Move:
   {
      const Element& e = pickElement();
      const Element& parent = elements[e.Parent];
      std::string text = m_Xml.substr(e.Start, e.End - e.Start);
      m.Xml.insert(parent.ContentEnd, text); // to the end of its parent; later text first, so offsets hold
      m.Xml.erase(e.Start, e.End - e.Start);
      what << "moved <" << e.Name << "> to the end of <" << parent.Name << ">";
      break;
   } // coverage: not reached: every path above returns or throws
   case ReplaceText:
   {
      std::vector<std::size_t> leaves;
      for (std::size_t i = 1; i < elements.size(); i++)
      {
         if (!elements[i].HasChildren)
            leaves.push_back(i);
      }
      if (leaves.empty())
      {
         m.Xml.resize(m.Xml.size() / 2); // coverage: the last element of a file has no children
         what << "truncated to " << m.Xml.size() << " bytes"; // coverage: the last element of a file has no children
         break; // coverage: the last element of a file has no children
      }
      const Element& e = elements[leaves[pick(leaves.size())]];
      const char* replacement = replacements[pick(std::size(replacements))];
      m.Xml.replace(e.ContentStart, e.ContentEnd - e.ContentStart, replacement);
      what << "set <" << e.Name << "> to \"" << replacement << "\"";
      break;
   } // coverage: not reached: every path above returns or throws
   case Truncate:
   {
      std::size_t size = m_Xml.empty() ? 0 : pick(m_Xml.size());
      m.Xml.resize(size);
      what << "truncated to " << size << " bytes";
      break;
   }
   case Encoding:
   {
      switch (pick(4))
      {
      case 0: m.Xml.insert(0, "\xFF\xFE"); what << "added a UTF-16 byte-order mark"; break;
      case 1: m.Xml.insert(0, "\xEF\xBB\xBF"); what << "added a UTF-8 byte-order mark"; break;
      case 2:
      {
         std::size_t at = m_Xml.empty() ? 0 : pick(m_Xml.size());
         m.Xml.insert(at, "\xFF");
         what << "inserted a byte that isn't UTF-8 at " << at;
         break;
      }
      default:
      {
         std::size_t at = m.Xml.find("?>");
         if (at != std::string::npos)
         {
            m.Xml.insert(at, " encoding=\"UTF-16\"");
            what << "declared the encoding as UTF-16";
         }
         else
         {
            m.Xml.insert(0, "\xFF\xFE");
            what << "added a UTF-16 byte-order mark";
         }
         break;
      }
      } // coverage: not reached: every path above returns or throws
      break;
   }
   case AddUnknown:
   {
      const Element& e = pickElement();
      m.Xml.insert(e.End, "<UnknownElement>1</UnknownElement>");
      what << "added an unknown element after <" << e.Name << ">";
      break;
   }
   case Rename:
   {
      const Element& e = pickElement();
      if (e.ContentEnd < e.End) // has an end tag
         m.Xml.replace(e.ContentEnd + 2, e.Name.size(), "Renamed");
      m.Xml.replace(e.Start + 1, e.Name.size(), "Renamed");
      what << "renamed <" << e.Name << ">";
      break;
   }
   case BadVersion:
   {
      std::vector<std::size_t> versioned;
      for (std::size_t i = 0; i < elements.size(); i++)
      {
         std::size_t tagEnd = elements[i].ContentStart;
         if (m_Xml.substr(elements[i].Start, tagEnd - elements[i].Start).find("version=\"") != std::string::npos)
            versioned.push_back(i);
      }
      if (versioned.empty())
      {
         const Element& e = pickElement();
         m.Xml.erase(e.Start, e.End - e.Start);
         what << "deleted <" << e.Name << ">";
         break;
      }
      const Element& e = elements[versioned[pick(versioned.size())]];
      std::size_t at = m_Xml.find("version=\"", e.Start) + 9;
      std::size_t valueEnd = m_Xml.find('"', at);
      static const char* versions[] = { "abc", "", "-1", "99", "1e999" };
      const char* version = versions[pick(std::size(versions))];
      m.Xml.replace(at, valueEnd - at, version);
      what << "set the version of <" << e.Name << "> to \"" << version << "\"";
      break;
   } // coverage: not reached: every path above returns or throws
   case Empty:
   default:
   {
      const Element& e = pickElement();
      m.Xml.erase(e.ContentStart, e.ContentEnd - e.ContentStart);
      what << "emptied <" << e.Name << ">";
      break;
   }
   } // coverage: not reached: every path above returns or throws

   m.Description = what.str();
   return m;
}

LoadRobustnessResult WBFL::System::CheckLoadRobustness(const std::string& xml, Uint32 seed, Uint32 count, const std::function<void(IStream*)>& load)
{
   XmlMutator mutator(xml);
   LoadRobustnessResult result;
   for (Uint32 index = 0; index < count; index++)
   {
      XmlMutator::Mutation mutation = mutator.Mutate(seed, index);
      StreamPtr stream = CreateMemoryStream(mutation.Xml);
      try
      {
         load(stream.get());
         result.Loaded++;
      }
      catch (const XStructuredLoad&)
      {
         result.Rejected++;
      }
      catch (const std::exception& e)
      {
         result.Failures.push_back(mutation.Description + " threw " + typeid(e).name() + ": " + e.what());
      }
      catch (...)
      {
         result.Failures.push_back(mutation.Description + " threw an unknown exception");
      }
   }
   return result;
}
