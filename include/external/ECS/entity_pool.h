#pragma once
#include"data_structure/array.h"

typedef struct
{
    // Entity -> Index in Dense for Component location (must be multiplied by component size, since dense is a byte array)
    Array* entities;
    Array* itest;
} Mint_Component_Pool;
