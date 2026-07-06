/**
 * @file   stdio.c
 * @brief  Minimal unbuffered stdio implementation for riscv-vp
 */

#include <stdint.h>
#include "syscall.h"
#include "stdio.h"

static FILE file_table[STDIO_MAX_FILES];

FILE stdin  = { 0, STDIO_F_READ };
FILE stdout = { 1, STDIO_F_WRITE };
FILE stderr = { 2, STDIO_F_WRITE };

static int parse_mode(const char *mode, int *flags, int *writable, int *readable) {
    int append = 0;
    *writable = 0;
    *readable = 0;

    switch (mode[0]) {
        case 'r':
            *flags = 0x0000;  /* RDONLY */
            *readable = 1;
            break;
        case 'w':
             *flags = 0x0601;  /* WRONLY | CREAT | TRUNC */
            *writable = 1;
            break;
        case 'a':
            *flags = 0x0008;  /* APPEND */
            *writable = 1;
            append = 1;
            break;
        default:
            return -1;
    }

    if (mode[1] == '+') {
        *writable = 1;
        *readable = 1;
        if (mode[0] == 'r') {
            *flags = 0x0002;  /* RDWR */
        } else if (mode[0] == 'w') {
            *flags = 0x0602;  /* RDWR | CREAT | TRUNC */
        } else if (mode[0] == 'a') {
            *flags = 0x020a;  /* RDWR | APPEND | CREAT */
        }
    }

    if (append) {
        *flags |= 0x0008;  /* APPEND */
    }

    return 0;
}

static FILE *alloc_file_slot(void) {
    for (int i = 0; i < STDIO_MAX_FILES; i++) {
        if (file_table[i].fd < 0 || (file_table[i].flags & (STDIO_F_READ | STDIO_F_WRITE)) == 0) {
            return &file_table[i];
        }
    }
    return NULL;
}

FILE *fopen(const char *pathname, const char *mode) {
    int flags, writable, readable;
    int fd;
    FILE *f;

    if (parse_mode(mode, &flags, &writable, &readable) != 0) {
        return NULL;
    }

    fd = _semihost_open(pathname, flags, 0666);
    if (fd < 0) {
        return NULL;
    }

    f = alloc_file_slot();
    if (f == NULL) {
        _semihost_close(fd);
        return NULL;
    }

    f->fd = fd;
    f->flags = 0;
    if (readable) f->flags |= STDIO_F_READ;
    if (writable) f->flags |= STDIO_F_WRITE;
    f->flags &= ~(STDIO_F_EOF | STDIO_F_ERR);

    return f;
}

int fclose(FILE *stream) {
    if (stream == NULL) {
        return -1;
    }

    int fd = stream->fd;
    stream->fd = -1;
    stream->flags = 0;

    return _semihost_close(fd);
}

int fputc(int c, FILE *stream) {
    if (stream == NULL || !(stream->flags & STDIO_F_WRITE)) {
        return -1;
    }

    stream->flags &= ~STDIO_F_ERR;

    int n = _semihost_write(stream->fd, &c, 1);
    if (n <= 0) {
        stream->flags |= STDIO_F_ERR;
        return -1;
    }

    return c;
}

int fgetc(FILE *stream) {
    char c;
    int n;

    if (stream == NULL || !(stream->flags & STDIO_F_READ)) {
        return -1;
    }

    if (stream->flags & STDIO_F_EOF) {
        return -1;
    }

    stream->flags &= ~STDIO_F_ERR;

    n = _semihost_read(stream->fd, &c, 1);
    if (n <= 0) {
        stream->flags |= STDIO_F_EOF;
        return -1;
    }

    return (unsigned char)c;
}

int fputs(const char *s, FILE *stream) {
    int count = 0;

    if (stream == NULL || !(stream->flags & STDIO_F_WRITE)) {
        return -1;
    }

    stream->flags &= ~STDIO_F_ERR;

    while (*s) {
        int n = _semihost_write(stream->fd, s, 1);
        if (n <= 0) {
            stream->flags |= STDIO_F_ERR;
            return -1;
        }
        count++;
        s++;
    }

    return count;
}

char *fgets(char *s, int n, FILE *stream) {
    int i = 0;
    int c;

    if (stream == NULL || !(stream->flags & STDIO_F_READ) || s == NULL || n <= 0) {
        return NULL;
    }

    stream->flags &= ~STDIO_F_ERR;

    while (i < n - 1) {
        c = fgetc(stream);
        if (c == -1) {
            if (i == 0) {
                return NULL;
            }
            break;
        }
        s[i++] = (char)c;
        if (c == '\n') {
            break;
        }
    }

    s[i] = '\0';
    return s;
}

size_t fwrite(const void *ptr, size_t size, size_t nmemb, FILE *stream) {
    size_t total = size * nmemb;
    int n;

    if (stream == NULL || !(stream->flags & STDIO_F_WRITE) || total == 0) {
        return 0;
    }

    stream->flags &= ~STDIO_F_ERR;

    n = _semihost_write(stream->fd, ptr, (int)total);
    if (n < 0) {
        stream->flags |= STDIO_F_ERR;
        return 0;
    }

    return (size_t)n / size;
}

size_t fread(void *ptr, size_t size, size_t nmemb, FILE *stream) {
    size_t total = size * nmemb;
    int n;

    if (stream == NULL || !(stream->flags & STDIO_F_READ) || total == 0) {
        return 0;
    }

    stream->flags &= ~STDIO_F_ERR;

    n = _semihost_read(stream->fd, ptr, (int)total);
    if (n < 0) {
        stream->flags |= STDIO_F_ERR;
        return 0;
    }

    if (n == 0) {
        stream->flags |= STDIO_F_EOF;
        return 0;
    }

    return (size_t)n / size;
}

int fflush(FILE *stream) {
    (void)stream;
    return 0;
}

int fseek(FILE *stream, long offset, int whence) {
    int rv;

    if (stream == NULL) {
        return -1;
    }

    stream->flags &= ~STDIO_F_ERR;
    stream->flags &= ~STDIO_F_EOF;

    rv = _semihost_lseek(stream->fd, (int)offset, whence);
    if (rv < 0) {
        stream->flags |= STDIO_F_ERR;
        return -1;
    }

    return 0;
}

long ftell(FILE *stream) {
    long pos;

    if (stream == NULL) {
        return -1;
    }

    pos = _semihost_lseek(stream->fd, 0, SEEK_CUR);
    if (pos < 0) {
        stream->flags |= STDIO_F_ERR;
        return -1;
    }

    return pos;
}

int feof(FILE *stream) {
    if (stream == NULL) {
        return 0;
    }
    return (stream->flags & STDIO_F_EOF) ? 1 : 0;
}

int ferror(FILE *stream) {
    if (stream == NULL) {
        return 0;
    }
    return (stream->flags & STDIO_F_ERR) ? 1 : 0;
}

int getchar(void) {
    return fgetc(&stdin);
}

int putc(int c, FILE *stream) {
    return fputc(c, stream);
}

int puts(const char *s) {
    if (s == NULL) {
        return -1;
    }

    int count = 0;
    while (*s) {
        int n = _semihost_write(stdout.fd, s, 1);
        if (n <= 0) {
            stdout.flags |= STDIO_F_ERR;
            return -1;
        }
        count++;
        s++;
    }

    int n = _semihost_write(stdout.fd, "\n", 1);
    if (n <= 0) {
        stdout.flags |= STDIO_F_ERR;
        return -1;
    }
    count++;

    return count;
}

int fileno(FILE *stream) {
    if (stream == NULL) {
        return -1;
    }
    return stream->fd;
}

void clearerr(FILE *stream) {
    if (stream != NULL) {
        stream->flags &= ~(STDIO_F_EOF | STDIO_F_ERR);
    }
}

int putchar(int c)
{
    return _semihost_writec(c);
}

int getc(FILE *stream)
{
    return fgetc(stream);
}
