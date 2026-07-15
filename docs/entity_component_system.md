# Entity Component System
A description of the program's entity component system (ECS). Much of the explanation and math is
heavily based on [this research paper](https://dl.acm.org/doi/10.1145/3763050).

## Terminology
**Component:** Datatype with specific values.  
**Component Schema:** Mapping of component labels to component types.  
**ECS:** Abbreviation for "entity component system".  
**Entity:** Unique identifier associated with component values.  
**Schedule:** Relation between systems.  
**State:** "Indexed family of partial mappings from entities to component values". REWORD  
**System:** Behaviour that mutates the state of the entities and/or components.  
**System Query:** condition for applying the system.  

## Introduction
Think of an ECS as a database table:
- Each row corresponds to an entity;
- Each column (aside from ID) corresponds to a component;
- Any query or logic run on the table is a system.

For example:
| Entity ID | Position | Colour |
|-----------|----------|--------|
| 0         | -        | Blue   |
| 1         | (0,0)    | -      |
| 2         | (2,3)    | Red    |

Here, each `Entity ID` is a different entity, `Position` and `Colour` are each components,
with some entities not having any.

## Implementation
### Entities

### Components
Component types are implemented using the standard `<type_traits>` library. To create a component type, create a struct, then set `is_component` to the `true_type` trait.

For example:
```C++
#include "ecs.hpp"

#include <type_traits>

struct Transform {
    float position[3];
    float rotation[3];
    float scale[3];
};

template<>
struct ecs::is_component<Transform> : public std::true_type {};
```

In the example above, we create a component called `Transform` and set the `is_component<Transform>` type trait to true.

### Systems
TODO: implement (q, function) pair.

Use function pointers or something.

### Queries
TODO: implement include, exclude, anyway, and (q and q').

### Mutations
TODO: implement attach, detach, (m * m'), v(E -> M), and nil.

### Schedule
TODO: implement conc(s), seq(s), (z || z'), and (z;z').
