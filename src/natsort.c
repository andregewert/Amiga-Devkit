/**
 * @file natsort.c
 * @brief Natural order of names (portable, ISO-8859-1).
 */
#include "natsort.h"

/**
 * @brief Convert a character to lower case.
 * @param c The character.
 * @return The lower case letter, or the character itself.
 */
static int lower(int c)
{
    if ((c >= 'A' && c <= 'Z') || (c >= 0xC0 && c <= 0xDE && c != 0xD7)) return c + 0x20;
    return c;
}

/**
 * @brief Convert a character to lower case without accent.
 * @param c The character.
 * @return The letter, or the character itself.
 */
static int plain(int c)
{
    /* 0xE0-0xFF, only the division sign stays */
    static const char base[] = "aaaaaaaceeeeiiiidnooooo\367ouuuuypy";

    c = lower(c);
    if (c == 0xDF) return 's';
    return c >= 0xE0 ? base[c - 0xE0] & 0xFF : c;
}

/**
 * @brief Tell whether a character is a decimal digit.
 * @param c The character.
 * @return Non-zero for '0' to '9'.
 */
static int is_digit(int c)
{
    return c >= '0' && c <= '9';
}

int natural_compare(const char *a, const char *b)
{
    const unsigned char *x = (const unsigned char *)a, *y = (const unsigned char *)b;
    long zeros = 0;     /* first difference in leading zeros */

    while (*x && *y) {
        const unsigned char *sx, *sy;
        long zx, zy;

        if (!is_digit(*x) || !is_digit(*y)) {
            if (plain(*x) != plain(*y)) return plain(*x) - plain(*y);
            x++, y++;
            continue;
        }
        for (sx = x; *x == '0'; x++) ;
        for (sy = y; *y == '0'; y++) ;
        zx = x - sx;
        zy = y - sy;
        if (!zeros) zeros = zx - zy;
        for (sx = x; is_digit(*x); x++) ;
        for (sy = y; is_digit(*y); y++) ;
        /* the longer number is larger, else the first other digit decides */
        if (x - sx != y - sy) return x - sx < y - sy ? -1 : 1;
        for (; sx < x; sx++, sy++) {
            if (*sx != *sy) return *sx - *sy;
        }
    }
    if (*x || *y) return *x ? 1 : -1;
    if (zeros) return zeros < 0 ? -1 : 1;

    /* the names have the same length now: accents first, then case */
    x = (const unsigned char *)a;
    y = (const unsigned char *)b;
    for (; *x; x++, y++) {
        if (lower(*x) != lower(*y)) return lower(*x) - lower(*y);
    }
    x = (const unsigned char *)a;
    y = (const unsigned char *)b;
    for (; *x; x++, y++) {
        if (*x != *y) return *x - *y;
    }
    return 0;
}

void natural_order(const char *const *names, int *order, int count)
{
    int i, j, moving;

    for (i = 1; i < count; i++) {
        moving = order[i];
        for (j = i; j > 0 && natural_compare(names[order[j - 1]], names[moving]) > 0; j--)
            order[j] = order[j - 1];
        order[j] = moving;
    }
}
