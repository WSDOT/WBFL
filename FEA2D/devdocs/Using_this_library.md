# Using this library {#WBFL_FEA2D_Using_this_library}

## Object creation

`WBFL::FEA2D::Model` is the only object you construct directly. Every joint, member, loading, and POI is created *through* the `Model` (or through a `Loading` it owns) via a `Create...` factory method, and is owned for its entire lifetime by the object that created it. It doesn't make sense to have a `Member` or a `Loading` that doesn't belong to a `Model`, so the API doesn't let you create one.

## A basic model

This example builds a simple two-span beam, applies a point load, and reads back a deflection and a member force.

~~~
#include <FEA2D\Model.h>

using namespace WBFL::FEA2D;

Model model;

// Joints: ID, X, Y
model.CreateJoint(1, 0.0, 0.0);
model.CreateJoint(2, 20.0, 0.0);
model.CreateJoint(3, 40.0, 0.0);

// Supports
model.FindJoint(1)->Support();
model.FindJoint(2)->Support();
model.FindJoint(3)->Support();

// Members: ID, start joint, end joint, EA, EI
model.CreateMember(1, 1, 2, 1e9, 1e7);
model.CreateMember(2, 2, 3, 1e9, 1e7);

// Locations are distances from the start of the member (0 or more), or fractions of its length (-1 to 0).
// A point of interest at midspan of member 1 - cheaper to query than adding a joint there
model.CreatePOI(1, 1, -0.5);

// A loading with a point load applied to member 1
Loading& loading = model.CreateLoading(1);
loading.CreatePointLoad(1, /*memberID*/ 1, /*location*/ -0.5, /*Fx*/ 0.0, /*Fy*/ -10.0, /*Mz*/ 0.0);

// Ask for results - there is no explicit "Analyze" step
Float64 dx, dy, rz;
model.ComputePOIDeflections(/*loadCase*/ 1, /*poiID*/ 1, LoadOrientation::Global, &dx, &dy, &rz);

Float64 startFx, startFy, startMz, endFx, endFy, endMz;
model.ComputeMemberForces(1, /*memberID*/ 1, LoadOrientation::Member, &startFx, &startFy, &startMz, &endFx, &endFy, &endMz);
~~~

## Releases

Member end releases and joint degree-of-freedom releases both use bit-flag enums, so you can combine them:

~~~
Member* pMember = model.FindMember(1);
pMember->ReleaseEnd(MemberEndType::Start, MemberReleaseType::Mz); // pinned at the start

Joint* pJoint = model.FindJoint(2);
pJoint->Support();
pJoint->ReleaseDof(JointReleaseType::Mz); // a pin
pJoint->ReleaseDof(JointReleaseType::Fx); // and now a roller
~~~

## Persistence

A `Model` saves and loads through the `WBFL::System::IStructuredSave`/`IStructuredLoad` interfaces:

~~~
#include <System\FileStream.h>
#include <System\StructuredSaveXml.h>
#include <System\StructuredLoadXml.h>

{
   WBFL::System::FileStream file;
   file.open(L"model.xml", /*read*/ false);
   WBFL::System::StructuredSaveXml save;
   save.BeginSave(&file);
   model.Save(&save);
   save.EndSave();
}

{
   WBFL::System::FileStream file;
   file.open(L"model.xml", /*read*/ true);
   WBFL::System::StructuredLoadXml load;
   load.BeginLoad(&file);
   model.Load(&load);
   load.EndLoad();
}
~~~

If a file can't be read, or something in it isn't valid, `Load` throws `XFEA2D` and leaves the model empty.

## Errors

Mistakes in the calling program, such as creating two joints with the same ID, asking for results at a joint that isn't in the model, or a stiffness that isn't positive, are precondition failures: `WBFL::System::XProgrammingError` is thrown. Don't catch it to handle the mistake; prevent it.

A model that's built correctly can still be one that can't be analyzed. The `ComputeXxx` methods then throw `XFEA2D`:

| Reason | Meaning |
|--------|---------|
| `InvalidModel` | The structure isn't complete: there are too few joints or members, a member's joint is missing, or a member has no length. The exception's cause is a `WBFL::System::XValidation` with a report that lists every problem. |
| `MissingJoint`, `MissingMember` | A load or POI refers to a joint or member that isn't in the model. |
| `OffMember` | A load or POI is beyond the end of its member. |
| `DisplacedFreeJoint` | A `JointDisplacement` moves a joint in a direction that isn't supported. |
| `UnstableStructure` | The structure can move without resistance. The context has the joint and direction where the solution found it, or the member that can slide because both of its ends are released axially. |
| `EquilibriumNotSatisfied` | The solution isn't in equilibrium with the loads, because the structure is nearly unstable, a member is very short compared with the others (such as 1 mm in a 40 m span, where double precision runs out of digits), or a load isn't a number. |

~~~
try
{
   model.ComputeReactions(1, 1, &fx, &fy, &mz);
}
catch (const XFEA2D& e)
{
   if (e.GetReasonCode() == XFEA2D::Reason::UnstableStructure) { /* tell the user */ }
   else throw;
}
~~~

## Additional examples

`WBFL::Examples::VC::FemView` (`WBFL\Examples\VC\FemView`) is a small MFC viewer application that builds and displays a `WBFL::FEA2D::Model` graphically, including editing joints/members/loadings interactively - useful as a fuller worked example of the API than the snippets above. The `FEA2DUnitTests` project (`WBFL\FEA2D\FEA2DUnitTests`) is also a good source of small, focused examples: each test builds a specific model configuration and checks its results against hand-verified or textbook values.
