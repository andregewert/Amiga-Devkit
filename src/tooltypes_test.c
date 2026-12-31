/**
 * @file tooltypes_test.c
 * @brief Host test of tooltypes.c.
 *
 * cc -fsanitize=address,undefined -o tooltypes_test tooltypes.c tooltypes_test.c
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "tooltypes.h"

static int failed;  /**< number of failed checks */

/** Check a condition and report it with its line. */
#define CHECK(c) do { if (!(c)) { printf("line %d: %s\n", __LINE__, #c); failed++; } } while (0)

/** @brief The tooltypes of an icon: brackets, pictures of NewIcons, limits. */
static void test_lines(void)
{
    static ToolTypes t;
    static char longest[TOOLTYPE_SIZE + 2], text[1000];
    char marker[] = "*** DON'T EDIT THE FOLLOWING LINES!! ***";
    char *icon[] = { "DONOTWAIT", "(CLICK=SYS:Prefs/Time)", " ", "()", "(a)(b)", " ", marker, "IM1=(x)", "IM2=y", NULL };
    char *array[20], *many[TOOLTYPE_MAX + 2];
    unsigned long pointers, size;
    int i;

    CHECK(tooltypes_read(&t, NULL) && !t.count);
    CHECK(tooltypes_read(&t, icon) && t.count == 5);
    CHECK(t.line[0].on && !t.line[1].on && !strcmp(t.line[1].text, "CLICK=SYS:Prefs/Time"));
    CHECK(!strcmp(t.line[2].text, " ") && t.line[2].on && !*t.line[3].text && !t.line[4].on);
    /* switch one on, change and add others; the pictures stay at the end */
    t.line[1].on = 1;
    tooltypes_set(&t.line[0], "(DONOTWAIT)");
    CHECK(!t.line[0].on && !strcmp(t.line[0].text, "DONOTWAIT"));
    tooltypes_remove(&t, 2);
    CHECK(tooltypes_add(&t) == 4 && t.line[4].on);
    tooltypes_set(&t.line[4], "INTERVAL=3");
    size = tooltypes_room(&t, icon, &pointers);
    CHECK(size <= sizeof text && pointers == 10);
    tooltypes_write(&t, icon, array, text);
    CHECK(!strcmp(array[0], "(DONOTWAIT)") && !strcmp(array[1], "CLICK=SYS:Prefs/Time"));
    CHECK(!strcmp(array[2], "(a)(b)") && !strcmp(array[3], "INTERVAL=3"));
    CHECK(array[4] == icon[5] && array[5] == marker && array[7] == icon[8] && !array[8]);
    CHECK(!tooltypes_same(array, icon) && tooltypes_same(icon, icon) && !tooltypes_same(icon, NULL));
    /* nothing changed */
    icon[3] = "X";
    CHECK(tooltypes_read(&t, icon));
    tooltypes_write(&t, icon, array, text);
    CHECK(tooltypes_same(array, icon));
    t.count = 0;
    tooltypes_write(&t, NULL, array, text);
    CHECK(!array[0] && tooltypes_same(array, NULL));
    /* what does not fit is refused instead of lost */
    memset(longest, 'x', TOOLTYPE_SIZE);
    icon[0] = longest;
    CHECK(!tooltypes_read(&t, icon));
    longest[TOOLTYPE_SIZE - 1] = 0;
    CHECK(tooltypes_read(&t, icon) && !strcmp(t.line[0].text, longest));
    for (i = 0; i <= TOOLTYPE_MAX; i++) many[i] = "a";
    many[TOOLTYPE_MAX + 1] = NULL;
    CHECK(!tooltypes_read(&t, many));
    many[TOOLTYPE_MAX] = NULL;
    CHECK(tooltypes_read(&t, many) && tooltypes_add(&t) == -1);
    tooltypes_remove(&t, TOOLTYPE_MAX);
    CHECK(t.count == TOOLTYPE_MAX);
}

/**
 * @brief Merge settings with exactly the room that is asked for, and compare.
 * @param keys The settings.
 * @param count Their number.
 * @param old The present tooltypes.
 * @param expected The new ones.
 * @return Non-zero if they are as expected.
 */
static int merges(ToolTypeKey *keys, int count, char *const *old, char *const *expected)
{
    unsigned long pointers, size = tooltypes_merge_room(keys, count, old, &pointers);
    char **array = malloc(pointers * sizeof *array), *text = malloc(size ? size : 1);
    int ok;

    tooltypes_merge(keys, count, old, array, text);
    ok = tooltypes_same(array, expected);
    free(array);
    free(text);
    return ok;
}

/** @brief The settings of a program; the cases are those of Kickdown. */
static void test_merge(void)
{
    ToolTypeKey keys[] = {
        { "TTF", NULL, 1, 0 }, { "DIALECT", "GitHub", 0, 0 }, { "NOSYNC", NULL, 0, 0 },
        { "SIZE", "14", 1, 0 }, { "TOP", "0", 0, 0 }
    };
    char marker[] = "*** DON'T EDIT THE FOLLOWING LINES!! ***";
    char *icon[] = { "(DIALECT=GitHub)", "(ttf)", "(NOSYNC)", "DONOTTOUCH=1", "(a comment)", "SIZES=1", " ",
                     marker, "IM1=abc", "IM2=def", NULL };
    char *first[] = { "(DIALECT=GitHub)", "TTF", "(NOSYNC)", "DONOTTOUCH=1", "(a comment)", "SIZES=1", "SIZE=14",
                      " ", marker, "IM1=abc", "IM2=def", NULL };
    char *second[] = { "DIALECT=", "(TTF)", "NOSYNC", "DONOTTOUCH=1", "(a comment)", "SIZES=1", "(SIZE=14)",
                       " ", marker, "IM1=abc", "IM2=def", NULL };
    char *twice[] = { "SIZE=1", "(SIZE=2)", "size=3", NULL }, *once[] = { "SIZE=14", NULL };
    char *fresh[] = { "TTF", "SIZE=14", NULL }, *none[] = { NULL };

    CHECK(merges(keys, 5, icon, first));
    /* saving again changes nothing */
    CHECK(merges(keys, 5, first, first));
    /* default values keep their old value in brackets */
    keys[0].active = 0;
    keys[1].active = 1;
    keys[1].value = "";
    keys[2].active = 1;
    keys[3].active = 0;
    keys[3].value = "0";
    CHECK(merges(keys, 5, first, second));
    keys[3].active = 1;
    keys[3].value = "14";
    CHECK(merges(keys + 3, 1, twice, once));
    keys[0].active = 1;
    keys[1].active = keys[2].active = 0;
    CHECK(merges(keys, 5, NULL, fresh));
    CHECK(merges(keys, 0, NULL, none) && merges(keys, 0, icon, icon));
}

/**
 * @brief Run all tests.
 * @return 0 if all checks passed.
 */
int main(void)
{
    test_lines();
    test_merge();
    puts(failed ? "FAILED" : "all tests passed");
    return failed != 0;
}
