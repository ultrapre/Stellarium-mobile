/*
 * Stellarium
 * Copyright (C) 2002 Fabien Chereau
 *
 * This program is free software; you can redistribute it and/or
 * modify it under the terms of the GNU General Public License
 * as published by the Free Software Foundation; either version 2
 * of the License, or (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, write to the Free Software
 * Foundation, Inc., 51 Franklin Street, Suite 500, Boston, MA  02110-1335, USA.
 */

#ifndef _STELOBJECT_HPP_
#define _STELOBJECT_HPP_

#include <QFlags>
#include <QString>
#include <QVariantMap>
#include <QMultiMap>
#include "VecMath.hpp"
#include "StelObjectType.hpp"
#include "StelRegionObject.hpp"

class StelCore;

//! The base abstract class for sky objects used in Stellarium like Stars, Planets, Constellations etc...
//! Normally you should use StelObjectP instead of StelObject* which have by default the same behaviour,
//! but which can be added reference counting if needed.
//! @sa StelObjectP
class StelObject : public StelRegionObject
{
public:
	//! @enum InfoStringGroup used as named bitfield flags as specifiers to
	//! filter results of getInfoString. The precise definition of these should
	//! be documented in the getInfoString documentation for the derived classes
	//! for all specifiers which are defined in that derivative.
	//! Use InfoStringGroup instead.
	enum InfoStringGroupFlags
    {
        None			= 0x00000000, //!< Show Nothing
        Name			= 0x00000001, //!< An object's name
        CatalogNumber		= 0x00000002, //!< Catalog numbers
        Magnitude		= 0x00000004, //!< Magnitude related data
        RaDecJ2000		= 0x00000008, //!< The equatorial position (J2000 ref)
        RaDecOfDate		= 0x00000010, //!< The equatorial position (of date)
        AltAzi			= 0x00000020, //!< The position (Altitude/Azimuth)
        Distance		= 0x00000040, //!< Info about an object's distance
        Elongation		= 0x00000080, //!< Info about elongation, phase angle etc. Most useful for Planets, but possible for all objects.
        Size			= 0x00000100, //!< Info about an object's size
        Velocity		= 0x00000200, //!< Info about object's velocity
        ProperMotion		= 0x00000400, //!< Annual proper motion (for stars) or hourly motion (for Planets)
        Extra			= 0x00000800, //!< Derived class-specific extra fields
        HourAngle		= 0x00001000, //!< The hour angle + DE (of date)
        AbsoluteMagnitude	= 0x00002000, //!< The absolute magnitude
        GalacticCoord		= 0x00004000, //!< The galactic position
        SupergalacticCoord	= 0x00008000, //!< The supergalactic position
        OtherCoord		= 0x00010000, //!< Unspecified additional coordinates. These can be "injected" into the extraInfoStrings by plugins.
        ObjectType		= 0x00020000, //!< The type of the object (star, planet, etc.)
        Type			= ObjectType,  //!< Mobile alias for ObjectType
        EclipticCoordJ2000	= 0x00040000, //!< The ecliptic position (J2000.0 ref) [+ XYZ of VSOP87A (used mainly for debugging, not public)]
        EclipticCoordOfDate	= 0x00080000, //!< The ecliptic position (of date)
        IAUConstellation        = 0x00100000, //!< Three-letter constellation code (And, Boo, Cas, ...)
        CulturalConstellation   = 0x00200000, //!< Culture-relevant constellation info
        SiderealTime		= 0x00400000, //!< Mean and Apparent Sidereal Time
        RTSTime			= 0x00800000, //!< Time of rise, transit and set of celestial object
        SolarLunarPosition      = 0x01000000, //!< Show Solar and Lunar horizontal position (on Earth location only)
        Script                  = 0x02000000, //!< Should be used by Scripts only which can inject extraInfoStrings.
        DebugAid                = 0x04000000, //!< Can be used for development only, place messages into extraInfoStrings.
        NoFont			= 0x08000000,
        PlainText		= 0x10000000  //!< Strip HTML tags from output
	};
	typedef QFlags<InfoStringGroupFlags> InfoStringGroup;
	Q_FLAGS(InfoStringGroup)

	//! A pre-defined "all available" set of specifiers for the getInfoString flags argument to getInfoString
	static const InfoStringGroupFlags AllInfo = (InfoStringGroupFlags)(Name|CatalogNumber|Magnitude|RaDecJ2000|RaDecOfDate|AltAzi|
									   Distance|Elongation|Size|Velocity|ProperMotion|Extra|HourAngle|AbsoluteMagnitude|
									   GalacticCoord|SupergalacticCoord|OtherCoord|ObjectType|EclipticCoordJ2000|
									   EclipticCoordOfDate|IAUConstellation|CulturalConstellation|SiderealTime|RTSTime|SolarLunarPosition);
	//! A pre-defined "default" set of specifiers for the getInfoString flags argument to getInfoString
	static const InfoStringGroupFlags DefaultInfo = (InfoStringGroupFlags)(Name|CatalogNumber|Magnitude|RaDecOfDate|HourAngle|AltAzi|OtherCoord|
									  Distance|Elongation|Size|Velocity|Extra|IAUConstellation|CulturalConstellation|SiderealTime|RTSTime);
	//! A pre-defined set of specifiers for the getInfoString flags argument to getInfoString
	static const InfoStringGroupFlags ShortInfo = (InfoStringGroupFlags)(Name|CatalogNumber|Magnitude|RaDecJ2000);

	virtual ~StelObject() {}

	//! Default implementation of the getRegion method.
	//! Return the spatial region of the object.
	virtual SphericalRegionP getRegion() const {return SphericalRegionP(new SphericalPoint(getJ2000EquatorialPos(NULL)));}

	//! Default implementation of the getPointInRegion method.
	//! Return the J2000 Equatorial Position of the object.
	virtual Vec3d getPointInRegion() const {return getJ2000EquatorialPos(NULL);}
	
	//! Write I18n information about the object in QString.
	//! @param core the StelCore object to use
	//! @param flags a set of InfoStringGroup flags which are used to
	//! filter the return value - including specified types of information
	//! and altering the output format.
	//! @return an HTML string containing information about the StelObject.
	virtual QString getInfoString(const StelCore *core, const InfoStringGroup& flags=StelObject::AllInfo) const = 0;

	//! Return object's type. It should be the name of the class.
	virtual QString getType() const = 0;

	//! Return object's type. It should be English lowercase name of the astronomical type of the object.
	virtual QString getObjectType() const {return getType();}
	//! Return object's type. It should be translated lowercase name of the type of the object.
	virtual QString getObjectTypeI18n() const {return getObjectType();}

	//! Returns a unique identifier for this object.
	virtual QString getID() const {return getEnglishName();}

	//! Return a QVariantMap with object data.
	//! The default implementation provides name, localized-name, type and object-type.
	virtual QVariantMap getInfoMap(const StelCore* core) const;

	//! Allow additions to the Info String.
	virtual void setExtraInfoString(const InfoStringGroup& flags, const QString& str);
	//! Add str to the extra string.
	virtual void addToExtraInfoString(const InfoStringGroup& flags, const QString& str);
	//! Retrieve an (unsorted) QStringList of all extra info strings that match flags.
	QStringList getExtraInfoStrings(const InfoStringGroup& flags) const;
	//! Remove the extraInfoStrings with the given flags.
	void removeExtraInfoStrings(const InfoStringGroup& flags);

	//! Return object's name in english
	virtual QString getEnglishName() const = 0;

	//! Return translated object's name
	virtual QString getNameI18n() const = 0;

	//! Get observer-centered equatorial coordinates at equinox J2000
	virtual Vec3d getJ2000EquatorialPos(const StelCore* core) const = 0;

	//! Get observer-centered equatorial coordinate at the current equinox
	//! The frame has it's Z axis at the planet's current rotation axis
	//! At time 2000-01-01 this frame is almost the same as J2000, but ONLY if the observer is on earth
	Vec3d getEquinoxEquatorialPos(const StelCore* core) const;

	//! Get observer-centered galactic coordinates
	Vec3d getGalacticPos(const StelCore* core) const;

	//! Get observer-centered hour angle + declination (at current equinox)
	//! It is the geometric position, i.e. without taking refraction effect into account.
	//! The frame has its Z axis at the planet's current rotation axis
	Vec3d getSideralPosGeometric(const StelCore* core) const;

	//! Get observer-centered hour angle + declination (at current equinox)
	//! It is the apparent position, i.e. taking the refraction effect into account.
	//! The frame has its Z axis at the planet's current rotation axis
	Vec3d getSideralPosApparent(const StelCore* core) const;

	//! Get observer-centered alt/az position
	//! It is the geometric position, i.e. without taking refraction effect into account.
	//! The frame has it's Z axis at the zenith
	Vec3d getAltAzPosGeometric(const StelCore* core) const;

	//! Get observer-centered alt/az position
	//! It is the apparent position, i.e. taking the refraction effect into account.
	//! The frame has it's Z axis at the zenith
	Vec3d getAltAzPosApparent(const StelCore* core) const;

	//! Get observer-centered alt/az position
	//! It is the automatic position, i.e. taking the refraction effect into account if atmosphere is on.
	//! The frame has it's Z axis at the zenith
	Vec3d getAltAzPosAuto(const StelCore* core) const;

	//! Return object's apparent V magnitude as seen from observer, without including extinction.
	virtual float getVMagnitude(const StelCore* core) const;
	
	//! Return object's apparent V magnitude as seen from observer including extinction.
	float getVMagnitudeWithExtinction(const StelCore* core) const;

	//! Return a priority value which is used to discriminate objects by priority
	//! As for magnitudes, the lower is the higher priority
	virtual float getSelectPriority(const StelCore*) const;

	//! Get a color used to display info about the object
	virtual Vec3f getInfoColor() const {return Vec3f(1,1,1);}

	//! Return the best FOV in degree to use for a close view of the object
	virtual double getCloseViewFov(const StelCore*) const {return 10.;}

	//! Return the best FOV in degree to use for a global view of the object satellite system (if there are satellites)
	virtual double getSatellitesFov(const StelCore*) const {return -1.;}
	virtual double getParentSatellitesFov(const StelCore*) const {return -1.;}

	//! Return the angular radius of a circle containing the object as seen from the observer
	//! with the circle center assumed to be at getJ2000EquatorialPos().
	//! @return radius in degree. This value is the apparent angular size of the object, and is independent of the current FOV.
	virtual double getAngularSize(const StelCore* core) const {Q_UNUSED(core) return 0.;}

protected:

	//! Format the positional info string contain J2000/of date/altaz/hour angle positions for the object
	QString getPositionInfoString(const StelCore *core, const InfoStringGroup& flags) const;

	//! Format the common info string (positions and object type).
	virtual QString getCommonInfoString(const StelCore *core, const InfoStringGroup& flags) const;

	//! Format the magnitude info string for the object.
	virtual QString getMagnitudeInfoString(const StelCore *core, const InfoStringGroup& flags, const int decimals=1, const float& magOffset=0.f) const;

	//! Format B-V color index information for InfoString (including trailing linebreak).
	static QString getB_VInfoString(float b_v);

	//! Add a section to the InfoString with horizontal data for the Sun and Moon.
	QString getSolarLunarInfoString(const StelCore *core, const InfoStringGroup& flags) const;

	//! Apply post processing on the info string
	void postProcessInfoString(QString& str, const InfoStringGroup& flags) const;

private:
	//! Location for additional object info that can be set for special purposes.
	QMultiMap<InfoStringGroup, QString> extraInfoStrings;
};

Q_DECLARE_OPERATORS_FOR_FLAGS(StelObject::InfoStringGroup)

#endif // _STELOBJECT_HPP_
