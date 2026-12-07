/*
 * Stellarium
 * Copyright (C) 2013 Guillaume Chereau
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

#include "GPSMgr.hpp"
#include "StelQuickStelItem.hpp"
#include "StelObjectMgr.hpp"
#include "StelModuleMgr.hpp"
#include "StelMovementMgr.hpp"
#include "StelMainView.hpp"
#include "StelApp.hpp"
#include "StelCore.hpp"
#include "StelIniParser.hpp"
#include "ConstellationMgr.hpp"
#include "SolarSystem.hpp"
#include "StelLocaleMgr.hpp"
#include "LandscapeMgr.hpp"
#include "StelUtils.hpp"
#include "StelSkyCultureMgr.hpp"
#include "StelFileMgr.hpp"
#include "StelLocationMgr.hpp"
#include "StelActionMgr.hpp"
#include "MilkyWay.hpp"

#include "SimbadSearcher.hpp"

#include "NebulaMgr.hpp"

#ifdef Q_OS_ANDROID
#include "StelAndroid.hpp"
#endif

#include <QGuiApplication>
#include <QTimer>
#include <QSettings>
#include <QVector>
#include <QFileInfo>
#include <QDir>

// Qml Renderer that render the sky in the stellarium item.
class SkyRenderer : public QQuickFramebufferObject::Renderer
{
public:
	virtual QOpenGLFramebufferObject *createFramebufferObject(const QSize &size) Q_DECL_OVERRIDE
	{
		qDebug() << "Creating FBO" << size;
		QOpenGLFramebufferObjectFormat format;
		format.setAttachment(QOpenGLFramebufferObject::CombinedDepthStencil);
		return new QOpenGLFramebufferObject(size, format);
	}

	virtual void render() Q_DECL_OVERRIDE
	{
		static double lastPaint = -1.;
		double newTime = StelApp::getTotalRunTime();
		if (lastPaint<0)
			lastPaint = newTime-0.01;
		StelApp::getInstance().update(newTime-lastPaint);
		lastPaint = newTime;
		StelApp::getInstance().draw();
		update();
	}
};


StelQuickStelItem::StelQuickStelItem()
{
	forwardClicks = false;
	timer = new QTimer(this);
	connect(timer, SIGNAL(timeout()), this, SLOT(update()));
	timer->setInterval(100);
	timer->start();
	setMirrorVertically(true);
	setAcceptHoverEvents(true);
	setAcceptedMouseButtons(Qt::AllButtons);

	LandscapeMgr* lmgr = GETSTELMODULE(LandscapeMgr);
	connect(lmgr, SIGNAL(landscapeChanged(QString)), this, SIGNAL(currentLandscapeChanged()));
	StelObjectMgr* omgr = GETSTELMODULE(StelObjectMgr);
	connect(omgr, SIGNAL(selectedObjectChanged(StelModule::StelModuleSelectAction)), this, SIGNAL(selectedObjectChanged()));
	connect(omgr, SIGNAL(selectedObjectChanged(StelModule::StelModuleSelectAction)), this, SIGNAL(selectedObjectInfoChanged()));
	connect(omgr, SIGNAL(selectedObjectChanged(StelModule::StelModuleSelectAction)), this, SIGNAL(selectedObjectShortInfoChanged()));
	connect(StelApp::getInstance().getCore(), SIGNAL(locationChanged(StelLocation)), this, SIGNAL(positionChanged()));
	GPSMgr* gpsMgr = GETSTELMODULE(GPSMgr);
	connect(gpsMgr, SIGNAL(stateChanged(GPSMgr::State)), this, SIGNAL(gpsStateChanged()));

	QSettings* conf = StelApp::getInstance().getSettings();
	setAutoGotoNight(conf->value("gui/auto_goto_night", true).toBool());
	StelApp::getInstance().getStelActionManager()->addAction(
	            "actionAuto_Goto_Night", N_("Gui Options"), N_("Move to night at startup"), this, "autoGotoNight");
	
	QGuiApplication::instance()->installEventFilter(this);
	StelMainView::getInstance().installEventFilter(this);

	mainThreadProxy = new MainThreadProxy;
	mainThreadProxy->moveToThread(StelApp::getInstance().thread());

	simbadSearcher = new SimbadSearcher(this);
	simbadReply = NULL;
}

QQuickFramebufferObject::Renderer* StelQuickStelItem::createRenderer() const
{
	return new SkyRenderer;
}

bool StelQuickStelItem::eventFilter(QObject* obj, QEvent* event)
{
	switch (event->type())
	{
		case QEvent::ApplicationDeactivate:
			timer->stop();
			break;
		case QEvent::ApplicationActivate:
		case QEvent::TouchBegin:
			timer->start();
			break;
		default:
			break;
	}
	return QObject::eventFilter(obj, event);
}

double StelQuickStelItem::getJd() const
{
	StelCore* core = StelApp::getInstance().getCore();
	double jd = core->getJDay(); // (TT).
	// Convert to UT (Note: what we really want is UTC).
	jd -= StelApp::getInstance().getCore()->computeDeltaT(jd) / 86400;
	return jd;
}

void StelQuickStelItem::setJd(double value)
{
	value += StelApp::getInstance().getCore()->computeDeltaT(value) / 86400;
	StelApp::getInstance().getCore()->setJDay(value);
	emit timeChanged();
}

double StelQuickStelItem::getTimeRate() const
{
	return StelApp::getInstance().getCore()->getTimeRate();
}

void StelQuickStelItem::setTimeRate(double value)
{
	StelApp::getInstance().getCore()->setTimeRate(value);
}

bool StelQuickStelItem::getTracking() const
{
	return GETSTELMODULE(StelMovementMgr)->getFlagTracking();
}

void StelQuickStelItem::update()
{
	static double jd = 0;
	if (jd != getJd()) emit timeChanged();

	static bool flagTracking = false;
	const bool newFlagTracking = GETSTELMODULE(StelMovementMgr)->getFlagTracking();
	if (flagTracking != newFlagTracking)
	{
		flagTracking = newFlagTracking;
		emit trackingModeChanged();
	}

	static double timeRate = 0;
	if (getTimeRate() != timeRate) {
		timeRate = getTimeRate();
		emit timeRateChanged();
	}

	if (!GETSTELMODULE(StelObjectMgr)->getSelectedObject().isEmpty())
	{
		emit selectedObjectInfoChanged();
		emit selectedObjectShortInfoChanged();
	}
}

QString StelQuickStelItem::getSelectedObjectName() const
{
	StelObject::InfoStringGroup infoTextFilters = StelObject::InfoStringGroup(StelObject::PlainText | StelObject::Name);
	const QList<StelObjectP>& selected = GETSTELMODULE(StelObjectMgr)->getSelectedObject();
	if (selected.empty()) return "";
	StelObjectP object = selected[0];
	QString ret = object->getInfoString(StelApp::getInstance().getCore(), infoTextFilters).trimmed();
	if (ret.isEmpty()) { // Try at least to show the catalog number.
		StelObject::InfoStringGroup infoTextFilters = StelObject::InfoStringGroup(StelObject::PlainText | StelObject::Name | StelObject::CatalogNumber);
		ret = object->getInfoString(StelApp::getInstance().getCore(), infoTextFilters).trimmed();
	}
	return ret;
}

QString StelQuickStelItem::getSelectedObjectInfo() const
{
	StelObject::InfoStringGroup infoTextFilters = GETSTELMODULE(StelObjectMgr)->getCustomInfoStrings();
	if (infoTextFilters == StelObject::None)
		infoTextFilters = StelObject::InfoStringGroup(StelObject::DefaultInfo);
	infoTextFilters |= StelObject::PlainText;
	const QList<StelObjectP>& selected = GETSTELMODULE(StelObjectMgr)->getSelectedObject();
	if (selected.empty()) return "";
	StelCore* core = StelApp::getInstance().getCore();
	StelObjectP object = selected[0];
	// If the object name already tells the catalog number, no need to show it again in the infos.
//	if (getSelectedObjectName().contains(
//	            object->getInfoString(core, StelObject::PlainText | StelObject::CatalogNumber).trimmed()))
//		infoTextFilters &= ~StelObject::CatalogNumber;
	return object->getInfoString(core, infoTextFilters);
}

QString StelQuickStelItem::getSelectedObjectShortInfo() const
{
	StelObject::InfoStringGroup infoTextFilters = StelObject::InfoStringGroup(StelObject::PlainText | StelObject::Magnitude | StelObject::Type | StelObject::Distance);
	const QList<StelObjectP>& selected = GETSTELMODULE(StelObjectMgr)->getSelectedObject();
	if (selected.empty()) return "";
	StelObjectP object = selected[0];
	return object->getInfoString(StelApp::getInstance().getCore(), infoTextFilters);
}

void StelQuickStelItem::unselectObject()
{
	GETSTELMODULE(StelObjectMgr)->unSelect();
	emit selectedObjectInfoChanged();
}

void StelQuickStelItem::zoom(int direction)
{
	StelMovementMgr* mvmgr = GETSTELMODULE(StelMovementMgr);
	switch (direction)
	{
	case (0):
		mvmgr->zoomIn(false);
		break;
	case (1):
		mvmgr->zoomIn(true);
		break;
	case (-1):
		mvmgr->zoomOut(true);
		break;
	default:
		Q_ASSERT(false);
		break;
	}
}

void StelQuickStelItem::pinch(float scale, bool started)
{
	StelApp::getInstance().handlePinch(scale, started);
}

void StelQuickStelItem::touch(int state, float x, float y)
{
	if (state == 0)
	{
		QMouseEvent event(QEvent::MouseButtonPress, QPoint(x, y), Qt::LeftButton, Qt::LeftButton, Qt::NoModifier);
		StelApp::getInstance().handleClick(&event);
	}
	else if (state == 1)
	{
		QMouseEvent event(QEvent::MouseButtonRelease, QPoint(x, y), Qt::LeftButton, Qt::LeftButton, Qt::NoModifier);
		StelApp::getInstance().handleClick(&event);
	}
	else if (state == 2)
	{
		StelApp::getInstance().handleMove(x, y, Qt::LeftButton);
	}
}

QString StelQuickStelItem::getPrintableTime() const
{
	double jd = StelApp::getInstance().getCore()->getJDay();
	// Convert from TT to UT1.
	// XXX: it would be better to merge the changes from trunk so that we can
	// use getJD (-> UT) and getJDE (-> TT).
	// Note: what we really want is UTC.
	jd -= StelApp::getInstance().getCore()->computeDeltaT(jd) / 86400;
	QString time = StelApp::getInstance().getLocaleMgr().getPrintableDateLocal(jd) + " "
			+ StelApp::getInstance().getLocaleMgr().getPrintableTimeLocal(jd);
	return time.trimmed();
}

bool StelQuickStelItem::isTimeNow() const
{
	return StelApp::getInstance().getCore()->getIsTimeNow();
}

bool StelQuickStelItem::getDragTimeMode() const
{
	return GETSTELMODULE(StelMovementMgr)->getDragTimeMode();
}

void StelQuickStelItem::setDragTimeMode(bool value)
{
	GETSTELMODULE(StelMovementMgr)->setDragTimeMode(value);
	emit dragTimeModeChanged();
}

int StelQuickStelItem::getFps() const
{
	return StelApp::getInstance().getFps();
}

QStringList StelQuickStelItem::getLandscapeNames() const
{
	LandscapeMgr* lmgr = GETSTELMODULE(LandscapeMgr);
	return lmgr->getAllLandscapeNames();
}

QString StelQuickStelItem::getCurrentLandscapeName() const
{
	LandscapeMgr* lmgr = GETSTELMODULE(LandscapeMgr);
	return lmgr->getCurrentLandscapeName();
}

void StelQuickStelItem::setCurrentLandscapeName(const QString& value)
{
	// setCurrentLandscapeName need to be called in the main thread.
	QMetaObject::invokeMethod(mainThreadProxy, "setCurrentLandscapeName", Qt::AutoConnection, Q_ARG(QString, value));
}

void MainThreadProxy::setCurrentLandscapeID(const QString& value)
{
	LandscapeMgr* lmgr = GETSTELMODULE(LandscapeMgr);
	lmgr->setCurrentLandscapeID(value);
	lmgr->setDefaultLandscapeID(lmgr->getCurrentLandscapeID());
}


void MainThreadProxy::setCurrentLandscapeName(const QString& value)
{
	LandscapeMgr* lmgr = GETSTELMODULE(LandscapeMgr);
	lmgr->setCurrentLandscapeName(value);
	lmgr->setDefaultLandscapeID(lmgr->getCurrentLandscapeID());
}

void MainThreadProxy::setLocation(const QString locationId)
{
	StelLocation loc = StelApp::getInstance().getLocationMgr().locationForString(locationId);
	StelApp::getInstance().getCore()->moveObserverTo(loc, 0.);
	StelApp::getInstance().getCore()->setDefaultLocationID(locationId);
}

void MainThreadProxy::setManualPosition(double latitude, double longitude)
{
	StelLocation loc;
	loc.planetName = "Earth";
	loc.latitude = latitude;
	loc.longitude = longitude;
	StelApp::getInstance().getCore()->moveObserverTo(loc, 0.);
	StelApp::getInstance().getCore()->setDefaultLocationID(loc.getID());
}

QString StelQuickStelItem::getCurrentLandscapeHtmlDescription() const {
	LandscapeMgr* lmgr = GETSTELMODULE(LandscapeMgr);
	return lmgr->getCurrentLandscapeHtmlDescription();
}

QStringList StelQuickStelItem::getSkyCultureListI18() const
{
	return StelApp::getInstance().getSkyCultureMgr().getSkyCultureListI18();
}

QString StelQuickStelItem::getCurrentSkyCultureI18() const
{
	return StelApp::getInstance().getSkyCultureMgr().getCurrentSkyCultureNameI18();
}

void StelQuickStelItem::setCurrentSkyCultureI18(const QString& value)
{
	StelSkyCultureMgr* sc = &StelApp::getInstance().getSkyCultureMgr();
	sc->setCurrentSkyCultureNameI18(value);
	sc->setDefaultSkyCultureID(sc->getCurrentSkyCultureID());
	emit currentSkyCultureChanged();
	emit currentSkyCultureBaseUrlChanged();
}

QString StelQuickStelItem::getCurrentSkyCultureHtmlDescription() const
{
	QString descPath;
#ifdef ENABLE_NLS
	descPath = StelFileMgr::findFile("skycultures/" + StelApp::getInstance().getSkyCultureMgr().getCurrentSkyCultureID() + "/description."+StelApp::getInstance().getLocaleMgr().getAppLanguage()+".utf8");
#endif
	if (descPath.isEmpty())
		descPath = StelFileMgr::findFile("skycultures/" + StelApp::getInstance().getSkyCultureMgr().getCurrentSkyCultureID() + "/description.en.utf8");

	if (descPath.isEmpty())
	{
		return q_("No description");
	}
	else
	{
		QFile f(descPath);
		f.open(QIODevice::ReadOnly);
		return QString::fromUtf8(f.readAll());
	}
}

QString StelQuickStelItem::getCurrentSkyCultureBaseUrl() const
{
#ifdef Q_OS_ANDROID  // Puke
	QString result = StelFileMgr::findFile("skycultures/" + StelApp::getInstance().getSkyCultureMgr().getCurrentSkyCultureID());
#else
	QString result = StelFileMgr::findFile("skycultures/" + StelApp::getInstance().getSkyCultureMgr().getCurrentSkyCultureID() + "/description.en.utf8");
#endif
	if (result.startsWith('.'))
	{
		const QFileInfo fileInfo(result);
		result = fileInfo.absoluteDir().absolutePath();
	}
	return result;
}

QStringList StelQuickStelItem::getCountryNames() const
{
	QSet<QString> done;
	QStringList ret;
	QList<StelLocation> allLocations = StelApp::getInstance().getLocationMgr().getAll();
	foreach(const StelLocation& loc, allLocations)
	{
		if (loc.planetName == "Earth" && !done.contains(loc.country))
		{
			ret << loc.country;
			done.insert(loc.country);
		}
	}
	ret.sort();
	return ret;
}

QStringList StelQuickStelItem::getCityNames(const QString& country) const
{
	QStringList ret;
	if (country.isEmpty()) return ret;
	QList<StelLocation> allLocations = StelApp::getInstance().getLocationMgr().getAll();
	foreach(const StelLocation& loc, allLocations)
	{
		if (loc.country == country)
			ret << loc.name;
	}
	ret.sort();
	return ret;
}

QString StelQuickStelItem::getLocation() const
{
	StelCore* core = StelApp::getInstance().getCore();
	const StelLocation& location = core->getCurrentLocation();
	if (location.name.isEmpty())
		return q_("Manual");
	return location.getID();
}

void StelQuickStelItem::setLocation(const QString locationId)
{
	QMetaObject::invokeMethod(mainThreadProxy, "setLocation", Qt::AutoConnection, Q_ARG(QString, locationId));
}

double StelQuickStelItem::getLatitude() const
{
	const StelLocation& location = StelApp::getInstance().getCore()->getCurrentLocation();
	return location.latitude;
}

void StelQuickStelItem::setManualPosition(double latitude, double longitude)
{
	QMetaObject::invokeMethod(mainThreadProxy, "setManualPosition", Qt::AutoConnection,
							  Q_ARG(double, latitude), Q_ARG(double, longitude));
}


double StelQuickStelItem::getLongitude() const
{
	const StelLocation& location = StelApp::getInstance().getCore()->getCurrentLocation();
	return location.longitude;
}

float StelQuickStelItem::getGuiScaleFactor() const
{
	return StelApp::getInstance().getGlobalScalingRatio();
}

float StelQuickStelItem::getFov() const
{
	return StelApp::getInstance().getCore()->getMovementMgr()->getCurrentFov();
}

void StelQuickStelItem::writeSetting(const QString& key, bool value)
{
	QSettings* conf = StelApp::getInstance().getSettings();
//	if (conf->value(key).toBool() == value) return;
	conf->setValue(key, value);
}

void StelQuickStelItem::writeDoubleSetting(const QString& key, double value)
{
    QSettings* conf = StelApp::getInstance().getSettings();
//	if (conf->value(key).toBool() == value) return;
    conf->setValue(key, value);
}

void StelQuickStelItem::writeStringSetting(const QString& key, QString value)
{
    QSettings* conf = StelApp::getInstance().getSettings();
//	if (conf->value(key).toBool() == value) return;
    conf->setValue(key, value);
    conf->sync();
}

QString StelQuickStelItem::getProjectionName() const
{
	StelCore* core = StelApp::getInstance().getCore();
	if (core == Q_NULLPTR)
		return QString();
	return core->projectionTypeKeyToNameI18n(core->getCurrentProjectionTypeKey());
}

void StelQuickStelItem::cycleProjection(int delta)
{
	StelCore* core = StelApp::getInstance().getCore();
	if (core == Q_NULLPTR || delta == 0)
		return;

	const QStringList keys = core->getAllProjectionTypeKeys();
	if (keys.isEmpty())
		return;

	int index = keys.indexOf(core->getCurrentProjectionTypeKey());
	if (index < 0)
		index = 0;
	index = (index + delta) % keys.size();
	if (index < 0)
		index += keys.size();

	const QString key = keys.at(index);
	core->setCurrentProjectionTypeKey(key);

	QSettings* conf = StelApp::getInstance().getSettings();
	if (conf != Q_NULLPTR)
		conf->setValue("projection/type", key);

	emit projectionChanged();
}
bool StelQuickStelItem::isEquationOfTimeEnabled() const
{
	QSettings* conf = StelApp::getInstance().getSettings();
	return conf != Q_NULLPTR && conf->value("viewing/flag_equation_of_time", false).toBool();
}

void StelQuickStelItem::setEquationOfTimeEnabled(bool value)
{
	QSettings* conf = StelApp::getInstance().getSettings();
	if (conf != Q_NULLPTR)
	{
		conf->setValue("viewing/flag_equation_of_time", value);
		conf->sync();
	}
	emit equationOfTimeChanged();
}

QString StelQuickStelItem::getEquationOfTimeText() const
{
	StelCore* core = StelApp::getInstance().getCore();
	SolarSystem* ssystem = GETSTELMODULE(SolarSystem);
	if (core == Q_NULLPTR || ssystem == Q_NULLPTR)
		return QString();

	// Fast solution from Meeus, Astronomical Algorithms (2nd ed.), chapter 28.
	const double JDE = core->getJDay();
	const double T = (JDE - 2451545.0) / 36525.0;
	const double tau = T * 0.1;
	const double epsilon = ssystem->getEarth()->getRotObliquity(JDE);
	const double e = (-0.0000001267*T - 0.000042037)*T + 0.016708634;
	const double M = ((-0.0001537*T + 35999.05029)*T + 357.52911) * M_PI_180;
	double Lo = std::fmod(280.4664567 + tau*(360007.6982779 + tau*(0.03032028 + tau*(1./49931. + tau*(-1./15300. - tau/2000000.)))), 360.0);
	if (Lo < 0.0)
		Lo += 360.0;
	Lo *= M_PI_180;

	double y = std::tan(epsilon*0.5);
	y *= y;
	const double equation = y*std::sin(2.0*Lo)
		+ 2.0*e*std::sin(M)*(2.0*y*std::cos(2.0*Lo) - 1.0)
		- 0.5*y*y*std::sin(4.0*Lo)
		- 1.25*e*e*std::sin(2.0*M);

	const double minutesValue = equation * M_180_PI * 4.0;
	const QString sign = (minutesValue < 0.0) ? QString("-") : QString("+");
	int minutes = qAbs(static_cast<int>(minutesValue));
	int seconds = qRound((qAbs(minutesValue) - minutes)*60.0);
	if (seconds == 60)
	{
		seconds = 0;
		++minutes;
	}
	return QString("%1%2m %3s").arg(sign).arg(minutes).arg(seconds, 2, 10, QLatin1Char('0'));
}
bool StelQuickStelItem::isPointerCoordinatesEnabled() const
{
	QSettings* conf = StelApp::getInstance().getSettings();
	return conf != Q_NULLPTR && conf->value("viewing/flag_pointer_coordinates", false).toBool();
}

void StelQuickStelItem::setPointerCoordinatesEnabled(bool value)
{
	QSettings* conf = StelApp::getInstance().getSettings();
	if (conf != Q_NULLPTR)
	{
		conf->setValue("viewing/flag_pointer_coordinates", value);
		conf->sync();
	}
	emit pointerCoordinatesChanged();
}

QString StelQuickStelItem::getPointerCoordinatesText() const
{
	StelCore* core = StelApp::getInstance().getCore();
	if (core == Q_NULLPTR)
		return QString();

	StelProjectorP projector = core->getProjection(StelCore::FrameJ2000, StelCore::RefractionOff);
	if (!projector)
		return QString();

	const StelProjector::StelProjectorParams params = core->getCurrentStelProjectorParams();
	const double centerX = params.viewportXywh[0] + 0.5*params.viewportXywh[2];
	const double centerY = params.viewportXywh[1] + 0.5*params.viewportXywh[3];
	Vec3d direction;
	projector->unProject(centerX, centerY, direction);

	double ra, dec;
	StelUtils::rectToSphe(&ra, &dec, direction);

	double azimuth, altitude;
	StelUtils::rectToSphe(&azimuth, &altitude, core->j2000ToAltAz(direction, StelCore::RefractionAuto));
	azimuth = std::fmod(3.0*M_PI - azimuth, 2.0*M_PI);
	if (azimuth < 0.0)
		azimuth += 2.0*M_PI;

	return QString("RA %1  Dec %2\nAz %3  Alt %4")
		.arg(StelUtils::radToHmsStr(ra, true))
		.arg(StelUtils::radToDmsStr(dec, true))
		.arg(StelUtils::radToDmsStr(azimuth, true))
		.arg(StelUtils::radToDmsStr(altitude, true));
}
void StelQuickStelItem::updateSkyView()
{
    qDebug()<<"GETSTELMODULE(NebulaMgr)->updateCatalogShow()";
    GETSTELMODULE(NebulaMgr)->updateCatalogShow();

//    GETSTELMODULE(StelSkyDrawer)->updateCatalog();
//    QSettings* conf = StelApp::getInstance().getSettings();
//    Q_ASSERT(conf);
//        GETSTELMODULE(StelSkyDrawer)->setFlagNebulaMagnitudeLimit((conf->value("astro/flag_nebula_magnitude_limit", false).toBool()));
//        GETSTELMODULE(StelSkyDrawer)->setCustomNebulaMagnitudeLimit(conf->value("astro/nebula_magnitude_limit", 8.5).toFloat());
}

bool StelQuickStelItem::getboolSetting(const QString key)
{
    QSettings* conf = StelApp::getInstance().getSettings();
    return conf->value(key,false).toBool();
}

double StelQuickStelItem::getDoubleSetting(const QString key)
{
    QSettings* conf = StelApp::getInstance().getSettings();
    return conf->value(key,0.0).toDouble();
}

QStringList StelQuickStelItem::search(const QString& text)
{
	QStringList ret;
	QString trimmedText = text.trimmed().toLower();
	if (trimmedText.isEmpty())
		return ret;
	StelObjectMgr* objectMgr = GETSTELMODULE(StelObjectMgr);
	ret += objectMgr->listMatchingObjectsI18n(trimmedText, 5);
	ret += objectMgr->listMatchingObjects(trimmedText, 5);
	ret.removeDuplicates();
	return ret;
}

void StelQuickStelItem::gotoObject(const QString& objectName)
{
	StelMovementMgr* mvmgr = GETSTELMODULE(StelMovementMgr);
	StelObjectMgr* objectMgr = GETSTELMODULE(StelObjectMgr);
	if (objectName.isEmpty()) return;
	if (!(objectMgr->findAndSelectI18n(objectName) || objectMgr->findAndSelect(objectName)))
		return;
	const QList<StelObjectP> newSelected = objectMgr->getSelectedObject();
	if (newSelected.empty())
		return;
	// Can't point to home planet
	if (newSelected[0]->getEnglishName() != StelApp::getInstance().getCore()->getCurrentLocation().planetName)
	{
		mvmgr->moveToJ2000(newSelected[0]->getEquinoxEquatorialPos(StelApp::getInstance().getCore()),mvmgr->getAutoMoveDuration());
		mvmgr->setFlagTracking(true);
	}
	else
	{
		GETSTELMODULE(StelObjectMgr)->unSelect();
	}
}

void StelQuickStelItem::simbadSearch(const QString& name)
{
	if (simbadReply)
	{
		disconnect(simbadReply, SIGNAL(statusChanged()), this, SLOT(onSimbadStatusChanged()));
		simbadReply->deleteLater();
		simbadReply = NULL;
	}

	const QString trimmed = name.trimmed();
	if (trimmed.isEmpty())
	{
		simbadResults.clear();
		simbadStatus.clear();
		emit simbadResultsChanged();
		emit simbadStatusChanged();
		return;
	}

	QSettings* conf = StelApp::getInstance().getSettings();
	const QString serverUrl = conf->value("search/simbad_server_url", "http://simbad.u-strasbg.fr/").toString();
	simbadResults.clear();
	simbadStatus = "Querying";
	emit simbadResultsChanged();
	emit simbadStatusChanged();

	simbadReply = simbadSearcher->lookup(serverUrl, trimmed, 5, 0);
	connect(simbadReply, SIGNAL(statusChanged()), this, SLOT(onSimbadStatusChanged()));
}

void StelQuickStelItem::onSimbadStatusChanged()
{
	if (!simbadReply)
		return;

	const SimbadLookupReply::SimbadLookupStatus status = simbadReply->getCurrentStatus();
	if (status == SimbadLookupReply::SimbadLookupFinished)
	{
		const QMap<QString, Vec3d> results = simbadReply->getResults();
		simbadResults.clear();
		for (QMap<QString, Vec3d>::const_iterator it = results.constBegin(); it != results.constEnd(); ++it)
		{
			const Vec3d& pos = it.value();
			const double ra = std::atan2(pos[1], pos[0]);
			const double dec = std::asin(std::max(-1.0, std::min(1.0, pos[2])));
			QVariantMap entry;
			entry["name"] = it.key();
			entry["ra"] = ra * 12.0 / M_PI;
			entry["dec"] = dec * 180.0 / M_PI;
			simbadResults.append(entry);
		}
		simbadStatus = simbadReply->getCurrentStatusString();
	}
	else if (status == SimbadLookupReply::SimbadLookupErrorOccured)
	{
		simbadStatus = simbadReply->getErrorString();
	}

	emit simbadStatusChanged();
	if (status == SimbadLookupReply::SimbadLookupFinished)
		emit simbadResultsChanged();

	if (status != SimbadLookupReply::SimbadLookupQuerying)
	{
		disconnect(simbadReply, SIGNAL(statusChanged()), this, SLOT(onSimbadStatusChanged()));
		simbadReply->deleteLater();
		simbadReply = NULL;
	}
}

void StelQuickStelItem::gotoRaDec(double raHours, double decDegrees)
{
	StelMovementMgr* mvmgr = GETSTELMODULE(StelMovementMgr);
	StelObjectMgr* objectMgr = GETSTELMODULE(StelObjectMgr);
	objectMgr->unSelect();

	Vec3d pos;
	StelUtils::spheToRect(raHours * M_PI / 12.0, decDegrees * M_PI / 180.0, pos);
	mvmgr->moveToJ2000(pos, mvmgr->getAutoMoveDuration());
}
QString StelQuickStelItem::getModel() const
{
#ifdef Q_OS_ANDROID
	return StelAndroid::getModel();
#endif
#ifdef Q_OS_IOS
	return "iPhone";
#endif
	return "";
}

bool StelQuickStelItem::isDay() const
{
	const Vec3d& sunPos = GETSTELMODULE(SolarSystem)->getSun()->getAltAzPosApparent(StelApp::getInstance().getCore());
	return sunPos[2] > -0.15;
}

bool StelQuickStelItem::isDesktop() const
{
#if defined Q_OS_ANDROID || defined Q_OS_IOS
	return false;
#else
	return true;
#endif
}

QString StelQuickStelItem::getGpsState() const
{
	switch (GETSTELMODULE(GPSMgr)->getState())
	{
		case GPSMgr::Disabled:
			return "Disabled";
		case GPSMgr::Searching:
			return "Searching";
		case GPSMgr::Found:
			return "Found";
		case GPSMgr::Unsupported:
			return "Unsupported";
		default:
			return "";
	}
}

int StelQuickStelItem::getLightPollution() const
{
	return StelApp::getInstance().getCore()->getSkyDrawer()->getBortleScale();
}

void StelQuickStelItem::setLightPollution(int value)
{
	LandscapeMgr* lmgr = GETSTELMODULE(LandscapeMgr);
	lmgr->setAtmosphereBortleLightPollution(value);
	StelApp::getInstance().getCore()->getSkyDrawer()->setBortleScale(value);
	StelApp::getInstance().getSettings()->setValue("stars/init_bortle_scale", value);
	emit lightPollutionChanged();
}

int StelQuickStelItem::getMilkyWayBrightness() const
{
	MilkyWay* mw = GETSTELMODULE(MilkyWay);
	return mw->getIntensity();
}

void StelQuickStelItem::setMilkyWayBrightness(int value)
{
	MilkyWay* mw = GETSTELMODULE(MilkyWay);
	mw->setIntensity(value);
	StelApp::getInstance().getSettings()->setValue("astro/milky_way_intensity", value);
	emit milkyWayBrightnessChanged();
}

int StelQuickStelItem::getLinesThickness() const
{
	ConstellationMgr* mw = GETSTELMODULE(ConstellationMgr);
	return mw->getConstellationLineThickness();
}

void StelQuickStelItem::setLinesThickness(int value)
{
	ConstellationMgr* mw = GETSTELMODULE(ConstellationMgr);
	mw->setConstellationLineThickness(value);
	StelApp::getInstance().getSettings()->setValue("viewing/constellation_line_thickness", value);
	emit LinesThicknessChanged();
}

QVariantMap StelQuickStelItem::getAlmanac() const
{
	QVariantMap result;
	StelCore* core = StelApp::getInstance().getCore();
	SolarSystem* solarSystem = GETSTELMODULE(SolarSystem);
	if (core == Q_NULLPTR || solarSystem == Q_NULLPTR)
		return result;

	PlanetP sun = solarSystem->getSun();
	PlanetP moon = solarSystem->getMoon();
	PlanetP earth = solarSystem->getEarth();
	if (sun.isNull() || earth.isNull())
		return result;

	StelLocaleMgr& localeMgr = StelApp::getInstance().getLocaleMgr();
	const double jdTT = core->getJDay();
	const double jdUT = jdTT - core->computeDeltaT(jdTT) / 86400.0;
	const StelLocation& location = core->getCurrentLocation();
	const double latRad = location.latitude * M_PI / 180.0;
	const double sinLat = std::sin(latRad);
	const double cosLat = std::cos(latRad);

	// Local midnight of the current date. The shift uses the same convention
	// as the time labels shown everywhere else in the application.
	const double shiftDays = StelUtils::getGMTShiftFromQT(jdUT) / 24.0;
	const double localJd = jdUT + shiftDays;
	const double jd0 = std::floor(localJd + 0.5) - 0.5 - shiftDays;

	result["date"] = localeMgr.getPrintableDateLocal(jdUT);
	result["location"] = location.name;
	result["equationOfTime"] = getEquationOfTimeText();

	const Vec3d observerPos = core->getObserverHeliocentricEclipticPos();
	const int steps = 96; // 15-minute samples over the local day
	QVector<double> sunAlt(steps + 1);
	QVector<double> sunAz(steps + 1);
	QVector<double> moonAlt(steps + 1);
	QVector<double> moonAz(steps + 1);

	auto sampleBody = [&](const PlanetP& planet, double lstDeg, double* altDeg, double* azDeg) {
		Vec3d equ = planet->getEquinoxEquatorialPos(core);
		equ.normalize();
		const double dec = std::asin(qBound(-1.0, equ[2], 1.0));
		double raHours = std::atan2(equ[1], equ[0]) * 12.0 / M_PI;
		if (raHours < 0.0)
			raHours += 24.0;
		const double hourAngle = (lstDeg - raHours * 15.0) * M_PI / 180.0;
		const double sinAlt = sinLat * std::sin(dec)
			+ cosLat * std::cos(dec) * std::cos(hourAngle);
		*altDeg = std::asin(qBound(-1.0, sinAlt, 1.0)) * 180.0 / M_PI;
		double az = std::atan2(-std::cos(dec) * std::sin(hourAngle),
			std::sin(dec) * cosLat - std::cos(dec) * sinLat * std::cos(hourAngle));
		az *= 180.0 / M_PI;
		if (az < 0.0)
			az += 360.0;
		*azDeg = az;
	};

	for (int i = 0; i <= steps; ++i)
	{
		const double sampleJdUT = jd0 + (24.0 * i / steps) / 24.0;
		const double sampleJdTT = sampleJdUT + core->computeDeltaT(sampleJdUT) / 86400.0;
		solarSystem->computePositions(sampleJdTT, observerPos);
		double lstDeg = earth->getSiderealTime(sampleJdUT, sampleJdTT) + location.longitude;
		lstDeg = std::fmod(lstDeg, 360.0);
		if (lstDeg < 0.0)
			lstDeg += 360.0;
		sampleBody(sun, lstDeg, &sunAlt[i], &sunAz[i]);
		if (!moon.isNull())
			sampleBody(moon, lstDeg, &moonAlt[i], &moonAz[i]);
	}
	// Restore the positions of the current date.
	solarSystem->computePositions(jdTT, observerPos);

	auto timeLabel = [&](double hoursFromMidnight) {
		return localeMgr.getPrintableTimeLocal(jd0 + hoursFromMidnight / 24.0);
	};
	auto sampleHours = [&](int index) { return 24.0 * index / steps; };
	const QString dash(QChar(0x2014));

	struct Rts
	{
		bool hasRise = false;
		bool hasSet = false;
		double rise = 0.0;
		double set = 0.0;
		double transit = 0.0;
		double maxAltitude = -90.0;
		double transitAzimuth = 0.0;
	};

	auto findRts = [&](const QVector<double>& alt, const QVector<double>& az, double threshold) {
		Rts rts;
		int argmax = 0;
		for (int i = 0; i <= steps; ++i)
		{
			if (alt[i] > alt[argmax])
				argmax = i;
			if (alt[i] > rts.maxAltitude)
				rts.maxAltitude = alt[i];
		}
		rts.transit = sampleHours(argmax);
		rts.transitAzimuth = az[argmax];
		if (argmax > 0 && argmax < steps)
		{
			const double y0 = alt[argmax - 1];
			const double y1 = alt[argmax];
			const double y2 = alt[argmax + 1];
			const double denom = y0 - 2.0 * y1 + y2;
			if (std::abs(denom) > 1e-9)
				rts.transit += (0.5 * 24.0 / steps) * (y0 - y2) / denom;
		}
		for (int i = 0; i < steps; ++i)
		{
			const double a0 = alt[i] - threshold;
			const double a1 = alt[i + 1] - threshold;
			const double frac = (a1 != a0) ? -a0 / (a1 - a0) : 0.0;
			if (a0 < 0.0 && a1 >= 0.0 && !rts.hasRise)
			{
				rts.rise = sampleHours(i) + frac * 24.0 / steps;
				rts.hasRise = true;
			}
			else if (a0 >= 0.0 && a1 < 0.0 && !rts.hasSet)
			{
				rts.set = sampleHours(i) + frac * 24.0 / steps;
				rts.hasSet = true;
			}
		}
		return rts;
	};

	const Rts sunRts = findRts(sunAlt, sunAz, -0.8333);
	const Rts moonRts = findRts(moonAlt, moonAz, 0.3);

	auto rtsMap = [&](const Rts& rts) {
		QVariantMap map;
		map["rise"] = rts.hasRise ? timeLabel(rts.rise) : dash;
		map["set"] = rts.hasSet ? timeLabel(rts.set) : dash;
		map["transit"] = timeLabel(rts.transit);
		map["riseHours"] = rts.hasRise ? rts.rise : -1.0;
		map["setHours"] = rts.hasSet ? rts.set : -1.0;
		map["transitHours"] = rts.transit;
		map["maxAltitude"] = rts.maxAltitude;
		map["transitAzimuth"] = rts.transitAzimuth;
		map["circumpolar"] = !rts.hasRise && !rts.hasSet && rts.maxAltitude > 0.0;
		map["neverRises"] = !rts.hasRise && !rts.hasSet && rts.maxAltitude <= 0.0;
		return map;
	};

	result["sun"] = rtsMap(sunRts);
	result["moon"] = rtsMap(moonRts);

	// First rising/descending crossing of the Sun at the twilight limits.
	auto twilightCrossings = [&](double threshold, double* dawn, double* dusk) {
		*dawn = -1.0;
		*dusk = -1.0;
		for (int i = 0; i < steps; ++i)
		{
			const double a0 = sunAlt[i] - threshold;
			const double a1 = sunAlt[i + 1] - threshold;
			if (a0 < 0.0 && a1 >= 0.0 && *dawn < 0.0)
				*dawn = sampleHours(i) + (-a0 / (a1 - a0)) * 24.0 / steps;
			else if (a0 >= 0.0 && a1 < 0.0 && *dusk < 0.0)
				*dusk = sampleHours(i) + (-a0 / (a1 - a0)) * 24.0 / steps;
		}
	};

	QVariantMap twilight;
	double dawn = -1.0;
	double dusk = -1.0;
	double civilDawn = -1.0;
	double civilDusk = -1.0;
	double nauticalDawn = -1.0;
	double nauticalDusk = -1.0;
	double astronomicalDawn = -1.0;
	double astronomicalDusk = -1.0;
	twilightCrossings(-6.0, &dawn, &dusk);
	civilDawn = dawn;
	civilDusk = dusk;
	twilight["civilDawn"] = civilDawn >= 0.0 ? timeLabel(civilDawn) : dash;
	twilight["civilDusk"] = civilDusk >= 0.0 ? timeLabel(civilDusk) : dash;
	twilightCrossings(-12.0, &dawn, &dusk);
	nauticalDawn = dawn;
	nauticalDusk = dusk;
	twilight["nauticalDawn"] = nauticalDawn >= 0.0 ? timeLabel(nauticalDawn) : dash;
	twilight["nauticalDusk"] = nauticalDusk >= 0.0 ? timeLabel(nauticalDusk) : dash;
	twilightCrossings(-18.0, &dawn, &dusk);
	astronomicalDawn = dawn;
	astronomicalDusk = dusk;
	twilight["astronomicalDawn"] = astronomicalDawn >= 0.0 ? timeLabel(astronomicalDawn) : dash;
	twilight["astronomicalDusk"] = astronomicalDusk >= 0.0 ? timeLabel(astronomicalDusk) : dash;
	result["twilight"] = twilight;

	double dayLength = 0.0;
	if (sunRts.hasRise && sunRts.hasSet)
	{
		dayLength = sunRts.set - sunRts.rise;
		if (dayLength < 0.0)
			dayLength += 24.0;
	}
	else if (sunRts.maxAltitude > 0.0)
		dayLength = 24.0;
	result["dayLengthHours"] = dayLength;

	double nightLength = 24.0;
	if (astronomicalDawn >= 0.0 && astronomicalDusk >= 0.0)
	{
		nightLength = astronomicalDusk - astronomicalDawn;
		if (nightLength < 0.0)
			nightLength += 24.0;
	}
	else if (sunRts.maxAltitude <= 0.0)
		nightLength = 24.0;
	result["nightLengthHours"] = nightLength;

	if (!moon.isNull())
	{
		double moonLon = 0.0;
		double moonLat = 0.0;
		double sunLon = 0.0;
		double sunLat = 0.0;
		StelUtils::rectToSphe(&moonLon, &moonLat, moon->getEclipticPos());
		StelUtils::rectToSphe(&sunLon, &sunLat, sun->getEclipticPos());
		double elongation = std::fmod(moonLon - sunLon, 2.0 * M_PI);
		if (elongation < 0.0)
			elongation += 2.0 * M_PI;
		result["moonIllumination"] = static_cast<double>(moon->getPhase(observerPos));
		result["moonWaxing"] = elongation < M_PI;
	}

	return result;
}


void StelQuickStelItem::resetSettings()
{
	QString defaultConfigFilePath = StelFileMgr::findFile("data/default_config.ini");
	QSettings conf(defaultConfigFilePath, StelIniFormat);
	setMilkyWayBrightness(conf.value("astro/milky_way_intensity",1.f).toFloat());
	setLightPollution(conf.value("stars/init_bortle_scale",2).toInt());
	setLinesThickness(conf.value("viewing/constellation_line_thickness",1).toInt());
	QMetaObject::invokeMethod(mainThreadProxy, "setCurrentLandscapeID", Qt::AutoConnection,
	                          Q_ARG(QString, conf.value("init_location/landscape_name").toString()));
	StelSkyCultureMgr* sc = &StelApp::getInstance().getSkyCultureMgr();
	sc->setCurrentSkyCultureID(conf.value("localization/sky_culture", "western").toString());
	sc->setDefaultSkyCultureID(sc->getCurrentSkyCultureID());

	const char *actions[][2] = {
		{"actionShow_Constellation_Lines", "viewing/flag_constellation_drawing"},
	    {"actionShow_Constellation_Labels", "viewing/flag_constellation_name"},
	    {"actionShow_Constellation_Art", "viewing/flag_constellation_art"},
	    {"actionShow_Equatorial_Grid", "viewing/flag_equatorial_grid"},
	    {"actionShow_Azimuthal_Grid", "viewing/flag_azimuthal_grid"},
	    {"actionShow_Ground", "landscape/flag_landscape"},
	    {"actionShow_Atmosphere", "landscape/flag_atmosphere"},
	    {"actionShow_Cardinal_Points", "viewing/flag_cardinal_points"},
	    {"actionShow_Nebulas", "astro/flag_nebula_name"},
	    {"actionShow_Satellite_hints", "Satellites/hints_visible"},
	    {"actionShow_Planets_Labels", "astro/flag_planets_labels"},
	    {"actionShow_Planets_Hints", "astro/flag_planets_hints"},
	    {"actionShow_Ecliptic_Line", "viewing/flag_ecliptic_line"},
	    {"actionShow_Meridian_Line", "viewing/flag_meridian_line"},
	    {"actionNight_Mode", "viewing/flag_night"},
	    {"actionShow_Constellation_Boundaries", "viewing/flag_constellation_boundaries"},
        {"actionShow_Telrads", "astro/flag_telrads"},
	};
	for (unsigned int i = 0; i < sizeof(actions) / sizeof(actions[0]); i++)
	{
		QVariant value = conf.value(actions[i][1]);
		if (value.isNull()) continue;
		StelAction* action = StelApp::getInstance().getStelActionManager()->findAction(actions[i][0]);
		Q_ASSERT(action);
		action->setChecked(value.toBool());
		writeSetting(actions[i][1], value.toBool());
	}
}
