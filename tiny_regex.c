/*
 * Embedded minimal regex library for Windows compatibility
 * Based on tiny-regex-c by kokke (public domain)
 * https://github.com/kokke/tiny-regex-c
 *
 * Modified for csonpath: Added dynamic allocation support
 */

#include "tiny_regex.h"
#include <stdio.h>
#include <ctype.h>
#include <string.h>

/* Private function declarations */
static int tinyre_matchpattern(tinyre_regex_obj_t* pattern, const char* text);
static int tinyre_matchcharclass(char c, const char* str);
static int tinyre_matchstar(tinyre_regex_obj_t p, tinyre_regex_obj_t* pattern, const char* text);
static int tinyre_matchplus(tinyre_regex_obj_t p, tinyre_regex_obj_t* pattern, const char* text);
static int tinyre_matchquestion(tinyre_regex_obj_t p, tinyre_regex_obj_t* pattern, const char* text);
static int tinyre_matchone(tinyre_regex_obj_t p, char c);
static int tinyre_matchdigit(char c);
static int tinyre_matchalpha(char c);
static int tinyre_matchalphanum(char c);
static int tinyre_matchwhitespace(char c);
static int tinyre_matchmetachar(char c, const char* str);
static int tinyre_matchrange(char c, const char* str);
static int tinyre_matchdot(char c);
static int tinyre_ismetachar(char c);

/* Compile regex pattern - returns dynamically allocated pattern or NULL on error */
tinyre_t tinyre_compile(const char* pattern)
{
    tinyre_regex_obj_t* re_compiled;
    int ccl_bufidx = 0;
    char c;
    int i = 0;
    int j = 0;

    if (pattern == NULL) {
        return NULL;
    }

    /* Allocate memory for compiled regex (plus sentinel) */
    re_compiled = (tinyre_regex_obj_t*)malloc(sizeof(tinyre_regex_obj_t) * (TINYRE_MAX_REGEXP_OBJECTS + 1));
    if (re_compiled == NULL) {
        return NULL;
    }

    /* Initialize to zero */
    memset(re_compiled, 0, sizeof(tinyre_regex_obj_t) * (TINYRE_MAX_REGEXP_OBJECTS + 1));

    while (pattern[i] != '\0' && (j + 1 < TINYRE_MAX_REGEXP_OBJECTS))
    {
        c = pattern[i];

        switch (c)
        {
            case '^': {
                re_compiled[j].type = TINYRE_BEGIN;
            } break;
            case '$': {
                re_compiled[j].type = TINYRE_END;
            } break;
            case '.': {
                re_compiled[j].type = TINYRE_DOT;
            } break;
            case '*': {
                re_compiled[j].type = TINYRE_STAR;
            } break;
            case '+': {
                re_compiled[j].type = TINYRE_PLUS;
            } break;
            case '?': {
                re_compiled[j].type = TINYRE_QUESTIONMARK;
            } break;

            case '\\':
            {
                if (pattern[i+1] != '\0')
                {
                    i += 1;
                    switch (pattern[i])
                    {
                        case 'd': {
                            re_compiled[j].type = TINYRE_DIGIT;
                        } break;
                        case 'D': {
                            re_compiled[j].type = TINYRE_NOT_DIGIT;
                        } break;
                        case 'w': {
                            re_compiled[j].type = TINYRE_ALPHA;
                        } break;
                        case 'W': {
                            re_compiled[j].type = TINYRE_NOT_ALPHA;
                        } break;
                        case 's': {
                            re_compiled[j].type = TINYRE_WHITESPACE;
                        } break;
                        case 'S': {
                            re_compiled[j].type = TINYRE_NOT_WHITESPACE;
                        } break;
                        default:
                        {
                            re_compiled[j].type = TINYRE_CHAR;
                            re_compiled[j].u.ch = pattern[i];
                        } break;
                    }
                }
            } break;

            case '[':
            {
                int buf_begin = ccl_bufidx;

                if (pattern[i+1] == '^')
                {
                    re_compiled[j].type = TINYRE_INV_CHAR_CLASS;
                    i += 1;
                    if (pattern[i+1] == 0)
                    {
                        free(re_compiled);
                        return NULL;
                    }
                }
                else
                {
                    re_compiled[j].type = TINYRE_CHAR_CLASS;
                }

                while ((pattern[++i] != ']') && (pattern[i] != '\0'))
                {
                    if (pattern[i] == '\\')
                    {
                        if (ccl_bufidx >= TINYRE_MAX_CHAR_CLASS_LEN - 1)
                        {
                            free(re_compiled);
                            return NULL;
                        }
                        if (pattern[i+1] == 0)
                        {
                            free(re_compiled);
                            return NULL;
                        }
                        re_compiled[j].u.ccl[ccl_bufidx++] = pattern[i++];
                    }
                    else if (ccl_bufidx >= TINYRE_MAX_CHAR_CLASS_LEN)
                    {
                        free(re_compiled);
                        return NULL;
                    }
                    re_compiled[j].u.ccl[ccl_bufidx++] = pattern[i];
                }
                if (ccl_bufidx >= TINYRE_MAX_CHAR_CLASS_LEN)
                {
                    free(re_compiled);
                    return NULL;
                }
                re_compiled[j].u.ccl[ccl_bufidx++] = 0;
            } break;

            default:
            {
                re_compiled[j].type = TINYRE_CHAR;
                re_compiled[j].u.ch = c;
            } break;
        }

        if (pattern[i] == 0)
        {
            free(re_compiled);
            return NULL;
        }

        i += 1;
        j += 1;
    }

    re_compiled[j].type = TINYRE_UNUSED;
    return re_compiled;
}

/* Match compiled pattern against text - returns 1 if matches, 0 if not */
int tinyre_match(tinyre_t pattern, const char* text)
{
    if (pattern == NULL || text == NULL) {
        return 0;
    }

    if (pattern[0].type == TINYRE_BEGIN)
    {
        return tinyre_matchpattern(&pattern[1], text);
    }
    else
    {
        int idx = -1;
        do
        {
            idx += 1;
            if (tinyre_matchpattern(pattern, text))
            {
                if (text[0] == '\0')
                    return 0;
                return 1;
            }
        }
        while (*text++ != '\0');
    }
    return 0;
}

/* Free compiled pattern */
void tinyre_free(tinyre_t pattern)
{
    if (pattern != NULL) {
        free(pattern);
    }
}

/* Private functions */
static int tinyre_matchdigit(char c)
{
    return isdigit((unsigned char)c);
}

static int tinyre_matchalpha(char c)
{
    return isalpha((unsigned char)c);
}

static int tinyre_matchalphanum(char c)
{
    return ((c == '_') || tinyre_matchalpha(c) || tinyre_matchdigit(c));
}

static int tinyre_matchwhitespace(char c)
{
    return isspace((unsigned char)c);
}

static int tinyre_matchrange(char c, const char* str)
{
    return ((c != '-') && (str[0] != '\0') && (str[0] != '-') &&
            (str[1] == '-') && (str[2] != '\0') &&
            (c >= str[0]) && (c <= str[2]));
}

static int tinyre_matchdot(char c)
{
    (void)c;
    return 1;
}

static int tinyre_ismetachar(char c)
{
    return ((c == 's') || (c == 'S') || (c == 'w') || (c == 'W') ||
            (c == 'd') || (c == 'D'));
}

static int tinyre_matchmetachar(char c, const char* str)
{
    switch (str[0])
    {
        case 'd': return tinyre_matchdigit(c);
        case 'D': return !tinyre_matchdigit(c);
        case 'w': return tinyre_matchalphanum(c);
        case 'W': return !tinyre_matchalphanum(c);
        case 's': return tinyre_matchwhitespace(c);
        case 'S': return !tinyre_matchwhitespace(c);
        default:  return (c == str[0]);
    }
}

static int tinyre_matchcharclass(char c, const char* str)
{
    do
    {
        if (tinyre_matchrange(c, str))
        {
            return 1;
        }
        else if (str[0] == '\\')
        {
            str += 1;
            if (tinyre_matchmetachar(c, str))
            {
                return 1;
            }
            else if ((c == str[0]) && !tinyre_ismetachar(c))
            {
                return 1;
            }
        }
        else if (c == str[0])
        {
            if (c == '-')
            {
                return ((str[-1] == '\0') || (str[1] == '\0'));
            }
            else
            {
                return 1;
            }
        }
    }
    while (*str++ != '\0');

    return 0;
}

static int tinyre_matchone(tinyre_regex_obj_t p, char c)
{
    switch (p.type)
    {
        case TINYRE_DOT:            return tinyre_matchdot(c);
        case TINYRE_CHAR_CLASS:     return tinyre_matchcharclass(c, (const char*)p.u.ccl);
        case TINYRE_INV_CHAR_CLASS: return !tinyre_matchcharclass(c, (const char*)p.u.ccl);
        case TINYRE_DIGIT:          return tinyre_matchdigit(c);
        case TINYRE_NOT_DIGIT:      return !tinyre_matchdigit(c);
        case TINYRE_ALPHA:          return tinyre_matchalphanum(c);
        case TINYRE_NOT_ALPHA:      return !tinyre_matchalphanum(c);
        case TINYRE_WHITESPACE:     return tinyre_matchwhitespace(c);
        case TINYRE_NOT_WHITESPACE: return !tinyre_matchwhitespace(c);
        default:                    return (p.u.ch == c);
    }
}

static int tinyre_matchstar(tinyre_regex_obj_t p, tinyre_regex_obj_t* pattern, const char* text)
{
    const char* prepoint = text;
    while ((text[0] != '\0') && tinyre_matchone(p, *text))
    {
        text++;
    }
    while (text >= prepoint)
    {
        if (tinyre_matchpattern(pattern, text--))
            return 1;
    }
    return 0;
}

static int tinyre_matchplus(tinyre_regex_obj_t p, tinyre_regex_obj_t* pattern, const char* text)
{
    const char* prepoint = text;
    while ((text[0] != '\0') && tinyre_matchone(p, *text))
    {
        text++;
    }
    while (text > prepoint)
    {
        if (tinyre_matchpattern(pattern, text--))
            return 1;
    }
    return 0;
}

static int tinyre_matchquestion(tinyre_regex_obj_t p, tinyre_regex_obj_t* pattern, const char* text)
{
    if (p.type == TINYRE_UNUSED)
        return 1;
    if (tinyre_matchpattern(pattern, text))
        return 1;
    if (*text && tinyre_matchone(p, *text++))
    {
        if (tinyre_matchpattern(pattern, text))
            return 1;
    }
    return 0;
}

static int tinyre_matchpattern(tinyre_regex_obj_t* pattern, const char* text)
{
    do
    {
        if ((pattern[0].type == TINYRE_UNUSED) || (pattern[1].type == TINYRE_QUESTIONMARK))
        {
            return tinyre_matchquestion(pattern[0], &pattern[2], text);
        }
        else if (pattern[1].type == TINYRE_STAR)
        {
            return tinyre_matchstar(pattern[0], &pattern[2], text);
        }
        else if (pattern[1].type == TINYRE_PLUS)
        {
            return tinyre_matchplus(pattern[0], &pattern[2], text);
        }
        else if ((pattern[0].type == TINYRE_END) && pattern[1].type == TINYRE_UNUSED)
        {
            return (text[0] == '\0');
        }
    }
    while ((text[0] != '\0') && tinyre_matchone(*pattern++, *text++));

    return 0;
}
