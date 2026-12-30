/* -*- Mode: C; tab-width: 4; indent-tabs-mode: t; c-basic-offset: 4 -*- */
/*
    Gpredict: Real-time satellite tracking and orbit prediction program

    Copyright (C)  2001-2008  Alexandru Csete.

    Comments, questions and bugreports should be submitted via
    http://sourceforge.net/projects/gpredict/
    More details can be found at the project home page:

            http://gpredict.oz9aec.net/
 
    This program is free software; you can redistribute it and/or modify
    it under the terms of the GNU General Public License as published by
    the Free Software Foundation; either version 2 of the License, or
    (at your option) any later version.
  
    This program is distributed in the hope that it will be useful,
    but WITHOUT ANY WARRANTY; without even the implied warranty of
    MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
    GNU General Public License for more details.
  
    You should have received a copy of the GNU General Public License
    along with this program; if not, write to the
          Free Software Foundation, Inc.,
      59 Temple Place, Suite 330,
      Boston, MA  02111-1307
      USA
*/
/* Unit test for SGP4 */
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <math.h>
#include "sgp4sdp4.h"

#define TEST_STEPS 5

/* structure to hold a set of data */
typedef struct {
    double          t;
    double          x;
    double          y;
    double          z;
    double          vx;
    double          vy;
    double          vz;
} dataset_t;


const dataset_t expected[TEST_STEPS] = {
    {0.0,
     2328.97048951, -5995.22076416, 1719.97067261,
     2.91207230, -0.98341546, -7.09081703},
    {360.0,
     2456.10705566, -6071.93853760, 1222.89727783,
     2.67938992, -0.44829041, -7.22879231},
    {720.0,
     2567.56195068, -6112.50384522, 713.96397400,
     2.44024599, 0.09810869, -7.31995916},
    {1080.0,
     2663.09078980, -6115.48229980, 196.39640427,
     2.19611958, 0.65241995, -7.36282432},
    {1440.0,
     2742.55133057, -6079.67144775, -326.38095856,
     1.94850229, 1.21106251, -7.35619372}
};


/* check digit of a 69 character TLE line, as computed by Checksum_Good() */
static char line_checksum(const char *line)
{
    int             i, sum = 0;

    for (i = 0; i < 68; i++)
    {
        if ((line[i] >= '0') && (line[i] <= '9'))
            sum += line[i] - '0';
        else if (line[i] == '-')
            sum += 1;
    }

    return (char)('0' + sum % 10);
}

char            tle_str[3][80];
sat_t           sat;

int main(void)
{
    FILE           *fp;
    int             i;

    /* read tle file */
    fp = fopen("test-001.tle", "r");
    if (fp != NULL)
    {
        if (fgets(tle_str[0], 80, fp) == NULL)
        {
            printf("Error reading TLE line 1\n");
            fclose(fp);
            return 1;
        }
        if (fgets(tle_str[1], 80, fp) == NULL)
        {
            printf("Error reading TLE line 2\n");
            fclose(fp);
            return 1;
        }
        if (fgets(tle_str[2], 80, fp) == NULL)
        {
            printf("Error reading TLE line 3\n");
            fclose(fp);
            return 1;
        }
        fclose(fp);

        if (Get_Next_Tle_Set(tle_str, &sat.tle) == 1)
        {
            printf("TEST DATA:\n");
        }
        else
        {
            printf("Could not read TLE data 1\n");
            return 1;
        }
    }
    else
    {
        printf("Could not open test-001.tle\n");
        return 1;
    }

    printf("%s", tle_str[0]);
    printf("%s", tle_str[1]);
    printf("%s", tle_str[2]);

    /* the mean motion field is eleven characters wide */
    if (fabs(sat.tle.xno - 16.05824518) > 1.0e-9)
    {
        printf("Mean motion read as %.8f (expected 16.05824518)\n",
               sat.tle.xno);
        return 1;
    }

    /* two-digit epoch years 57-99 belong to the 20th century */
    if (sat.tle.epoch_year != 1980)
    {
        printf("Epoch year read as %u (expected 1980)\n", sat.tle.epoch_year);
        return 1;
    }

    /* a letter in the epoch field must be rejected, even when it
       replaced a 0 and the checksum still holds */
    {
        char            tle_set[139];

        memcpy(tle_set, tle_str[1], 69);
        memcpy(&tle_set[69], tle_str[2], 69);
        tle_set[138] = '\0';

        if (!Good_Elements(tle_set))
        {
            printf("Good_Elements() rejected the unmodified TLE\n");
            return 1;
        }

        tle_set[27] = 'O';      /* epoch 80275.98708465 -> 80275.987O8465 */
        if (Good_Elements(tle_set))
        {
            printf("Good_Elements() accepted a letter in the epoch\n");
            return 1;
        }

        tle_set[27] = '0';
        tle_set[20] = ' ';      /* day of year 5, padded with spaces */
        tle_set[21] = ' ';
        tle_set[68] = line_checksum(tle_set);
        if (!Good_Elements(tle_set))
        {
            printf("Good_Elements() rejected a space-padded day of year\n");
            return 1;
        }
    }

    /* Alpha-5 catalog numbers (IDs >= 100000). */
    {
        char            a5_str[3][80];
        tle_t           a5_tle;

        if (Convert_Sat_Catnr("25544") != 25544)
        {
            printf("Convert_Sat_Catnr(25544) returned %d\n",
                   Convert_Sat_Catnr("25544"));
            return 1;
        }
        if (Convert_Sat_Catnr("a1286") != 101286)
        {
            printf("Convert_Sat_Catnr(a1286) returned %d (expected 101286)\n",
                   Convert_Sat_Catnr("a1286"));
            return 1;
        }

        strcpy(a5_str[0], "OBJECT A1286");
        strcpy(a5_str[1],
               "1 A1286U 26249D   26310.97532605  .00001678  00000-0  14252-3 0  9998");
        strcpy(a5_str[2],
               "2 A1286  45.2801 232.2047 0090652 210.3603 149.2004 14.99515474   207");
        if (Get_Next_Tle_Set(a5_str, &a5_tle) != 1)
        {
            printf("Get_Next_Tle_Set() rejected an Alpha-5 catalog TLE\n");
            return 1;
        }
        if (a5_tle.catnr != 101286)
        {
            printf("Alpha-5 catalog A1286 read as %d (expected 101286)\n",
                   a5_tle.catnr);
            return 1;
        }
        if (a5_tle.epoch_year != 2026)
        {
            printf("Epoch year read as %u (expected 2026)\n",
                   a5_tle.epoch_year);
            return 1;
        }

        /* Satellite names with and without operational status (issue #480) */
        {
            static const struct {
                const char     *line;
                const char     *name;
                op_stat_t       status;
            } names[] = {
                {"NOAA 15 [B]", "NOAA 15", OP_STAT_STDBY},
                {"NOAA 15[B]", "NOAA 15", OP_STAT_STDBY},
                {"NOAA 15   ", "NOAA 15", OP_STAT_UNKNOWN},
                {"[+]", "2026-249D", OP_STAT_OPERATIONAL},
                {"[-] NOAA 15", "2026-249D", OP_STAT_NONOP},
                {" [+]", "2026-249D", OP_STAT_OPERATIONAL},
                {"", "2026-249D", OP_STAT_UNKNOWN},
                {"123456789012345678901 [S]", "123456789012345678901",
                 OP_STAT_SPARE},
                {"1234567890123456789012345", "123456789012345678901234",
                 OP_STAT_UNKNOWN}
            };
            unsigned int    n;

            for (n = 0; n < sizeof(names) / sizeof(names[0]); n++)
            {
                /* make sure that a missing terminator is noticed */
                memset(&a5_tle, '#', sizeof(a5_tle));
                strcpy(a5_str[0], names[n].line);
                if (Get_Next_Tle_Set(a5_str, &a5_tle) != 1 ||
                    strncmp(a5_tle.sat_name, names[n].name,
                            sizeof(a5_tle.sat_name)) != 0 ||
                    a5_tle.status != names[n].status)
                {
                    printf("Satellite name \"%s\" read as \"%.25s\" "
                           "(status %d)\n", names[n].line, a5_tle.sat_name,
                           a5_tle.status);
                    return 1;
                }
            }

            /* no name and no international designator */
            strcpy(a5_str[0], "[+]");
            strcpy(a5_str[1],
                   "1 A1286U          26310.97532605  .00001678  00000-0  14252-3 0  9995");
            if (Get_Next_Tle_Set(a5_str, &a5_tle) != 1 ||
                strcmp(a5_tle.sat_name, "OBJECT 101286") != 0)
            {
                printf("Satellite without name and designator read as "
                       "\"%.25s\"\n", a5_tle.sat_name);
                return 1;
            }
        }
    }

    select_ephemeris(&sat);

    printf("\nDEEP_SPACE_EPHEM: %d (expected 0)\n\n",
           (sat.flags & DEEP_SPACE_EPHEM_FLAG));


    printf("                         RESULT          EXPECTED          "
           "  DELTA\n");
    printf("-----------------------------------------------------------"
           "-------------------\n");

    for (i = 0; i < TEST_STEPS; i++)
    {

        SGP4(&sat, expected[i].t);
        Convert_Sat_State(&sat.pos, &sat.vel);

        printf("STEP %d  t: %6.1f  X: %14.8f   %14.8f   %.8f (%.5f%%)\n",
               i + 1, expected[i].t, sat.pos.x, expected[i].x,
               fabs(sat.pos.x - expected[i].x),
               100.0 * fabs(sat.pos.x - expected[i].x) / fabs(expected[i].x));
        printf("                   Y: %14.8f   %14.8f   %.8f (%.5f%%)\n",
               sat.pos.y, expected[i].y,
               fabs(sat.pos.y - expected[i].y),
               100.0 * fabs(sat.pos.y - expected[i].y) / fabs(expected[i].y));
        printf("                   Z: %14.8f   %14.8f   %.8f (%.5f%%)\n",
               sat.pos.z, expected[i].z,
               fabs(sat.pos.z - expected[i].z),
               100.0 * fabs(sat.pos.z - expected[i].z) / fabs(expected[i].z));
        printf("                  VX: %14.8f   %14.8f   %.8f (%.5f%%)\n",
               sat.vel.x, expected[i].vx,
               fabs(sat.vel.x - expected[i].vx),
               100.0 * fabs(sat.vel.x -
                            expected[i].vx) / fabs(expected[i].vx));
        printf("                  VY: %14.8f   %14.8f   %.8f (%.5f%%)\n",
               sat.vel.y, expected[i].vy, fabs(sat.vel.y - expected[i].vy),
               100.0 * fabs(sat.vel.y -
                            expected[i].vy) / fabs(expected[i].vy));
        printf("                  VZ: %14.8f   %14.8f   %.8f (%.5f%%)\n",
               sat.vel.z, expected[i].vz, fabs(sat.vel.z - expected[i].vz),
               100.0 * fabs(sat.vel.z -
                            expected[i].vz) / fabs(expected[i].vz));
    }

    return 0;
}
