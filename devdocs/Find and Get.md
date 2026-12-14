# Naming Lookups: Find and Get {#WBFL_Find_And_Get}

A function that looks something up by name, key, ID or index says in its name what the caller may assume about the result.

| Prefix | Meaning | When the item isn't there |
|---|---|---|
| `Find...` | **Searches** for an item that may or may not exist. Not finding it is a normal outcome, and the caller decides what it means. | Returns an empty result: `nullptr`, an empty `std::shared_ptr`, `std::nullopt` or `INVALID_INDEX`. The caller must check it. |
| `Get...` | **Retrieves** an item the caller knows exists. | A programming error: a precondition fails with the NotFound kind (see \ref WBFL_Error_Handling). |

## Choosing between them

Ask whether "not there" is a normal outcome *for the caller*, not whether the function can fail:

- A name read from a file, typed by a user or supplied by a plug-in may not match anything: use `Find...`. The library doesn't judge where the name came from. The caller decides that an unknown name means a bad file and reports it.
- An item the program itself created, registered or validated a moment ago is known to exist: use `Get...`. If it isn't there, the program has a bug.
- When both are needed, provide both: `Find...` for callers that handle "not there", and `Get...` for callers that know the item exists. Callers don't write `Find...` followed by an unchecked dereference.

~~~
// a name from the file: not finding it is possible, and the loader handles it
auto pEntry = pLibrary->FindEntry(strName.c_str());
if (pEntry == nullptr)
{
   THROW_LOAD(InvalidFileFormat, pLoad);
}

// a joint this code just created: it exists
auto* pJoint = model.GetJointByIndex(0);
~~~

## Access by index

- Access by index is always `Get...`. An index out of range is a programming error: `PRECONDITION_INDEX`.
- When the same items can also be looked up by ID, the index form's name ends in `ByIndex` (`GetJointByIndex` beside `FindJoint(id)`, `GetDisplayObjectByIndex` beside `FindDisplayObject(id)`), so the call site shows which kind of number it passes.
- **Never overload a lookup on `IDType` versus `IndexType`.** Both are plain integers (`Int64` and `UInt64` in x64 builds) and each converts to the other without a warning, so the compiler can't catch an ID passed as an index or the reverse. Give the two forms different names: `FindDisplayObject(IDType id)` and `GetDisplayObjectByIndex(IndexType index)`.

## Exceptions to the rule

- **Wrappers around MFC follow MFC.** EAF classes that mimic or wrap MFC (toolbars, menus, accelerators, windows) keep MFC's names, return types and behaviour, including null and -1 results. For example, `GetToolBar(id)` returns null when the toolbar doesn't exist, as `CFrameWnd::GetControlBar` does.
- **IDs that come from the user's model.** Where the IDs are the user's data (for example the points, paths and alignments of a CoordGeom `Model`), a `Get...` with an unknown ID throws the library's own exception (`XCoordGeom`, `XUnit`, `XFEA2D`) rather than failing a precondition, because the mistake is in the input, not in the program.
- **COM libraries** keep their IDL interface names. They adopt this convention when they are ported to native C++.
