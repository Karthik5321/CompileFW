# Semantic Representation – Type Concept

This document captures the current design thinking for CompileFW's semantic
representation layer, starting with the concept of `Type`. It is a design
note, not an implementation spec — implementation should follow once the
model below stabilizes.

## Two areas of semantics

We divide semantics into two broad areas:

- **Memory Semantics** – how program entities exist, are stored, and are
  accessed.
- **Code Semantics** – how program entities behave and how program execution
  flows.

We are currently focusing on Memory Semantics, starting with the concept of
`Type`.

## Type

A type is not only a label such as `int`, `float`, or `string`.
Fundamentally, a type defines how a value is represented and what semantic
boundaries apply to that value.

A type may define:

- Memory size
- Memory representation and layout
- Value range
- Encoding
- Valid states
- Allowed operations
- Assignment rules
- Conversion rules
- Compatibility rules
- Overflow behavior
- Precision and special values, where applicable

Therefore, a type can be understood as:

```
Type
├── Representation
│   ├── Size
│   ├── Memory Layout
│   └── Encoding
│
├── Properties
│   ├── Value Range
│   ├── Valid States
│   ├── Precision
│   └── Special Values
│
└── Boundaries / Constraints
    ├── Allowed Operations
    ├── Assignment Rules
    ├── Conversion Rules
    ├── Compatibility Rules
    └── Overflow Behavior
```

## Primitive Types

Primitive types generally do not contain user-defined behavior such as
methods, but they still contain significant semantic properties and
boundaries.

For example, an integer type may define:

- Its memory size
- Signed or unsigned representation
- Minimum and maximum values
- Arithmetic operations
- Comparison operations
- Conversion rules
- Overflow behavior

Thus, a primitive type is better understood as:

> A definition of a fundamental value representation together with its
> properties and semantic boundaries.

## Evolution to Structured and Class Types

The concept of type can expand from primitive values to structured values.

```
Primitive Type
    ↓
Structured Type / Record
    ↓
Class Type
```

A structured type combines multiple typed values and defines their layout.

A class extends the type concept by defining:

- Fields or properties
- Methods
- Access rules
- Relationships with other types
- Inheritance or interfaces
- Other language-specific semantics

Therefore, a class can be viewed as a richer form of type:

```
Class Type
=
Representation
+ Properties
+ Boundaries
+ Structured Fields
+ Behavior
+ Type Relationships
```

## Static and Dynamic Typing

Both statically typed and dynamically typed languages require type
information. The difference is mainly *where* the type information is
associated.

In a statically typed language:

```
Variable
├── Name
├── Scope
├── Fixed Type
└── Value
```

In a dynamically typed language, a variable is conceptually more flexible
and can reference objects of different types over time:

```
Variable
├── Name
├── Scope
└── Reference
     ↓
   Object
   ├── Type
   ├── Properties
   ├── Layout / Size
   └── Data
```

This means that **Variable, Type, and Object should be treated as separate
concepts** in the semantic representation. A dynamically typed variable may
change the type of object it references, while the objects themselves still
require type information and memory representation.

## Current Conclusion

For the semantic representation framework, `Type` belongs primarily to
Memory Semantics because it describes how values are represented,
constrained, and interpreted.

The current conceptual model is:

```
Semantic Representation
│
├── Memory Semantics
│   ├── Type
│   │   ├── Representation
│   │   ├── Properties
│   │   └── Boundaries
│   │
│   ├── Variable
│   ├── Reference
│   ├── Scope
│   ├── Access
│   └── Object
│
└── Code Semantics
    ├── Expressions
    ├── Operations
    ├── Function Calls
    ├── Control Flow
    └── Side Effects
```

This is the current foundation. Each Memory Semantics component
(`Variable`, `Reference`, `Scope`, `Access`, `Object`) can be expanded
further in follow-up notes.
