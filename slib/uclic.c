/***
** @file    uclic.c
** @brief   RISC-V Unified Interrupt Architecture - uCLIC Driver API
**
** @author  Alexey Khomich <reosdev@gmail.com>
**
**          Copyright (c) 2025-2026 Synopsys Inc.
**          SPDX-License-Identifier: Apache-2.0
***/

#include "arch/arch.h"
#include "semihost.h"
#include "printf.h"
#include "uclic.h"

// #undef  TRACE
// #define TRACE(...)


/******************************************************************************
** RISC-V UIA uCLIC default trap handlers
******************************************************************************/


/**
** @name    void exc_default_handler(void)
** @brief   uCLIC default exception trap handler
*/
void exc_default_handler(void) {
    ERROR("Unexpected exception trap\n");
    exit(-1);
}


/**
** @name    void irq_default_handler(void)
** @brief   uCLIC default interrupt trap handler
*/
void irq_default_handler(void) {
    ERROR("Unexpected interrupt trap\n");
    exit(-1);
}



/******************************************************************************
** RISC-V UIA uCLIC driver API implementation
******************************************************************************/

/**
** @name    int uclic_config(int mode, int llen, void *tvec)
** @brief   Set uCLIC operating mode and number of interrupt priority levels
*/
int uclic_config(int mode, int llen, void *tvec) {

    register unsigned long xtvec = (unsigned long)tvec;

    switch (mode) {
        case UCLIC_MODE_NEST_DIR: {

            __meid_base[UCLIC_DOMAINCFG]  = 0x00000100;     // enable domain delivery
            __meid_base[UCLIC_IDELIVERY] |= (llen << 16);   // set uCLIC prio level length
            xtvec |= UCLIC_MODE_NEST_DIR;                     // mtvec.MODE = NEST_DIR

            break;
        }
        case UCLIC_MODE_NEST_VEC: {

            __meid_base[UCLIC_DOMAINCFG]  = 0x00000100;     // enable domain delivery
            __meid_base[UCLIC_IDELIVERY] |= (llen << 16);   // set uCLIC prio level length
            xtvec |= UCLIC_MODE_NEST_VEC;                     // mtvec.MODE = NEST_VEC

            break;
        }
        case UCLIC_MODE_DIR:
        case UCLIC_MODE_VEC:
        default: {

            ERROR("uCLIC mode x%x is not yet supported\n", mode);
            exit(-1);
        }
    }

    __csrw(CSR_MTVEC, xtvec);

    TRACE("          mtvec: 0x%lx\n", (unsigned long)(xtvec));
    TRACE("uCLIC domaincfg: 0x%lx\n", __meid_base[UCLIC_DOMAINCFG]);
    TRACE("uCLIC idelivery: 0x%lx\n", __meid_base[UCLIC_IDELIVERY]);

    return 0;
}


/**
** @name    int uclic_enable(int enable)
** @brief   Enable/disable uCLIC IDC delivery (to hart)
*/
int uclic_enable(int enable) {

    if (enable) {
        __meid_base[UCLIC_IDELIVERY] |= 0x00000001;     // IDC delivery (enable)
    }
    else {
        __meid_base[UCLIC_IDELIVERY] &= ~0x00000001;    // IDC delivery (disable)
    }

    TRACE("uCLIC idelivery: 0x%lx\n", __meid_base[UCLIC_IDELIVERY]);

    return 0;
}


/**
** @name    int uclic_threshold(int ithreshold)
** @brief   Set software interrupt threshold
*/
int uclic_threshold(int ithreshold) {

    __meid_base[UCLIC_ITHRESHOLD] = ithreshold;

    return 0;
}


/**
** @name    int uclic_irq_config(int id, int config)
** @brief   Configure uCLIC interrupt source
*/
int uclic_irq_config(int id, int sourcecfg) {

    __meid_base[id] = sourcecfg;

    if (sourcecfg < 0)
        __meid_base[UCLIC_SETIENUM] = id;
    else
        __meid_base[UCLIC_CLRIENUM] = id;

    TRACE("sourcecfg#%d: 0x%lx\n", id, __meid_base[id]);

    return 0;
}


/**
** @name    nt uclic_irq_enable(int id, int enable)
** @brief   Enable/disable uCLIC interrupt source
*/
int uclic_irq_enable(int id, int enable) {
    if (enable) {
        __meid_base[UCLIC_SETIENUM] = id;
    }
    else {
        __meid_base[UCLIC_CLRIENUM] = id;
    }

    TRACE("uCLIC idelivery: 0x%lx\n", __meid_base[UCLIC_IDELIVERY]);

    return 0;
}


/**
** @name    int uclic_irq_inject(int type, int id)
** @brief   Inject uCLIC interrupt (via setipnum register)
*/
int uclic_irq_inject(int id) {
    __meid_base[UCLIC_SETIPNUM] = id;
    return 0;
}

