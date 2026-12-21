#pragma once

#include <QStringList>

#include <optional>

namespace osu {

QStringList parseBeatmapIds(const QString &text, bool skipComments = false);
QStringList readBeatmapIds(const QString &path);
std::optional<QStringList> parseCollectionIds(const QString &text);
QString collectionFolderName(QString name, const QString &id);

}
