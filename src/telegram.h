#ifndef TELEGRAM_H
#define TELEGRAM_H

// Initialize the Telegram module with config and a fixed server name
void telegram_init(const char* enabled, const char* bot_token, const char* chat_id, const char* server_name);

// Base function to send a raw message asynchronously
void telegram_send_message(const char* text);

// Cache the server name for later use
void telegram_set_last_server(const char* server_name);

// High-level functions for specific TeamSpeak events
void telegram_send_connect(void);
void telegram_send_disconnect(void);

#endif // TELEGRAM_H