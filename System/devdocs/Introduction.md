WBFL System {#WBFL_System}
========================
The WBFL System Library provides low level system-wide services such as string manipulation, date and time, debugging and logging, and more.

System
------
The classes in the System namespace are an eclectic collection of useful low level utility classes.

Debug
-----
The classes in the Debug namespace provide debugging, logging, and other diagnostic tools

Diagnostic macros for checking (see \ref WBFL_Error_Handling):

    PRECONDITION(cond)              API contracts; always on; throws XProgrammingError (values of a comparison are captured)
    PRECONDITION_INDEX(i, count)    0 <= i < count (kind IndexOutOfRange)
    PRECONDITION_RANGE(v, lo, hi)   lo <= v <= hi (kind OutOfRange)
    PRECONDITION_NOT_NULL(p)        p isn't null (kind NullArgument)
    PRECONDITION_FOUND(found, key)  a Get...() lookup found key (kind NotFound)
    PRECONDITIONX(cond, text)       a plain precondition with your own text
    CHECK[X]                        a library's own invariants; Debug builds only; logs and breaks into an attached debugger

The macros are described in Checks.h. Only the compiler's `_DEBUG` changes what they do; WBFLDebug.h lists the switches. For diagnostic output, use `WBFL_LOG` (\ref WBFL_Logging).

## WBFL

This library is part of the \ref WBFL_Introduction "Washington Bridge Foundation Libraries (WBFL)". The conventions that apply to every WBFL library are in \ref WBFL_Implementor_Notes. It builds on \ref WBFL_Types "WBFLTypes".
