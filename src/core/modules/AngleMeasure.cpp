/*
 * Stellarium
 * Copyright (C) 2009 Matthew Gates
 * Copyright (C) 2014, 2020 Georg Zotti (extensions and properties)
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

#include "AngleMeasure.hpp"
#include "StelApp.hpp"
#include "StelCore.hpp"
#include "StelModuleMgr.hpp"
#include "StelObjectMgr.hpp"
#include "StelPainter.hpp"
#include "StelProjector.hpp"
#include "StelTranslator.hpp"
#include "StelUtils.hpp"

#include <QGuiApplication>
#include <QMouseEvent>
#include <QSettings>
#include <QFont>
#include <cmath>

namespace
{
// Nick Fedoseev patch: improve the click match by re-projecting the point.
void improveClickMatch(StelProjectorP prj, double x, double y, Vec3d& v)
{
	Vec3d win;
	prj->project(v, win);
	const double dx = x - win.v[0];
	const double dy = y - win.v[1];
	prj->unProject(x + dx, y + dy, v);
}
}

AngleMeasure::AngleMeasure()
	: conf(Q_NULLPTR)
	, fontSize(16)
	, flagShowAngleMeasure(false)
	, withDecimalDegree(false)
	, dragging(false)
	, angleEquatorial(0.0)
	, flagPanAndSelect(false)
	, flagFollowCursor(false)
	, flagUseDmsFormat(false)
	, flagShowEquatorial(false)
	, flagShowHorizontal(false)
	, flagShowEquatorialPA(false)
	, flagShowHorizontalPA(false)
	, flagShowHorizontalStartSkylinked(false)
	, flagShowHorizontalEndSkylinked(false)
	, angleHorizontal(0.0)
{
	startPoint.set(0., 0., 0.);
	endPoint.set(0., 0., 0.);
	perp1StartPoint.set(0., 0., 0.);
	perp1EndPoint.set(0., 0., 0.);
	perp2StartPoint.set(0., 0., 0.);
	perp2EndPoint.set(0., 0., 0.);

	startPointHor.set(0., 0., 0.);
	endPointHor.set(0., 0., 0.);
	perp1StartPointHor.set(0., 0., 0.);
	perp1EndPointHor.set(0., 0., 0.);
	perp2StartPointHor.set(0., 0., 0.);
	perp2EndPointHor.set(0., 0., 0.);

	lineVisible = false;
	setObjectName("AngleMeasure");
}

AngleMeasure::~AngleMeasure()
{
}

double AngleMeasure::getCallOrder(StelModuleActionName actionName) const
{
	if (actionName == StelModule::ActionDraw)
	{
		StelModule* landscape = StelApp::getInstance().getModuleMgr().getModule("LandscapeMgr", true);
		return (landscape ? landscape->getCallOrder(actionName) : 0.0) + 10.0;
	}
	if (actionName == StelModule::ActionHandleMouseClicks)
		return -11;
	return 0;
}

void AngleMeasure::init()
{
	conf = StelApp::getInstance().getSettings();
	if (!conf->childGroups().contains("AngleMeasure"))
		restoreDefaultSettings();
	loadSettings();

	fontSize = qRound(16.0 * StelApp::getInstance().getGlobalScalingRatio());
	addAction("actionShow_Angle_Measure", N_("Angle Measure"), N_("Angle measure"), "enabled");
}

void AngleMeasure::update(double deltaTime)
{
	lineVisible.update(static_cast<int>(deltaTime * 1000));
	withDecimalDegree = conf->value("AngleMeasure/decimal_degrees", false).toBool();

	if (!flagShowAngleMeasure)
		return;

	StelCore* core = StelApp::getInstance().getCore();
	if (flagShowHorizontalStartSkylinked)
	{
		startPointHor = core->equinoxEquToAltAz(startPoint, StelCore::RefractionAuto);
		calculateEnds();
	}
	if (flagShowHorizontalEndSkylinked)
	{
		endPointHor = core->equinoxEquToAltAz(endPoint, StelCore::RefractionAuto);
		calculateEnds();
	}
}

void AngleMeasure::drawOne(StelCore* core, const StelCore::FrameType frameType,
						   const StelCore::RefractionMode refractionMode,
						   const Vec3f& txtColor, const Vec3f& lineColor)
{
	if (lineVisible.getInterstate() < 0.000001f)
		return;

	const StelProjectorP prj = core->getProjection(frameType, refractionMode);
	StelPainter painter(prj);
	QFont font = QGuiApplication::font();
	font.setPixelSize(fontSize);
	painter.setFont(font);
	painter.setBlending(true);

	const bool isEquatorialFrame = (frameType == StelCore::FrameEquinoxEqu);
	const double angle = isEquatorialFrame ? angleEquatorial : angleHorizontal;
	const Vec3d& anchor = isEquatorialFrame
		? (flagFollowCursor ? perp2StartPoint : perp1EndPoint)
		: (flagFollowCursor ? perp2StartPointHor : perp1EndPointHor);

	Vec3f xy;
	if (prj->project(Vec3f(anchor[0], anchor[1], anchor[2]), xy))
	{
		const bool showPA = isEquatorialFrame ? flagShowEquatorialPA : flagShowHorizontalPA;
		QString displayedText = formatAngleString(angle);
		if (showPA)
		{
			displayedText = QString("%1 (PA=%2)").arg(displayedText,
				calculatePositionAngle(isEquatorialFrame ? startPoint : startPointHor,
									  isEquatorialFrame ? endPoint : endPointHor));
		}
		painter.setColor(txtColor[0], txtColor[1], txtColor[2], lineVisible.getInterstate());
		painter.drawText(xy[0], xy[1], displayedText, 0.f, 15.f, 15.f);
	}

	painter.setColor(lineColor[0], lineColor[1], lineColor[2], lineVisible.getInterstate());
	if (isEquatorialFrame)
	{
		painter.drawGreatCircleArc(startPoint, endPoint);
		painter.drawGreatCircleArc(perp1StartPoint, perp1EndPoint);
		painter.drawGreatCircleArc(perp2StartPoint, perp2EndPoint);
	}
	else
	{
		painter.drawGreatCircleArc(startPointHor, endPointHor);
		painter.drawGreatCircleArc(perp1StartPointHor, perp1EndPointHor);
		painter.drawGreatCircleArc(perp2StartPointHor, perp2EndPointHor);
	}
	painter.setBlending(false);
}

void AngleMeasure::draw(StelCore* core)
{
	if (startPoint.lengthSquared() == 0.0)
		return;
	if (lineVisible.getInterstate() < 0.000001f)
		return;
	if (flagShowHorizontal)
		drawOne(core, StelCore::FrameAltAz, StelCore::RefractionOff,
				horizontalTextColor, horizontalLineColor);
	if (flagShowEquatorial)
		drawOne(core, StelCore::FrameEquinoxEqu, StelCore::RefractionAuto,
				equatorialTextColor, equatorialLineColor);
}

QString AngleMeasure::calculatePositionAngle(const Vec3d& p1, const Vec3d& p2) const
{
	const double y = std::cos(p2.latitude()) * std::sin(p2.longitude() - p1.longitude());
	const double x = std::cos(p1.latitude()) * std::sin(p2.latitude())
		- std::sin(p1.latitude()) * std::cos(p2.latitude())
		* std::cos(p2.longitude() - p1.longitude());
	double r = std::atan2(y, x);
	if (r < 0.0)
		r += 2.0 * M_PI;

	if (withDecimalDegree)
	{
		const double s = std::abs(r * M_180_PI);
		if (flagUseDmsFormat)
			return QString("%1d").arg(s, 0, 'f', 5);
		return QString("%1%2").arg(s, 0, 'f', 5).arg(QChar(0x00B0));
	}
	else
	{
		unsigned int d, m;
		bool sign;
		double s;
		StelUtils::radToDms(r, sign, d, m, s);
		if (flagUseDmsFormat)
			return QString("%1d %2m %3s").arg(d).arg(m).arg(s, 0, 'f', 2);
		return QString("%1%2 %3' %4\"").arg(d).arg(QChar(0x00B0)).arg(m).arg(s, 0, 'f', 2);
	}
}

void AngleMeasure::handleMouseClicks(QMouseEvent* event)
{
	if (!flagShowAngleMeasure)
	{
		event->setAccepted(false);
		return;
	}

#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
	const qreal x = event->position().x();
	const qreal y = event->position().y();
#else
	const qreal x = event->x();
	const qreal y = event->y();
#endif

	if (!flagPanAndSelect)
	{
		if (event->type() == QEvent::MouseButtonPress && event->button() == Qt::LeftButton)
		{
			const StelProjectorP prj = StelApp::getInstance().getCore()->getProjection(StelCore::FrameEquinoxEqu);
			if (prj->unProject(x, y, startPoint))
				improveClickMatch(prj, x, y, startPoint);
			const StelProjectorP prjHor = StelApp::getInstance().getCore()->getProjection(
				StelCore::FrameAltAz, StelCore::RefractionOff);
			prjHor->unProject(x, y, startPointHor);

			if (!dragging)
			{
				lineVisible = false;
				endPoint = startPoint;
				endPointHor = startPointHor;
			}
			else
			{
				lineVisible = true;
			}

			dragging = true;
			calculateEnds();
			event->setAccepted(true);
			return;
		}
		else if (event->type() == QEvent::MouseButtonRelease && event->button() == Qt::LeftButton)
		{
			dragging = false;
			calculateEnds();
			event->setAccepted(true);
			return;
		}
		else if (event->type() == QEvent::MouseButtonPress && event->button() == Qt::RightButton)
		{
			const StelProjectorP prj = StelApp::getInstance().getCore()->getProjection(StelCore::FrameEquinoxEqu);
			if (prj->unProject(x, y, endPoint))
				improveClickMatch(prj, x, y, endPoint);
			const StelProjectorP prjHor = StelApp::getInstance().getCore()->getProjection(
				StelCore::FrameAltAz, StelCore::RefractionOff);
			prjHor->unProject(x, y, endPointHor);
			calculateEnds();
			event->setAccepted(true);
			return;
		}
	}

	event->setAccepted(false);
}

bool AngleMeasure::handleMouseMoves(int x, int y, Qt::MouseButtons)
{
	if (!flagShowAngleMeasure || !dragging)
		return false;

	const StelProjectorP prj = StelApp::getInstance().getCore()->getProjection(StelCore::FrameEquinoxEqu);
	if (prj->unProject(x, y, endPoint))
		improveClickMatch(prj, x, y, endPoint);
	const StelProjectorP prjHor = StelApp::getInstance().getCore()->getProjection(
		StelCore::FrameAltAz, StelCore::RefractionOff);
	prjHor->unProject(x, y, endPointHor);
	calculateEnds();
	lineVisible = true;
	return !flagPanAndSelect;
}

void AngleMeasure::calculateEnds()
{
	if (flagShowEquatorial)
		calculateEndsOneLine(startPoint, endPoint, perp1StartPoint, perp1EndPoint,
							 perp2StartPoint, perp2EndPoint, angleEquatorial);
	if (flagShowHorizontal)
		calculateEndsOneLine(startPointHor, endPointHor, perp1StartPointHor, perp1EndPointHor,
							 perp2StartPointHor, perp2EndPointHor, angleHorizontal);
	emit measurementChanged();
}

void AngleMeasure::calculateEndsOneLine(const Vec3d& start, const Vec3d& end,
										Vec3d& perp1Start, Vec3d& perp1End,
										Vec3d& perp2Start, Vec3d& perp2End,
										double& angle)
{
	const Vec3d v0 = end - start;
	Vec3d v1 = start / end.length();
	Vec3d p = v0 ^ v1;
	p *= 0.08; // end width
	perp1Start.set(start[0] - p[0], start[1] - p[1], start[2] - p[2]);
	perp1End.set(start[0] + p[0], start[1] + p[1], start[2] + p[2]);

	v1 = end / start.length();
	p = v0 ^ v1;
	p *= 0.08; // end width
	perp2Start.set(end[0] - p[0], end[1] - p[1], end[2] - p[2]);
	perp2End.set(end[0] + p[0], end[1] + p[1], end[2] + p[2]);

	angle = start.angle(end);
}

QString AngleMeasure::formatAngleString(double angle) const
{
	if (withDecimalDegree)
	{
		const double s = std::abs(angle * M_180_PI);
		if (flagUseDmsFormat)
			return QString("%1d").arg(s, 0, 'f', 5);
		return QString("%1%2").arg(s, 0, 'f', 5).arg(QChar(0x00B0));
	}
	else
	{
		unsigned int d, m;
		bool sign;
		double s;
		StelUtils::radToDms(angle, sign, d, m, s);
		if (flagUseDmsFormat)
			return QString("%1d %2m %3s").arg(d).arg(m).arg(s, 0, 'f', 2);
		return QString("%1%2 %3' %4\"").arg(d).arg(QChar(0x00B0)).arg(m).arg(s, 0, 'f', 2);
	}
}

QString AngleMeasure::getMeasurementText() const
{
	if (!flagShowAngleMeasure)
		return QString();
	if (flagShowEquatorial)
		return formatAngleString(angleEquatorial);
	if (flagShowHorizontal)
		return formatAngleString(angleHorizontal);
	return QString();
}

QString AngleMeasure::getPositionAngleText() const
{
	if (!flagShowAngleMeasure)
		return QString();
	if (flagShowEquatorial)
		return calculatePositionAngle(startPoint, endPoint);
	if (flagShowHorizontal)
		return calculatePositionAngle(startPointHor, endPointHor);
	return QString();
}

void AngleMeasure::clearMeasurement()
{
	startPoint = Vec3d(0., 0., 0.);
	endPoint = Vec3d(0., 0., 0.);
	startPointHor = Vec3d(0., 0., 0.);
	endPointHor = Vec3d(0., 0., 0.);
	perp1StartPoint = perp1EndPoint = perp2StartPoint = perp2EndPoint = Vec3d(0., 0., 0.);
	perp1StartPointHor = perp1EndPointHor = perp2StartPointHor = perp2EndPointHor = Vec3d(0., 0., 0.);
	angleEquatorial = 0.0;
	angleHorizontal = 0.0;
	dragging = false;
	lineVisible = false;
	emit measurementChanged();
}

void AngleMeasure::enableAngleMeasure(bool b)
{
	if (b == flagShowAngleMeasure)
		return;
	flagShowAngleMeasure = b;
	lineVisible = b;
	if (!b)
		dragging = false;
	emit flagAngleMeasureChanged(b);
	emit measurementChanged();
}

void AngleMeasure::showEquatorialPA(bool b)
{
	flagShowEquatorialPA = b;
	conf->setValue("AngleMeasure/show_position_angle", b);
	emit flagShowEquatorialPAChanged(b);
}

void AngleMeasure::showHorizontalPA(bool b)
{
	flagShowHorizontalPA = b;
	conf->setValue("AngleMeasure/show_position_angle_horizontal", b);
	emit flagShowHorizontalPAChanged(b);
}

void AngleMeasure::showEquatorial(bool b)
{
	flagShowEquatorial = b;
	conf->setValue("AngleMeasure/show_equatorial", b);
	emit flagShowEquatorialChanged(b);
}

void AngleMeasure::showHorizontal(bool b)
{
	flagShowHorizontal = b;
	conf->setValue("AngleMeasure/show_horizontal", b);
	emit flagShowHorizontalChanged(b);
}

void AngleMeasure::showHorizontalStartSkylinked(bool b)
{
	flagShowHorizontalStartSkylinked = b;
	conf->setValue("AngleMeasure/link_horizontal_start_to_sky", b);
	emit flagShowHorizontalStartSkylinkedChanged(b);
}

void AngleMeasure::showHorizontalEndSkylinked(bool b)
{
	flagShowHorizontalEndSkylinked = b;
	conf->setValue("AngleMeasure/link_horizontal_end_to_sky", b);
	emit flagShowHorizontalEndSkylinkedChanged(b);
}

void AngleMeasure::panAndSelect(bool b)
{
	flagPanAndSelect = b;
	conf->setValue("AngleMeasure/pan_and_select", b);
	emit flagPanAndSelectChanged(b);
}

void AngleMeasure::followCursor(bool b)
{
	flagFollowCursor = b;
	conf->setValue("AngleMeasure/follow_cursor", b);
	emit flagFollowCursorChanged(b);
}

void AngleMeasure::useDmsFormat(bool b)
{
	flagUseDmsFormat = b;
	conf->setValue("AngleMeasure/angle_format_dms", b);
	emit dmsFormatChanged(b);
	emit measurementChanged();
}

void AngleMeasure::restoreDefaultSettings()
{
	Q_ASSERT(conf);
	conf->remove("AngleMeasure");
	loadSettings();
	conf->beginGroup("AngleMeasure");
	conf->setValue("text_color", "0,0.5,1");
	conf->setValue("line_color", "0,0.5,1");
	conf->setValue("text_color_horizontal", "0.9,0.6,0.4");
	conf->setValue("line_color_horizontal", "0.9,0.6,0.4");
	conf->endGroup();
}

void AngleMeasure::loadSettings()
{
	panAndSelect(conf->value("AngleMeasure/pan_and_select", false).toBool());
	followCursor(conf->value("AngleMeasure/follow_cursor", false).toBool());
	useDmsFormat(conf->value("AngleMeasure/angle_format_dms", false).toBool());
	withDecimalDegree = conf->value("AngleMeasure/decimal_degrees", false).toBool();

	equatorialTextColor = Vec3f(conf->value("AngleMeasure/text_color", "0,0.5,1").toString());
	equatorialLineColor = Vec3f(conf->value("AngleMeasure/line_color", "0,0.5,1").toString());
	horizontalTextColor = Vec3f(conf->value("AngleMeasure/text_color_horizontal", "0.9,0.6,0.4").toString());
	horizontalLineColor = Vec3f(conf->value("AngleMeasure/line_color_horizontal", "0.9,0.6,0.4").toString());

	showEquatorialPA(conf->value("AngleMeasure/show_position_angle", false).toBool());
	showHorizontalPA(conf->value("AngleMeasure/show_position_angle_horizontal", false).toBool());
	showEquatorial(conf->value("AngleMeasure/show_equatorial", true).toBool());
	showHorizontal(conf->value("AngleMeasure/show_horizontal", false).toBool());
	showHorizontalStartSkylinked(conf->value("AngleMeasure/link_horizontal_start_to_sky", false).toBool());
	showHorizontalEndSkylinked(conf->value("AngleMeasure/link_horizontal_end_to_sky", false).toBool());

	enableAngleMeasure(conf->value("AngleMeasure/enabled", false).toBool());
}
