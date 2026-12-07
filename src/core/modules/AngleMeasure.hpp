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

#ifndef _ANGLEMEASURE_HPP_
#define _ANGLEMEASURE_HPP_

#include "VecMath.hpp"
#include "StelModule.hpp"
#include "StelFader.hpp"
#include "StelCore.hpp"

class QSettings;

//! Mobile port of the desktop Angle Measure plug-in.
//! Measures the angular distance and position angle between two points on the
//! sky. Dragging with one finger while the tool is enabled replaces the normal
//! panning gesture, exactly like the desktop default mode.
class AngleMeasure : public StelModule
{
	Q_OBJECT
	Q_PROPERTY(bool enabled                 READ isEnabled                 WRITE enableAngleMeasure        NOTIFY flagAngleMeasureChanged)
	Q_PROPERTY(bool panAndSelect            READ isPanAndSelect            WRITE panAndSelect              NOTIFY flagPanAndSelectChanged)
	Q_PROPERTY(bool followCursor            READ isFollowCursor            WRITE followCursor              NOTIFY flagFollowCursorChanged)
	Q_PROPERTY(bool dmsFormat               READ isDmsFormat               WRITE useDmsFormat              NOTIFY dmsFormatChanged)
	Q_PROPERTY(bool equatorial              READ isEquatorial              WRITE showEquatorial            NOTIFY flagShowEquatorialChanged)
	Q_PROPERTY(bool horizontal              READ isHorizontal              WRITE showHorizontal            NOTIFY flagShowHorizontalChanged)
	Q_PROPERTY(bool equatorialPositionAngle READ isEquatorialPADisplayed   WRITE showEquatorialPA          NOTIFY flagShowEquatorialPAChanged)
	Q_PROPERTY(bool horizontalPositionAngle READ isHorizontalPADisplayed   WRITE showHorizontalPA          NOTIFY flagShowHorizontalPAChanged)
	Q_PROPERTY(bool startSkylinked          READ isHorizontalStartSkylinked WRITE showHorizontalStartSkylinked NOTIFY flagShowHorizontalStartSkylinkedChanged)
	Q_PROPERTY(bool endSkylinked            READ isHorizontalEndSkylinked   WRITE showHorizontalEndSkylinked   NOTIFY flagShowHorizontalEndSkylinkedChanged)
	Q_PROPERTY(QString measurement          READ getMeasurementText         NOTIFY measurementChanged)
	Q_PROPERTY(QString positionAngle        READ getPositionAngleText       NOTIFY measurementChanged)

public:
	AngleMeasure();
	~AngleMeasure() override;

	void init() override;
	void update(double deltaTime) override;
	void draw(StelCore* core) override;
	double getCallOrder(StelModuleActionName actionName) const override;
	void handleMouseClicks(class QMouseEvent* event) override;
	bool handleMouseMoves(int x, int y, Qt::MouseButtons b) override;

	void loadSettings();
	void restoreDefaultSettings();

	bool isEnabled() const { return flagShowAngleMeasure; }
	bool isPanAndSelect() const { return flagPanAndSelect; }
	bool isFollowCursor() const { return flagFollowCursor; }
	bool isDmsFormat() const { return flagUseDmsFormat; }
	bool isEquatorial() const { return flagShowEquatorial; }
	bool isHorizontal() const { return flagShowHorizontal; }
	bool isEquatorialPADisplayed() const { return flagShowEquatorialPA; }
	bool isHorizontalPADisplayed() const { return flagShowHorizontalPA; }
	bool isHorizontalStartSkylinked() const { return flagShowHorizontalStartSkylinked; }
	bool isHorizontalEndSkylinked() const { return flagShowHorizontalEndSkylinked; }

	QString getMeasurementText() const;
	QString getPositionAngleText() const;

public slots:
	void enableAngleMeasure(bool b);
	void followCursor(bool b);
	void useDmsFormat(bool b);
	void showEquatorialPA(bool b);
	void showHorizontalPA(bool b);
	void showEquatorial(bool b);
	void showHorizontal(bool b);
	void showHorizontalStartSkylinked(bool b);
	void showHorizontalEndSkylinked(bool b);
	void panAndSelect(bool b);

	//! Remove the current measurement from the sky.
	Q_INVOKABLE void clearMeasurement();

signals:
	void flagAngleMeasureChanged(bool b);
	void flagPanAndSelectChanged(bool b);
	void flagFollowCursorChanged(bool b);
	void dmsFormatChanged(bool b);
	void flagShowEquatorialChanged(bool b);
	void flagShowHorizontalChanged(bool b);
	void flagShowEquatorialPAChanged(bool b);
	void flagShowHorizontalPAChanged(bool b);
	void flagShowHorizontalStartSkylinkedChanged(bool b);
	void flagShowHorizontalEndSkylinkedChanged(bool b);
	void measurementChanged();

private:
	void calculateEnds();
	void calculateEndsOneLine(const Vec3d& start, const Vec3d& end, Vec3d& perp1Start,
							  Vec3d& perp1End, Vec3d& perp2Start, Vec3d& perp2End,
							  double& angle);
	QString formatAngleString(double angle) const;
	QString calculatePositionAngle(const Vec3d& p1, const Vec3d& p2) const;
	void drawOne(StelCore* core, const StelCore::FrameType frameType,
				 const StelCore::RefractionMode refractionMode,
				 const Vec3f& txtColor, const Vec3f& lineColor);

	QSettings* conf;
	int fontSize;
	bool flagShowAngleMeasure;
	bool withDecimalDegree;
	LinearFader lineVisible;
	bool dragging;
	Vec3d startPoint;
	Vec3d endPoint;
	Vec3d perp1StartPoint;
	Vec3d perp1EndPoint;
	Vec3d perp2StartPoint;
	Vec3d perp2EndPoint;
	double angleEquatorial;
	bool flagPanAndSelect;
	bool flagFollowCursor;
	bool flagUseDmsFormat;
	bool flagShowEquatorial;
	bool flagShowHorizontal;
	bool flagShowEquatorialPA;
	bool flagShowHorizontalPA;
	bool flagShowHorizontalStartSkylinked;
	bool flagShowHorizontalEndSkylinked;
	Vec3f equatorialTextColor;
	Vec3f equatorialLineColor;
	Vec3f horizontalTextColor;
	Vec3f horizontalLineColor;
	Vec3d startPointHor;
	Vec3d endPointHor;
	Vec3d perp1StartPointHor;
	Vec3d perp1EndPointHor;
	Vec3d perp2StartPointHor;
	Vec3d perp2EndPointHor;
	double angleHorizontal;
};

#endif // _ANGLEMEASURE_HPP_
