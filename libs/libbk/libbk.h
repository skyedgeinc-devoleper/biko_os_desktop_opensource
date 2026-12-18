/* libbk — стандартная библиотека C для Biko OS Desktop 8 */
#ifndef LIBBK_H
#define LIBBK_H
#include <stdint.h>
#include <stddef.h>
#include <stdarg.h>
typedef uint8_t u8; typedef uint16_t u16; typedef uint32_t u32; typedef int32_t i32;
void *memcpy(void *d, const void *s, size_t n);
void *memmove(void *d, const void *s, size_t n);
void *memset(void *d, int c, size_t n);
int   memcmp(const void *a, const void *b, size_t n);
size_t strlen(const char *s);
int   strcmp(const char *a, const char *b);
int   strncmp(const char *a, const char *b, size_t n);
char *strcpy(char *d, const char *s);
char *strncpy(char *d, const char *s, size_t n);
char *strcat(char *d, const char *s);
char *strchr(const char *s, int c);
int   atoi(const char *s);
int   toupper(int c);
int   tolower(int c);
int   isdigit(int c);
int   isspace(int c);
int   vsnprintf(char *buf, size_t n, const char *fmt, va_list ap);
int   snprintf(char *buf, size_t n, const char *fmt, ...);
#endif
