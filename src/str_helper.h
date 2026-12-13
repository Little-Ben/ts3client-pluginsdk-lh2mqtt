#ifndef STR_HELPER_H
#define STR_HELPER_H

#include <stdarg.h>
#include <stdbool.h>
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

    /// <summary>
    /// Defines how input strings are sanitized for MQTT topics or payloads.
    /// </summary>
    typedef enum {
        /// <summary>
        /// Allows A-Z, a-z, 0-9, '-', '_', and '/'. Transliterates German umlauts and
        /// replaces other characters with '_', collapsing consecutive underscores.
        /// </summary>
        MQTT_MODE_TOPIC = 0,

        /// <summary>
        /// Same as MQTT_MODE_TOPIC, while also allowing MQTT wildcards '+' and '#'.
        /// </summary>
        MQTT_MODE_TOPIC_WILDCARDS,

        /// <summary>
        /// Allows common ASCII text/punctuation characters (such as '.', '/', '\\', ':', ','),
        /// transliterates German umlauts, and replaces other characters with collapsed '_'.
        /// </summary>
        MQTT_MODE_PAYLOAD_ASCII,

        /// <summary>
        /// Allows common ASCII characters plus valid UTF-8 sequences (such as emojis and flags),
        /// transliterates German umlauts, and replaces invalid or disallowed bytes with collapsed '_'.
        /// </summary>
        MQTT_MODE_PAYLOAD_UTF8
    } MqttSanitizeMode;

    /// <summary>
    /// Represents a bounds-checked string buffer view over a caller-provided memory buffer.
    /// </summary>
    typedef struct {
        /// <summary>Pointer to the underlying character buffer.</summary>
        char* data;
        /// <summary>Total buffer capacity in bytes, including the null terminator.</summary>
        size_t cap;
        /// <summary>Current string length in bytes, excluding the null terminator.</summary>
        size_t len;
        /// <summary>Set to true if any write operation had to truncate output to fit cap.</summary>
        bool truncated;
    } StrBuf;

    /// <summary>
    /// Initializes a StrBuf over an existing buffer and ensures null termination when cap > 0.
    /// </summary>
    /// <param name="sb">Pointer to the StrBuf instance to initialize.</param>
    /// <param name="buf">Destination character buffer (stack or heap allocated).</param>
    /// <param name="cap">Total size of buf in bytes, including space for '\0'.</param>
    /// <returns>Nothing.</returns>
    void strbuf_init(StrBuf* sb, char* buf, size_t cap);

    /// <summary>
    /// Resets the string length to 0, clears the truncated flag, and null-terminates the buffer.
    /// </summary>
    /// <param name="sb">Pointer to the StrBuf instance to reset.</param>
    /// <returns>Nothing.</returns>
    void strbuf_reset(StrBuf* sb);

    /// <summary>
    /// Appends a null-terminated string safely without exceeding the buffer capacity.
    /// </summary>
    /// <param name="sb">Pointer to an initialized StrBuf instance.</param>
    /// <param name="str">Null-terminated source string to append; NULL is treated as a no-op.</param>
    /// <returns>True if the entire string fit without truncation; false on invalid arguments or truncation.</returns>
    bool strbuf_append(StrBuf* sb, const char* str);

    /// <summary>
    /// Appends formatted text using a va_list safely without exceeding the buffer capacity.
    /// </summary>
    /// <param name="sb">Pointer to an initialized StrBuf instance.</param>
    /// <param name="fmt">Format string as used by vsnprintf.</param>
    /// <param name="args">Initialized variable argument list matching the format specifiers in fmt.</param>
    /// <returns>True if the formatted text fit without truncation; false on error or truncation.</returns>
    bool strbuf_appendvf(StrBuf* sb, const char* fmt, va_list args);

    /// <summary>
    /// Appends formatted text (printf-style) safely without exceeding the buffer capacity.
    /// </summary>
    /// <param name="sb">Pointer to an initialized StrBuf instance.</param>
    /// <param name="fmt">Format string as used by vsnprintf.</param>
    /// <param name="...">Variable arguments matching the format specifiers in fmt.</param>
    /// <returns>True if the formatted text fit without truncation; false on error or truncation.</returns>
    bool strbuf_appendf(StrBuf* sb, const char* fmt, ...);

    /// <summary>
    /// Sanitizes a UTF-8 string according to the selected MQTT mode.
    /// </summary>
    /// <param name="input">Null-terminated UTF-8 input string.</param>
    /// <param name="mode">Sanitization mode controlling allowed characters and UTF-8 handling.</param>
    /// <returns>Newly allocated null-terminated string that the caller must free with free(), or NULL on failure.</returns>
    char* str_sanitize_mqtt(const char* input, MqttSanitizeMode mode);

    /// <summary>
    /// Converts a UTF-8 string into a lowercase slug using '-' separators and collapsed dashes.
    /// </summary>
    /// <param name="input">Null-terminated UTF-8 input string.</param>
    /// <returns>Newly allocated null-terminated slug string that the caller must free with free(), or NULL on failure.</returns>
    char* str_make_slug(const char* input);

    /// <summary>
    /// Replaces the input string with a fallback value if the specified character occurs anywhere in the input.
    /// </summary>
    /// <param name="input">The source null-terminated string to inspect.</param>
    /// <param name="check">The character to search for within the input string.</param>
    /// <param name="replacement">The replacement string written to the output buffer when <paramref name="check"/> is found. If null, <paramref name="input"/> is used instead.</param>
    /// <param name="out">The destination buffer that receives the resulting null-terminated string.</param>
    /// <param name="out_size">The total capacity of the destination buffer in bytes.</param>
    /// <returns>This function does not return a value.</returns>
    void str_anonymize_contains(const char* input, char check, const char* replacement, char* out, size_t out_size);

    /// <summary>
    /// Replaces the input string with a fallback value if the specified character is the last non-whitespace character in the input.
    /// </summary>
    /// <param name="input">The source null-terminated string to inspect.</param>
    /// <param name="check">The character expected at the end of the trimmed input string.</param>
    /// <param name="replacement">The replacement string written to the output buffer when <paramref name="check"/> matches at the end. If null, <paramref name="input"/> is used instead.</param>
    /// <param name="out">The destination buffer that receives the resulting null-terminated string.</param>
    /// <param name="out_size">The total capacity of the destination buffer in bytes.</param>
    /// <returns>This function does not return a value.</returns>
    void str_anonymize_ends_with(const char* input, char check, const char* replacement, char* out, size_t out_size);

    /// <summary>
    /// Generates a random uppercase hexadecimal string of the requested length using rand().
    /// </summary>
    /// <param name="out">Destination buffer for the generated hex string.</param>
    /// <param name="out_size">Size of out in bytes, including space for '\0'.</param>
    /// <param name="length">Number of random hexadecimal characters to generate.</param>
    /// <returns>True if generated and null-terminated successfully; false if parameters or buffer size are invalid.</returns>
    bool str_random_hex(char* out, size_t out_size, size_t length);

#ifdef __cplusplus
}
#endif

#endif // STR_HELPER_H