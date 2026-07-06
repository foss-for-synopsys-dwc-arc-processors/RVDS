/// @file   stdio.h
/// @brief  Minimal unbuffered stdio implementation for riscv-vp

#pragma once

#include <stddef.h>
#include <stdarg.h>
#include "syscall.h"

#define STDIO_MAX_FILES 16

#define STDIO_F_READ  0x01
#define STDIO_F_WRITE 0x02
#define STDIO_F_EOF   0x04
#define STDIO_F_ERR   0x08

typedef struct {
    int fd;
    unsigned char flags;
} FILE;

#define SEEK_SET 0
#define SEEK_CUR 1
#define SEEK_END 2

#define EOF (-1)

extern FILE stdin;
extern FILE stdout;
extern FILE stderr;

extern FILE *fopen(const char *pathname, const char *mode);
extern int fclose(FILE *stream);
extern int fputc(int c, FILE *stream);
extern int fgetc(FILE *stream);
extern int fputs(const char *s, FILE *stream);
extern char *fgets(char *s, int n, FILE *stream);
extern size_t fwrite(const void *ptr, size_t size, size_t nmemb, FILE *stream);
extern size_t fread(void *ptr, size_t size, size_t nmemb, FILE *stream);
extern int fflush(FILE *stream);
extern int fseek(FILE *stream, long offset, int whence);
extern long ftell(FILE *stream);
extern int feof(FILE *stream);
extern int ferror(FILE *stream);
extern int getchar(void);
extern int putc(int c, FILE *stream);
extern int putchar(int c);
extern int getc(FILE *stream);
extern int puts(const char *s);
extern int fileno(FILE *stream);
extern void clearerr(FILE *stream);

// printf-family (printf.c)
extern int printf(const char *fmt, ...);
extern int sprintf(char *buf, const char *fmt, ...);
extern int snprintf(char *buf, size_t n, const char *fmt, ...);
extern int fprintf(FILE *stream, const char *fmt, ...);
extern int vsnprintf(char *buf, size_t size, const char *fmt, va_list ap);
extern int vprintf(const char *fmt, va_list ap);
extern int vfprintf(FILE *stream, const char *fmt, va_list ap);
