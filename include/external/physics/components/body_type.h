#pragma once

typedef enum
{
    MINT_BODY_KINEMATICS,
    MINT_BODY_DYNAMIC,
    MINT_BODY_STATIC
} Mint_Body_Kind;

typedef struct
{
    Mint_Body_Kind body_type;
} Body_Type_Component;

