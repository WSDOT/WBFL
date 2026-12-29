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

// Removed from LRFD/Rebar.cpp on 2026-12-28. It wasn't used by any program.
// Use Rebar::GetRebarDevelopmentLengthDetails instead. It has the same equations for the basic development length and also the
// factors for lightweight concrete, top bars and epoxy coated bars. The SI minimum of 305 mm in this function should be 300 mm.

Float64 Rebar::GetTensileDevelopmentLength(const WBFL::Materials::Rebar& rebar, Float64 fc)
{
   PRECONDITION(BDSManager::GetEdition() < BDSManager::Edition::SeventhEditionWith2015Interims);
   PRECONDITION(0 < fc);

   Float64 dl=0.0;

   Float64 ab = rebar.GetNominalArea();
   Float64 db = rebar.GetNominalDimension();
   Float64 fy = rebar.GetYieldStrength();

   // get size
   WBFL::Materials::Rebar::Size size = rebar.GetSize();

   // Equations taken from 5.11.2.1.1
   if (BDSManager::GetUnits() == BDSManager::Units::SI)
   {
      Float64 ab_u = WBFL::Units::ConvertFromSysUnits(ab,WBFL::Units::Measure::Millimeter2);
      Float64 db_u = WBFL::Units::ConvertFromSysUnits(db,WBFL::Units::Measure::Millimeter);
      Float64 fy_u = WBFL::Units::ConvertFromSysUnits(fy,WBFL::Units::Measure::MPa);
      Float64 fc_u = WBFL::Units::ConvertFromSysUnits(fc,WBFL::Units::Measure::MPa);

      Float64 dl_u = 0;

      if (size==WBFL::Materials::Rebar::Size::bs3 || size==WBFL::Materials::Rebar::Size::bs4 || size==WBFL::Materials::Rebar::Size::bs5  || size==WBFL::Materials::Rebar::Size::bs6 || size==WBFL::Materials::Rebar::Size::bs7 ||
          size==WBFL::Materials::Rebar::Size::bs8 || size==WBFL::Materials::Rebar::Size::bs9 || size==WBFL::Materials::Rebar::Size::bs10 || size==WBFL::Materials::Rebar::Size::bs11)
      {
         dl_u = 0.02*ab_u*fy_u / sqrt(fc_u);
         dl_u = max(dl_u, 0.06 * db_u * fy_u);
      }
      else if (size==WBFL::Materials::Rebar::Size::bs14)
      {
         dl_u = 25 * fy_u / sqrt(fc_u);
      }
      else if (size==WBFL::Materials::Rebar::Size::bs18)
      {
         dl_u = 34 * fy_u / sqrt(fc_u);
      }
      else
      {
         CHECK(false); // an unknown bar snuck in.
      }

      dl_u = max(dl_u, 305);

      dl = ConvertToSysUnits(dl_u,WBFL::Units::Measure::Millimeter);
   }
   else
   {
      Float64 ab_u = WBFL::Units::ConvertFromSysUnits(ab,WBFL::Units::Measure::Inch2);
      Float64 db_u = WBFL::Units::ConvertFromSysUnits(db,WBFL::Units::Measure::Inch);
      Float64 fy_u = WBFL::Units::ConvertFromSysUnits(fy,WBFL::Units::Measure::KSI);
      Float64 fc_u = WBFL::Units::ConvertFromSysUnits(fc,WBFL::Units::Measure::KSI);

      Float64 dl_u = 0;

      if (size==WBFL::Materials::Rebar::Size::bs3 || size==WBFL::Materials::Rebar::Size::bs4 || size==WBFL::Materials::Rebar::Size::bs5  || size==WBFL::Materials::Rebar::Size::bs6 || size==WBFL::Materials::Rebar::Size::bs7 ||
          size==WBFL::Materials::Rebar::Size::bs8 || size==WBFL::Materials::Rebar::Size::bs9 || size==WBFL::Materials::Rebar::Size::bs10 || size==WBFL::Materials::Rebar::Size::bs11)
      {
         dl_u = 1.25*ab_u*fy_u / sqrt(fc_u);
         dl_u = max(dl_u, 0.4 * db_u * fy_u);
      }
      else if (size==WBFL::Materials::Rebar::Size::bs14)
      {
         dl_u = 2.7*fy_u / sqrt(fc_u);
      }
      else if (size==WBFL::Materials::Rebar::Size::bs18)
      {
         dl_u = 3.5*fy_u / sqrt(fc_u);
      }
      else
      {
         CHECK(false); // an unknown bar snuck in.
      }

      dl_u = max(dl_u, 12.0);

      dl = ConvertToSysUnits(dl_u,WBFL::Units::Measure::Inch);
   }

   return dl;
}

