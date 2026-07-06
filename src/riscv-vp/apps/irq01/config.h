/// @file   config.h
/// @brief  Application-specific configuration

#pragma once

// Preemption level width - MSB bits of IPRIO[7:0] for preemption level.
// Must match the uCLIC hardware configuration for this app.
#define UCLIC_LLEN              0

// App vector table span (subset of platform tables in linker.ld).
#define TRAP_IRQ_VECTOR_SIZE    256

// App exception vector span (subset of platform exc table; linker.ld reserves 32).
#define TRAP_EXC_VECTOR_SIZE    32
