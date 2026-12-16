#ifndef SAMP_STEALER_UTIL_H
#define SAMP_STEALER_UTIL_H

#include <windows.h>
#include <stddef.h>

int   is_readable(const void *ptr, size_t size);
int   safe_copy_str(char *dst, size_t dst_cap, const char *src);
int   safe_copy_wstr(wchar_t *dst, size_t dst_cap, const wchar_t *src);

int   wide_to_utf8(const wchar_t *in, char *out, size_t out_cap);
int   cp1251_to_utf8(const char *in, char *out, size_t out_cap);
int   url_encode(const char *in, char *out, size_t out_cap);

void  now_local_string(char *out, size_t out_cap);
int   get_module_dir(HMODULE mod, char *out, size_t out_cap);
void  trim_inplace(char *s);
void  truncate_utf8(char *s, size_t max_bytes);
int   starts_with_ci(const char *s, const char *prefix);
int   equals_ci(const char *a, const char *b);
int   contains_ci(const char *haystack, const char *needle);

void  debug_log_init(int enabled, const char *dir);
void  debug_log(const char *fmt, ...);

#endif
