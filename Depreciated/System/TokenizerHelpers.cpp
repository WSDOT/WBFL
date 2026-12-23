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

// Helpers that were in System/Tokenizer.cpp. Nothing used them. TS_to_CS was a private member of Tokenizer.

LPTSTR Tokenizer::TS_to_CS(TString &TS)
{
    LPTSTR CS = 0;
    
    if(TS.size())
    {
       CS = new TCHAR[TS.size() + 1];
		 for(std::_tstring::size_type i = 0; i < TS.size(); i++) 
		 {
		    CS[i] = TS[i];
		 }

       CS[TS.size()] = 0;
    }
    
    return CS;
}

inline std::_tostream &operator<<(std::_tostream &os, const TString &TS) 
{
    for(TString::const_iterator cti = TS.begin();
        cti != TS.end();
        os<<*cti++);

    return os;
}

inline std::_tostream &operator<<(std::_tostream &os, const std::vector<Token> &VT)
{
    os<<_T("[");
    for(std::vector<Token>::const_iterator cvti = VT.begin();
        cvti != VT.end();
        os<<_T(" (")<<*cvti++<<_T(") "));
    os<<_T("]");
    return os;
}
