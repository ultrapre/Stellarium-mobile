/*
 * Stellarium
 * Copyright (C) 2007 Fabien Chereau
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

#include "StelApp.hpp"
#include "StelObjectMgr.hpp"
#include "StelApp.hpp"
#include "StelObjectModule.hpp"
#include "StelModuleMgr.hpp"
#include "StelCore.hpp"
#include "StelUtils.hpp"
#include "StelProjector.hpp"
#include "StelMovementMgr.hpp"
#include "RefractionExtinction.hpp"
#include "StelSkyDrawer.hpp"

#include <QMouseEvent>
#include <QSettings>
#include <QString>
#include <QDebug>
#include <QStringList>

StelObjectMgr::StelObjectMgr() : searchRadiusPixel(25.f), distanceWeight(1.f)
{
	setObjectName("StelObjectMgr");
	objectPointerVisibility = true;
}

StelObjectMgr::~StelObjectMgr()
{
}

StelObject::InfoStringGroup StelObjectMgr::getCustomInfoStrings()
{
	QSettings* conf = StelApp::getInstance().getSettings();
	Q_ASSERT(conf);
	StelObject::InfoStringGroup infoTextFilters = StelObject::InfoStringGroup(StelObject::None);

	conf->beginGroup("custom_selected_info");
	if (conf->value("flag_show_name", false).toBool())
		infoTextFilters |= StelObject::Name;
	if (conf->value("flag_show_catalognumber", false).toBool())
		infoTextFilters |= StelObject::CatalogNumber;
	if (conf->value("flag_show_magnitude", false).toBool())
		infoTextFilters |= StelObject::Magnitude;
	if (conf->value("flag_show_absolutemagnitude", false).toBool())
		infoTextFilters |= StelObject::AbsoluteMagnitude;
	if (conf->value("flag_show_radecj2000", false).toBool())
		infoTextFilters |= StelObject::RaDecJ2000;
	if (conf->value("flag_show_radecofdate", false).toBool())
		infoTextFilters |= StelObject::RaDecOfDate;
	if (conf->value("flag_show_hourangle", false).toBool())
		infoTextFilters |= StelObject::HourAngle;
	if (conf->value("flag_show_altaz", false).toBool())
		infoTextFilters |= StelObject::AltAzi;
	if (conf->value("flag_show_elongation", false).toBool())
		infoTextFilters |= StelObject::Elongation;
	if (conf->value("flag_show_distance", false).toBool())
		infoTextFilters |= StelObject::Distance;
	if (conf->value("flag_show_velocity", false).toBool())
		infoTextFilters |= StelObject::Velocity;
	if (conf->value("flag_show_propermotion", false).toBool())
		infoTextFilters |= StelObject::ProperMotion;
	if (conf->value("flag_show_size", false).toBool())
		infoTextFilters |= StelObject::Size;
	if (conf->value("flag_show_extra", false).toBool())
		infoTextFilters |= StelObject::Extra;
	if (conf->value("flag_show_type", false).toBool())
		infoTextFilters |= StelObject::ObjectType;
	if (conf->value("flag_show_galcoord", false).toBool())
		infoTextFilters |= StelObject::GalacticCoord;
	if (conf->value("flag_show_supergalcoord", false).toBool())
		infoTextFilters |= StelObject::SupergalacticCoord;
	if (conf->value("flag_show_othercoord", false).toBool())
		infoTextFilters |= StelObject::OtherCoord;
	if (conf->value("flag_show_eclcoordofdate", false).toBool())
		infoTextFilters |= StelObject::EclipticCoordOfDate;
	if (conf->value("flag_show_eclcoordj2000", false).toBool())
		infoTextFilters |= StelObject::EclipticCoordJ2000;
	if (conf->value("flag_show_constellation", false).toBool())
		infoTextFilters |= StelObject::IAUConstellation;
	if (conf->value("flag_show_cultural_constellation", false).toBool())
		infoTextFilters |= StelObject::CulturalConstellation;
	if (conf->value("flag_show_sidereal_time", false).toBool())
		infoTextFilters |= StelObject::SiderealTime;
	if (conf->value("flag_show_rts_time", false).toBool())
		infoTextFilters |= StelObject::RTSTime;
	if (conf->value("flag_show_solar_lunar", false).toBool())
		infoTextFilters |= StelObject::SolarLunarPosition;
	conf->endGroup();

	return infoTextFilters;
}

/*************************************************************************
 Add a new StelObject manager into the list of supported modules.
*************************************************************************/
void StelObjectMgr::registerStelObjectMgr(StelObjectModule* mgr)
{
	objectsModule.push_back(mgr);
}


StelObjectP StelObjectMgr::searchByNameI18n(const QString &name) const
{
	StelObjectP rval;
	foreach (const StelObjectModule* m, objectsModule)
	{
		rval = m->searchByNameI18n(name);
		if (rval)
			return rval;
	}
	return rval;
}

//! Find any kind of object by its standard program name
StelObjectP StelObjectMgr::searchByName(const QString &name) const
{
	StelObjectP rval;
	foreach (const StelObjectModule* m, objectsModule)
	{
		rval = m->searchByName(name);
		if (rval)
			return rval;
	}
	return rval;
}


//! Find and select an object from its translated name
//! @param nameI18n the case sensitive object translated name
//! @return true if an object was found with the passed name
bool StelObjectMgr::findAndSelectI18n(const QString &nameI18n, StelModule::StelModuleSelectAction action)
{
	// Then look for another object
	StelObjectP obj = searchByNameI18n(nameI18n);
	if (!obj)
		return false;
	else
		return setSelectedObject(obj, action);
}

//! Find and select an object from its standard program name
bool StelObjectMgr::findAndSelect(const QString &name, StelModule::StelModuleSelectAction action)
{
	// Then look for another object
	StelObjectP obj = searchByName(name);
	if (!obj)
		return false;
	else
		return setSelectedObject(obj, action);
}


//! Find and select an object near given equatorial position
bool StelObjectMgr::findAndSelect(const StelCore* core, const Vec3d& pos, StelModule::StelModuleSelectAction action)
{
	StelObjectP tempselect = cleverFind(core, pos);
	return setSelectedObject(tempselect, action);
}

//! Find and select an object near given screen position
bool StelObjectMgr::findAndSelect(const StelCore* core, int x, int y, StelModule::StelModuleSelectAction action)
{
	StelObjectP tempselect = cleverFind(core, x, y);
	return setSelectedObject(tempselect, action);
}

// Find an object in a "clever" way, v in J2000 frame
StelObjectP StelObjectMgr::cleverFind(const StelCore* core, const Vec3d& v) const
{
	StelObjectP sobj;
	QList<StelObjectP> candidates;

	const StelProjectorP prj = core->getProjection(StelCore::FrameJ2000);

	// Field of view for a searchRadiusPixel pixel diameter circle on screen
	float fov_around = core->getMovementMgr()->getCurrentFov()/qMin(prj->getViewportWidth(), prj->getViewportHeight()) * prj->getDevicePixelsPerPixel() * searchRadiusPixel;

	// Collect the objects inside the range
	foreach (const StelObjectModule* m, objectsModule)
		candidates += m->searchAround(v, fov_around, core);

	float limitMag = core->getSkyDrawer()->getLimitMagnitude()-2.f;
	QList<StelObjectP> tmp;
	foreach (const StelObjectP& obj, candidates)
	{
		if (obj->getSelectPriority(core)<=limitMag)
			tmp.append(obj);
	}
	
	candidates = tmp;
	
	// Now select the object minimizing the function y = distance(in pixel) + magnitude
	Vec3d winpos;
	prj->project(v, winpos);
	float xpos = winpos[0];
	float ypos = winpos[1];

	float best_object_value;
	best_object_value = 100000.f;
	foreach (const StelObjectP& obj, candidates)
	{
		prj->project(obj->getJ2000EquatorialPos(core), winpos);
		float distance = sqrt((xpos-winpos[0])*(xpos-winpos[0]) + (ypos-winpos[1])*(ypos-winpos[1]))*distanceWeight;
		float priority =  obj->getSelectPriority(core);
		// qDebug() << (*iter).getShortInfoString(core) << ": " << priority << " " << distance;
		if (distance + priority < best_object_value)
		{
			best_object_value = distance + priority;
			sobj = obj;
		}
	}

	return sobj;
}

/*************************************************************************
 Find in a "clever" way an object from its equatorial position
*************************************************************************/
StelObjectP StelObjectMgr::cleverFind(const StelCore* core, int x, int y) const
{
	Vec3d v;
	if (core->getProjection(StelCore::FrameJ2000)->unProject(x,y,v))
	{
		return cleverFind(core, v);
	}
	return StelObjectP();
}

/*************************************************************************
 Notify that we want to unselect any object
*************************************************************************/
void StelObjectMgr::unSelect(void)
{
	lastSelectedObjects.clear();
	emit(selectedObjectChanged(StelModule::RemoveFromSelection));
}

/*************************************************************************
 Notify that we want to select the given object
*************************************************************************/
bool StelObjectMgr::setSelectedObject(const StelObjectP obj, StelModule::StelModuleSelectAction action)
{
	if (!obj)
	{
		unSelect();
		return false;
	}

	// An object has been found
	QList<StelObjectP> objs;
	objs.push_back(obj);
	return setSelectedObject(objs, action);
}

/*************************************************************************
 Notify that we want to select the given objects
*************************************************************************/
bool StelObjectMgr::setSelectedObject(const QList<StelObjectP>& objs, StelModule::StelModuleSelectAction action)
{
	if (action==StelModule::AddToSelection)
		lastSelectedObjects.append(objs);
	else
		lastSelectedObjects = objs;
	emit(selectedObjectChanged(action));
	return true;
}

/*************************************************************************
 Return the list objects of type "withType" which was recently selected by
  the user
*************************************************************************/
QList<StelObjectP> StelObjectMgr::getSelectedObject(const QString& type)
{
	QList<StelObjectP> result;
	for (QList<StelObjectP>::iterator iter=lastSelectedObjects.begin();iter!=lastSelectedObjects.end();++iter)
	{
		if ((*iter)->getType()==type)
			result.push_back(*iter);
	}
	return result;
}


/*************************************************************************
 Find and return the list of at most maxNbItem objects auto-completing
 passed object I18 name
*************************************************************************/
QStringList StelObjectMgr::listMatchingObjectsI18n(const QString& objPrefix, unsigned int maxNbItem, bool useStartOfWords) const
{
	QStringList result;

	// For all StelObjectmodules..
	foreach (const StelObjectModule* m, objectsModule)
	{
		// Get matching object for this module
		QStringList matchingObj = m->listMatchingObjectsI18n(objPrefix, maxNbItem, useStartOfWords);
		result += matchingObj;
		maxNbItem-=matchingObj.size();
	}

	result.sort();
	return result;
}

/*************************************************************************
 Find and return the list of at most maxNbItem objects auto-completing
 passed object English name
*************************************************************************/
QStringList StelObjectMgr::listMatchingObjects(const QString& objPrefix, unsigned int maxNbItem, bool useStartOfWords) const
{
	QStringList result;

	// For all StelObjectmodules..
	foreach (const StelObjectModule* m, objectsModule)
	{
		// Get matching object for this module
		QStringList matchingObj = m->listMatchingObjects(objPrefix, maxNbItem, useStartOfWords);
		result += matchingObj;
		maxNbItem-=matchingObj.size();
	}

	result.sort();
	return result;
}

QStringList StelObjectMgr::listAllModuleObjects(const QString &moduleId, bool inEnglish) const
{
	// search for module
	StelObjectModule* module = NULL;
	foreach(StelObjectModule* m, objectsModule)
	{
		if (m->objectName() == moduleId)
		{
			module = m;
			break;
		}
	}
	if (module == NULL)
	{
		qWarning() << "Can't find module with id " << moduleId;
		return QStringList();
	}
	return module->listAllObjects(inEnglish);
}

QMap<QString, QString> StelObjectMgr::objectModulesMap() const
{
	QMap<QString, QString> result;
	foreach(const StelObjectModule* m, objectsModule)
	{
		result[m->objectName()] = m->getName();
	}
	return result;
}

StelObjectP StelObjectMgr::searchByID(const QString& type, const QString& id) const
{
	StelObjectP rval;
	// First try modules whose name/objectName matches the requested type.
	foreach (StelObjectModule* m, objectsModule)
	{
		if (m->objectName() == type || m->getName() == type)
		{
			rval = m->searchByID(id);
			if (rval)
				return rval;
		}
	}
	// Fall back to searching every module.
	foreach (StelObjectModule* m, objectsModule)
	{
		rval = m->searchByID(id);
		if (rval)
			return rval;
	}
	return rval;
}

QVariantMap StelObjectMgr::getObjectInfo(const StelObjectP obj)
{
	QVariantMap map;
	if (!obj)
	{
		qWarning() << "getObjectInfo: object not found";
		map.insert("found", false);
	}
	else
	{
		map = obj->getInfoMap(StelApp::getInstance().getCore());
		map.insert("found", true);
	}
	return map;
}
