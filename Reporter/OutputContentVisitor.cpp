///////////////////////////////////////////////////////////////////////
// Reporter - Report Creation and Representation Library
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

#include <Reporter\ReporterLib.h>
#include <Reporter\OutputContentVisitor.h>

using namespace WBFL::Reporter;

OutputContentVisitor::OutputContentVisitor(std::_tostream* pMyOstream)
{
   m_pOstream = pMyOstream;
}

Uint8 OutputContentVisitor::GetRomanForGreek(Symbol::SymbolType sym)
{
   Uint8 symlet='0';

   switch (sym)
   { 
   case Symbol::alpha:
      symlet='a';
      break;
   case Symbol::ALPHA:
      symlet='A';
      break;
   case Symbol::beta:
      symlet='b';
      break;
   case Symbol::BETA:
      symlet='B';
      break;
   case Symbol::chi:
      symlet='c';
      break;
   case Symbol::CHI:
      symlet='C';
      break;
   case Symbol::delta:
      symlet='d';
      break;
   case Symbol::DELTA:
      symlet='D';
      break;
   case Symbol::epsilon:
      symlet='e';
      break;
   case Symbol::EPSILON:
      symlet='E';
      break;
   case Symbol::eta:
      symlet='h';
      break;
   case Symbol::ETA:
      symlet='H';
      break;
   case Symbol::gamma:
      symlet='g';
      break;
   case Symbol::GAMMA:
      symlet='G';
      break;
   case Symbol::zeta:
      symlet = 'z';
      break;
   case Symbol::ZETA:
      symlet = 'Z';
      break;
   case Symbol::kappa:
      symlet=107;
      break;
   case Symbol::KAPPA:
      symlet=75;
      break;
   case Symbol::lambda:
      symlet=108;
      break;
   case Symbol::LAMBDA:
      symlet=76;
      break;
   case Symbol::mu:
      symlet=109;
      break;
   case Symbol::MU:
      symlet=77;
      break;
   case Symbol::nu:
      symlet='n';
      break;
   case Symbol::NU:
      symlet='n';
      break;
   case Symbol::varphi:
      symlet=0x6A;
      break;
   case Symbol::phi:
      symlet='f';
      break;
   case Symbol::PHI:
      symlet='F';
      break;
   case Symbol::rho:
      symlet='r';
      break;
   case Symbol::RHO:
      symlet='R';
      break;
   case Symbol::omega:
      symlet='w';
      break;
   case Symbol::OMEGA:
      symlet='W';
      break;
   case Symbol::pi:
      symlet='p';
      break;
   case Symbol::PI:
      symlet='P';
      break;
   case Symbol::psi:
      symlet='y';
      break;
   case Symbol::PSI:
      symlet='Y';
      break;
   case Symbol::sigma:
      symlet='s';
      break;
   case Symbol::SIGMA:
      symlet='S';
      break;
   case Symbol::tau:
      symlet = 't';
      break;
   case Symbol::TAU:
      symlet = 'T';
      break;
   case Symbol::theta:
      symlet = 'q';
      break;
   case Symbol::THETA:
      symlet = 'Q';
      break;
   case Symbol::xi:
      symlet = 0x78;
      break;
   case Symbol::XI:
      symlet = 0x58;
      break;
   case Symbol::QED:
      symlet=92;
      break;   
   case Symbol::infinity:
      symlet=165;
      break;  
   case Symbol::DEGREES:
      symlet=176;
      break;  
   case Symbol::OMICRON:
      symlet=181;
      break;  
   case Symbol::PARTIAL:
      symlet=182;
      break;  
   case Symbol::DOT:
      symlet=183;
      break;  
   case Symbol::DIAMOND:
      symlet=224;
      break;  
   case Symbol::FUNCTION:
      symlet=166;
      break;  
   case Symbol::PRODUCT:
      symlet=213;
      break;  
   case Symbol::SUM:
      symlet=229;
      break;  
   case Symbol::INTEGRAL:
      symlet=242;
      break;  
   case Symbol::ROOT:
      symlet=214;
      break;  
   case Symbol::TIMES:
      symlet=180;
      break;  
   case Symbol::DIVIDE:
      symlet=184;
      break;  
   case Symbol::LTE:
      symlet=163;
      break;  
   case Symbol::GTE:
      symlet=179;
      break;  
   case Symbol::NE:
      symlet=185;
      break;  
   case Symbol::EXACTLY:
      symlet=186;
      break;  
   case Symbol::PLUS_MINUS:
      symlet=177;
      break;  
   case Symbol::ABOUT_EQUAL:
      symlet=64;
      break;   
   case Symbol::APPROXIMATELY:
      symlet=187;
      break;  
   case Symbol::ELLIPSES:
      symlet=188;
      break;  
   case Symbol::VERTICAL_BAR:
      symlet=189;
      break;  
   case Symbol::HORIZONTAL_BAR:
      symlet=190;
      break;  
   case Symbol::ENTER:
      symlet=191;
      break;  
   case Symbol::EMPTY_SET:
      symlet=198;
      break;
   case Symbol::REGISTER:
      symlet=210;
      break;  
   case Symbol::COPYRIGHT:
      symlet=211;
      break;  
   case Symbol::TRADEMARK:
      symlet=212;
      break;  
   case Symbol::LEFT_RIGHT_SINGLE_ARROW:
      symlet=171;
      break;  
   case Symbol::LEFT_SINGLE_ARROW:
      symlet=172;
      break;  
   case Symbol::UP_SINGLE_ARROW:
      symlet=173;
      break;  
   case Symbol::RIGHT_SINGLE_ARROW:
      symlet=174;
      break;  
   case Symbol::DOWN_SINGLE_ARROW:
      symlet=175;
      break;  
   case Symbol::LEFT_RIGHT_DOUBLE_ARROW:
      symlet=219;
      break;  
   case Symbol::LEFT_DOUBLE_ARROW:
      symlet=220;
      break;  
   case Symbol::UP_DOUBLE_ARROW:
      symlet=221;
      break;  
   case Symbol::RIGHT_DOUBLE_ARROW:
      symlet=222;
      break;  
   case Symbol::DOWN_DOUBLE_ARROW:
      symlet=223;
      break;  
   case Symbol::NORMAL:
      symlet=94;
      break;  

   default:
      CHECKX(0,_T("Error - Bad Symbol Type")); // coverage: only if a caller has a bad value
   } // coverage: the compiler puts nothing that runs here

   return symlet;
}
