/**
 * @file natsort.h
 * @brief Natural order of names (portable, ISO-8859-1).
 *
 * Plain C without the C library, so it also fits into classes and libraries
 * without a full C runtime. Projects compile src/natsort.c themselves.
 *
 * Copyright (c) 2026 André Gewert <agewert@ubergeek.de>
 * Released under the MIT License, see LICENSE.
 */
#ifndef NATSORT_H
#define NATSORT_H

/**
 * @brief Compare two names in natural order.
 *
 * Numbers in the names count as a whole: "Part 2" comes before "Part 10".
 * Case and accents do not matter at first, so that "Ärger" stands beside
 * "Arger". Names that are equal then are ordered by leading zeros (fewer
 * first), accents and case, so only identical names yield 0.
 *
 * @note The accents follow the use of most languages, among them German,
 *       English and French. Alphabets with additional letters at their end,
 *       such as Swedish, are not considered.
 *
 * @param a The first name.
 * @param b The second name.
 * @return Less than, equal to or greater than 0, like strcmp().
 */
int natural_compare(const char *a, const char *b);

/**
 * @brief Sort indices by the names they stand for.
 *
 * For short lists, such as the choices of a gadget: the names stay where they
 * are. Equal names keep their order.
 *
 * @param names The names.
 * @param[in,out] order Places in names.
 * @param count Number of places in order.
 */
void natural_order(const char *const *names, int *order, int count);

#endif
