/*
 * Stellarium
 * Copyright (C) 2006 Fabien Chereau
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

#include "StelSkyCultureMgr.hpp"
#include "StelFileMgr.hpp"
#include "StelTranslator.hpp"
#include "StelApp.hpp"
#include "StelIniParser.hpp"

#include <QSettings>
#include <QString>
#include <QStringList>
#include <QVariant>
#include <QDebug>
#include <QFile>
#include <QMap>
#include <QMapIterator>
#include <QDir>
#include <QJsonDocument>
#include <QJsonObject>

//! Read the top-level Markdown heading from description.md as the culture's English name.
//! PC 26 sky cultures only ship index.json + description.md instead of info.ini.
static QString englishNameFromDescription(const QString& dir)
{
	const QString descPath = StelFileMgr::findFile("skycultures/" + dir + "/description.md");
	if (descPath.isEmpty())
		return QString();

	QFile f(descPath);
	if (!f.open(QIODevice::ReadOnly))
		return QString();

	while (!f.atEnd())
	{
		const QString line = QString::fromUtf8(f.readLine()).trimmed();
		if (line.isEmpty())
			continue;
		if (line.startsWith('#'))
			return line.mid(1).trimmed();
		break;
	}
	return QString();
}

StelSkyCultureMgr::StelSkyCultureMgr()
{
	QSet<QString> cultureDirNames = StelFileMgr::listContents("skycultures",StelFileMgr::Directory);
	
	foreach (const QString& dir, cultureDirNames)
	{
		QString pdFile = StelFileMgr::findFile("skycultures/" + dir + "/info.ini");
		if (!pdFile.isEmpty())
		{
			QSettings pd(pdFile, StelIniFormat);
			dirToNameEnglish[dir].englishName = pd.value("info/name").toString();
			dirToNameEnglish[dir].author = pd.value("info/author").toString();
			continue;
		}

		// PC 26.x format: index.json + description.md
		const QString indexFile = StelFileMgr::findFile("skycultures/" + dir + "/index.json");
		if (indexFile.isEmpty())
		{
			qWarning() << "WARNING: no info.ini or index.json found in skyculture dir" << QDir::toNativeSeparators(dir);
			continue;
		}

		QFile f(indexFile);
		if (!f.open(QIODevice::ReadOnly))
		{
			qWarning() << "WARNING: unable to open index.json in skyculture dir" << QDir::toNativeSeparators(dir);
			continue;
		}
		QJsonParseError parseError;
		const QJsonDocument doc = QJsonDocument::fromJson(f.readAll(), &parseError);
		f.close();
		if (parseError.error != QJsonParseError::NoError || !doc.isObject())
		{
			qWarning() << "WARNING: invalid index.json in skyculture dir" << QDir::toNativeSeparators(dir) << parseError.errorString();
			continue;
		}

		const QJsonObject obj = doc.object();
		QString name = englishNameFromDescription(dir);
		if (name.isEmpty())
			name = obj.value("id").toString();
		if (name.isEmpty())
			name = dir;
		dirToNameEnglish[dir].englishName = name;
		dirToNameEnglish[dir].author = obj.value("author").toString();
	}
}


StelSkyCultureMgr::~StelSkyCultureMgr()
{
}


//! Init itself from a config file.
void StelSkyCultureMgr::init()
{
	defaultSkyCultureID = StelApp::getInstance().getSettings()->value("localization/sky_culture", "western").toString();
	setCurrentSkyCultureID(defaultSkyCultureID);
}

//! Set the current sky culture from the passed directory
bool StelSkyCultureMgr::setCurrentSkyCultureID(const QString& cultureDir)
{
	// make sure culture definition exists before attempting or will die
	if (directoryToSkyCultureEnglish(cultureDir) == "")
	{
		qWarning() << "Invalid sky culture directory: " << QDir::toNativeSeparators(cultureDir);
		return false;
	}
	currentSkyCultureDir = cultureDir;
	currentSkyCulture = dirToNameEnglish[cultureDir];
	StelApp::getInstance().updateSkyCulture();
	return true;
}

// Set the default sky culture from the ID.
bool StelSkyCultureMgr::setDefaultSkyCultureID(const QString& id)
{
	// make sure culture definition exists before attempting or will die
	if (directoryToSkyCultureEnglish(id) == "")
	{
		qWarning() << "Invalid sky culture ID: " << id;
		return false;
	}
	defaultSkyCultureID = id;
	QSettings* conf = StelApp::getInstance().getSettings();
	Q_ASSERT(conf);
	conf->setValue("localization/sky_culture", id);
	return true;
}
	
QString StelSkyCultureMgr::getCurrentSkyCultureNameI18() const {return q_(currentSkyCulture.englishName);}

QString StelSkyCultureMgr::getCurrentSkyCultureEnglishName() const {return currentSkyCulture.englishName;}

//! returns newline delimited list of human readable culture names in english
QString StelSkyCultureMgr::getSkyCultureListEnglish(void)
{
	QString cultures;
	QMapIterator<QString, StelSkyCulture> i(dirToNameEnglish);
	while(i.hasNext())
	{
		i.next();
		cultures += QString("%1\n").arg(i.value().englishName);
	}
	return cultures;
}

//! returns newline delimited list of human readable culture names translated to current locale
QStringList StelSkyCultureMgr::getSkyCultureListI18(void)
{
	QStringList cultures;
	QMapIterator<QString, StelSkyCulture> i(dirToNameEnglish);
	while (i.hasNext())
	{
		i.next();
		cultures += q_(i.value().englishName);
	}
	return cultures;
}

QStringList StelSkyCultureMgr::getSkyCultureListIDs(void)
{
	return dirToNameEnglish.keys();
}

QString StelSkyCultureMgr::directoryToSkyCultureEnglish(const QString& directory)
{
	return dirToNameEnglish[directory].englishName;
}

QString StelSkyCultureMgr::directoryToSkyCultureI18(const QString& directory) const
{
	QString culture = dirToNameEnglish[directory].englishName;
	if (culture=="")
	{
		qWarning() << "WARNING: StelSkyCultureMgr::directoryToSkyCultureI18(\""
			   << QDir::toNativeSeparators(directory) << "\"): could not find directory";
		return "";
	}
	return q_(culture);
}

QString StelSkyCultureMgr::skyCultureI18ToDirectory(const QString& cultureName) const
{
	QMapIterator<QString, StelSkyCulture> i(dirToNameEnglish);
	while (i.hasNext())
	{
		i.next();
		if (q_(i.value().englishName) == cultureName)
			return i.key();
	}
	return "";
}
