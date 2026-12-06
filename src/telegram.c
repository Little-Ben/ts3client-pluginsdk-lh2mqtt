#define _CRT_SECURE_NO_WARNINGS

#include "telegram.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>

// Operating system specific includes
#if defined(_WIN32) || defined(_WIN64)
#include <windows.h>
#else
#include <pthread.h>
#include <unistd.h>
#endif


static char g_enabled[64] = "";
static char g_bot_token[256] = "";
static char g_chat_id[64] = "";
static char g_last_server_name[256] = "";

typedef struct {
    char text[512];
} TelegramThreadArgs;

// =========================================================================
// THE THREAD FUNCTION (Adapted for Windows and Linux)
// =========================================================================
#if defined(_WIN32) || defined(_WIN64)
static DWORD WINAPI telegram_thread_proc(LPVOID lpParam) {
#else
static void* telegram_thread_proc(void* lpParam) {
#endif
    TelegramThreadArgs* args = (TelegramThreadArgs*)lpParam;
    char cmd[2048];

    if (strlen(g_bot_token) == 0 || strlen(g_chat_id) == 0) {
        free(args);
        return 0;
    }

#if defined(_WIN32) || defined(_WIN64)
    snprintf(cmd, sizeof(cmd),
        "curl -s -X POST \"https://api.telegram.org/bot%s/sendMessage\" "
        "--data-urlencode \"chat_id=%s\" "
        "--data-urlencode \"text=%s\" > nul",
        g_bot_token, g_chat_id, args->text);
#else
    snprintf(cmd, sizeof(cmd),
        "curl -s -X POST 'https://api.telegram.org/bot%s/sendMessage' "
        "--data-urlencode 'chat_id=%s' "
        "--data-urlencode 'text=%s' > /dev/null 2>&1",
        g_bot_token, g_chat_id, args->text);
#endif

    
    free(args);

#if defined(_WIN32) || defined(_WIN64)
    STARTUPINFOA si;
    PROCESS_INFORMATION pi;
    ZeroMemory(&si, sizeof(si));
    si.cb = sizeof(si);
    ZeroMemory(&pi, sizeof(pi));

    // CREATE_NO_WINDOW verhindert das Aufpoppen des CMD-Fensters
    if (CreateProcessA(NULL, cmd, NULL, NULL, FALSE, CREATE_NO_WINDOW, NULL, NULL, &si, &pi)) {
        WaitForSingleObject(pi.hProcess, INFINITE); // Warten bis der Befehl fertig ist
        CloseHandle(pi.hProcess);
        CloseHandle(pi.hThread);
    }
    return 0; 

#else
    int result = system(cmd);
    return (void*)(intptr_t)result;
#endif

}

void telegram_init(const char* enabled, const char* bot_token, const char* chat_id, const char* server_name) {
    if (enabled)
        strncpy(g_enabled, enabled, sizeof(g_enabled) - 1);
    else
        strncpy(g_enabled, "0", sizeof(g_enabled) - 1);

    if (bot_token) strncpy(g_bot_token, bot_token, sizeof(g_bot_token) - 1);
    if (chat_id) strncpy(g_chat_id, chat_id, sizeof(g_chat_id) - 1);
    if (server_name) strncpy(g_last_server_name, server_name, sizeof(g_last_server_name) - 1);
}

// =========================================================================
// THREAD CREATION (Adapted for Windows and Linux)
// =========================================================================
void telegram_send_message(const char* text) {
    
    // only send message if telegram is enabled
    if (strcmp(g_enabled, "1") != 0) {
        return;
    }

    TelegramThreadArgs* args = (TelegramThreadArgs*)calloc(1, sizeof(TelegramThreadArgs));
    if (!args) return;

    strncpy(args->text, text, sizeof(args->text) - 1);

#if defined(_WIN32) || defined(_WIN64)
    // Windows Thread Creation
    HANDLE thread = CreateThread(NULL, 0, telegram_thread_proc, args, 0, NULL);
    if (thread) {
        CloseHandle(thread);
    }
    else {
        free(args);
    }
#else
    // Linux (POSIX) Thread Creation
    pthread_t thread;
    if (pthread_create(&thread, NULL, telegram_thread_proc, args) == 0) {
        // Detach thread so it cleans up its own memory automatically when done
        pthread_detach(thread);
    }
    else {
        free(args);
    }
#endif
}

void telegram_send_connect(void) {
    static char global_connect_msg[512];
    memset(global_connect_msg, 0, sizeof(global_connect_msg));

    snprintf(global_connect_msg, sizeof(global_connect_msg),
        "[%s] TS connected", g_last_server_name);

    telegram_send_message(global_connect_msg);
}

void telegram_send_disconnect(void) {
    static char global_disconnect_msg[512];
    memset(global_disconnect_msg, 0, sizeof(global_disconnect_msg));

    snprintf(global_disconnect_msg, sizeof(global_disconnect_msg),
        "[%s] TS disconnected", g_last_server_name);

    telegram_send_message(global_disconnect_msg);
}