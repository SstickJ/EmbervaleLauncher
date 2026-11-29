// SPDX-License-Identifier: GPL-3.0-only
/*
 *  Prism Launcher - Minecraft Launcher
 *  Copyright (c) 2022 Jamie Mansfield <jmansfield@cadixdev.org>
 *  Copyright (C) 2022 Sefa Eyeoglu <contact@scrumplex.net>
 *
 *  This program is free software: you can redistribute it and/or modify
 *  it under the terms of the GNU General Public License as published by
 *  the Free Software Foundation, version 3.
 *
 *  This program is distributed in the hope that it will be useful,
 *  but WITHOUT ANY WARRANTY; without even the implied warranty of
 *  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 *  GNU General Public License for more details.
 *
 *  You should have received a copy of the GNU General Public License
 *  along with this program.  If not, see <https://www.gnu.org/licenses/>.
 *
 * This file incorporates work covered by the following copyright and
 * permission notice:
 *
 *      Copyright 2013-2021 MultiMC Contributors
 *
 *      Licensed under the Apache License, Version 2.0 (the "License");
 *      you may not use this file except in compliance with the License.
 *      You may obtain a copy of the License at
 *
 *          http://www.apache.org/licenses/LICENSE-2.0
 *
 *      Unless required by applicable law or agreed to in writing, software
 *      distributed under the License is distributed on an "AS IS" BASIS,
 *      WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 *      See the License for the specific language governing permissions and
 *      limitations under the License.
 */

#include "ImportPage.h"

#include "ui_ImportPage.h"

#include <QDragEnterEvent>
#include <QDropEvent>
#include <QFileDialog>
#include <QMimeData>
#include <QMimeDatabase>
#include <QPointer>
#include <QTimer>
#include <QUrlQuery>
#include <QValidator>
#include <utility>

#include "ui/dialogs/NewInstanceDialog.h"

#include "modplatform/flame/FlameAPI.h"

#include "Json.h"

#include "InstanceImportTask.h"

namespace {
bool isArchiveDrop(const QMimeData* data)
{
    const auto urls = data->urls();
    if (urls.size() != 1 || !urls.first().isLocalFile()) {
        return false;
    }
    const auto suffix = QFileInfo(urls.first().toLocalFile()).suffix().toLower();
    return suffix == "zip" || suffix == "mrpack";
}
}

class UrlValidator : public QValidator {
   public:
    using QValidator::QValidator;

    State validate(QString& in, [[maybe_unused]] int& pos) const override
    {
        const auto input = in.trimmed();
        const QUrl url(input);
        if (url.isValid() && !url.isRelative() && !url.isEmpty()) {
            return Acceptable;
        } else if (QFile::exists(input)) {
            return Acceptable;
        } else {
            return Intermediate;
        }
    }
};

ImportPage::ImportPage(NewInstanceDialog* dialog, QWidget* parent) : QWidget(parent), ui(new Ui::ImportPage), dialog(dialog)
{
    ui->setupUi(this);
    ui->archiveIcon->setPixmap(QIcon::fromTheme("viewfolder").pixmap(36, 36));
    setStyleSheet(R"(
        QFrame#importDropPanel {
            background: palette(alternate-base);
            border: 1px dashed palette(mid);
            border-radius: 12px;
        }
        QFrame#importDropPanel QLabel { background: transparent; }
        QLabel#archiveTitle { font-size: 18px; font-weight: 700; }
        QLabel#archiveFormats, QLabel#supportedLaunchers, QLabel#sourceStatus { color: palette(placeholder-text); }
        QLineEdit#modpackEdit { min-height: 30px; }
    )");
    ui->modpackEdit->setValidator(new UrlValidator(ui->modpackEdit));
    connect(ui->modpackEdit, &QLineEdit::textChanged, this, &ImportPage::updateState);
}

ImportPage::~ImportPage()
{
    cancelLookup();
    delete ui;
}

bool ImportPage::shouldDisplay() const
{
    return true;
}

void ImportPage::retranslate()
{
    ui->retranslateUi(this);
}

void ImportPage::openedImpl()
{
    updateState();
}

void ImportPage::closedImpl()
{
    cancelLookup();
}

void ImportPage::dragEnterEvent(QDragEnterEvent* event)
{
    if (isArchiveDrop(event->mimeData())) {
        event->acceptProposedAction();
    }
}

void ImportPage::dropEvent(QDropEvent* event)
{
    if (isArchiveDrop(event->mimeData())) {
        setUrl(event->mimeData()->urls().first().toLocalFile());
        event->acceptProposedAction();
    }
}

void ImportPage::updateState()
{
    if (!isOpened) {
        return;
    }

    cancelLookup();
    dialog->setSuggestedPack();
    const QString input = ui->modpackEdit->text().trimmed();
    if (input.isEmpty()) {
        ui->sourceStatus->clear();
        return;
    }
    if (!ui->modpackEdit->hasAcceptableInput()) {
        ui->sourceStatus->setText(tr("Choose an existing archive or enter a complete download URL."));
        return;
    }

    const QFileInfo candidate(input);
    auto url = candidate.exists() ? QUrl::fromLocalFile(candidate.absoluteFilePath()) : QUrl::fromUserInput(input);
    if (url.isLocalFile()) {
        const QFileInfo file(url.toLocalFile());
        const bool isZip = QMimeDatabase().mimeTypeForUrl(url).suffixes().contains("zip");
        const bool isModrinthPack = file.suffix().compare("mrpack", Qt::CaseInsensitive) == 0;
        if (!file.isFile() || (!isZip && !isModrinthPack)) {
            ui->sourceStatus->setText(tr("Choose an existing ZIP or Modrinth pack file."));
            return;
        }
        dialog->setSuggestedPack(file.completeBaseName(), new InstanceImportTask(url, false, this, m_extra_info));
        ui->sourceStatus->setText(tr("Ready to import %1").arg(file.fileName()));
    } else if (url.scheme() == "curseforge") {
        resolveCurseForgeLink(url);
        return;
    } else {
        if (url.scheme() != "http" && url.scheme() != "https") {
            ui->sourceStatus->setText(tr("Use an HTTP or HTTPS download link."));
            return;
        }
        if (input.endsWith("?client=y")) {
            url.setQuery(QString());
            url.setPath(url.path() + "/file");
        }
        const QString name = QFileInfo(url.fileName()).completeBaseName();
        dialog->setSuggestedPack(name.isEmpty() ? tr("Imported instance") : name,
                                 new InstanceImportTask(url, false, this, m_extra_info));
        ui->sourceStatus->setText(tr("The archive will download when you import it."));
    }
    dialog->setSuggestedIcon("default");
}

void ImportPage::resolveCurseForgeLink(const QUrl& url)
{
    const QUrlQuery query(url);
    const QString addonId = query.queryItemValue("addonId");
    const QString fileId = query.queryItemValue("fileId");
    bool addonValid = false;
    bool fileValid = false;
    const auto addonNumber = addonId.toUInt(&addonValid);
    const auto fileNumber = fileId.toUInt(&fileValid);
    if (!addonValid || !fileValid || addonNumber == 0 || fileNumber == 0) {
        ui->sourceStatus->setText(tr("This CurseForge link is missing a valid project or file ID."));
        return;
    }

    ui->sourceStatus->setText(tr("Looking up this CurseForge pack…"));
    auto [job, payload] = FlameAPI::getFile(addonId, fileId);
    m_lookup = std::move(job);
    connect(m_lookup.get(), &Task::failed, this, [this](const QString& reason) {
        ui->sourceStatus->setText(tr("Could not find the CurseForge pack. %1").arg(reason));
    });
    connect(m_lookup.get(), &Task::succeeded, this, [this, payload, addonId, fileId] {
        const auto doc = Json::requireDocument(*payload);
        if (!doc) {
            ui->sourceStatus->setText(tr("CurseForge returned an unreadable response."));
            return;
        }
        const auto data = doc->object()["data"].toObject();
        const QString fileName = data["fileName"].toString();
        if (!fileName.endsWith(".zip", Qt::CaseInsensitive)) {
            ui->sourceStatus->setText(tr("This CurseForge link does not point to a modpack archive."));
            return;
        }
        const QUrl download(data["downloadUrl"].toString());
        if (!download.isValid() || download.host().isEmpty() || (download.scheme() != "https" && download.scheme() != "http")) {
            ui->sourceStatus->setText(tr("CurseForge does not offer this pack to third-party launchers. Download its ZIP and import it."));
            return;
        }
        auto info = m_extra_info;
        info.insert("pack_id", addonId);
        info.insert("pack_version_id", fileId);
        QString name = data["displayName"].toString();
        if (name.isEmpty()) {
            name = QFileInfo(fileName).completeBaseName();
        }
        dialog->setSuggestedPack(name, new InstanceImportTask(download, false, this, std::move(info)));
        dialog->setSuggestedIcon("default");
        ui->sourceStatus->setText(tr("Ready to import %1").arg(name));
    });
    const QPointer<Task> pending = m_lookup.get();
    QTimer::singleShot(300, this, [this, pending] {
        if (pending && m_lookup.get() == pending.data()) {
            pending->start();
        }
    });
}

void ImportPage::cancelLookup()
{
    auto prior = std::exchange(m_lookup, Task::Ptr{});
    if (prior) {
        disconnect(prior.get(), nullptr, this, nullptr);
        if (prior->isRunning()) {
            prior->abort();
        }
    }
}

void ImportPage::setUrl(const QString& url)
{
    ui->modpackEdit->setText(url);
    updateState();
}

void ImportPage::setExtraInfo(const QMap<QString, QString>& extra_info)
{
    m_extra_info = extra_info;
    updateState();
}

void ImportPage::on_modpackBtn_clicked()
{
    const QMimeType zip = QMimeDatabase().mimeTypeForName("application/zip");
    auto filter = tr("Supported files") + QString(" (%1 *.mrpack)").arg(zip.globPatterns().join(" "));
    filter += ";;" + zip.filterString();
    //: Option for filtering for *.mrpack files when importing
    filter += ";;" + tr("Modrinth pack") + " (*.mrpack)";
    const QUrl url = QFileDialog::getOpenFileUrl(this, tr("Choose modpack"), modpackUrl(), filter);
    if (url.isValid()) {
        if (url.isLocalFile()) {
            ui->modpackEdit->setText(url.toLocalFile());
        } else {
            ui->modpackEdit->setText(url.toString());
        }
    }
}

QUrl ImportPage::modpackUrl() const
{
    const QUrl url(ui->modpackEdit->text());
    if (url.isValid() && !url.isRelative() && !url.host().isEmpty()) {
        return url;
    } else {
        return QUrl::fromLocalFile(ui->modpackEdit->text());
    }
}
