/**
 * @file icontypes.h
 * @brief Writes tooltypes into icons (AmigaOS, icon.library V36).
 *
 * The program opens icon.library and defines IconBase. The pictures and all
 * other contents of an icon stay, and icon.library tells the Workbench about
 * the change. An icon that does not exist is made from the standard one for
 * tools; one that cannot be read is never replaced.
 *
 * Paths are those of the program or project, without ".info".
 *
 * Projects compile src/icontypes.c and src/tooltypes.c themselves.
 *
 * Copyright (c) 2026 André Gewert <agewert@ubergeek.de>
 * Released under the MIT License, see LICENSE.
 */
#ifndef ICONTYPES_H
#define ICONTYPES_H

#include <exec/types.h>
#include <workbench/workbench.h>

#include "tooltypes.h"

/**
 * @brief Save the settings of a program in its icon, see tooltypes_merge().
 * @param path The program.
 * @param[in,out] keys The settings.
 * @param count Their number.
 * @return 0 or the DOS error code.
 */
LONG icontypes_merge(const char *path, ToolTypeKey *keys, int count);

/**
 * @brief Read an icon in order to change it.
 * @param path The program.
 * @param[out] error 0 or the DOS error code.
 * @return The icon, or the standard one for tools if there is none; NULL on
 *         failure. To be freed with FreeDiskObject().
 */
struct DiskObject *icontypes_open(const char *path, LONG *error);

/**
 * @brief Write the edited lines into an icon, if they have changed.
 * @param path The program.
 * @param icon The icon from icontypes_open(); it keeps its old tooltypes.
 * @param t The lines, from tooltypes_read() for this icon.
 * @param[out] error 0 or the DOS error code.
 * @return TRUE if the icon was written; FALSE without an error if nothing has
 *         changed.
 */
BOOL icontypes_write(const char *path, struct DiskObject *icon, const ToolTypes *t, LONG *error);

#endif
