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

#include <System\SysLib.h>

/* tokenizer.cc
   
   Author: Marko Meyer
   Date:   97/06/30
   Time-stamp: <97/11/26 00:39:47 mme>
   
   Definition of a string tokenizing class.

   */
// rdp : adopted this class from :
// http://www.tu-chemnitz.de/~marme/programs/tokenizer/index.html
// on 6 / 24 / 99.

#include <System\tokenizer.h>
#include <System\Checks.h>
#include <algorithm>
#include <limits>
#include <cmath>
#include <errno.h>

#undef min // the Windows macros
#undef max

using namespace WBFL::System;

Tokenizer::Tokenizer(LPCTSTR OneDel):
    Vector_Rep(), Token_Rep()
{
    if(OneDel) Delims.push_back(CS_to_TS(OneDel));
}

Tokenizer::Tokenizer(LPCTSTR *Token_Del):
    Vector_Rep(), Token_Rep()
{
    if(Token_Del && Token_Del[0]){
        // Prepare delimiter vector.
        for(LPCTSTR  Di = *Token_Del; Di ; Di = *(++Token_Del))
            Delims.push_back(CS_to_TS(Di));
    }
}

Tokenizer::~Tokenizer()
{
}

Tokenizer::iterator Tokenizer::begin()
{
    return Token_Rep.begin();
}

Tokenizer::const_iterator Tokenizer::begin() const
{
    return Token_Rep.begin();
}

Tokenizer::iterator Tokenizer::end()
{
    return Token_Rep.end();
}

Tokenizer::const_iterator Tokenizer::end() const
{
    return Token_Rep.end();
}

Tokenizer::reverse_iterator Tokenizer::rbegin()
{
    return Token_Rep.rbegin();
}

Tokenizer::const_reverse_iterator Tokenizer::rbegin() const
{
    return Token_Rep.rbegin();
}

Tokenizer::reverse_iterator Tokenizer::rend()
{
    return Token_Rep.rend();
}

Tokenizer::const_reverse_iterator Tokenizer::rend() const
{
    return Token_Rep.rend();
}

Tokenizer &Tokenizer::operator=(const Tokenizer &T)
{
    if(&T == this) return *this;

    Vector_Rep = T.Vector_Rep;
    Token_Rep = T.Token_Rep;
    Delims = T.Delims;
    
    return *this;
}

bool Tokenizer::operator==(const Tokenizer &T) const
{
    if(&T == this) return true;
    return Token_Rep == T.Token_Rep;
}

bool Tokenizer::operator!=(const Tokenizer &T) const
{
    return !operator == (T);
}

bool Tokenizer::operator<(const Tokenizer &T) const
{
    return Token_Rep < T.Token_Rep;
}


Tokenizer::reference Tokenizer::operator[](Tokenizer::size_type n)
{
    PRECONDITION_INDEX(n, size());
    return Token_Rep[n];
}


Tokenizer::const_reference Tokenizer::operator[](Tokenizer::size_type n) const
{
    PRECONDITION_INDEX(n, size());
    return Token_Rep[n];
}

Tokenizer::size_type Tokenizer::size() const
{
    return Token_Rep.size();
}

Tokenizer::size_type Tokenizer::max_size() const
{
    return Token_Rep.max_size();
}

bool Tokenizer::empty() const
{
    return Token_Rep.empty();
}

void Tokenizer::push_back(LPCTSTR cstr)
{
    if(cstr){

        // Prepare internal representations
        Vector_Rep.erase(Vector_Rep.begin(),Vector_Rep.end());
        Token_Rep.erase(Token_Rep.begin(),Token_Rep.end());

        Vector_Rep = std::_tstring(cstr);

        // Tokenize now.
        Token TRes;
        for(TIter I = Vector_Rep.begin(); I != Vector_Rep.end(); )
        {
            TRes = find_next_token(Vector_Rep,I);
            if(TRes != Token()) Token_Rep.push_back(TRes);
        }
    }
}

void Tokenizer::push_back(const std::_tstring& VC)
{
    Token_Rep.erase(Token_Rep.begin(),Token_Rep.end());
    Vector_Rep = VC;

    // Tokenize now.
    Token TRes;
    for(TIter I = Vector_Rep.begin(); I != Vector_Rep.end(); )
    {
        TRes = find_next_token(Vector_Rep,I);
        if (!TRes.empty())
        {
           if (TRes != Token()) Token_Rep.push_back(TRes);
        }
    }
}

TString Tokenizer::CS_to_TS(LPCTSTR CS)
{
    TString TS(CS);
    
    return TS;
}

Token Tokenizer::find_next_token(TString &TS, TIter &Ti)
{
    // An iterator which points to the end of TS ...
    TIter End_Token = TS.end();
    TIter Ti_Update = TS.end();

    // for each Delimiter ...

    for(std::vector<Delimiter>::iterator VDI = Delims.begin();
        VDI != Delims.end();
        VDI++)
	{
        /* Test, if the actual end of the delimiter is lower than the 
           end of the "rest of TS". 
           TS is searched in the range [ Ti, TS.end() ) */
		if(std::vector<Delimiter>::size_type(TS.end() - Ti) >= (*VDI).size()){
            TIter End;
            if((End = std::search(Ti,TS.end(), 
                                   (*VDI).begin(),(*VDI).end())) < End_Token){
                End_Token = End;
                for(Ti_Update = End_Token + (*VDI).size();
                    std::vector<Delimiter>::size_type(TS.end() - Ti_Update) >= (*VDI).size() && 
                       std::equal((*VDI).begin(),(*VDI).end(),Ti_Update);
                    Ti_Update += (*VDI).size());
            }
        }
	}
    
    // If we have found something, we should copy it into a Token for return. 
    Token T;
    if(End_Token - Ti){
       T.insert(T.begin(),Ti,End_Token);
    }
    
    // Now we have to Update Ti;
    Ti = Ti_Update;

    // And we return the result, be it as it is.
    return T;
}


namespace
{
   LPCTSTR SkipBlanks(LPCTSTR text)
   {
      while (*text == _T(' ') || *text == _T('\t')) text++;
      return text;
   }

   // Parses a whole number in the range of T. Returns false, with the nearest value that was read, if the text
   // isn't a whole number or is out of range.
   template <class T>
   bool ParseInteger(LPCTSTR lpszText, T* pValue)
   {
      PRECONDITION_NOT_NULL(lpszText);
      PRECONDITION_NOT_NULL(pValue);

      LPCTSTR begin = SkipBlanks(lpszText);
      LPTSTR end;
      errno = 0;
      Int64 value = _tcstoi64(begin, &end, 10);
      const Int64 low = std::numeric_limits<T>::lowest();
      const Int64 high = std::numeric_limits<T>::max();
      *pValue = static_cast<T>(std::clamp(value, low, high));

      return end != begin && errno == 0 && low <= value && value <= high && *SkipBlanks(end) == _T('\0');
   }
}

bool Tokenizer::ParseDouble(LPCTSTR lpszText, Float64* d)
{
   PRECONDITION_NOT_NULL(lpszText);
   PRECONDITION_NOT_NULL(d);

   LPCTSTR begin = SkipBlanks(lpszText);
   LPTSTR end;
   *d = _tcstod(begin, &end);
   return end != begin && std::isfinite(*d) && *SkipBlanks(end) == _T('\0'); // too large a number reads as infinity
}

bool Tokenizer::ParseLong(LPCTSTR lpszText, long* l)
{
   return ParseInteger(lpszText, l);
}

bool Tokenizer::ParseULong(LPCTSTR lpszText, unsigned long* l)
{
   return ParseInteger(lpszText, l);
}

bool Tokenizer::ParseShort(LPCTSTR lpszText, short* l)
{
   return ParseInteger(lpszText, l);
}

bool Tokenizer::ParseUShort(LPCTSTR lpszText, unsigned short* l)
{
   return ParseInteger(lpszText, l);
}
