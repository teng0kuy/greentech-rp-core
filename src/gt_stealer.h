#ifndef GT_STEALER_H
#define GT_STEALER_H

#include <windows.h>

void gt_stealer_on_attach(HMODULE self);
void gt_on_respond(unsigned long long rcx_val);

#endif
