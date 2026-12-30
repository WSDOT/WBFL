WBFL Geometry {#WBFL_Geometry}
================
Introduction
------------

This library provides geometric modeling services. It is a COM library over the native 
 \ref WBFL_GeomModel "GeomModel" library. It remains because other code still depends on it; 
 new code uses GeomModel.

This library provides Geometric Primitives services, Shape Modeling 
 services, and Geometric Utility classes.

Geometric Primitives
--------------------
Geometric primitive objects include points, lines, line segments, rectangles, 
 and vectors. Primitive objects are useful for a variety of things including 
 geometric calculations, geometric modeling, and graphics.

Shape Modeling
---------------
Building on the geometric primitives, this library provides objects 
 for modeling the shapes. Geometric shapes can represents the cross section 
 of a bridge beam or a parcel of land. Every shape has a hook point. The 
 hook point is a predefined location on the shape. The shapes position 
 on the XY plane can be managed by moving the location of the hook point.

Geometric properties can be computed for shapes as well. A shape properties 
 object represents these geometric properties. Using the shape properties 
 object, you can transform the geometric properties into a coordinate system 
 of your choice.

Native Shapes
-------------
A COM shape is a wrapper around a shape from the GeomModel library, or a collection of other COM shapes. 
 geomUtil::GetNativeShape gives a copy of the native shape, with its actual type and the same section 
 properties. Use it when a native library, such as RCSection, analyzes a COM shape. geomUtil::ConvertShape gives a 
 polygon instead. It is good enough for drawing, but it loses the voids of shapes that aren't an ICompositeShape 
 and the area of shapes that have no points, such as a GenericShape.

A COM shape in another library can be converted if it implements INativeShape or ICompositeShape.

Geometric Utilities
--------------------
Several geometric utility objects are implemented in this library. These 
 objects perform geometric manipulations such as coordinate transformations, 
 computing intersection points of line and circle, and generating coordinates. 
 Class factories are also provided to extend the capability of the geometric 
 utility objects.
 
 Examples
 ----------
 * @subpage WBFL_Geometry_Examples
 

## WBFL

This library is part of the \ref WBFL_Introduction "Washington Bridge Foundation Libraries (WBFL)". The conventions that apply to every WBFL library are in \ref WBFL_Implementor_Notes. It builds on \ref WBFL_Types "WBFLTypes".
