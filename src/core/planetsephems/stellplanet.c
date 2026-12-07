/*
Copyright (C) 2003 Fabien Chereau

This program is free software; you can redistribute it and/or modify
it under the terms of the GNU General Public License as published by
the Free Software Foundation; either version 2 of the License, or
(at your option) any later version.

This program is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU General Public License for more details.

You should have received a copy of the GNU General Public License
along with this program; if not, write to the Free Software
Foundation, Inc., 51 Franklin Street, Suite 500, Boston, MA  02110-1335, USA.
*/

#include <math.h>

#include "vsop87.h"
#include "elp82b.h"
#include "marssat.h"
#include "l12.h"
#include "tass17.h"
#include "gust86.h"

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

/* VSOP87 body indices (PC keeps these in EphemWrapper). */
enum {
	VSOP87_MERCURY = 0,
	VSOP87_VENUS   = 1,
	VSOP87_EMB     = 2,
	VSOP87_MARS    = 3,
	VSOP87_JUPITER = 4,
	VSOP87_SATURN  = 5,
	VSOP87_URANUS  = 6,
	VSOP87_NEPTUNE = 7
};

void get_pluto_helio_coords(double jd, double * X, double * Y, double * Z);

static void copy6(const double in[6], double xyz[3], double xyzdot[3])
{
	xyz[0]=in[0]; xyz[1]=in[1]; xyz[2]=in[2];
	xyzdot[0]=in[3]; xyzdot[1]=in[4]; xyzdot[2]=in[5];
}

void get_pluto_helio_coordsv(double jd,double xyz[3], double xyzdot[3], void* unused)
{
	(void)unused;
	get_pluto_helio_coords(jd, &xyz[0], &xyz[1], &xyz[2]);
	xyzdot[0]=0.; xyzdot[1]=0.; xyzdot[2]=0.;
}

/* Return 0 of course... */
void get_sun_helio_coordsv(double jd,double xyz[3], double xyzdot[3], void* unused)
{
	(void)jd; (void)unused;
	xyz[0]=0.; xyz[1]=0.; xyz[2]=0.;
	xyzdot[0]=0.; xyzdot[1]=0.; xyzdot[2]=0.;
}

void get_mercury_helio_coordsv(double jd,double xyz[3], double xyzdot[3], void* unused)
{
	double x6[6]; (void)unused;
	GetVsop87Coor(jd,VSOP87_MERCURY,x6); copy6(x6,xyz,xyzdot);
}
void get_venus_helio_coordsv(double jd,double xyz[3], double xyzdot[3], void* unused)
{
	double x6[6]; (void)unused;
	GetVsop87Coor(jd,VSOP87_VENUS,x6); copy6(x6,xyz,xyzdot);
}

void get_earth_helio_coordsv(const double jd,double xyz[3], double xyzdot[3], void* unused)
{
	double x6[6];
	double moon[3];
	(void)unused;
	GetVsop87Coor(jd,VSOP87_EMB,x6);
	GetElp82bCoor(jd,moon);
	/* Earth != EMB:
	   0.0121505677733761 = mu_m/(1+mu_m),
	   mu_m = mass(moon)/mass(earth) = 0.01230002 */
	x6[0] -= 0.0121505677733761 * moon[0];
	x6[1] -= 0.0121505677733761 * moon[1];
	x6[2] -= 0.0121505677733761 * moon[2];
	copy6(x6,xyz,xyzdot);
}

void get_mars_helio_coordsv(double jd,double xyz[3], double xyzdot[3], void* unused)
{
	double x6[6]; (void)unused;
	GetVsop87Coor(jd,VSOP87_MARS,x6); copy6(x6,xyz,xyzdot);
}
void get_jupiter_helio_coordsv(double jd,double xyz[3], double xyzdot[3], void* unused)
{
	double x6[6]; (void)unused;
	GetVsop87Coor(jd,VSOP87_JUPITER,x6); copy6(x6,xyz,xyzdot);
}
void get_saturn_helio_coordsv(double jd,double xyz[3], double xyzdot[3], void* unused)
{
	double x6[6]; (void)unused;
	GetVsop87Coor(jd,VSOP87_SATURN,x6); copy6(x6,xyz,xyzdot);
}
void get_uranus_helio_coordsv(double jd,double xyz[3], double xyzdot[3], void* unused)
{
	double x6[6]; (void)unused;
	GetVsop87Coor(jd,VSOP87_URANUS,x6); copy6(x6,xyz,xyzdot);
}
void get_neptune_helio_coordsv(double jd,double xyz[3], double xyzdot[3], void* unused)
{
	double x6[6]; (void)unused;
	GetVsop87Coor(jd,VSOP87_NEPTUNE,x6); copy6(x6,xyz,xyzdot);
}

void get_mercury_helio_osculating_coords(double jd0,double jd,double xyz[3], double xyzdot[3])
{
	double x6[6]; GetVsop87OsculatingCoor(jd0,jd,VSOP87_MERCURY,x6); copy6(x6,xyz,xyzdot);
}
void get_venus_helio_osculating_coords(double jd0,double jd,double xyz[3], double xyzdot[3])
{
	double x6[6]; GetVsop87OsculatingCoor(jd0,jd,VSOP87_VENUS,x6); copy6(x6,xyz,xyzdot);
}
void get_earth_helio_osculating_coords(double jd0,double jd,double xyz[3], double xyzdot[3])
{
	double x6[6]; GetVsop87OsculatingCoor(jd0,jd,VSOP87_EMB,x6); copy6(x6,xyz,xyzdot);
}
void get_mars_helio_osculating_coords(double jd0,double jd,double xyz[3], double xyzdot[3])
{
	double x6[6]; GetVsop87OsculatingCoor(jd0,jd,VSOP87_MARS,x6); copy6(x6,xyz,xyzdot);
}
void get_jupiter_helio_osculating_coords(double jd0,double jd,double xyz[3], double xyzdot[3])
{
	double x6[6]; GetVsop87OsculatingCoor(jd0,jd,VSOP87_JUPITER,x6); copy6(x6,xyz,xyzdot);
}
void get_saturn_helio_osculating_coords(double jd0,double jd,double xyz[3], double xyzdot[3])
{
	double x6[6]; GetVsop87OsculatingCoor(jd0,jd,VSOP87_SATURN,x6); copy6(x6,xyz,xyzdot);
}
void get_uranus_helio_osculating_coords(double jd0,double jd,double xyz[3], double xyzdot[3])
{
	double x6[6]; GetVsop87OsculatingCoor(jd0,jd,VSOP87_URANUS,x6); copy6(x6,xyz,xyzdot);
}
void get_neptune_helio_osculating_coords(double jd0,double jd,double xyz[3], double xyzdot[3])
{
	double x6[6]; GetVsop87OsculatingCoor(jd0,jd,VSOP87_NEPTUNE,x6); copy6(x6,xyz,xyzdot);
}
void get_pluto_helio_osculating_coords(double jd0,double jd,double xyz[3], double xyzdot[3])
{
	(void)jd0;
	get_pluto_helio_coords(jd, &xyz[0], &xyz[1], &xyz[2]);
	xyzdot[0]=0.; xyzdot[1]=0.; xyzdot[2]=0.;
}

/* Calculate the rectangular geocentric lunar coordinates to the inertial mean
 * ecliptic and equinox of J2000.
 * The geocentric coordinates returned are in units of AU.
 * This function is based upon the Lunar Solution ELP2000-82B by
 * Michelle Chapront-Touze and Jean Chapront of the Bureau des Longitudes,
 * Paris. ELP 2000-82B theory
 * param jd Julian day, rect pos */
void get_lunar_parent_coordsv(double jd,double xyz[3], double xyzdot[3], void* unused)
{
	(void)unused;
	// Compute speed from positional difference within 10 seconds.
	GetElp82bCoor(jd+10.0/86400.0, xyzdot);
	GetElp82bCoor(jd,xyz);
	xyzdot[0]-=xyz[0]; xyzdot[1]-=xyz[1]; xyzdot[2]-=xyz[2];
	const double factor=8640.; // 86400/10 seconds
	xyzdot[0]*=factor; xyzdot[1]*=factor; xyzdot[2]*=factor;

	/* Correct for the difference between the Moon's geometric centre and its
	 * centre of mass. Important for solar eclipses and lunar occultations.
	 * Reference: Astronomical Phenomena for the year 2017, USNO/HMNAO, p.69. */
	const double lng=atan2(xyz[1],xyz[0]) + 0.50/3600.0*M_PI/180.0;
	const double xy=sqrt(xyz[0]*xyz[0]+xyz[1]*xyz[1]);
	const double lat=atan2(xyz[2],xy) - 0.25/3600.0*M_PI/180.0;
	const double r=sqrt(xyz[0]*xyz[0]+xyz[1]*xyz[1]+xyz[2]*xyz[2]);
	const double cosLat=cos(lat);
	xyz[0]=r*cosLat*cos(lng);
	xyz[1]=r*cosLat*sin(lng);
	xyz[2]=r*sin(lat);
}

void get_phobos_parent_coordsv(double jd,double xyz[3], double xyzdot[3], void* unused)
{
	(void)unused;
	GetMarsSatCoor(jd,MARS_SAT_PHOBOS,xyz,xyzdot);
}
void get_deimos_parent_coordsv(double jd,double xyz[3], double xyzdot[3], void* unused)
{
	(void)unused;
	GetMarsSatCoor(jd,MARS_SAT_DEIMOS,xyz,xyzdot);
}

void get_io_parent_coordsv(double jd,double xyz[3], double xyzdot[3], void* unused)
{
	(void)unused;
	GetL12Coor(jd,L12_IO,xyz,xyzdot);
}
void get_europa_parent_coordsv(double jd,double xyz[3], double xyzdot[3], void* unused)
{
	(void)unused;
	GetL12Coor(jd,L12_EUROPA,xyz,xyzdot);
}
void get_ganymede_parent_coordsv(double jd,double xyz[3], double xyzdot[3], void* unused)
{
	(void)unused;
	GetL12Coor(jd,L12_GANYMEDE,xyz,xyzdot);
}
void get_callisto_parent_coordsv(double jd,double xyz[3], double xyzdot[3], void* unused)
{
	(void)unused;
	GetL12Coor(jd,L12_CALLISTO,xyz,xyzdot);
}

void get_mimas_parent_coordsv(double jd,double xyz[3], double xyzdot[3], void* unused)
{
	(void)unused;
	GetTass17Coor(jd,TASS17_MIMAS,xyz,xyzdot);
}
void get_enceladus_parent_coordsv(double jd,double xyz[3], double xyzdot[3], void* unused)
{
	(void)unused;
	GetTass17Coor(jd,TASS17_ENCELADUS,xyz,xyzdot);
}
void get_tethys_parent_coordsv(double jd,double xyz[3], double xyzdot[3], void* unused)
{
	(void)unused;
	GetTass17Coor(jd,TASS17_TETHYS,xyz,xyzdot);
}
void get_dione_parent_coordsv(double jd,double xyz[3], double xyzdot[3], void* unused)
{
	(void)unused;
	GetTass17Coor(jd,TASS17_DIONE,xyz,xyzdot);
}
void get_rhea_parent_coordsv(double jd,double xyz[3], double xyzdot[3], void* unused)
{
	(void)unused;
	GetTass17Coor(jd,TASS17_RHEA,xyz,xyzdot);
}
void get_titan_parent_coordsv(double jd,double xyz[3], double xyzdot[3], void* unused)
{
	(void)unused;
	GetTass17Coor(jd,TASS17_TITAN,xyz,xyzdot);
}
void get_hyperion_parent_coordsv(double jd,double xyz[3], double xyzdot[3], void* unused)
{
	(void)unused;
	GetTass17Coor(jd,TASS17_HYPERION,xyz,xyzdot);
}
void get_iapetus_parent_coordsv(double jd,double xyz[3], double xyzdot[3], void* unused)
{
	(void)unused;
	GetTass17Coor(jd,TASS17_IAPETUS,xyz,xyzdot);
}

void get_miranda_parent_coordsv(double jd,double xyz[3], double xyzdot[3], void* unused)
{
	(void)unused;
	GetGust86Coor(jd,GUST86_MIRANDA,xyz,xyzdot);
}
void get_ariel_parent_coordsv(double jd,double xyz[3], double xyzdot[3], void* unused)
{
	(void)unused;
	GetGust86Coor(jd,GUST86_ARIEL,xyz,xyzdot);
}
void get_umbriel_parent_coordsv(double jd,double xyz[3], double xyzdot[3], void* unused)
{
	(void)unused;
	GetGust86Coor(jd,GUST86_UMBRIEL,xyz,xyzdot);
}
void get_titania_parent_coordsv(double jd,double xyz[3], double xyzdot[3], void* unused)
{
	(void)unused;
	GetGust86Coor(jd,GUST86_TITANIA,xyz,xyzdot);
}
void get_oberon_parent_coordsv(double jd,double xyz[3], double xyzdot[3], void* unused)
{
	(void)unused;
	GetGust86Coor(jd,GUST86_OBERON,xyz,xyzdot);
}
