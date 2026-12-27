/*
  Gpredict: Real-time satellite tracking and orbit prediction program

  Copyright (C)  2026       Claniel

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

/* Unit tests for the transponder import in trsp-update.c */

#ifdef HAVE_CONFIG_H
#include <build-config.h>
#endif
#include <glib.h>
#include <glib/gstdio.h>
#include <stdio.h>

#include "compat.h"
#include "sat-cfg.h"
#include "sat-log.h"
#include "trsp-conf.h"
#include "trsp-update.h"

/* minimal versions of the functions that need the rest of gpredict */
gchar *sat_cfg_get_str(sat_cfg_str_e param)
{
    (void)param;

    return NULL;
}

void sat_log_log(sat_log_level_t level, const char *fmt, ...)
{
    (void)level;
    (void)fmt;
}

/* METEOR-M2 3 uses the same description for more than one frequency and AQUA
   has square brackets in one of its descriptions */
static const gchar *transmitters = "["
    "{\"description\":\"HRPT\",\"downlink_low\":1700000000,"
    "\"mode_id\":1,\"norad_cat_id\":57166},"
    "{\"description\":\"LRPT\",\"downlink_low\":137912500,"
    "\"mode_id\":1,\"norad_cat_id\":57166},"
    "{\"description\":\"S-band telemetry\",\"downlink_low\":2287500000,"
    "\"mode_id\":1,\"norad_cat_id\":27424},"
    "{\"description\":\"LRPT\",\"uplink_low\":145900000,"
    "\"downlink_low\":137100000,\"mode_id\":1,\"norad_cat_id\":57166},"
    "{\"description\":\"X-band [SQPSK, RHCP]\",\"downlink_low\":8160000000,"
    "\"mode_id\":1,\"norad_cat_id\":27424},"
    "{\"description\":\"LRPT (2)\",\"downlink_low\":137900000,"
    "\"mode_id\":1,\"norad_cat_id\":57166}]";

static int check_trsp(guint catnum, const trsp_t * expected, guint num)
{
    GSList         *trsplist;
    trsp_t         *trsp;
    guint           i;
    int             ret = 0;

    trsplist = read_transponders(catnum);
    if (g_slist_length(trsplist) != num)
    {
        printf("%u: Read %u transponders (expected %u)\n", catnum,
               g_slist_length(trsplist), num);
        ret = 1;
    }

    for (i = 0; ret == 0 && i < num; i++)
    {
        trsp = (trsp_t *) g_slist_nth_data(trsplist, i);
        if (g_strcmp0(trsp->name, expected[i].name) != 0 ||
            trsp->uplow != expected[i].uplow ||
            trsp->downlow != expected[i].downlow)
        {
            printf("%u: Transponder %u is '%s' %" G_GINT64_FORMAT " %"
                   G_GINT64_FORMAT "\n", catnum, i, trsp->name, trsp->uplow,
                   trsp->downlow);
            ret = 1;
        }
    }
    free_transponders(trsplist);

    return ret;
}

static int test_transponder_names(gchar * input_file)
{
    const trsp_t    meteor[] = {
        {.name = "HRPT",.downlow = 1700000000},
        {.name = "LRPT",.downlow = 137912500},
        {.name = "LRPT (2)",.uplow = 145900000,.downlow = 137100000},
        {.name = "LRPT (2) (2)",.downlow = 137900000}
    };
    const trsp_t    aqua[] = {
        {.name = "S-band telemetry",.downlow = 2287500000},
        {.name = "X-band (SQPSK, RHCP)",.downlow = 8160000000}
    };
    int             i, ret = 0;

    /* the second update replaces the files, the names have to be the same */
    for (i = 0; i < 2; i++)
    {
        trsp_update_files(input_file);
        ret |= check_trsp(57166, meteor, G_N_ELEMENTS(meteor));
        ret |= check_trsp(27424, aqua, G_N_ELEMENTS(aqua));
    }

    return ret;
}

int main(void)
{
    gchar          *tmpdir, *confdir, *trspdir, *input_file, *file;
    int             ret = 1;

    /* use a temporary directory instead of the configuration of the user */
    tmpdir = g_dir_make_tmp("gpredict-XXXXXX", NULL);
    if (tmpdir == NULL)
    {
        printf("Could not create temporary directory\n");
        return 1;
    }
    g_setenv("HOME", tmpdir, TRUE);
    g_setenv("XDG_CONFIG_HOME", tmpdir, TRUE);

    confdir = get_user_conf_dir();
    trspdir = get_trsp_dir();
    input_file = g_build_filename(tmpdir, "transmitters.json", NULL);

    if (g_mkdir_with_parents(trspdir, 0755) == 0 &&
        g_file_set_contents(input_file, transmitters, -1, NULL))
        ret = test_transponder_names(input_file);
    else
        printf("Could not write to %s\n", tmpdir);

    file = trsp_file_name("57166.trsp");
    g_remove(file);
    g_free(file);
    file = trsp_file_name("27424.trsp");
    g_remove(file);
    g_free(file);
    g_remove(input_file);
    g_rmdir(trspdir);
    g_rmdir(confdir);
    g_rmdir(tmpdir);

    g_free(input_file);
    g_free(trspdir);
    g_free(confdir);
    g_free(tmpdir);

    return ret;
}
