/*
 * Embedded minimal regex library for Windows compatibility
 * Based on tiny-regex-c by kokke (public domain)
 * https://github.com/kokke/tiny-regex-c
 *
 * Modified for csonpath: Added dynamic allocation support to allow
 * multiple compiled regex patterns to coexist.
 */

#ifndef TINY_REGEX_H
#define TINY_REGEX_H

#include <stdlib.h>

/* Maximum sizes */
#define TINYRE_MAX_REGEXP_OBJECTS 30    /* Max number of regex symbols in expression */
#define TINYRE_MAX_CHAR_CLASS_LEN 40    /* Max length of character-class buffer */

/* Regex object types */
enum {
    TINYRE_UNUSED,
    TINYRE_DOT,
    TINYRE_BEGIN,
    TINYRE_END,
    TINYRE_QUESTIONMARK,
    TINYRE_STAR,
    TINYRE_PLUS,
    TINYRE_CHAR,
    TINYRE_CHAR_CLASS,
    TINYRE_INV_CHAR_CLASS,
    TINYRE_DIGIT,
    TINYRE_NOT_DIGIT,
    TINYRE_ALPHA,
    TINYRE_NOT_ALPHA,
    TINYRE_WHITESPACE,
    TINYRE_NOT_WHITESPACE
};

/* Single regex object */
typedef struct tinyre_regex_obj {
    unsigned char type;
    union {
        unsigned char ch;
        unsigned char ccl[TINYRE_MAX_CHAR_CLASS_LEN];
    } u;
} tinyre_regex_obj_t;

/* Compiled regex pattern - dynamically allocated array of regex objects */
typedef tinyre_regex_obj_t* tinyre_t;

/* Compile regex pattern - returns dynamically allocated pattern or NULL on error */
tinyre_t tinyre_compile(const char* pattern);

/* Match compiled pattern against text - returns 1 if matches, 0 if not */
int tinyre_match(tinyre_t pattern, const char* text);

/* Free compiled pattern */
void tinyre_free(tinyre_t pattern);

/* POSIX-compatible type alias for csonpath */
typedef tinyre_t regex_t;

/* POSIX-compatible functions */
static inline int regcomp(regex_t* preg, const char* pattern, int cflags) {
    (void)cflags;  /* cflags not used in tiny-regex-c */
    *preg = tinyre_compile(pattern);
    return (*preg == NULL) ? 1 : 0;
}

static inline int regexec(const regex_t* preg, const char* string, size_t nmatch,
                          void* pmatch, int eflags) {
    (void)nmatch; (void)pmatch; (void)eflags;  /* Not used */
    if (*preg == NULL) return 1;
    return tinyre_match(*preg, string) ? 0 : 1;
}

static inline void regfree(regex_t* preg) {
    if (*preg != NULL) {
        tinyre_free(*preg);
        *preg = NULL;
    }
}

#endif /* TINY_REGEX_H */
