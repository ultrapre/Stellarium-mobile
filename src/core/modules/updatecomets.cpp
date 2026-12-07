#include "updatecomets.h"

#include "StelApp.hpp"
#include "StelModuleMgr.hpp"
#include "StelProgressController.hpp"
#include "StelUtils.hpp"
#include "SolarSystem.hpp"
#include "SolarSystemEditor.hpp"

#include <cmath>

UpdateComets::UpdateComets()
    :importType(ImportType())
    , downloadReply(Q_NULLPTR)
    , queryReply(Q_NULLPTR)
    , downloadProgressBar(Q_NULLPTR)
    , queryProgressBar(Q_NULLPTR)
    , downloadIndex(-1)
{
    // SolarSystemEditor is a plugin which is not loaded at startup, so create a
    // private instance. init() is required to clone ssystem_minor.ini into the
    // user data directory before anything can be appended to it.
    ssoManager = new SolarSystemEditor();
    ssoManager->init();
    networkManager = new QNetworkAccessManager(this);
    candidateObjectsModel = new QStandardItemModel(this);
    connect(networkManager, &QNetworkAccessManager::finished,
            this, &UpdateComets::downloadComplete);
}

UpdateComets::~UpdateComets()
{
    delete ssoManager;
    ssoManager = Q_NULLPTR;
}

void UpdateComets::startDownload(QString urlString)
{
//    QString urlString = "http://astro.vanbuitenen.nl/cometelements?format=mpc&mag=obs";
    if (downloadReply)
    {
        //There's already an operation in progress?
        //TODO
        return;
    }

    QUrl url(urlString);
    if (!url.isValid() || url.isRelative() || !url.scheme().startsWith("http", Qt::CaseInsensitive))
    {
        qWarning() << "Invalid URL:" << urlString;
        return;
    }

    //TODO: Interface changes!

    downloadProgressBar = StelApp::getInstance().addProgressBar();
    downloadProgressBar->setValue(0);
    downloadProgressBar->setRange(0, 0);

    //TODO: Better handling of the interface
    //dialog->setVisible(false);
//        enableInterface(false);
//        ui->pushButtonAbortDownload->setVisible(true);

    QNetworkRequest request;
    request.setUrl(QUrl(url));
    request.setRawHeader("User-Agent", StelUtils::getUserAgentString().toUtf8());
    #if QT_VERSION >= 0x050600
    request.setAttribute(QNetworkRequest::FollowRedirectsAttribute, true);
    #endif
    downloadReply = networkManager->get(request);
    connect(downloadReply, &QNetworkReply::downloadProgress,
            this, &UpdateComets::updateDownloadProgress);
}

void UpdateComets::deleteDownloadProgressBar()
{
    if (downloadReply)
        disconnect(downloadReply, &QNetworkReply::downloadProgress,
                   this, &UpdateComets::updateDownloadProgress);

    if (downloadProgressBar)
    {
        StelApp::getInstance().removeProgressBar(downloadProgressBar);
        downloadProgressBar = Q_NULLPTR;
    }
}

void UpdateComets::updateDownloadProgress(qint64 bytesReceived, qint64 bytesTotal)
{
    if (downloadProgressBar == Q_NULLPTR)
        return;

    int currentValue = 0;
    int endValue = 0;

    if (bytesTotal > -1 && bytesReceived <= bytesTotal)
    {
        //Round to the greatest possible derived unit
        while (bytesTotal > 1024)
        {
            bytesReceived = std::floor(bytesReceived / 1024.);
            bytesTotal    = std::floor(bytesTotal / 1024.);
        }
        currentValue = bytesReceived;
        endValue = bytesTotal;
    }

    downloadProgressBar->setValue(currentValue);
    downloadProgressBar->setRange(0, endValue);
}

void UpdateComets::downloadComplete(QNetworkReply *reply)
{
    // Ignore replies that do not belong to the current download.
    if (reply != downloadReply || reply == Q_NULLPTR)
        return;

    deleteDownloadProgressBar();
//    ui->pushButtonAbortDownload->setVisible(false);

    /*
    qDebug() << "reply->isOpen():" << reply->isOpen()
        << "reply->isReadable():" << reply->isReadable()
        << "reply->isFinished():" << reply->isFinished();
    */

    if(reply->error() || reply->bytesAvailable()==0)
    {
        qWarning() << "Download error: While downloading"
                   << reply->url().toString()
                   << "the following error occured:"
                   << reply->errorString();
//		enableInterface(true);
        reply->deleteLater();
        downloadReply = Q_NULLPTR;
        tryNextDownload();
        return;
    }

    QList<SsoElements> objects;
    QTemporaryFile file;
    if (file.open())
    {
        file.write(reply->readAll());
        file.close();
        objects = readElementsFromFile(file.fileName());
    }
    else
    {
        qWarning() << "Unable to open a temporary file. Aborting operation.";
    }

    if (objects.isEmpty())
    {
        qWarning() << "No objects found in the file downloaded from"
                   << reply->url().toString();
    }
    else
    {
        //The request has been successful: add the URL to bookmarks?
//        if (ui->checkBoxAddBookmark->isChecked())
//        {
//            QString url = reply->url().toString();
//            QString title = ui->lineEditBookmarkTitle->text().trimmed();
//            //If no title has been entered, use the URL as a title
//            if (title.isEmpty())
//                title = url;
//            if (!bookmarks.value(importType).values().contains(url))
//            {
//                bookmarks[importType].insert(title, url);
//                populateBookmarksList();
//                saveBookmarks();
//            }
//        }
    }

    reply->deleteLater();
    downloadReply = Q_NULLPTR;

    if (objects.isEmpty())
    {
        tryNextDownload();
        return;
    }

    //The chain succeeded, so the next update starts from the first source.
    downloadIndex = -1;

    //Temporary, until the slot/socket mechanism is ready
    populateCandidateObjects(objects);
//    ui->stackedWidget->setCurrentIndex(1);
    //As this window is persistent, if the Solar System is changed
    //while there is a list, it should be reset.
//    connect(ssoManager, SIGNAL(solarSystemChanged()), this, SLOT(resetDialog()));

    addObjects();
}


//填充候选对象
void UpdateComets::populateCandidateObjects(QList<SsoElements> objects)
{
    candidatesForAddition.clear();

    //Get a list of the current objects
    //QHash<QString,QString> defaultSsoIdentifiers = ssoManager->getDefaultSsoIdentifiers();
    QHash<QString,QString> loadedSsoIdentifiers = ssoManager->listAllLoadedSsoIdentifiers();

    //Separating the objects into visual groups in the list
    //int newDefaultSsoIndex = 0;
    int newLoadedSsoIndex = 0;
    int newNovelSsoIndex = 0;
    int insertionIndex = 0;

    QStandardItemModel * model = candidateObjectsModel;
    model->clear();
    model->setColumnCount(1);

    for (auto object : objects)
    {
        QString name = object.value("name").toString();

        if (name.isEmpty())
            continue;

        QString group = object.value("section_name").toString();
        if (group.isEmpty())
            continue;

        //Prevent name conflicts between asteroids and moons
        if (loadedSsoIdentifiers.contains(name))
        {
            if (loadedSsoIdentifiers.value(name) != group)
            {
                name.append('*');
                object.insert("name", name);
            }
        }

        QStandardItem * item = new QStandardItem();
        item->setText(name);
        item->setFlags(Qt::ItemIsUserCheckable | Qt::ItemIsEnabled);
        item->setCheckState(Qt::Unchecked);

//      //重复
//		if (defaultSsoIdentifiers.contains(name))
//		{
//			//Duplicate of a default solar system object
//			QFont itemFont(item->font());
//			itemFont.setBold(true);
//			item->setFont(itemFont);

//			candidatesForUpdate.append(object);

//			insertionIndex = newDefaultSsoIndex;
//			newDefaultSsoIndex++;
//			newLoadedSsoIndex++;
//			newNovelSsoIndex++;
//		}
//		else
        if (loadedSsoIdentifiers.contains(name))
        {
            //Duplicate of another existing object
            QFont itemFont(item->font());
            itemFont.setItalic(true);
            item->setFont(itemFont);

            candidatesForUpdate.append(object);

            insertionIndex = newLoadedSsoIndex;
            newLoadedSsoIndex++;
            newNovelSsoIndex++;
        }
        else
        {
            candidatesForAddition.append(object);
            insertionIndex = newNovelSsoIndex;
            newNovelSsoIndex++;
        }

        model->insertRow(insertionIndex, item);

    }

    //Scroll to the first items
//    ui->listViewObjects->scrollToTop();
}


QList<SsoElements> UpdateComets::readElementsFromFile(QString filePath)
{
    Q_ASSERT(ssoManager);

    return ssoManager->readMpcOneLineCometElementsFromFile(filePath);

//    switch (type)
//    {
//        case MpcComets:
//            return ssoManager->readMpcOneLineCometElementsFromFile(filePath);
//        case MpcMinorPlanets:
//        default:
//            return ssoManager->readMpcOneLineMinorPlanetElementsFromFile(filePath);
//    }
}



void UpdateComets::addObjects()
{
//    disconnect(ssoManager, SIGNAL(solarSystemChanged()), this, SLOT(resetDialog()));

    QList<QString> checkedObjectsNames;

    //Extract the marked objects
    //TODO: Something smarter?
    for (int row = 0; row < candidateObjectsModel->rowCount(); row++)
    {
        QStandardItem * item = candidateObjectsModel->item(row);
//        if (item->checkState() == Qt::Checked)
//        {
            checkedObjectsNames.append(item->text());
//            if (row==0)
//                SearchDialog::extSearchText = item->text();
//        }
    }




    QList<SsoElements> approvedForAddition;
    for (int i = 0; i < candidatesForAddition.count(); i++)
    {
        QString name = candidatesForAddition.at(i).value("name").toString();
        if (checkedObjectsNames.contains(name))
            approvedForAddition.append(candidatesForAddition.at(i));
    }

//    bool overwrite = ui->radioButtonOverwrite->isChecked();
    bool overwrite = true;
    QList<SsoElements> approvedForUpdate;
    for (int j = 0; j < candidatesForUpdate.count(); j++)
    {
        QString name = candidatesForUpdate.at(j).value("name").toString();
        if (checkedObjectsNames.contains(name))
        {
            if (overwrite)
            {
                approvedForAddition.append(candidatesForUpdate.at(j));
            }
            else
            {
                approvedForUpdate.append(candidatesForUpdate.at(j));
            }
        }
    }

    //Write to file
    qDebug()<<"Write to file .approvedForAddition.length:"<<approvedForAddition.length();
    if (approvedForAddition.isEmpty() && approvedForUpdate.isEmpty())
    {
        qWarning() << "No comet elements to add or update.";
        return;
    }
    ssoManager->appendToSolarSystemConfigurationFile(approvedForAddition);

//    if (ui->radioButtonUpdate->isChecked())
//    {
        SolarSystemEditor::UpdateFlags flags(SolarSystemEditor::UpdateNameAndNumber | SolarSystemEditor::UpdateOrbitalElements);
//        if (!ui->checkBoxOnlyOrbitalElements->isChecked())
//        {
            flags |= SolarSystemEditor::UpdateType;
            flags |= SolarSystemEditor::UpdateMagnitudeParameters;
//        }

        ssoManager->updateSolarSystemConfigurationFile(approvedForUpdate, flags);
//    }

    //Refresh the Solar System
    GETSTELMODULE(SolarSystem)->reloadPlanets();

//    resetDialog();
//    emit objectsImported();
}

void UpdateComets::setDownloadUrls(const QStringList &urls)
{
    downloadUrls = urls;
}

void UpdateComets::startDownloads()
{
    if (downloadReply)
    {
        //There's already an operation in progress.
        return;
    }

    if (downloadUrls.isEmpty())
    {
        if (!downloadUrl.isEmpty())
        {
            downloadUrls << downloadUrl;
        }
        else
        {
            // Bundled MPC snapshot first (works offline), then the online
            // sources in decreasing order of reliability.
            downloadUrls << ":/comets.mpc"
                         << "https://www.minorplanetcenter.net/iau/MPCORB/CometEls.txt"
                         << "https://cobs.si/api/elements.api?format=mpc&mag=obs"
                         << "https://astro.vanbuitenen.nl/cometelements?format=mpc&mag=obs";
        }
    }

    downloadIndex = -1;
    tryNextDownload();
}

void UpdateComets::tryNextDownload()
{
    if (downloadReply)
        return;

    ++downloadIndex;
    if (downloadIndex >= downloadUrls.size())
    {
        qWarning() << "All comet sources failed";
        downloadIndex = -1;
        return;
    }

    const QString source = downloadUrls.at(downloadIndex);

    // Bundled snapshot from the Qt resource: parse it directly, without going
    // through the network.
    if (source.startsWith(":/") || source.startsWith("qrc:"))
    {
        QFile resource(source);
        if (resource.open(QIODevice::ReadOnly))
        {
            QTemporaryFile file;
            if (file.open())
            {
                file.write(resource.readAll());
                file.close();
                const QList<SsoElements> objects = readElementsFromFile(file.fileName());
                if (!objects.isEmpty())
                {
                    downloadIndex = -1;
                    populateCandidateObjects(objects);
                    addObjects();
                    return;
                }
            }
        }
        qWarning() << "Unable to load comet snapshot:" << source;
        tryNextDownload();
        return;
    }

    startDownload(source);
}

void UpdateComets::setDownloadUrl(QString url)
{
    downloadUrl = url;
    downloadUrls = QStringList() << url;
}
