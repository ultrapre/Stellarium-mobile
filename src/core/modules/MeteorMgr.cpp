/*
 * Stellarium
 * This file Copyright (C) 2004 Robert Spearman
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

#include <functional>
#include <cstdlib>
#include <algorithm>
#include <cmath>
#include <QSettings>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonValue>
#include <QVariantMap>
#include <QDebug>

#include "StelProjector.hpp"

#include "MeteorMgr.hpp"
#include "StelApp.hpp"
#include "StelCore.hpp"
#include "Meteor.hpp"
#include "LandscapeMgr.hpp"
#include "StelModuleMgr.hpp"
#include "StelPainter.hpp"
#include "SolarSystem.hpp"
#include "Planet.hpp"
#include "StelLocaleMgr.hpp"
#include "StelLocation.hpp"
#include "StelUtils.hpp"

namespace
{
const double J2000_OBLIQUITY = 23.439291111 * M_PI / 180.0;

double normalizeDegrees(double value)
{
	value = std::fmod(value, 360.0);
	if (value < 0.0)
		value += 360.0;
	return value;
}

// Geocentric solar longitude in degrees, referred to the J2000 ecliptic.
double sunEclipticLongitude(StelCore* core)
{
	SolarSystem* solarSystem = GETSTELMODULE(SolarSystem);
	if (solarSystem == Q_NULLPTR || solarSystem->getSun().isNull())
		return 0.0;

	double ra = 0.0;
	double dec = 0.0;
	StelUtils::rectToSphe(&ra, &dec, solarSystem->getSun()->getJ2000EquatorialPos(core));

	const double x = std::cos(dec) * std::cos(ra);
	const double y = std::cos(dec) * std::sin(ra);
	const double z = std::sin(dec);
	const double yEcl = y * std::cos(J2000_OBLIQUITY) + z * std::sin(J2000_OBLIQUITY);
	return normalizeDegrees(std::atan2(yEcl, x) * 180.0 / M_PI);
}

void eclipticToEquatorial(double lonDeg, double latDeg, double& raDeg, double& decDeg)
{
	const double lon = lonDeg * M_PI / 180.0;
	const double lat = latDeg * M_PI / 180.0;
	const double x = std::cos(lat) * std::cos(lon);
	const double y = std::cos(lat) * std::sin(lon);
	const double z = std::sin(lat);
	const double yEq = y * std::cos(J2000_OBLIQUITY) - z * std::sin(J2000_OBLIQUITY);
	const double zEq = y * std::sin(J2000_OBLIQUITY) + z * std::cos(J2000_OBLIQUITY);
	raDeg = normalizeDegrees(std::atan2(yEq, x) * 180.0 / M_PI);
	decDeg = std::asin(qBound(-1.0, zEq, 1.0)) * 180.0 / M_PI;
}

double radiantAltitude(double raDeg, double decDeg, double jdUT, const StelLocation& location)
{
	SolarSystem* solarSystem = GETSTELMODULE(SolarSystem);
	if (solarSystem == Q_NULLPTR || solarSystem->getEarth().isNull())
		return -90.0;

	const double jdTT = jdUT + StelApp::getInstance().getCore()->computeDeltaT(jdUT) / 86400.0;
	double lst = solarSystem->getEarth()->getSiderealTime(jdUT, jdTT) + location.longitude;
	lst = normalizeDegrees(lst);

	const double lat = location.latitude * M_PI / 180.0;
	const double dec = decDeg * M_PI / 180.0;
	const double hourAngle = (lst - raDeg) * M_PI / 180.0;
	const double sinAlt = std::sin(lat) * std::sin(dec)
		+ std::cos(lat) * std::cos(dec) * std::cos(hourAngle);
	return std::asin(qBound(-1.0, sinAlt, 1.0)) * 180.0 / M_PI;
}

// Approximate Julian day of a given solar longitude (Ofek 2000, as used by the
// desktop MeteorShowers plugin).
double jdFromSolarLongitude(double solarLong, int year)
{
	double approxJD = 0.0;
	StelUtils::getJDFromDate(&approxJD, year, 1, 1, 0, 0, 1);
	const double diffJD = approxJD - 2451545.0;
	const double lon = solarLong * M_PI / 180.0;
	const double dt = 1.94330 * std::sin(lon - 1.798135)
		+ 0.01305272 * std::sin(2.0 * lon + 2.634232)
		+ 78.195268 + 58.13165 * lon - 0.0000089408 * diffJD;
	double jd = 2451182.24736 + 365.25963575 * (year - 2000) + dt;
	if (jd < approxJD)
		jd += 365.25963575;
	return jd;
}

bool solarLongitudeInRange(double lon, double start, double finish)
{
	if (start <= finish)
		return lon >= start && lon <= finish;
	return lon >= start || lon <= finish;
}
}

MeteorMgr::MeteorMgr(int zhr, int maxv ) : showersLoaded(false), flagShow(true)
{
	setObjectName("MeteorMgr");
			
	ZHR = zhr;
	maxVelocity = maxv;

	// calculate factor for meteor creation rate per second since visible area ZHR is for
	// estimated visible radius of 458km
	// (calculated for average meteor magnitude of +2.5 and limiting magnitude of 5)

	//  zhrToWsr = 1.0f/3600.f;
	zhrToWsr = 1.6667f/3600.f;
	// this is a correction factor to adjust for the model as programmed to match observed rates
}

MeteorMgr::~MeteorMgr()
{
	for(std::vector<Meteor*>::iterator iter = active.begin(); iter != active.end(); ++iter)
	{
		delete *iter;
	}
	active.clear();
}

void MeteorMgr::init()
{
	setZHR(StelApp::getInstance().getSettings()->value("astro/meteor_rate", 10).toInt());
	loadShowerCatalog();
}

void MeteorMgr::loadShowerCatalog()
{
	showersLoaded = true;
	showers.clear();

	QFile file(":/MeteorShowers.json");
	if (!file.open(QIODevice::ReadOnly))
	{
		qWarning() << "MeteorMgr: unable to open the meteor shower catalog";
		return;
	}

	QJsonParseError error;
	const QJsonDocument document = QJsonDocument::fromJson(file.readAll(), &error);
	file.close();
	if (error.error != QJsonParseError::NoError || !document.isObject())
	{
		qWarning() << "MeteorMgr: invalid meteor shower catalog:" << error.errorString();
		return;
	}

	const QJsonObject list = document.object().value("showers").toObject();
	for (QJsonObject::const_iterator it = list.constBegin(); it != list.constEnd(); ++it)
	{
		const QJsonObject object = it.value().toObject();
		ShowerInfo shower;
		shower.id = it.key();
		shower.designation = object.value("designation").toString();
		shower.parent = object.value("parentObj").toString();
		shower.speed = object.value("speed").toInt();
		shower.radiantAlpha = object.value("radiantAlpha").toDouble();
		shower.radiantDelta = object.value("radiantDelta").toDouble();
		shower.driftAlpha = object.value("driftAlpha").toDouble();
		shower.driftDelta = object.value("driftDelta").toDouble();

		const QJsonArray activities = object.value("activity").toArray();
		for (const QJsonValue& value : activities)
		{
			const QJsonObject entry = value.toObject();
			ShowerActivity activity;
			const QJsonValue yearValue = entry.value("year");
			if (yearValue.isString())
				activity.year = (yearValue.toString() == "generic") ? 0 : yearValue.toString().toInt();
			else
				activity.year = yearValue.toInt();
			activity.zhr = entry.value("zhr").toInt();
			if (activity.zhr < 0 && entry.contains("variable"))
			{
				// Variable showers store a range such as "5-20"; use the upper bound.
				const QStringList range = entry.value("variable").toString().split('-');
				if (range.size() == 2)
					activity.zhr = range.at(1).toInt();
			}
			if (entry.contains("start"))
				activity.start = entry.value("start").toDouble();
			if (entry.contains("finish"))
				activity.finish = entry.value("finish").toDouble();
			if (entry.contains("peak"))
				activity.peak = entry.value("peak").toDouble();
			shower.activities.append(activity);
		}

		if (!shower.activities.isEmpty() && !shower.designation.isEmpty())
			showers.append(shower);
	}

	qDebug() << "MeteorMgr: loaded" << showers.size() << "meteor showers";
}

QVariantList MeteorMgr::getMeteorShowers()
{
	if (!showersLoaded)
		loadShowerCatalog();

	QVariantList result;
	StelCore* core = StelApp::getInstance().getCore();
	if (core == Q_NULLPTR)
		return result;

	const double jdTT = core->getJDay();
	const double jdUT = jdTT - core->computeDeltaT(jdTT) / 86400.0;
	const StelLocation& location = core->getCurrentLocation();
	int year = 2000;
	int month = 1;
	int day = 1;
	StelUtils::getDateFromJulianDay(jdUT, &year, &month, &day);
	const double currentSolLong = sunEclipticLongitude(core);

	for (const ShowerInfo& shower : showers)
	{
		// Generic data provides the date range; year-specific entries override
		// the peak and ZHR when they exist for the current year.
		ShowerActivity activity;
		bool haveActivity = false;
		for (const ShowerActivity& candidate : shower.activities)
		{
			if (candidate.year == 0)
			{
				activity = candidate;
				haveActivity = true;
				break;
			}
		}
		for (const ShowerActivity& candidate : shower.activities)
		{
			if (candidate.year == year)
			{
				if (candidate.zhr != 0)
					activity.zhr = candidate.zhr;
				if (activity.start < 0.0 && candidate.start >= 0.0)
					activity.start = candidate.start;
				if (activity.finish < 0.0 && candidate.finish >= 0.0)
					activity.finish = candidate.finish;
				if (candidate.peak >= 0.0)
					activity.peak = candidate.peak;
				haveActivity = true;
				break;
			}
		}
		if (!haveActivity || activity.start < 0.0 || activity.finish < 0.0 || activity.peak < 0.0)
			continue;

		const bool active = solarLongitudeInRange(currentSolLong, activity.start, activity.finish);

		// Find the next peak date, skipping peaks already in the past.
		int peakYear = year;
		double peakJD = jdFromSolarLongitude(activity.peak, peakYear);
		while (peakJD < jdUT - 1.5)
			peakJD = jdFromSolarLongitude(activity.peak, ++peakYear);
		const double daysToPeak = peakJD - jdUT;

		// Radiant position, corrected for the drift from the peak when the
		// shower is active.
		double raDeg = shower.radiantAlpha;
		double decDeg = shower.radiantDelta;
		if (active)
		{
			double dLong = currentSolLong - activity.peak;
			if (dLong < -180.0)
				dLong += 360.0;
			else if (dLong > 180.0)
				dLong -= 360.0;
			raDeg = normalizeDegrees(shower.radiantAlpha + shower.driftAlpha * dLong);
			decDeg = shower.radiantDelta + shower.driftDelta * dLong;
			if (shower.id == "ANT")
			{
				// The antihelion radiant lies on the ecliptic, opposite the Sun.
				eclipticToEquatorial(currentSolLong + 195.0, 0.0, raDeg, decDeg);
			}
		}

		QVariantMap entry;
		entry["id"] = shower.id;
		entry["name"] = shower.designation;
		entry["parent"] = shower.parent;
		entry["speed"] = shower.speed;
		entry["zhr"] = activity.zhr;
		entry["active"] = active;
		entry["peakJd"] = peakJD;
		// The antihelion source is active all year and has no meaningful peak.
		entry["peakDate"] = (shower.id == "ANT")
			? QString()
			: StelApp::getInstance().getLocaleMgr().getPrintableDateLocal(peakJD);
		entry["daysToPeak"] = daysToPeak;
		entry["raHours"] = normalizeDegrees(raDeg) / 15.0;
		entry["decDeg"] = decDeg;
		entry["radiantAltitude"] = radiantAltitude(raDeg, decDeg, jdUT, location);
		result.append(entry);
	}

	std::sort(result.begin(), result.end(), [](const QVariant& left, const QVariant& right) {
		const QVariantMap a = left.toMap();
		const QVariantMap b = right.toMap();
		if (a.value("active").toBool() != b.value("active").toBool())
			return a.value("active").toBool();
		return a.value("daysToPeak").toDouble() < b.value("daysToPeak").toDouble();
	});
	return result;
}

/*************************************************************************
 Reimplementation of the getCallOrder method
*************************************************************************/
double MeteorMgr::getCallOrder(StelModuleActionName actionName) const
{
	if (actionName==StelModule::ActionDraw)
		return StelApp::getInstance().getModuleMgr().getModule("SolarSystem")->getCallOrder(actionName)+10;
	return 0;
}

void MeteorMgr::setZHR(int zhr)
{
	ZHR = zhr;
	emit zhrChanged(zhr);
}

int MeteorMgr::getZHR()
{
	return ZHR;
}

void MeteorMgr::setMaxVelocity(int maxv)
{
	maxVelocity = maxv;
}

void MeteorMgr::update(double deltaTime)
{
#ifdef _MSC_BUILD
	return;
#endif
	if (!flagShow)
		return;
	
	deltaTime*=1000;
	StelCore* core = StelApp::getInstance().getCore();

	// step through and update all active meteors
	for (std::vector<Meteor*>::iterator iter = active.begin(); iter != active.end(); ++iter)
	{
		if (!(*iter)->update(deltaTime))
		{
			// remove dead meteor
			//      qDebug("Meteor \tdied\n");

			delete *iter;
			active.erase(iter);
			iter--;  // important!
		}
	}

	// only makes sense given lifetimes of meteors to draw when timeSpeed is realtime
	// otherwise high overhead of large numbers of meteors
	double tspeed = core->getTimeRate()*86400;  // sky seconds per actual second
	if (tspeed<=0 || fabs(tspeed)>1.)
	{
		// don't start any more meteors
		return;
	}

	// if stellarium has been suspended, don't create huge number of meteors to
	// make up for lost time!
	if (deltaTime > 500)
	{
		deltaTime = 500;
	}

	// determine average meteors per frame needing to be created
	int mpf = (int)((double)ZHR*zhrToWsr*deltaTime/1000.0 + 0.5);
	if (mpf<1)
		mpf = 1;

	int mlaunch = 0;
	for (int i=0; i<mpf; ++i)
	{
		// start new meteor based on ZHR time probability
		double prob = ((double)rand())/RAND_MAX;
		if (ZHR>0 && prob<((double)ZHR*zhrToWsr*deltaTime/1000.0/(double)mpf) )
		{
			Meteor *m = new Meteor(StelApp::getInstance().getCore(), maxVelocity);
			active.push_back(m);
			mlaunch++;
		}
	}
	//  qDebug("mpf: %d\tm launched: %d\t(mps: %f)\t%d\n", mpf, mlaunch, ZHR*zhrToWsr, deltaTime);
}


void MeteorMgr::draw(StelCore* core)
{
	if (!flagShow)
		return;
	
	LandscapeMgr* landmgr = (LandscapeMgr*)StelApp::getInstance().getModuleMgr().getModule("LandscapeMgr");
	if (landmgr->getFlagAtmosphere() && landmgr->getLuminance()>5)
		return;

	StelPainter sPainter(core->getProjection(StelCore::FrameAltAz));
	glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
	glEnable(GL_BLEND);
	sPainter.enableTexture2d(false);

	// step through and draw all active meteors
	for (std::vector<Meteor*>::iterator iter = active.begin(); iter != active.end(); ++iter)
	{
		(*iter)->draw(core, sPainter);
	}
}
