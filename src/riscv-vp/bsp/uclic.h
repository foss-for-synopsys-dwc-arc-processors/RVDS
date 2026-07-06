/**
 * @file   uclic.h
 * @brief  uCLIC register layout: domain configuration and IDC structures
 * @author Alex Khorus <reosdev@gmail.com>
 */

#pragma once

#include <stdint.h>

#ifndef UCLIC_LLEN
#error "UCLIC_LLEN must be defined in app config.h"
#endif

// -- trigger mode (sourcecfg smode field) --
typedef enum {
    TRIG_INACTIVE = 0,
    TRIG_DETACHED = 1,
    TRIG_RISING   = 3,
    TRIG_EDGE1    = 4,
    TRIG_EDGE0    = 5,
    TRIG_LEVEL1   = 6,
    TRIG_LEVEL0   = 7,
} trig_mode_t;

// -- domaincfg (offset 0x0000) ---------------------------------------------
typedef union {
    uint32_t raw;
    struct {
        uint32_t dm:1;
        uint32_t :7;
        uint32_t ie:1;
        uint32_t :23;
    };
} uclic_domaincfg_t;

// -- sourcecfg[n] (offset 0x0004 + (n-1)*4) -------------------------------
typedef union {
    uint32_t raw;
    struct {
        uint32_t smode:3;
        uint32_t :7;
        uint32_t deleg:1;
        uint32_t :5;
        uint32_t iprio: (8 - UCLIC_LLEN);     // lower bits - intra-level priority (IPRIO byte)
#if UCLIC_LLEN > 0
        uint32_t level: UCLIC_LLEN;           // upper bits - preemption level (IPRIO byte)
#endif
        uint32_t :6;
        uint32_t ip:1;
        uint32_t ie:1;
    };
} uclic_sourcecfg_t;

// -- uCLIC domain configuration layout -------------------------------------
typedef volatile struct {
    union {
        uclic_domaincfg_t  domaincfg;                    // 0x0000 (also sourcecfg[0], reserved IID=0)
        uclic_sourcecfg_t  sourcecfg[1024];               // 0x0000 .. 0x0FFF
    };
    uint32_t           reserved_1000[0x337];              // 0x1000 .. 0x1CDB
    uint32_t           setipnum;                          // 0x1CDC
    uint32_t           reserved_1CE0[0x3F];               // 0x1CE0 .. 0x1DDB
    uint32_t           clripnum;                          // 0x1DDC
    uint32_t           reserved_1DE0[0x3F];               // 0x1DE0 .. 0x1EDB
    uint32_t           setienum;                          // 0x1EDC
    uint32_t           reserved_1EE0[0x3F];               // 0x1EE0 .. 0x1FDB
    uint32_t           clrienum;                          // 0x1FDC
} uclic_cfg_t;

// -- idelivery (IDC offset 0x00) -------------------------------------------
typedef union {
    uint32_t raw;
    struct {
        uint32_t enable:1;
        uint32_t :15;
        uint32_t llen:3;         // bits 18:16 - preemption level bit width
        uint32_t :13;
    };
} uclic_idelivery_t;

// -- ithreshold (IDC offset 0x08) ------------------------------------------
typedef union {
    uint32_t raw;
    struct {
        uint32_t threshold:8;
        uint32_t :24;
    };
} uclic_ithreshold_t;

// -- compli (IDC offset 0x10) ----------------------------------------------
typedef union {
    uint32_t raw;
    struct {
        uint32_t complete:1;
        uint32_t :31;
    };
} uclic_compli_t;

// -- topi (IDC offset 0x18) ------------------------------------------------
typedef union {
    uint32_t raw;
    struct {
        uint32_t iid:8;
        uint32_t :24;
    };
} uclic_topi_t;

// -- claimi (IDC offset 0x1C) ----------------------------------------------
typedef union {
    uint32_t raw;
    struct {
        uint32_t iid:8;
        uint32_t :24;
    };
} uclic_claimi_t;

// -- uCLIC IDC layout (base 0x40004000) ------------------------------------
typedef volatile struct {
    uclic_idelivery_t   idelivery;   // 0x00
    uint32_t            reserved_04; // 0x04 (clripnum alias)
    uclic_ithreshold_t  ithreshold;  // 0x08
    uint32_t            reserved_0C; // 0x0C (clrienum alias)
    uclic_compli_t      compli;      // 0x10
    uint32_t            iforce;      // 0x14
    uclic_topi_t        topi;        // 0x18
    uclic_claimi_t      claimi;      // 0x1C
} uclic_idc_t;

// -- Base pointers (volatile MMIO) -----------------------------------------
#define UCLIC_CFG   ((uclic_cfg_t *)0x40000000)
#define UCLIC_IDC   ((uclic_idc_t *)0x40004000)



