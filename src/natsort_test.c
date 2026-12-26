/**
 * @file natsort_test.c
 * @brief Host test of natsort.c.
 *
 * cc -fsanitize=address,undefined -o natsort_test natsort.c natsort_test.c
 */
#include <stdio.h>

#include "natsort.h"

static int failed;  /**< number of failed checks */

/** Check a condition and report it with its line. */
#define CHECK(c) do { if (!(c)) { printf("line %d: %s\n", __LINE__, #c); failed++; } } while (0)

/** Check that a comes before b, both ways round. */
#define BEFORE(a, b) CHECK(natural_compare(a, b) < 0 && natural_compare(b, a) > 0)

/**
 * @brief Run all tests.
 * @return 0 if all checks passed.
 */
int main(void)
{
    static const char *const names[] = { "Zubeh\366r", "B\374ro", "Bildung", "\334bung", "Teil 10",
                                         "Teil 9", "Bildung" };
    int order[] = { 0, 1, 2, 3, 4, 5, 6 };

    /* numbers */
    BEFORE("Kapitel 2", "Kapitel 10");
    BEFORE("2-Bedienung.html", "10-Anhang.html");
    BEFORE("file9z", "file10a");
    BEFORE("x1y2", "x1y10");
    BEFORE("99", "100");
    BEFORE("99999999999999999999998", "99999999999999999999999");
    BEFORE("02", "2a");
    BEFORE("2", "02");
    BEFORE("a02b1", "a2b2");
    BEFORE("0", "1");
    BEFORE("0", "00");
    /* letters */
    BEFORE("a", "B");
    BEFORE("B", "c");
    BEFORE("A", "a");
    BEFORE("", "a");
    BEFORE("file", "file1");
    BEFORE("file1", "file1a");
    BEFORE("img", "index.html");
    /* accents: like the plain letter, only then different */
    BEFORE("B\374ro", "Bz");
    BEFORE("Bildung", "B\374ro");
    BEFORE("\304pfel", "\344rger");
    BEFORE("Arger", "\304rger");
    BEFORE("\304rger", "Arges");
    BEFORE("Ma\337", "Mat");
    BEFORE("\304", "\344");
    CHECK(!natural_compare("007 \304b", "007 \304b") && !natural_compare("", ""));

    natural_order(names, order, 7);
    CHECK(order[0] == 2 && order[1] == 6 && order[2] == 1 && order[3] == 5 && order[4] == 4 &&
          order[5] == 3 && order[6] == 0);
    natural_order(names, order, 0);
    puts(failed ? "FAILED" : "all tests passed");
    return failed != 0;
}
