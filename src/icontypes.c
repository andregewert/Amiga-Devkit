/**
 * @file icontypes.c
 * @brief Writes tooltypes into icons.
 *
 * Copyright (c) 2026 André Gewert <agewert@ubergeek.de>
 * Released under the MIT License, see LICENSE.
 */
#include <exec/types.h>
#include <exec/memory.h>
#include <dos/dos.h>
#include <workbench/workbench.h>

#include <proto/dos.h>
#include <proto/exec.h>
#include <proto/icon.h>

#include "icontypes.h"

/**
 * @brief Get the reason of a failure.
 * @return IoErr(), or a general one if icon.library has not set it.
 */
static LONG reason(void)
{
    LONG error = IoErr();

    return error ? error : ERROR_OBJECT_WRONG_TYPE;
}

/**
 * @brief Write an icon with other tooltypes, if they are others.
 * @param path The program.
 * @param icon The icon. It gets its own array back, which FreeDiskObject() frees.
 * @param array The new tooltypes.
 * @param[out] error 0 or the DOS error code.
 * @return TRUE if the icon was written.
 */
static BOOL put(const char *path, struct DiskObject *icon, char **array, LONG *error)
{
    char **old = (char **)icon->do_ToolTypes;
    BOOL ok;

    *error = 0;
    if (tooltypes_same(old, array)) return FALSE;
    icon->do_ToolTypes = (APTR)array;
    ok = PutDiskObject((STRPTR)path, icon) != 0;
    if (!ok) *error = reason();
    icon->do_ToolTypes = (APTR)old;
    return ok;
}

struct DiskObject *icontypes_open(const char *path, LONG *error)
{
    struct DiskObject *icon = GetDiskObject((STRPTR)path);

    *error = 0;
    if (icon) return icon;
    if (IoErr() == ERROR_OBJECT_NOT_FOUND && (icon = GetDefDiskObject(WBTOOL))) {
        icon->do_CurrentX = icon->do_CurrentY = NO_ICON_POSITION;
        return icon;
    }
    *error = reason();
    return NULL;
}

BOOL icontypes_write(const char *path, struct DiskObject *icon, const ToolTypes *t, LONG *error)
{
    char **old = (char **)icon->do_ToolTypes, **array;
    unsigned long pointers, size = tooltypes_room(t, old, &pointers);
    BOOL written;

    if (!(array = AllocVec(pointers * sizeof *array + size, MEMF_ANY))) {
        *error = ERROR_NO_FREE_STORE;
        return FALSE;
    }
    tooltypes_write(t, old, array, (char *)(array + pointers));
    written = put(path, icon, array, error);
    FreeVec(array);
    return written;
}

LONG icontypes_merge(const char *path, ToolTypeKey *keys, int count)
{
    LONG error;
    struct DiskObject *icon = icontypes_open(path, &error);
    char **old, **array;
    unsigned long pointers, size;

    if (!icon) return error;
    old = (char **)icon->do_ToolTypes;
    size = tooltypes_merge_room(keys, count, old, &pointers);
    if ((array = AllocVec(pointers * sizeof *array + size, MEMF_ANY))) {
        tooltypes_merge(keys, count, old, array, (char *)(array + pointers));
        put(path, icon, array, &error);
        FreeVec(array);
    } else {
        error = ERROR_NO_FREE_STORE;
    }
    FreeDiskObject(icon);
    return error;
}
