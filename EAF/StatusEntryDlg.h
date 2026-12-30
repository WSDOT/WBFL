///////////////////////////////////////////////////////////////////////
// EAF - Extensible Application Framework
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

#include "resource.h"
#include <EAF\StatusEntry.h>

namespace WBFL { namespace EAF { class InputWindows; class StatusCenter; }; };

/// Shows an item of the Status Center, with what the user can do about it. It only asks: ShowStatusEntry does what the user chose.
class CStatusEntryDlg : public CDialog
{
public:
   enum class Choice { Close, Remove, GoToInput, Apply };

   CStatusEntryDlg(const WBFL::EAF::StatusEntry& entry, bool bCanRemove, const WBFL::EAF::InputWindows& windows, CWnd* pParent = nullptr);

   Choice GetChoice() const { return m_Choice; }
   const WBFL::EAF::Resolution& GetResolution() const; ///< For Choice::Apply

protected:
   BOOL OnInitDialog() override;
   void OnSelectionChanged();
   void OnApply();
   void OnGoToInput();
   void OnRemove();
   void OnClosePressed();
   DECLARE_MESSAGE_MAP()

private:
   void End(Choice choice);
   bool CanApply(const WBFL::EAF::Resolution& resolution) const;

   const WBFL::EAF::StatusEntry& m_Entry;
   const WBFL::EAF::InputWindows& m_Windows;
   bool m_bCanRemove;
   Choice m_Choice = Choice::Close;
   IndexType m_ResolutionIdx = 0;
};

/// Shows an item and does what the user chooses. A resolution that can't be applied is a message for the user.
void ShowStatusEntry(WBFL::EAF::StatusCenter& statusCenter, const WBFL::EAF::InputWindows& windows, StatusItemIDType id);
