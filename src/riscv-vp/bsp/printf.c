/**
 * @file   printf.c
 * @brief  compact printf() / fprintf() / sprintf() / snprintf() implementation
 * @author Alex Khorus <reosdev@gmail.com>
 */


#include <stdint.h>
#include <stdarg.h>
#include <stddef.h>

#include "stdio.h"

/**
 * @brief  Convert an unsigned integer to a string in the given base.
 *
 * Fills the buffer with the string representation of `number` in the specified
 * `base` (2-16), then reverses it in-place. Digits above 9 are represented as
 * lowercase letters 'a'-'f'.
 *
 * @param[in]  number  The value to convert.
 * @param[in]  base    The numeric base (e.g., 10 for decimal, 16 for hex).
 * @param[out] buf     Buffer to write the result into (must be large enough
 *                     for the full representation plus NUL terminator).
 * @return     int Number of characters written to `buf` (excluding NUL).
 */
static inline int itoa_buf(unsigned long long number, unsigned base, char *buf)
{
    char *p = buf;

    if (number == 0) {
        *p++ = '0';
        return p - buf;
    }

    while (number > 0) {
        unsigned int rem = number % base;
        *p++ = (rem < 10) ? (rem + '0') : (rem - 10 + 'a');
        number /= base;
    }

    int count = p - buf;

    char *start = buf, *end = p - 1;
    while (start < end) {
        char tmp = *start;
        *start++ = *end;
        *end-- = tmp;
    }

    return count;
}

/**
 * @brief  Emit a repeated character via a write callback.
 *
 * @param[in]  ctx     Callback context (FILE* or buf_state*).
 * @param[in]  c      The character to emit.
 * @param[in]  count  Number of times to emit the character.
 * @param[in]  cb     Write callback function.
 */
typedef void (*write_fn)(void *ctx, char c, int count);

static inline void emit_char(void *ctx, char c, int count, write_fn cb)
{
    if (count > 0)
        cb(ctx, c, count);
}

/**
 * @brief  Emit up to `n` characters from a string via a write callback.
 *
 * @param[in]  ctx     Callback context (FILE* or buf_state*).
 * @param[in]  s   The string to emit.
 * @param[in]  n   Maximum number of characters to emit.
 * @param[in]  cb     Write callback function.
 */
static inline void emit_str(void *ctx, const char *s, int n, write_fn cb)
{
    for (int i = 0; i < n && s[i]; i++)
        cb(ctx, s[i], 1);
}

/**
 * @brief  Buffer state for vsnprintf-style output.
 */
typedef struct {
    char *buf;       /* destination buffer (NULL = discard) */
    size_t size;     /* total buffer size */
    size_t written;  /* chars written so far (excl. NUL) */
} buf_state;

/**
 * @brief  Write callback for buffer output (vsnprintf).
 */
static void buf_write(void *ctx, char c, int count)
{
    buf_state *bs = (buf_state *)ctx;
    for (int i = 0; i < count; i++) {
        if (bs->written < bs->size) {
            bs->buf[bs->written] = c;
        }
        bs->written++;
    }
}

/**
 * @brief  Write callback for stream output (vfprintf).
 */
static void stream_write(void *ctx, char c, int count)
{
    FILE *f = (FILE *)ctx;
    for (int i = 0; i < count; i++) {
        fputc(c, f);
    }
}

/**
 * @brief  Internal printf core: formats using a va_list and write callback.
 *
 * Parses the format string `fmt` character by character. Runs characters
 * through the write callback until a '%' is encountered. The '%' triggers
 * parsing of optional width, flags, and length modifiers before dispatching
 * to the appropriate type handler (c, s, d, u, o, x, p, %%).
 *
 * @param[in]  ctx  Write callback context (FILE* or buf_state*).
 * @param[in]  cb   Write callback function.
 * @param[in]  fmt  The format string.
 * @param[in]  ap   va_list opened by the caller.
 * @return     int Total characters that would be written (excluding NUL).
 */
#pragma GCC push_options
#pragma GCC optimize ("no-tree-loop-distribute-patterns")
static int _printf_core(void *ctx, write_fn cb, const char *fmt, va_list ap)
{
    const char *s;
    unsigned ch;
    unsigned long long num;
    unsigned int width;
    int base, lflag;
    int spec;
    int total = 0;

    for (;;) {
        /* Print literal characters until '%' */
        for (ch = *(const unsigned char *) fmt; ch != '%'; ch = *(const unsigned char *)++fmt) {
            if (ch == '\0')
                return total;
            cb(ctx, (char)ch, 1);
            total++;
        }
        fmt++;

        /* Parse format flags */
        width = 0;
        lflag = 0;
        int zero_pad = 0;
        int left_align = 0;

        for (;;) {
            ch = *(const unsigned char *) fmt;
            if (ch == '-') {
                left_align = 1;
                fmt++;
            } else if (ch == '0') {
                zero_pad = 1;
                fmt++;
            } else {
                break;
            }
        }

        /* Parse width digits or * */
        while (ch >= '0' && ch <= '9') {
            width = width * 10 + (ch - '0');
            fmt++;
            ch = *(const unsigned char *) fmt;
        }
        if (ch == '*') {
            int width_signed = va_arg(ap, int);
            fmt++;
            ch = *(const unsigned char *) fmt;
            if (width_signed < 0) {
                left_align = 1;
                width = (unsigned int)(-width_signed);
            } else {
                width = (unsigned int)width_signed;
            }
        }

        /* Parse length modifiers */
        while ((ch = *(const unsigned char *) fmt) == 'l') {
            lflag++;
            fmt++;
        }

        /* Fetch the format specifier */
        spec = *(const unsigned char *) fmt++;

        switch (spec) {
            /* character */
            case 'c':
            {
                int c = va_arg(ap, int);
                int cw = width > 1 ? width - 1 : 0;
                if (cw > 0 && !left_align) emit_char(ctx, ' ', cw, cb);
                cb(ctx, (char)c, 1);
                if (cw > 0 && left_align) emit_char(ctx, ' ', cw, cb);
                total += width > 0 ? width : 1;
                break;
            }

            /* string */
            case 's':
            {
                unsigned int slen;
                if ((s = va_arg(ap, char *)) == NULL)
                    s = "(null)";
                slen = 0;
                while (s[slen])
                    slen++;
                if (width > slen) {
                    if (left_align) {
                        emit_str(ctx, s, (int)slen, cb);
                        emit_char(ctx, ' ', (int)(width - slen), cb);
                    } else {
                        emit_char(ctx, ' ', (int)(width - slen), cb);
                        emit_str(ctx, s, (int)slen, cb);
                    }
                } else {
                    emit_str(ctx, s, (int)slen, cb);
                }
                total += width > slen ? width : (int)slen;
                break;
            }

            /* (signed) decimal / hex / octal */
            case 'd':
            case 'u':
            case 'o':
            case 'x':
                if (spec == 'd') base = 10;
                else if (spec == 'u') base = 10;
                else if (spec == 'o') base = 8;
                else base = 16;

                {
                    long long signed_val = 0;
                    if (spec == 'd') {
                        if (lflag >= 2) {
                            /*
                             * RV32 workaround: va_arg(ap, long long) aligns
                             * the argument pointer to 8 bytes, which can
                             * misread the value when %lld follows an odd
                             * number of 32-bit args.  Read two consecutive
                             * 32-bit words instead; the register save area
                             * is always packed as 4-byte slots so this
                             * correctly reconstructs the original value.
                             */
                            unsigned int lo = va_arg(ap, unsigned int);
                            int hi = va_arg(ap, int);
                            signed_val = ((long long)hi << 32) | lo;
                        }
                        else if (lflag == 1) signed_val = va_arg(ap, long);
                        else signed_val = va_arg(ap, int);

                        if (signed_val < 0)
                            num = -(unsigned long long)signed_val;
                        else
                            num = (unsigned long long)signed_val;
                    } else {
                        if (lflag >= 2) {
                            /*
                             * RV32 workaround - same issue as %lld above:
                             * read two consecutive 32-bit words instead of
                             * using va_arg(ap, unsigned long long) directly.
                             */
                            unsigned int lo = va_arg(ap, unsigned int);
                            unsigned int hi = va_arg(ap, unsigned int);
                            num = ((unsigned long long)hi << 32) | lo;
                        }
                        else if (lflag == 1) num = va_arg(ap, unsigned long);
                        else num = va_arg(ap, unsigned int);
                    }

                    char digits[20];
                    unsigned int ndigits = itoa_buf(num, base, digits);
                    int has_sign = (spec == 'd' && signed_val < 0);
                    int total_field = ndigits + has_sign;
                    int pad_count = width > total_field ? width - total_field : 0;

                    if (left_align) {
                        if (has_sign) cb(ctx, '-', 1);
                        for (unsigned int i = 0; i < ndigits; i++)
                            cb(ctx, digits[i], 1);
                        if (pad_count) emit_char(ctx, ' ', pad_count, cb);
                    } else {
                        if (pad_count) {
                            if (zero_pad && !has_sign)
                                emit_char(ctx, '0', pad_count, cb);
                            else
                                emit_char(ctx, ' ', pad_count, cb);
                        }
                        if (has_sign) cb(ctx, '-', 1);
                        for (unsigned int i = 0; i < ndigits; i++)
                            cb(ctx, digits[i], 1);
                    }
                    total += total_field + pad_count;
                }
                break;

            /* pointer */
            case 'p':
            {
                char digits[16];
                unsigned long long addr = (uintptr_t)va_arg(ap, void *);
                cb(ctx, '0', 1);
                cb(ctx, 'x', 1);
                int n = itoa_buf(addr, 16, digits);
                for (int i = 0; i < 8 - n; i++)
                    cb(ctx, '0', 1);
                for (int i = 0; i < n; i++)
                    cb(ctx, digits[i], 1);
                total += 10;
                break;
            }

            /* escaped '%' character */
            case '%':
                if (width > 1)
                    emit_char(ctx, '%', width - 1, cb);
                cb(ctx, '%', 1);
                total += width > 0 ? width : 1;
                break;

            /* unrecognized */
            default:
                cb(ctx, '%', 1);
                fmt--;
                total++;
                break;
        }
    }
}
#pragma GCC pop_options

/**
 * @brief  Print a formatted string to stdout.
 *
 * @param[in] fmt  The format string.
 * @return     int Number of characters printed.
 */
int printf(const char *fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);

    int n = _printf_core(&stdout, stream_write, fmt, ap);

    va_end(ap);
    return n;
}

/**
 * @brief  Format a string into a buffer without writing to any stream.
 *
 * Writes at most `size - 1` characters to `buf`, then appends a NUL
 * terminator.  If `size` is zero, `buf` may be NULL and no bytes are
 * written (a NUL is still conceptually appended).  The function returns
 * the number of characters that *would* have been written if the buffer
 * were large enough (always excluding the trailing NUL).
 *
 * @param[in]  buf  Destination buffer (may be NULL if size == 0).
 * @param[in]  size Maximum number of bytes to write (including NUL).
 * @param[in]  fmt  The format string.
 * @param[in]  ap   va_list opened on behalf of `fmt`.
 * @return     int Total characters that would be written (excluding NUL).
 */
int vsnprintf(char *buf, size_t size, const char *fmt, va_list ap)
{
    buf_state bs;
    bs.buf = buf;
    bs.size = size;
    bs.written = 0;

    _printf_core(&bs, buf_write, fmt, ap);

    /* Ensure NUL termination */
    if (size > 0 && bs.written < size) {
        buf[bs.written] = '\0';
    } else if (size > 0) {
        buf[size - 1] = '\0';
    }

    return (int)bs.written;
}

/**
 * @brief  Format a string into a buffer.
 *
 * @param[out] buf  Destination buffer.
 * @param[in]  fmt  The format string.
 * @param[in]  ...  Format arguments.
 * @return     int Number of characters written (excluding NUL).
 */
int sprintf(char *buf, const char *fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);

    int n = vsnprintf(buf, (size_t)-1, fmt, ap);

    va_end(ap);
    return n;
}

/**
 * @brief  Format a string into a buffer with size limit.
 *
 * @param[out] buf  Destination buffer.
 * @param[in]  n    Maximum number of bytes to write (including NUL).
 * @param[in]  fmt  The format string.
 * @param[in]  ...  Format arguments.
 * @return     int Number of characters written (excluding NUL).
 */
int snprintf(char *buf, size_t n, const char *fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);

    int result = vsnprintf(buf, n, fmt, ap);

    va_end(ap);
    return result;
}

/**
 * @brief  Print a formatted string to stdout.
 *
 * @param[in] fmt  The format string.
 * @param[in] ap   va_list opened on behalf of `fmt`.
 * @return     int Number of characters printed.
 */
int vprintf(const char *fmt, va_list ap)
{
    return _printf_core(&stdout, stream_write, fmt, ap);
}

/**
 * @brief  Print a formatted string to a stream.
 *
 * @param[in] stream  The target stream.
 * @param[in] fmt     The format string.
 * @param[in] ...     Format arguments.
 * @return     int Number of characters written, or -1 on error.
 */
int fprintf(FILE *stream, const char *fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);

    int n = _printf_core(stream, stream_write, fmt, ap);

    va_end(ap);
    return n;
}

/**
 * @brief  Print a formatted string to a stream.
 *
 * @param[in] stream  The target stream.
 * @param[in] fmt     The format string.
 * @param[in] ap      va_list opened on behalf of `fmt`.
 * @return     int Number of characters written, or -1 on error.
 */
int vfprintf(FILE *stream, const char *fmt, va_list ap)
{
    return _printf_core(stream, stream_write, fmt, ap);
}
