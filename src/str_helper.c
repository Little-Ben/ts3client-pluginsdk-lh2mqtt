#include "str_helper.h"

#include <ctype.h>
#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void strbuf_init(StrBuf* sb, char* buf, size_t cap) {
    if (sb == NULL) {
        return;
    }

    sb->data = buf;
    sb->cap = cap;
    sb->len = 0;
    sb->truncated = false;

    if (buf != NULL && cap > 0) {
        buf[0] = '\0';
    }
    else if (cap > 0) {
        sb->truncated = true;
    }
}

void strbuf_reset(StrBuf* sb) {
    if (sb == NULL) {
        return;
    }

    sb->len = 0;
    sb->truncated = false;

    if (sb->data != NULL && sb->cap > 0) {
        sb->data[0] = '\0';
    }
}

bool strbuf_append(StrBuf* sb, const char* str) {
    if (sb == NULL || sb->data == NULL || sb->cap == 0) {
        return false;
    }

    if (str == NULL) {
        return true;
    }

    size_t add_len = strlen(str);
    size_t avail = (sb->cap - 1) - sb->len;

    if (add_len <= avail) {
        memcpy(sb->data + sb->len, str, add_len);
        sb->len += add_len;
        sb->data[sb->len] = '\0';
        return true;
    }

    if (avail > 0) {
        memcpy(sb->data + sb->len, str, avail);
        sb->len += avail;
    }

    sb->data[sb->cap - 1] = '\0';
    sb->truncated = true;
    return false;
}

bool strbuf_appendvf(StrBuf* sb, const char* fmt, va_list args) {
    if (sb == NULL || sb->data == NULL || sb->cap == 0 || fmt == NULL) {
        return false;
    }

    if (sb->len >= sb->cap - 1) {
        sb->truncated = true;
        return false;
    }

    size_t avail = sb->cap - sb->len;
    va_list copy;
    va_copy(copy, args);
    int written = vsnprintf(sb->data + sb->len, avail, fmt, copy);
    va_end(copy);

    if (written < 0) {
        sb->data[sb->len] = '\0';
        sb->truncated = true;
        return false;
    }

    size_t uwritten = (size_t)written;
    if (uwritten >= avail) {
        sb->len = sb->cap - 1;
        sb->data[sb->len] = '\0';
        sb->truncated = true;
        return false;
    }

    sb->len += uwritten;
    return true;
}

bool strbuf_appendf(StrBuf* sb, const char* fmt, ...) {
    if (fmt == NULL) {
        return false;
    }

    va_list args;
    va_start(args, fmt);
    bool ok = strbuf_appendvf(sb, fmt, args);
    va_end(args);
    return ok;
}

// Checks whether c is an ASCII alphanumeric character (0-9, A-Z, a-z).
static bool is_alnum_ascii(unsigned char c) {
    return (c >= 'A' && c <= 'Z') ||
        (c >= 'a' && c <= 'z') ||
        (c >= '0' && c <= '9');
}

// Checks whether an ASCII byte is permitted directly for the active MQTT mode.
static bool is_allowed_ascii(unsigned char c, MqttSanitizeMode mode) {
    if (is_alnum_ascii(c)) {
        return true;
    }

    if (mode == MQTT_MODE_TOPIC) {
        return (c == '-' || c == '_' || c == '/');
    }

    if (mode == MQTT_MODE_TOPIC_WILDCARDS) {
        return (c == '-' || c == '_' || c == '/' || c == '+' || c == '#');
    }

    // MQTT_MODE_PAYLOAD_ASCII and MQTT_MODE_PAYLOAD_UTF8
    switch (c) {
    case '-':
    case '_':
    case '.':
    case '/':
    case ':':
    case ',':
    case ' ':
    case '!':
    case '?':
    case '@':
    case '(':
    case ')':
    case '[':
    case ']':
    case '=':
        return true;
    default:
        return false;
    }
}

// Returns the byte length (2..4) of a valid UTF-8 sequence starting at s,
// or 0 if the sequence is invalid or truncated.
static size_t utf8_seq_len(const unsigned char* s, size_t remaining) {
    unsigned char b0 = s[0];

    if (b0 >= 0xC2 && b0 <= 0xDF) {
        if (remaining >= 2 && (s[1] & 0xC0) == 0x80) {
            return 2;
        }
    }
    else if (b0 >= 0xE0 && b0 <= 0xEF) {
        if (remaining >= 3 &&
            (s[1] & 0xC0) == 0x80 &&
            (s[2] & 0xC0) == 0x80) {
            // Reject overlong encodings and UTF-16 surrogates (U+D800..U+DFFF)
            if (b0 == 0xE0 && s[1] < 0xA0) {
                return 0;
            }
            if (b0 == 0xED && s[1] >= 0xA0) {
                return 0;
            }
            return 3;
        }
    }
    else if (b0 >= 0xF0 && b0 <= 0xF4) {
        if (remaining >= 4 &&
            (s[1] & 0xC0) == 0x80 &&
            (s[2] & 0xC0) == 0x80 &&
            (s[3] & 0xC0) == 0x80) {
            // Reject overlong encodings and code points above U+10FFFF
            if (b0 == 0xF0 && s[1] < 0x90) {
                return 0;
            }
            if (b0 == 0xF4 && s[1] > 0x8F) {
                return 0;
            }
            return 4;
        }
    }

    return 0;
}

// Matches a 2-byte UTF-8 German umlaut or sharp s (0xC3 xx) and returns its ASCII pair.
static bool match_german_umlaut(const unsigned char* s, char* out_1, char* out_2) {
    if (s[0] != 0xC3) {
        return false;
    }

    switch (s[1]) {
    case 0xA4: *out_1 = 'a'; *out_2 = 'e'; return true; // ä
    case 0xB6: *out_1 = 'o'; *out_2 = 'e'; return true; // ö
    case 0xBC: *out_1 = 'u'; *out_2 = 'e'; return true; // ü
    case 0x84: *out_1 = 'A'; *out_2 = 'E'; return true; // Ä
    case 0x96: *out_1 = 'O'; *out_2 = 'E'; return true; // Ö
    case 0x9C: *out_1 = 'U'; *out_2 = 'E'; return true; // Ü
    case 0x9F: *out_1 = 's'; *out_2 = 's'; return true; // ß
    default:   return false;
    }
}

// Emits a single '_' unless the immediately preceding output character was already '_'.
static void emit_underscore_collapsed(char* out, size_t* out_idx, bool* last_was_underscore) {
    if (!(*last_was_underscore)) {
        out[(*out_idx)++] = '_';
        *last_was_underscore = true;
    }
}

char* str_sanitize_mqtt(const char* input, MqttSanitizeMode mode) {
    if (input == NULL) {
        return NULL;
    }

    size_t len = strlen(input);
    // Worst case: every input byte could expand to at most 2 output characters
    if (len > (SIZE_MAX - 1) / 2) {
        return NULL;
    }

    size_t cap = len * 2 + 1;
    char* out = malloc(cap);
    if (out == NULL) {
        return NULL;
    }

    const unsigned char* src = (const unsigned char*)input;
    size_t out_idx = 0;
    bool last_was_underscore = false;

    size_t i = 0;
    while (i < len) {
        unsigned char c = src[i];

        if (c < 0x80) {
            if (is_allowed_ascii(c, mode)) {
                // Multi-level wildcard '#' is only meaningful at the very end of a topic
                if (mode == MQTT_MODE_TOPIC_WILDCARDS && c == '#' && (i + 1 < len)) {
                    emit_underscore_collapsed(out, &out_idx, &last_was_underscore);
                }
                else {
                    out[out_idx++] = (char)c;
                    last_was_underscore = (c == '_');
                }
            }
            else {
                emit_underscore_collapsed(out, &out_idx, &last_was_underscore);
            }
            i += 1;
        }
        else {
            size_t seq_len = utf8_seq_len(src + i, len - i);
            char p1 = 0;
            char p2 = 0;

            if (seq_len == 2 && match_german_umlaut(src + i, &p1, &p2)) {
                out[out_idx++] = p1;
                out[out_idx++] = p2;
                last_was_underscore = false;
                i += 2;
            }
            else if (mode == MQTT_MODE_PAYLOAD_UTF8 && seq_len > 0) {
                memcpy(out + out_idx, src + i, seq_len);
                out_idx += seq_len;
                last_was_underscore = false;
                i += seq_len;
            }
            else {
                emit_underscore_collapsed(out, &out_idx, &last_was_underscore);
                i += (seq_len > 0) ? seq_len : 1;
            }
        }
    }

    out[out_idx] = '\0';
    return out;
}

// Converts an uppercase ASCII letter to lowercase; leaves other bytes unchanged.
static char ascii_to_lower(unsigned char c) {
    return (c >= 'A' && c <= 'Z') ? (char)(c + ('a' - 'A')) : (char)c;
}

char* str_make_slug(const char* input) {
    if (input == NULL) {
        return NULL;
    }

    size_t len = strlen(input);
    if (len > (SIZE_MAX - 1) / 2) {
        return NULL;
    }

    char* out = malloc(len * 2 + 1);
    if (out == NULL) {
        return NULL;
    }

    const unsigned char* src = (const unsigned char*)input;
    size_t out_idx = 0;
    // Start with prev_dash = true so leading dashes are suppressed
    bool prev_dash = true;

    size_t i = 0;
    while (i < len) {
        unsigned char c = src[i];

        if (c < 0x80) {
            if (is_alnum_ascii(c)) {
                out[out_idx++] = ascii_to_lower(c);
                prev_dash = false;
            }
            else if (!prev_dash) {
                out[out_idx++] = '-';
                prev_dash = true;
            }
            i += 1;
        }
        else {
            size_t seq_len = utf8_seq_len(src + i, len - i);
            char p1 = 0;
            char p2 = 0;

            if (seq_len == 2 && match_german_umlaut(src + i, &p1, &p2)) {
                out[out_idx++] = ascii_to_lower((unsigned char)p1);
                out[out_idx++] = ascii_to_lower((unsigned char)p2);
                prev_dash = false;
                i += 2;
            }
            else {
                if (!prev_dash) {
                    out[out_idx++] = '-';
                    prev_dash = true;
                }
                i += (seq_len > 0) ? seq_len : 1;
            }
        }
    }

    // Remove trailing dash if present
    if (out_idx > 0 && out[out_idx - 1] == '-') {
        out_idx--;
    }

    out[out_idx] = '\0';
    return out;
}

void str_anonymize_contains(const char* input, char check, const char* replacement, char* out, size_t out_size) {
    if (out == NULL || out_size == 0) {
        return;
    }

    if (input == NULL) {
        out[0] = '\0';
        return;
    }

    bool found = false;
    for (size_t i = 0; input[i] != '\0'; i++) {
        if (input[i] == check) {
            found = true;
            break;
        }
    }

    const char* source = (found && replacement != NULL) ? replacement : input;

    StrBuf sb;
    strbuf_init(&sb, out, out_size);
    strbuf_append(&sb, source);
}

void str_anonymize_ends_with(const char* input, char check, const char* replacement, char* out, size_t out_size) {
    if (out == NULL || out_size == 0) {
        return;
    }

    if (input == NULL) {
        out[0] = '\0';
        return;
    }

    bool found = false;
    size_t len = strlen(input);
    for (size_t i = len; i > 0; i--) {
        unsigned char ch = (unsigned char)input[i - 1];
        if (isspace(ch)) {
            continue;
        }
        found = (input[i - 1] == check);
        break;
    }

    const char* source = (found && replacement != NULL) ? replacement : input;

    StrBuf sb;
    strbuf_init(&sb, out, out_size);
    strbuf_append(&sb, source);
}

bool str_random_hex(char* out, size_t out_size, size_t length) {
    if (out == NULL || length == 0 || out_size < length + 1) {
        if (out != NULL && out_size > 0) {
            out[0] = '\0';
        }
        return false;
    }

    static const char hex_chars[] = "0123456789ABCDEF";
    for (size_t i = 0; i < length; i++) {
        out[i] = hex_chars[(size_t)rand() % 16];
    }
    out[length] = '\0';
    return true;
}