/*
**  @file   arch_mmio.h
**  @brief  RISC-V MMIO register interfaces 
**
**          Copyright (c) 2025-2026 Synopsys Inc.
**          SPDX-License-Identifier: Apache-2.0
*/



#pragma once

// uCLIC - micro Core Level Interrupt Controller

#define UCLIC_DOMAINCFG     (0)
#define UCLIC_SOURCECFG(i)  (i)

#define UCLIC_SETIPNUM      (0x1CDC>>2)
#define UCLIC_CLRIPNUM      (0x1DDC>>2)
#define UCLIC_SETIENUM      (0x1EDC>>2)
#define UCLIC_CLRIENUM      (0x1FDC>>2)

#define UCLIC_IDELIVERY     (0x4000>>2)
#define UCLIC_IFORCE        (0x4004>>2)
#define UCLIC_ITHRESHOLD    (0x4008>>2)
#define UCLIC_TOPI          (0x4018>>2)
#define UCLIC_CLAIMI        (0x401C>>2)

#define UCLIC_LTHRESHOLD    (0x4020>>2)


// APLIC - Advanced Platform Level Interrupt Controller

#define APLIC_HART0_BASE          0x40000000
#define APLIC_DOMAIN_OFFSET       0x10000

#define APLIC_M_DOMAIN_BASE       (APLIC_HART0_BASE + 0)
#define APLIC_S_DOMAIN_BASE       (APLIC_HART0_BASE + APLIC_DOMAIN_OFFSET)

#define APLIC_M_DOMAIN            0
#define APLIC_S_DOMAIN            1

#define APLIC_PAGE_BITS           12
#define APLIC_PAGE_SIZE           (1 << APLIC_PAGE_BITS)

#define APLIC_DOMAINCFG           0x0000
#define APLIC_SOURCECFG           0x0004
#define APLIC_MMSIADDRCFG         0x1BC0
#define APLIC_MMSIADDRCFGH        0x1BC4
#define APLIC_SMSIADDRCFG         0x1BC8
#define APLIC_SMSIADDRCFGH        0x1BCC
#define APLIC_SETIP               0x1C00
#define APLIC_SETIPNUM            0x1CDC
#define APLIC_IN_CLRIP            0x1D00
#define APLIC_CLRIPNUM            0x1DDC
#define APLIC_SETIE               0x1E00
#define APLIC_SETIENUM            0x1EDC
#define APLIC_CLRIE               0x1F00
#define APLIC_CLRIENUM            0x1FDC
#define APLIC_SETIPNUMLE          0x2000
#define APLIC_SETIPNUMBE          0x2004
#define APLIC_GENMSI              0x3000
#define APLIC_TARGET              0x3004

#define BIT(n)  (1U << (n))

/* Bit definitions */
#define APLIC_DOMAINCFG_BE_BIT              0ULL
#define APLIC_DOMAINCFG_BE_MASK             0x1
#define APLIC_DOMAINCFG_DM_BIT              2ULL
#define APLIC_DOMAINCFG_DM_MASK             0x1
#define APLIC_DOMAINCFG_IE_BIT              8ULL
#define APLIC_DOMAINCFG_IE_MASK             0x1
#define APLIC_DOMAINCFG_RO80_BIT            24ULL
#define APLIC_DOMAINCFG_RO80_MASK           0xFF

#define APLIC_SOURCECFG_CHILDIND_BIT        0ULL
#define APLIC_SOURCECFG_CHILDIND_MASK       0x3FF
#define APLIC_SOURCECFG_SM_BIT              0ULL
#define APLIC_SOURCECFG_SM_MASK             0x7
#define APLIC_SOURCECFG_D_BIT               10ULL
#define APLIC_SOURCECFG_D_MASK              0x1

enum source_mode {
	INACTIVE = 0, /* Inactive in this domain (and not delegated) */
	DETACHED = 1, /* Active, detached from the source wire */
	RESERVED1 = 2,
	RESERVED2 = 3,
	EDGE1 = 4, /* Active, edge-sensitive; interrupt asserted on rising edge */
	EDGE0 = 5, /* Active, edge-sensitive; interrupt asserted on falling edge */
	LEVEL1 = 6, /* Active, level-sensitive; interrupt asserted when high */
	LEVEL0 = 7 /* Active, level-sensitive; interrupt asserted when low */
};

#define APLIC_MMSIADDRCFGH_HIPPN_BIT        0ULL
#define APLIC_MMSIADDRCFGH_HIPPN_MASK       0xFFF
#define APLIC_MMSIADDRCFGH_LHXW_BIT         12ULL
#define APLIC_MMSIADDRCFGH_LHXW_MASK        0xF
#define APLIC_MMSIADDRCFGH_HHXW_BIT         16ULL
#define APLIC_MMSIADDRCFGH_HHXW_MASK        0x7
#define APLIC_MMSIADDRCFGH_LHXS_BIT         20ULL
#define APLIC_MMSIADDRCFGH_LHXS_MASK        0x7
#define APLIC_MMSIADDRCFGH_HHXS_BIT         24ULL
#define APLIC_MMSIADDRCFGH_HHXS_MASK        0x1F
#define APLIC_MMSIADDRCFGH_L_BIT            31ULL
#define APLIC_MMSIADDRCFGH_L_MASK           0x1

#define APLIC_SMSIADDRCFGH_HIPPN_BIT        0ULL
#define APLIC_SMSIADDRCFGH_HIPPN_MASK       0xFFF
#define APLIC_SMSIADDRCFGH_LHXS_BIT         20ULL
#define APLIC_SMSIADDRCFGH_LHXS_MASK        0x1FFF

#define APLIC_GENMSI_EIID_BIT               0ULL
#define APLIC_GENMSI_EIID_MASK              0x7FF
#define APLIC_GENMSI_BUSY_BIT               12ULL
#define APLIC_GENMSI_BUSY_MASK              0x1
#define APLIC_GENMSI_HARTIND_BIT            18ULL
#define APLIC_GENMSI_HARTIND_MASK           0x3FFF

#define APLIC_TARGETS_EIID_BIT              0ULL
#define APLIC_TARGETS_EIID_MASK             0x7FF
#define APLIC_TARGETS_RESERV_BIT            11ULL
#define APLIC_TARGETS_RESERV_MASK           0x1
#define APLIC_TARGETS_GUESTIND_BIT          12ULL
#define APLIC_TARGETS_GUESTIND_MASK         0x3F
#define APLIC_TARGETS_HARTIND_BIT           18ULL
#define APLIC_TARGETS_HARTIND_MASK          0x3FFF

// PLIC - Platform Level Interrupt Controller

#define PLIC_BASE               (0x0c000000)
#define PLIC_PRIORITY           (PLIC_BASE + 0x0)
#define PLIC_PENDING            (PLIC_BASE + 0x1000)
#define PLIC_MENABLE(hart)      (PLIC_BASE + 0x2000 + (hart)*0x100)
#define PLIC_SENABLE(hart)      (PLIC_BASE + 0x2080 + (hart)*0x100)
#define PLIC_MPRIORITY(hart)    (PLIC_BASE + 0x200000 + (hart)*0x2000)
#define PLIC_SPRIORITY(hart)    (PLIC_BASE + 0x201000 + (hart)*0x2000)
#define PLIC_MCLAIM(hart)       (PLIC_BASE + 0x200004 + (hart)*0x2000)
#define PLIC_SCLAIM(hart)       (PLIC_BASE + 0x201004 + (hart)*0x2000)

// CLINT - Core Local Interrupt Devices

#define MSIP_HART_0             (CONFIG_CLINT_BASE + 0x0000)
#define MSIP_HART_1             (CONFIG_CLINT_BASE + 0x0004)
#define MSIP_HART_2             (CONFIG_CLINT_BASE + 0x0008)
#define MSIP_HART_3             (CONFIG_CLINT_BASE + 0x000c)

#define MTIME_BASE              (CONFIG_CLINT_BASE + 0xbff8)
#define MTIME_LO                (MTIME_BASE + 0x0000)
#define MTIME_HI                (MTIME_BASE + 0x0004)
#define MTIME_CMP               (CONFIG_CLINT_BASE + 0x4000)

extern volatile long __mmio_base[];
extern volatile long __mmsi_base[];
extern volatile long __smsi_base[];

extern volatile long __meid_base[];
extern volatile long __seid_base[];
