/**
** @file   printf.h
** @brief  compact printf() header file
**
** @author  Alexey Khomich <reosdev@gmail.com>
**
**          Copyright (c) 2025-2026 Synopsys Inc.
**          SPDX-License-Identifier: Apache-2.0
*/

#pragma once

/* print module API */

extern int  printf(const char* fmt, ...);
extern int  puts(const char* str);

/* helpers */

#define ANSI_COLOR_RED     "\x1b[31m"
#define ANSI_COLOR_GREEN   "\x1b[32m"
#define ANSI_COLOR_YELLOW  "\x1b[33m"
#define ANSI_COLOR_BLUE    "\x1b[34m"
#define ANSI_COLOR_MAGENTA "\x1b[35m"
#define ANSI_COLOR_CYAN    "\x1b[36m"
#define ANSI_COLOR_RESET   "\x1b[0m"

#define VA_ARGS(...)            , ##__VA_ARGS__

#define CASE(__idx__)           printf("%s:%d:%s() " ANSI_COLOR_GREEN "CASE #%d" ANSI_COLOR_RESET "\n", __FILE__, __LINE__, __func__, __idx__)
#define TRACE(__fmt__, ...)     printf("%s:%d:%s() " ANSI_COLOR_BLUE "trace" ANSI_COLOR_RESET ": " __fmt__, __FILE__, __LINE__, __func__ VA_ARGS(__VA_ARGS__))
#define ERROR(__fmt__, ...)     printf("%s:%d:%s():" ANSI_COLOR_RED "error" ANSI_COLOR_RESET ": " __fmt__, __FILE__, __LINE__, __func__ VA_ARGS(__VA_ARGS__))
#define WARNING(__fmt__, ...)   printf("%s:%d:%s():" ANSI_COLOR_MAGENTA "warning" ANSI_COLOR_RESET ": " __fmt__, __FILE__, __LINE__, __func__ VA_ARGS(__VA_ARGS__))
