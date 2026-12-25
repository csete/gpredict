/*
  Gpredict: Real-time satellite tracking and orbit prediction program

  Copyright (C)  2026       Miodrag Obradovic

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

/* Unit tests for the pass prediction in predict-tools.c */

#ifdef HAVE_CONFIG_H
#include <build-config.h>
#endif
#include <glib.h>
#include <stdio.h>
#include <string.h>

#include "orbit-tools.h"
#include "predict-tools.h"
#include "qth-data.h"
#include "sat-cfg.h"
#include "sat-log.h"
#include "sgpsdp/sgp4sdp4.h"

/* minimal versions of the functions that need the rest of gpredict */
gint sat_cfg_get_int(sat_cfg_int_e param)
{
    switch (param)
    {
    case SAT_CFG_INT_PRED_MIN_EL:
        return 5;
    case SAT_CFG_INT_PRED_NUM_ENTRIES:
        return 20;
    case SAT_CFG_INT_PRED_RESOLUTION:
        return 10;
    default:
        return 0;
    }
}

void sat_log_log(sat_log_level_t level, const char *fmt, ...)
{
    (void)level;
    (void)fmt;
}

void qth_small_save(qth_t * qth, qth_small_t * qth_small)
{
    (void)qth;
    (void)qth_small;
}

gdouble get_current_daynum(void)
{
    return 0.0;
}

static int init_sat(sat_t * sat, char tle_str[3][80])
{
    memset(sat, 0, sizeof(sat_t));
    if (Get_Next_Tle_Set(tle_str, &sat->tle) != 1)
    {
        printf("Could not read TLE data\n");
        return 1;
    }
    select_ephemeris(sat);
    sat->jul_epoch = Julian_Date_of_Epoch(sat->tle.epoch);
    sat->otype = get_orbit_type(sat);

    return 0;
}

static int test_near_miss(void)
{
    /* Seen from Belgrade, this satellite sets at 00:38 UTC on 2027-01-07,
       peaks just below the horizon around 07:47 and rises at 17:19. */
    char            tle_str[3][80] = {
        "GPS BIIR-13 (PRN 02)",
        "1 28474U 04045A   26345.80132722 -.00000073  00000+0  00000+0 0  9992",
        "2 28474  55.0216 317.7223 0175705 321.8570  39.7545  2.00563576161995"
    };
    const gdouble   start = 2461412.541;        /* 2027-01-07 00:59 UTC */
    const gdouble   rise = 2461413.221; /* 2027-01-07 17:19 UTC */
    sat_t           sat;
    qth_t           qth;
    gdouble         aos, los;
    pass_t         *pass;

    memset(&qth, 0, sizeof(qth_t));
    qth.lat = 44.80;
    qth.lon = 20.46;

    if (init_sat(&sat, tle_str) != 0)
        return 1;

    aos = find_aos(&sat, &qth, start, 3.0);
    if (fabs(aos - rise) > 0.01)
    {
        printf("AOS found at %.4f (expected %.4f)\n", aos, rise);
        return 1;
    }

    /* get_pass() never returns if the LOS is before the start time */
    los = find_los(&sat, &qth, start, 3.0);
    if (los < aos)
    {
        printf("LOS found at %.4f, before AOS at %.4f\n", los, aos);
        return 1;
    }

    pass = get_pass(&sat, &qth, start, 3.0);
    if (pass == NULL || fabs(pass->aos - rise) > 0.01)
    {
        printf("get_pass() did not find the pass\n");
        return 1;
    }
    free_pass(pass);

    return 0;
}

static int test_max_elevation(void)
{
    /* The ISS passes almost straight over Belgrade at 00:04 UTC on
       2026-12-27. The highest point is between two of the pass details. */
    char            tle_str[3][80] = {
        "ISS",
        "1 25544U 98067A   26346.22693184  .00006988  00000+0  13096-3 0  9998",
        "2 25544  51.6310 138.9448 0007185 120.7642 239.4055 15.49846382599357"
    };
    const gdouble   start = 2461401.5;  /* 2026-12-27 00:00 UTC */
    sat_t           sat;
    qth_t           qth;
    pass_t         *pass;
    int             ret = 0;

    memset(&qth, 0, sizeof(qth_t));
    qth.lat = 44.80;
    qth.lon = 20.46;

    if (init_sat(&sat, tle_str) != 0)
        return 1;

    pass = get_pass(&sat, &qth, start, 3.0);
    if (pass == NULL || fabs(pass->max_el - 89.8) > 0.5)
    {
        printf("Max elevation is %.2f (expected 89.8)\n",
               pass ? pass->max_el : 0.0);
        ret = 1;
    }
    if (pass != NULL)
        free_pass(pass);

    return ret;
}

int main(void)
{
    int             ret = 0;

    ret |= test_near_miss();
    ret |= test_max_elevation();

    return ret;
}
