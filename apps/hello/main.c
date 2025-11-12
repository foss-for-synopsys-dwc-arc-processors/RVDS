/*
** @file    main.c
** @brief   RISC-V Virtual Platform trivial "Hello World" Demo Application
**
** @author  Alexey Khomich <reosdev@gmail.com>
**
**          Copyright (c) 2025-2026 Synopsys Inc.
**          SPDX-License-Identifier: Apache-2.0
**/

#include "semihost.h"
#include "printf.h"

/// @fn     int main(void )
/// @brief  Application main function
int main(void)
{
        printf("Hello world!\n");
        exit(0);
}
