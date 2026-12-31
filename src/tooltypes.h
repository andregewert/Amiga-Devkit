/**
 * @file tooltypes.h
 * @brief Tooltypes of an icon: change those of a program, or edit all of
 *        them (portable, ISO-8859-1).
 *
 * Both ways make a new array for the icon from the old one and leave alone
 * what is not theirs:
 * - tooltypes_merge(): a program saves its settings, one #ToolTypeKey each
 * - tooltypes_read(), tooltypes_write(): the user edits the lines
 *
 * icontypes.h writes the result into an icon. For reading single values
 * FindToolType() is enough.
 *
 * As in the window with the information of the Workbench, a tooltype in
 * brackets is switched off. NewIcons keep their pictures in tooltypes, after a
 * line that warns of changing them. They stay behind all others, unchanged.
 *
 * Projects compile src/tooltypes.c themselves. Host test in
 * src/tooltypes_test.c.
 *
 * Copyright (c) 2026 André Gewert <agewert@ubergeek.de>
 * Released under the MIT License, see LICENSE.
 */
#ifndef TOOLTYPES_H
#define TOOLTYPES_H

#define TOOLTYPE_MAX  48    /**< most lines that can be edited */
#define TOOLTYPE_SIZE 256   /**< size of a line with NUL, without the brackets */

/** A tooltype. */
typedef struct ToolType {
    char text[TOOLTYPE_SIZE];       /**< its text without brackets */
    int on;                         /**< whether it is switched on */
} ToolType;

/** The tooltypes of an icon. */
typedef struct ToolTypes {
    int count;                      /**< their number */
    ToolType line[TOOLTYPE_MAX];    /**< the lines */
} ToolTypes;

/** A setting of a program, for tooltypes_merge(). */
typedef struct ToolTypeKey {
    const char *key;                /**< its name, compared without case */
    const char *value;              /**< its value, NULL for a tooltype without one */
    int active;                     /**< 0 if it has its default value */
    int done;                       /**< used by tooltypes_merge() */
} ToolTypeKey;

/** @name Settings of a program */
/** @{ */

/**
 * @brief Ask how much room tooltypes_merge() needs.
 * @param keys The settings.
 * @param count Their number.
 * @param old The present tooltypes of the icon, or NULL.
 * @param[out] pointers The number of pointers.
 * @return The number of characters.
 */
unsigned long tooltypes_merge_room(const ToolTypeKey *keys, int count, char *const *old, unsigned long *pointers);

/**
 * @brief Put the settings of a program into the tooltypes of its icon.
 *
 * - An entry of the program keeps its place, also one in brackets.
 * - A setting with its default value is put into brackets with its old value,
 *   so that the icon still shows what can be set. If the icon does not have
 *   it, it is not added.
 * - New entries follow the others, before the pictures of a NewIcon.
 * - Of several entries for a setting the first one stays.
 * - All other lines stay as they are.
 *
 * @param[in,out] keys The settings.
 * @param count Their number.
 * @param old The present tooltypes, or NULL. The new array points to those
 *            that stay.
 * @param[out] array The new tooltypes, NULL at the end.
 * @param[out] text Room for the texts, see tooltypes_merge_room().
 */
void tooltypes_merge(ToolTypeKey *keys, int count, char *const *old, char **array, char *text);
/** @} */

/** @name Lines to edit */
/** @{ */

/**
 * @brief Read the tooltypes of an icon.
 * @param[out] t The lines.
 * @param array The tooltypes of the icon, NULL at the end; or NULL.
 * @return 0 if there are too many or one is too long: They would be lost when
 *         writing.
 */
int tooltypes_read(ToolTypes *t, char *const *array);

/**
 * @brief Change the text of a line.
 *
 * If it is in brackets, they are removed and the line is switched off.
 *
 * @param[in,out] line The line.
 * @param text The new text; the rest of one that is too long is cut off.
 */
void tooltypes_set(ToolType *line, const char *text);

/**
 * @brief Append an empty line that is switched on.
 * @param t The lines.
 * @return Its place, -1 if there is no room.
 */
int tooltypes_add(ToolTypes *t);

/**
 * @brief Remove a line.
 * @param t The lines.
 * @param i Its place.
 */
void tooltypes_remove(ToolTypes *t, int i);

/**
 * @brief Ask how much room tooltypes_write() needs.
 * @param t The lines.
 * @param old The present tooltypes of the icon, or NULL.
 * @param[out] pointers The number of pointers.
 * @return The number of characters.
 */
unsigned long tooltypes_room(const ToolTypes *t, char *const *old, unsigned long *pointers);

/**
 * @brief Make the tooltypes for the icon. Empty lines are left out.
 * @param t The lines.
 * @param old The present tooltypes, or NULL. Those of the pictures are taken
 *            over: the new array points to them.
 * @param[out] array The new tooltypes, NULL at the end.
 * @param[out] text Room for the texts of the lines, see tooltypes_room().
 */
void tooltypes_write(const ToolTypes *t, char *const *old, char **array, char *text);

/** @} */

/**
 * @brief Compare two arrays of tooltypes.
 * @param a The one, or NULL.
 * @param b The other one, or NULL.
 * @return Non-zero if they are equal.
 */
int tooltypes_same(char *const *a, char *const *b);

#endif
