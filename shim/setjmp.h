#pragma once
/* 10 words and 8 doubles */
typedef struct { _Alignas(8) unsigned r[26]; } jmp_buf[1];
int q2_setjmp(void *) __attribute__((returns_twice));
_Noreturn void q2_longjmp(void *, int);
#define setjmp(b) q2_setjmp(b)
#define longjmp(b, v) q2_longjmp(b, v)
#define sigsetjmp(b, m) q2_setjmp(b)
#define siglongjmp(b, v) q2_longjmp(b, v)
