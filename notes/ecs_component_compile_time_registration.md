I ran into some troubles with the register component pool.
Its fundamentally flawed because it needs mint ECS to be initialized, but I was originally just hoping to have it somehow occur at compile time. Itll never work. For now, Im just going to hard code some things within ECS init. I think theres 2 pretty good solutions to this problem:
1) Build/Compile time pre-processor around C: recursive search through components/ folders found in the headers, and look for a specific function call and then just copy the args into a struct array
2) Config Parsing (same idea, just central to a single config)
I just had some ephifanies, and ai generated some notes (see 'ecs_build.md')
## TODO: Automatic ECS Component Registration

Right now `entity_registry.c` hard-codes registration for every component:

```c
MINT_ECS_REGISTER_COMPONENT_POOL(Transform, 1000000000);
MINT_ECS_REGISTER_COMPONENT_POOL(Rectangle, 1000000);
MINT_ECS_REGISTER_COMPONENT_POOL(Rectangle_Drawable, 1000000);
MINT_ECS_REGISTER_COMPONENT_POOL(Rectangle_Uniform, 0);
```

This means the registry implementation has to include every component header. That's fine for now, but eventually users should not have to modify some random ECS `.c` file whenever they add a component.

The X-macro component list should remain the source of truth:

```c
#define MINT_COMPONENT_LIST \
    X(Transform) \
    X(Rectangle) \
    X(Rectangle_Drawable) \
    X(Rectangle_Uniform)
```

Eventually, add build tooling that:

1. Reads the X-macro component list.
2. Finds the corresponding component structs in the codebase.
3. Determines the compiled `sizeof()` and `alignof()` for each component.
4. Generates an internal/hidden JSON file containing this metadata.
5. Stores that file somewhere gitignored and outside the user's normal configuration.

Example generated metadata:

```json
{
    "Transform": [8, 4],
    "Rectangle": [8, 4],
    "Rectangle_Drawable": [16, 4],
    "Rectangle_Uniform": [32, 4]
}
```

The user-facing configuration should only contain the values they actually control: maximum component counts.

Example:

```json
{
    "Transform": 1000000000,
    "Rectangle": 1000000,
    "Rectangle_Drawable": 1000000,
    "Rectangle_Uniform": 0
}
```

During `mint_ECS_init()`:

```text
X-macro entry
    ↓
load generated size/align metadata
    ↓
load user-configured max
    ↓
mint_ECS_register_component_pool(...)
```

Conceptually:

```c
mint_ECS_register_component_pool(
    Mint_Transform,
    generated_size,
    generated_align,
    user_max
);
```

This keeps the responsibilities separate:

* X-macro → which components exist
* Build system → compiled component metadata (`size`, `align`)
* User config → component capacity (`max`)
* ECS initialization → creates the actual runtime pools

The generated metadata is an implementation detail and should not need to be edited by users.



