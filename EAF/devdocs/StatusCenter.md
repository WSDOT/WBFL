The Status Center {#WBFL_EAF_StatusCenter}
==========================
The Status Center has the problems that a project has now: errors, warnings and information. An agent posts an item as data: what is wrong, where in the input it is, and what can be done about it. There is no window code in an item, so a script, a command line program and an MCP server can use it in the same way as a user.

| Part | Header | What it is |
|------|--------|------------|
| `StatusEntry` | `EAF/StatusEntry.h` | An item: a finding, a location and resolutions |
| `StatusSource` | `EAF/StatusSource.h` | The items of one owner. They are removed with it |
| `IEAFStatusCenter` | `EAF/EAFStatusCenter.h` | Posts, lists, resolves and removes items |
| `IEAFInputWindows` | `EAF/EAFInputWindows.h` | Which window has which part of the input. Only in a program with windows |

## Posting an item

~~~
WBFL::EAF::StatusEntry entry;
entry.Finding.Severity = WBFL::System::ValidationSeverity::Warning;
entry.Finding.Rule = _T("MyExtension.Bearing.TooWide"); // for programs: it doesn't change when the message does
entry.Finding.Message = _T("The bearing is wider than the girder.");
entry.Location = WBFL::EAF::InputLocation{ _T("MyExtension.Bearing"), { { _T("pier"), 2 } } };
m_pStatus->Post(entry); // a StatusSource
~~~

The owner calls `StatusSource::Clear` before it checks the input again. An item goes away because the problem is gone, and not because somebody looked at it.

- **Say what is wrong and why.** "Could not be calculated" isn't enough: add the reason.
- **Use an ID for the location, not a position in a list.** Positions change.

## Resolutions
A resolution is a change that solves the problem. Often there are several, and it is an engineering decision which one is right. So the program never applies one by itself, and a window doesn't preselect one.

- `Apply` makes the change as **one edit**, or throws `XUnwind` and changes nothing.
- `Apply` doesn't show a window and doesn't ask anything. What it needs is in `Inputs`, and the values come as text.
- The item can be there longer than the project. Capture a `std::weak_ptr` to the broker and not the broker.

`IEAFStatusCenter::Resolve(id, resolutionID, values)` checks the values and applies the resolution. The owner removes the item when it hears of the change.

~~~
for (auto id : pStatusCenter->GetItems())
{
   const auto entry = pStatusCenter->GetEntry(id);
   if (entry.Finding.Rule == _T("PGS.LiveLoad.RangeOfApplicability")) pStatusCenter->Resolve(id, _T("LeverRule"));
}
~~~

## Removing items
A user can remove information and warnings. An error stays until its cause is gone. `CanRemove` tells which it is.

## Windows
A program with windows shows every item in the same window: the message, the resolutions, *Go to input* and *Remove*. An agent only says which window has its input, in `IntegrateWithUI`:

~~~
GET_IFACE(IEAFInputWindows, pWindows);
VERIFY(pWindows->AddInputWindow(_T("MyExtension.Bearing"), [this](const auto& location) { EditBearing(location); }));
~~~

A resolution with inputs that are required and have no default can't be applied from this window, because it doesn't ask for values. `AddResolutionWindow` adds a window that does. That window makes the change itself. Without one, *Apply* is disabled for that resolution, and only a script can use it.

Both functions return false if there is already a window for that part or resolution. Nothing is added then.

## Items with a callback
Older items are a class derived from `StatusItem` with a `StatusCallback` that shows a window. They still work, but a program without windows can't do anything with them. Don't write new ones.
