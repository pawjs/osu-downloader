#pragma once

#include <QColor>
#include <QHash>
#include <QJsonObject>

namespace osu {

using Palette = QHash<QString, QString>;

Palette presetPalette(const QString &name);
bool isDark(const QString &hex);

class Settings {
public:
    Settings();
    void save() const;
    QString string(const QString &key, const QString &fallback = {}) const;
    void set(const QString &key, const QJsonValue &value);
    QString outputDirectory() const;
    void setOutputDirectory(const QString &path);
    bool openFolder() const;
    bool createCollectionCopy() const;
    double dim() const;
    double blur() const;
    QString theme() const;
    Palette palette() const;
    void setTheme(const QString &theme);
    void setColor(const QString &key, const QColor &color);
    void resetColors();

private:
    static QJsonObject customColors(const Palette &palette);
    static QJsonObject readFile(const QString &path);
    QJsonObject values_;
    QString path_;
    QString sourcePath_;
};

}
