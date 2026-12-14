Geometric Modeling {#WBFL_GeomModel}
====================================
This library provides WBFL Engineering Services Layer geometric modeling services. Geometric modeling services include Geometric Primitives, Shape Modeling, Section Modeling, and Geometric Utilities to facilite basic geometry calculations. This library primarly supports 2D geometry, however there is support for 3D points, lines, and planes.

Geometric Primitives
--------------------
Geometric primitive are the most basic building blocks of a geometric model. Primitives include points, lines, line segments, rectangles, arcs, circles, and vectors.

### Points, Sizes, and Vectors
Point2d/Point3d, Size2d/Size3d, and Vector2d/Vector3d all hold two or three numbers, but they mean different things:

| Type | Represents | Default |
|---|---|---|
| Point2d, Point3d | A position | (0,0), (0,0,0) |
| Size2d, Size3d | A displacement, or the width and height of a rectangle | (0,0), (0,0,0) |
| Vector2d, Vector3d | A magnitude and direction | (1,0), (1,0,0) |

The arithmetic operators follow from these meanings:

| Expression | Result |
|---|---|
| Point - Point | Size (the displacement from the second point to the first) |
| Point + Size, Point - Size | Point |
| Point + Vector, Point - Vector | Point |
| Point + Point, Point += Point, Point -= Point | Point, component by component (for example, to sum points before averaging them) |
| Point * Point | Point, component by component |
| Size + Size, Size - Size | Size |
| Vector + Vector, Vector - Vector | Vector |
| Point, Size, or Vector * scalar, scalar * Point, Size, or Vector, Point, Size, or Vector / scalar | The same type, scaled. `*=` and `/=` are also defined |

A scalar divided by a point, size, or vector has no meaning and isn't defined.

The constructors that convert between these types are explicit, so the conversion must be written: `Size2d(point)`, `Vector2d(size)`, and `vector.GetSize()`. This keeps a position from being used as a displacement by accident.

Note the two-argument Vector2d constructor is polar: `Vector2d(magnitude, direction)`, with the direction in radians, measured counterclockwise from the x axis. To create a vector from its components, use `Vector2d(Size2d(dx,dy))`. The three-argument Vector3d constructor takes components: `Vector3d(x,y,z)`.

Points, sizes, and vectors are compared with a tolerance. Points, sizes, and rectangles use the default tolerance of `IsEqual`, and vectors use 1.0e-10.

Shape Modeling
---------------
Building on the geometric primitives, geometric shapes can represent the shape of anything. Examples include the cross section of a beam and a parcel of land. Every shape is positioned on the XY plane by a hook point and oriented with a rotation angle.

Basic shapes can be modeled, such as rectangles, circles, circular segments, triangles, and a general polygon. Composite shapes comprised of multiple shapes can also be modeled. Composite shapes can include shapes with voids created by other shapes. 

Commonly used bridge beam shapes, such as Box Beams, Voided Slabs, UBeams, and others are provided.

The geometric properties of shapes can be computed. Shape properties including area, moment of inertia, centroid, and bounding box. Using the shape properties object, you can transform the geometric properties into a coordinate system of your choice.

Section Modeling
----------------
Shape modeling is exteneded to modeling of structural sections. The Section object models a collection of shapes and associated material properties. Shapes can be designated as structural elements and non-structural elements. Elastic properties, such as EA and EI, can be computed. Elastic properties can tranformed into shape properties.

Geometric Utilities
--------------------
Several geometric utility objects are implemented in this library. These objects perform geometric manipulations such as coordinate transformations, computing intersection points of line and circle, and generating coordinates.
 

## WBFL

This library is part of the \ref WBFL_Introduction "Washington Bridge Foundation Libraries (WBFL)". The conventions that apply to every WBFL library are in \ref WBFL_Implementor_Notes. It builds on \ref WBFL_System "System".
