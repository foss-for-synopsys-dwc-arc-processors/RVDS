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

extern void* _uclic_trap_wrapper;           // [utvec.S] uCLIC trap entry point

static void exc_default_handler(void*);
static void irq_default_handler(void );

void* uclic_trap_vector[32+64] = {
    [ 0 ... 31] = exc_default_handler,      // 32 exception trap vectors
    [32 ... 95] = irq_default_handler,      // 64 interrupt trap vectors
};


/******************************************************************************
** RISC-V UIA uCLIC default trap handlers
******************************************************************************/


/**
** @name    void exc_default_handler(void *S)
** @brief   uCLIC default exception trap handler
*/
static void exc_default_handler(void *S) {
    unsigned int *s = (unsigned int*)S;
    ERROR("Unexpected exception trap %d@0x%x\n", s[20], s[17]);
    exit(-1);
}


/**
** @name    void irq_default_handler(void)
** @brief   uCLIC default interrupt trap handler
*/
static void irq_default_handler(void ) {
    ERROR("Unexpected interrupt trap\n");
    exit(-1);
}



/******************************************************************************
** RISC-V UIA uCLIC driver API implementation
******************************************************************************/

/**
** @name    int uclic_config(int mode, int llen)
** @brief   Set uCLIC operating mode and number of interrupt priority levels
*/
int uclic_config(int mode, int llen) {

    register void* xtvec = 0;

    switch (mode) {
        case UCLIC_MODE_PRIDIR: {
        
            __meid_base[UCLIC_DOMAINCFG]  = 0x00000100;     // enable domain delivery
            __meid_base[UCLIC_IDELIVERY] |= 0x80000000;     // set uCLIC delivery to PRIMARY
            __meid_base[UCLIC_IDELIVERY] |= (llen << 16);   // set uCLIC prio level length
            xtvec = &_uclic_trap_wrapper;                   // init X-mode trap vector
                        
            break;
        }
        case UCLIC_MODE_SECDIR:
        case UCLIC_MODE_SECVEC:
        case UCLIC_MODE_PRIVEC: 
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
** @name    int uclic_exc_config(int id, int config, void *handler)
** @brief   Configure uCLIC exception source
*/
int uclic_exc_config(int id, int sourcecfg, void *handler) {


    if (sourcecfg) {
        __csrs(CSR_MEDELEG, 1<<id);
    }
    uclic_trap_vector[id] = handler;

    return 0;
}


/**
** @name    int uclic_irq_config(int id, int config, void *handler)
** @brief   Configure uCLIC interrupt source
*/
int uclic_irq_config(int id, int sourcecfg, void *handler) {

    uclic_trap_vector[32+id] = handler;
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

