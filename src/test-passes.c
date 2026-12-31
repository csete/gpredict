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

/* minimum elevation used by the predictions */
static gint     min_el = 5;

/* minimal versions of the functions that need the rest of gpredict */
gint sat_cfg_get_int(sat_cfg_int_e param)
{
    switch (param)
    {
    case SAT_CFG_INT_PRED_MIN_EL:
        return min_el;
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

static int test_inclined_geosynchronous(void)
{
    /* This satellite rises over Belgrade at 21:12 UTC on 2026-12-28 and sets
       at 05:38 on the next day. It never sets in Singapore. */
    char            tle_str[3][80] = {
        "BEIDOU-3 IGSO-2 (C07)",
        "1 44337U 19035A   26360.87074808 -.00000100  00000+0  00000+0 0  9998",
        "2 44337  55.2666 157.1624 0042010 211.1508 157.1250  1.00287649 27607"
    };
    const gdouble   start = 2461403.0;  /* 2026-12-28 12:00 UTC */
    const gdouble   rise = 2461403.3834;
    const gdouble   set = 2461403.7352;
    sat_t           sat;
    qth_t           qth;
    pass_t         *pass;
    int             ret = 0;

    memset(&qth, 0, sizeof(qth_t));
    qth.lat = 44.80;
    qth.lon = 20.46;

    if (init_sat(&sat, tle_str) != 0)
        return 1;

    if (geostationary(&sat))
    {
        printf("Satellite with 55 degrees inclination is geostationary\n");
        ret = 1;
    }

    pass = get_pass(&sat, &qth, start, 3.0);
    if (pass == NULL || fabs(pass->aos - rise) > 0.001 ||
        fabs(pass->los - set) > 0.001)
    {
        printf("Pass from %.4f to %.4f (expected %.4f to %.4f)\n",
               pass ? pass->aos : 0.0, pass ? pass->los : 0.0, rise, set);
        ret = 1;
    }
    if (pass != NULL)
        free_pass(pass);

    qth.lat = 1.35;
    qth.lon = 103.80;
    predict_calc(&sat, &qth, start);
    if (has_aos(&sat, &qth))
    {
        printf("Satellite that is always in range has AOS\n");
        ret = 1;
    }

    return ret;
}

static int test_short_time_window(void)
{
    /* Passes of this satellite last 7 hours. Seen from Belgrade, it sets at
       01:23 UTC on 2026-12-27, rises at 18:04 and sets again at 01:19. */
    char            tle_str[3][80] = {
        "GPS BIIR-13 (PRN 02)",
        "1 28474U 04045A   26345.80132722 -.00000073  00000+0  00000+0 0  9992",
        "2 28474  55.0216 317.7223 0175705 321.8570  39.7545  2.00563576161995"
    };
    const gdouble   start[] = { 2461401.5, 2461402.0 }; /* 00:00, 12:00 UTC */
    const gdouble   rise[] = { 2461401.255, 2461402.2525 };
    const gdouble   set[] = { 2461401.5578, 2461402.5550 };
    sat_t           sat;
    qth_t           qth;
    pass_t         *pass;
    int             i, ret = 0;

    memset(&qth, 0, sizeof(qth_t));
    qth.lat = 44.80;
    qth.lon = 20.46;

    if (init_sat(&sat, tle_str) != 0)
        return 1;

    /* The first time window has no other AOS after the current pass, the
       second one ends before the LOS. */
    for (i = 0; i < 2; i++)
    {
        pass = get_pass(&sat, &qth, start[i], 8.0 / 24.0);
        if (pass == NULL || fabs(pass->aos - rise[i]) > 0.001 ||
            fabs(pass->los - set[i]) > 0.001)
        {
            printf("Pass from %.4f to %.4f (expected %.4f to %.4f)\n",
                   pass ? pass->aos : 0.0, pass ? pass->los : 0.0,
                   rise[i], set[i]);
            ret = 1;
        }
        if (pass != NULL)
            free_pass(pass);
    }

    return ret;
}

static int test_pass_list_time_limit(void)
{
    /* Seen from Belgrade, this satellite rises at 18:04 UTC on 2026-12-27
       and about 4 minutes earlier each day after that. Passes last 7 hours. */
    char            tle_str[3][80] = {
        "GPS BIIR-13 (PRN 02)",
        "1 28474U 04045A   26345.80132722 -.00000073  00000+0  00000+0 0  9992",
        "2 28474  55.0216 317.7223 0175705 321.8570  39.7545  2.00563576161995"
    };
    const gdouble   start = 2461402.0;  /* 2026-12-27 12:00 UTC */
    /* The second limit is during a pass, which must be in the list. The last
       one is no limit, where only the number of passes counts. */
    const gdouble   maxdt[] = { 1.0, 1.5, 0.0 };
    const guint     expected[] = { 1, 2, 3 };
    sat_t           sat;
    qth_t           qth;
    GSList         *passes, *node;
    pass_t         *pass;
    int             i, ret = 0;

    memset(&qth, 0, sizeof(qth_t));
    qth.lat = 44.80;
    qth.lon = 20.46;

    if (init_sat(&sat, tle_str) != 0)
        return 1;

    for (i = 0; i < 3; i++)
    {
        passes = get_passes(&sat, &qth, start, maxdt[i], 3);
        if (g_slist_length(passes) != expected[i])
        {
            printf("Found %u passes in %.1f days (expected %u)\n",
                   g_slist_length(passes), maxdt[i], expected[i]);
            ret = 1;
        }
        for (node = passes; node != NULL; node = node->next)
        {
            pass = PASS(node->data);
            if (maxdt[i] > 0.0 && pass->aos > start + maxdt[i])
            {
                printf("AOS at %.4f is after the time limit %.4f\n",
                       pass->aos, start + maxdt[i]);
                ret = 1;
            }
        }
        free_passes(passes);
    }

    return ret;
}

static int test_min_elevation_events(void)
{
    /* During these three days, some passes of the ISS over Belgrade are above
       the minimum elevation and some are not. None of them reach 90 deg. */
    char            tle_str[3][80] = {
        "ISS",
        "1 25544U 98067A   26346.22693184  .00006988  00000+0  13096-3 0  9998",
        "2 25544  51.6310 138.9448 0007185 120.7642 239.4055 15.49846382599357"
    };
    const gdouble   start = 2461401.5;  /* 2026-12-27 00:00 UTC */
    const gdouble   maxdt = 3.0;
    sat_t           sat;
    qth_t           qth;
    pass_t         *pass, *current;
    gdouble         t;
    gboolean        in_pass;
    gint            i, high = 0, low = 0, ret = 0;

    memset(&qth, 0, sizeof(qth_t));
    qth.lat = 44.80;
    qth.lon = 20.46;

    if (init_sat(&sat, tle_str) != 0)
        return 1;

    min_el = 30;
    for (i = 0; (i < 3 * 1440) && (ret == 0); i++)
    {
        t = start + i / 1440.0;
        update_events(&sat, &qth, t, maxdt);
        predict_calc(&sat, &qth, t);

        /* the current pass if it is high enough, otherwise the next one */
        pass = get_pass(&sat, &qth, t, maxdt);
        in_pass = (pass != NULL) && (pass->aos <= t);
        if (sat_in_pass(&sat) != in_pass)
        {
            printf("Satellite is %sin a pass at %.4f\n",
                   in_pass ? "not " : "", t);
            ret = 1;
        }
        if (pass == NULL || fabs(sat.los - pass->los) > 0.0001 ||
            (!in_pass && fabs(sat.aos - pass->aos) > 0.0001))
        {
            printf("Events at %.4f and %.4f (expected %.4f and %.4f)\n",
                   sat.aos, sat.los, pass ? pass->aos : 0.0,
                   pass ? pass->los : 0.0);
            ret = 1;
        }
        if (pass != NULL)
            free_pass(pass);

        if (sat.el > 0.0)
        {
            current = get_current_pass(&sat, &qth, t);
            if (sat_in_pass(&sat) != (current->max_el >= min_el))
            {
                printf("Pass with %.1f deg elevation is %s\n",
                       current->max_el,
                       sat_in_pass(&sat) ? "used" : "skipped");
                ret = 1;
            }
            free_pass(current);
            if (sat_in_pass(&sat))
                high++;
            else
                low++;
        }
    }
    if (high == 0 || low == 0)
    {
        printf("Expected both high and low passes\n");
        ret = 1;
    }

    min_el = 90;
    update_events(&sat, &qth, start, maxdt);
    predict_calc(&sat, &qth, start + 0.003);    /* during a pass */
    if (sat.aos != 0.0 || sat.los != 0.0 || !sat.low || sat.el <= 0.0 ||
        sat_in_pass(&sat))
    {
        printf("Found events although all passes are too low\n");
        ret = 1;
    }
    min_el = 5;

    return ret;
}

static int test_always_in_range_events(void)
{
    /* This satellite never sets in Singapore, so the minimum elevation does
       not apply. */
    char            tle_str[3][80] = {
        "BEIDOU-3 IGSO-2 (C07)",
        "1 44337U 19035A   26360.87074808 -.00000100  00000+0  00000+0 0  9998",
        "2 44337  55.2666 157.1624 0042010 211.1508 157.1250  1.00287649 27607"
    };
    const gdouble   start = 2461403.0;  /* 2026-12-28 12:00 UTC */
    sat_t           sat;
    qth_t           qth;
    int             ret = 0;

    memset(&qth, 0, sizeof(qth_t));
    qth.lat = 1.35;
    qth.lon = 103.80;

    if (init_sat(&sat, tle_str) != 0)
        return 1;

    min_el = 90;
    update_events(&sat, &qth, start, 3.0);
    predict_calc(&sat, &qth, start);
    if (sat.aos != 0.0 || sat.los != 0.0 || !sat_in_pass(&sat))
    {
        printf("Satellite that is always in range is not in range\n");
        ret = 1;
    }
    min_el = 5;

    return ret;
}

int main(void)
{
    int             ret = 0;

    ret |= test_near_miss();
    ret |= test_max_elevation();
    ret |= test_inclined_geosynchronous();
    ret |= test_short_time_window();
    ret |= test_pass_list_time_limit();
    ret |= test_min_elevation_events();
    ret |= test_always_in_range_events();

    return ret;
}
