#pragma once

// shouldnt this... just be the body types? what are my broad sources?
// i feel like its not easy to do thi lol
typedef enum
{
    MINT_COLLISION_WORLD    = 1 << 0,
    MINT_COLLISION_BODY     = 1 << 1,
    MINT_COLLISION_TRIGGER  = 1 << 2,
    MINT_COLLISION_SENSOR   = 1 << 3

} Collision_Source;

typedef struct
{
    Collision_Source source;
    Collision_Source filter;
} Collision_Component;

