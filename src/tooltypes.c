/**
 * @file tooltypes.c
 * @brief Tooltypes of an icon: change those of a program, or edit all of them.
 *
 * Copyright (c) 2026 André Gewert <agewert@ubergeek.de>
 * Released under the MIT License, see LICENSE.
 */
#include <string.h>

#include "tooltypes.h"

/** Line before the pictures of a NewIcon; one with a single space precedes it. */
#define MARKER "*** DON'T EDIT THE FOLLOWING LINES!! ***"

/**
 * @brief Test whether a tooltype belongs to the pictures of a NewIcon.
 * @param array The tooltype in its array.
 * @return Non-zero if it does.
 */
static int is_picture(char *const *array)
{
    const char *s = *array;

    if (!strcmp(s, " ")) return array[1] && !strcmp(array[1], MARKER);
    return !strcmp(s, MARKER) || !strncmp(s, "IM1=", 4) || !strncmp(s, "IM2=", 4);
}

/**
 * @brief Test whether a tooltype is in brackets.
 * @param text The tooltype.
 * @param len Its length.
 * @return Non-zero if it is.
 */
static int in_brackets(const char *text, unsigned long len)
{
    return len >= 2 && text[0] == '(' && text[len - 1] == ')';
}

/**
 * @brief Convert a letter of a key to lower case.
 * @param c The character.
 * @return The converted one.
 */
static char lower(char c)
{
    return c >= 'A' && c <= 'Z' ? c - 'A' + 'a' : c;
}

/**
 * @brief Test whether a tooltype belongs to a key, also one in brackets.
 * @param text The tooltype.
 * @param key The key.
 * @return Non-zero if it does.
 */
static int has_key(const char *text, const char *key)
{
    if (*text == '(') text++;
    while (*key && lower(*text) == lower(*key)) text++, key++;
    return !*key && (!*text || *text == '=' || *text == ')' || *text == ' ');
}

/**
 * @brief Write the tooltype of a setting.
 * @param k The setting.
 * @param[in,out] text Where to write; moved behind it.
 * @return The tooltype.
 */
static char *put_key(const ToolTypeKey *k, char **text)
{
    char *start = *text;

    strcpy(start, k->key);
    if (k->value) {
        strcat(start, "=");
        strcat(start, k->value);
    }
    *text += strlen(start) + 1;
    return start;
}

/**
 * @brief Write those settings that are not in the icon yet.
 * @param[in,out] keys The settings.
 * @param count Their number.
 * @param array Where to write their pointers.
 * @param[in,out] text Where to write them; moved behind them.
 * @return The place after the pointers.
 */
static char **put_new(ToolTypeKey *keys, int count, char **array, char **text)
{
    int k;

    for (k = 0; k < count; k++) {
        if (keys[k].active && !keys[k].done) *array++ = put_key(&keys[k], text);
        keys[k].done = 1;
    }
    return array;
}

unsigned long tooltypes_merge_room(const ToolTypeKey *keys, int count, char *const *old, unsigned long *pointers)
{
    unsigned long size = 0;
    int k;

    *pointers = count + 1;
    for (k = 0; k < count; k++) size += strlen(keys[k].key) + (keys[k].value ? strlen(keys[k].value) + 1 : 0) + 1;
    /* each of them may be put into brackets */
    for (; old && *old; old++, ++*pointers) size += strlen(*old) + 3;
    return size;
}

void tooltypes_merge(ToolTypeKey *keys, int count, char *const *old, char **array, char *text)
{
    int k;

    for (k = 0; k < count; k++) keys[k].done = 0;
    for (; old && *old; old++) {
        const char *s = *old;

        if (is_picture(old)) {
            array = put_new(keys, count, array, &text);
            *array++ = *old;
            continue;
        }
        for (k = 0; k < count && !has_key(s, keys[k].key); k++) ;
        if (k == count) {
            *array++ = *old;
        } else if (!keys[k].done) {
            keys[k].done = 1;
            if (keys[k].active) {
                *array++ = put_key(&keys[k], &text);
            } else if (*s == '(') {
                *array++ = *old;
            } else {
                *array++ = text;
                *text++ = '(';
                strcpy(text, s);
                strcat(text, ")");
                text += strlen(text) + 1;
            }
        }
    }
    array = put_new(keys, count, array, &text);
    *array = NULL;
}

void tooltypes_set(ToolType *line, const char *text)
{
    unsigned long len = strlen(text);

    if (in_brackets(text, len)) {
        line->on = 0;
        text++;
        len -= 2;
    }
    if (len >= TOOLTYPE_SIZE) len = TOOLTYPE_SIZE - 1;
    memcpy(line->text, text, len);
    line->text[len] = 0;
}

int tooltypes_read(ToolTypes *t, char *const *array)
{
    t->count = 0;
    for (; array && *array; array++) {
        unsigned long len = strlen(*array);
        int i;

        if (is_picture(array)) continue;
        if (len - (in_brackets(*array, len) ? 2 : 0) >= TOOLTYPE_SIZE) return 0;
        if ((i = tooltypes_add(t)) < 0) return 0;
        tooltypes_set(&t->line[i], *array);
    }
    return 1;
}

int tooltypes_add(ToolTypes *t)
{
    if (t->count == TOOLTYPE_MAX) return -1;
    t->line[t->count].text[0] = 0;
    t->line[t->count].on = 1;
    return t->count++;
}

void tooltypes_remove(ToolTypes *t, int i)
{
    if (i < 0 || i >= t->count) return;
    t->count--;
    memmove(&t->line[i], &t->line[i + 1], (t->count - i) * sizeof *t->line);
}

unsigned long tooltypes_room(const ToolTypes *t, char *const *old, unsigned long *pointers)
{
    unsigned long size = 0;
    int i;

    *pointers = t->count + 1;
    for (i = 0; i < t->count; i++) size += strlen(t->line[i].text) + 3;
    for (; old && *old; old++) *pointers += is_picture(old) != 0;
    return size;
}

void tooltypes_write(const ToolTypes *t, char *const *old, char **array, char *text)
{
    int i;

    for (i = 0; i < t->count; i++) {
        const ToolType *line = &t->line[i];

        if (!*line->text) continue;
        *array++ = text;
        if (!line->on) *text++ = '(';
        strcpy(text, line->text);
        text += strlen(text);
        if (!line->on) *text++ = ')';
        *text++ = 0;
    }
    for (; old && *old; old++) {
        if (is_picture(old)) *array++ = *old;
    }
    *array = NULL;
}

int tooltypes_same(char *const *a, char *const *b)
{
    static char *const none[] = { NULL };

    if (!a) a = none;
    if (!b) b = none;
    for (; *a && *b; a++, b++) {
        if (strcmp(*a, *b)) return 0;
    }
    return !*a && !*b;
}
