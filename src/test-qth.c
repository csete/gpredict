/*
  Gpredict: Real-time satellite tracking and orbit prediction program

  Copyright (C)  2026       Filip Nowakowicz

  This program is free software; you can redistribute it and/or modify
  it under the terms of the GNU General Public License as published by
  the Free Software Foundation; either version 2 of the License, or
  (at your option) any later version.

  This program is distributed in the hope that it will be useful,
  but WITHOUT ANY WARRANTY; without even the implied warranty of
  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
  GNU General Public License for more details.

  You should have received a copy of the GNU General Public License
  along with this program; if not, visit http://www.fsf.org/
*/

/* Unit test for saving and reading ground stations in qth-data.c */

#ifdef HAVE_CONFIG_H
#include <build-config.h>
#endif
#include <glib.h>
#include <glib/gstdio.h>
#include <locale.h>
#include <math.h>
#include <stdio.h>

#include "qth-data.h"
#include "sat-cfg.h"
#include "sat-log.h"

/* minimal versions of the functions that need the rest of gpredict */
gboolean sat_cfg_get_bool(sat_cfg_bool_e param)
{
    (void)param;

    return FALSE;
}

void sat_log_log(sat_log_level_t level, const char *fmt, ...)
{
    (void)level;
    (void)fmt;
}

/* Save a station, read it back and compare the coordinates. The editor shows
   four decimals. */
static int check_coordinates(const gchar * filename, gdouble lat, gdouble lon)
{
    qth_t           saved = {.lat = lat,.lon = lon,.alt = 321 };
    qth_t          *loaded = g_new0(qth_t, 1);
    int             ret = 0;

    if (!qth_data_save(filename, &saved) || !qth_data_read(filename, loaded))
    {
        printf("Could not save and read %.4f %.4f\n", lat, lon);
        ret = 1;
    }
    else if (fabs(loaded->lat - lat) > 0.00005 ||
             fabs(loaded->lon - lon) > 0.00005 || loaded->alt != saved.alt)
    {
        printf("Saved %.4f %.4f %d, read %.4f %.4f %d\n", lat, lon,
               saved.alt, loaded->lat, loaded->lon, loaded->alt);
        ret = 1;
    }

    g_key_file_free(saved.data);
    qth_data_free(loaded);

    return ret;
}

int main(void)
{
    gchar          *tmpdir, *filename;
    int             ret = 0;

    /* the file must not depend on the locale */
    setlocale(LC_ALL, "");

    tmpdir = g_dir_make_tmp("gpredict-XXXXXX", NULL);
    if (tmpdir == NULL)
    {
        printf("Could not create temporary directory\n");
        return 1;
    }
    filename = g_build_filename(tmpdir, "test.qth", NULL);

    ret |= check_coordinates(filename, 45.1250, -123.4567);
    ret |= check_coordinates(filename, -45.6789, 123.4567);
    ret |= check_coordinates(filename, -0.0001, 0.0001);
    ret |= check_coordinates(filename, -89.9999, -179.9999);
    ret |= check_coordinates(filename, 90.0, 180.0);

    g_remove(filename);
    g_rmdir(tmpdir);
    g_free(filename);
    g_free(tmpdir);

    return ret;
}
