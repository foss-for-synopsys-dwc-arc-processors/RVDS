/*
** @file    arch_type.h
** @brief   RISC-V data type definitions
**
**          Copyright (c) 2025-2026 Synopsys Inc.
**          SPDX-License-Identifier: Apache-2.0
*/

#pragma once

/* RV32 scalar data types */

typedef signed long long    s64_t;
typedef signed long         s32_t;
typedef signed short        s16_t;
typedef signed char         s8_t;

typedef unsigned long long  u64_t;
typedef unsigned long       u32_t;
typedef unsigned short      u16_t;
typedef unsigned char       u8_t;

typedef unsigned long       reg32_t;

/* RV32 vector data types */

typedef union v64_u {
    u8_t        u8[8];
    u16_t       u16[4];
    u32_t       u32[2];
    u64_t       u64;
} v2u32_t, v4u16_t, v8u8_t, *p2u32_t, *p4u16_t, *p8u8_t;

typedef union v32_u {
    u8_t        u8[4];
    u16_t       u16[2];
    u32_t       u32;
} v2u16_t, v4u8_t, *p2u16_t, *p4u8_t;
