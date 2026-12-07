/*
Copyright (C) 2000 Liam Girdwood <liam@nova-ioe.org>
Copyright (C) 2003 Fabien Chereau
Copyright (C) 2010 Georg Zotti (parts)

This program is free software; you can redistribute it and/or modify
it under the terms of the GNU Library General Public License as published by
the Free Software Foundation; either version 2 of the License, or
(at your option) any later version.

This program is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU General Public License for more details.

You should have received a copy of the GNU General Public License
along with this program; if not, write to the Free Software
Foundation, Inc., 59 Temple Place - Suite 330, Boston, MA 02111-1307, USA.
*/

#ifndef _STELLASTRO_H
#define _STELLASTRO_H

#ifdef __cplusplus
extern "C" {
#endif

/* Calculate mean sidereal time from date.
 * JD is Universal Time (UT), JDE is Terrestrial Time (TT). */
double get_mean_sidereal_time (double JD, double JDE);

/* Calculate apparent sidereal time from date.
 * JD is Universal Time (UT), JDE is Terrestrial Time (TT). */
double get_apparent_sidereal_time (double JD, double JDE);
/* Calculate mean ecliptical obliquity of date in degrees (Vondrak 2011). */
double get_mean_ecliptical_obliquity(double JDE);

/* Vondrak et al. (2011) precession angles. All results are in radians.
 * epsilon_A: mean obliquity of date, chi_A/omega_A/psi_A: precession angles. */
void getPrecessionAnglesVondrak(const double jde, double *epsilon_A, double *chi_A, double *omega_A, double *psi_A);

/* Mean ecliptic obliquity of date in radians (Vondrak 2011). */
double getPrecessionAngleVondrakEpsilon(const double jde);

/* Abridged IAU-2000B nutation angles. Results are in radians. JDE is TT. */
void getNutationAngles(const double JDE, double *deltaPsi, double *deltaEpsilon);

#ifdef __cplusplus
}
#endif


#endif /* _STELLASTRO_H */
