Containers {#WBFL_Tools_Containers}
========================
The WBFL Tools provides COM containers for common data types and generic objects. They remain because other code still depends on them; new code uses the C++ standard library containers. The containers model a sequence of items in a zero-based indexable array.

The containers support the following data types:

Data Type | Container Object
----------|-----------------
LONG      | WBFLTools::LongArray
IDType    | WBFLTools::IDArray
IndexType | WBFLTools::IndexArray
Float64   | WBFLTools::DblArray
BSTR      | WBFLTools::BstrArray
IUnknown* | WBFLTools::UnkArray
