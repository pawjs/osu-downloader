#include "settings.h"

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonDocument>
#include <QRegularExpression>
#include <QSaveFile>

#include <algorithm>

namespace osu {
namespace {

using namespace Qt::StringLiterals;

QString blend(const QString &first, const QString &second, double fraction)
{
    const QColor a(first);
    const QColor b(second);
    const auto mix = [fraction](int x, int y) { return int(x + (y - x) * fraction); };
    return QColor(mix(a.red(), b.red()), mix(a.green(), b.green()), mix(a.blue(), b.blue()))
        .name().toUpper();
}

}

bool isDark(const QString &hex)
{
    const QColor color(hex);
    return .299 * color.red() + .587 * color.green() + .114 * color.blue() < 128;
}

Settings::Settings()
    : path_(QDir(QCoreApplication::applicationDirPath()).filePath(u"settings.json"_s)),
      sourcePath_(QFileInfo::exists(path_) ? path_ : QDir::current().filePath(u"settings.json"_s))
{
    values_ = readFile(sourcePath_);
    const auto mode = theme();
    if (mode != u"light"_s && mode != u"dark"_s && mode != u"custom"_s) {
        set(u"theme"_s, u"light"_s);
    } else {
        set(u"theme"_s, mode);
    }

    static const QRegularExpression hex(u"^#[0-9A-Fa-f]{6}$"_s);
    auto colors = presetPalette(u"light"_s);
    const auto stored = values_.value(u"custom_colors"_s).toObject();
    for (auto it = colors.begin(); it != colors.end(); ++it) {
        const auto candidate = stored.value(it.key()).toString();
        if (hex.match(candidate).hasMatch()) {
            it.value() = candidate;
        }
    }
    set(u"custom_colors"_s, customColors(colors));
    set(u"bg_image"_s, string(u"bg_image"_s));
    set(u"bg_dim"_s, dim());
    set(u"bg_blur"_s, blur());
}

QJsonObject Settings::readFile(const QString &path)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        return {};
    }
    return QJsonDocument::fromJson(file.readAll()).object();
}

void Settings::save() const
{
    QSaveFile file(path_);
    if (file.open(QIODevice::WriteOnly)) {
        const auto bytes = QJsonDocument(values_).toJson();
        if (file.write(bytes) == bytes.size()) {
            file.commit();
        }
    }
}

QString Settings::string(const QString &key, const QString &fallback) const
{
    return values_.value(key).toString(fallback);
}

void Settings::set(const QString &key, const QJsonValue &value)
{
    values_.insert(key, value);
}

QString Settings::outputDirectory() const
{
    const auto stored = values_.value(u"output_dir"_s);
    if (!stored.isString()) {
        return QDir::toNativeSeparators(QDir(QFileInfo(path_).absolutePath()).filePath(u"downloads"_s));
    }
    const auto dir = stored.toString();
    if (dir.trimmed().isEmpty()) {
        return dir;
    }
    return QDir::toNativeSeparators(QFileInfo(sourcePath_).absoluteDir().absoluteFilePath(dir));
}

void Settings::setOutputDirectory(const QString &path)
{
    if (path != outputDirectory() || sourcePath_ != path_) {
        set(u"output_dir"_s, path);
    }
}

bool Settings::openFolder() const
{
    return values_.value(u"open_folder"_s).toBool();
}

bool Settings::createCollectionCopy() const
{
    return values_.value(u"create_collection_copy"_s).toBool();
}

double Settings::dim() const
{
    const auto value = values_.value(u"bg_dim"_s);
    return std::clamp(value.isBool() ? double(value.toBool()) : value.toDouble(.35), 0.0, .9);
}

double Settings::blur() const
{
    return std::clamp(values_.value(u"bg_blur"_s).toDouble(), 0.0, 30.0);
}

QString Settings::theme() const
{
    return string(u"theme"_s, u"light"_s);
}

Palette Settings::palette() const
{
    if (theme() != u"custom"_s) {
        return presetPalette(theme());
    }
    auto result = presetPalette(u"light"_s);
    const auto custom = values_.value(u"custom_colors"_s).toObject();
    for (auto it = result.begin(); it != result.end(); ++it) {
        it.value() = custom.value(it.key()).toString(it.value());
    }
    result[u"accent_soft_hover"_s] = blend(result[u"accent_soft"_s], result[u"accent"_s], .25);
    result[u"disabled_bg"_s] = blend(result[u"card"_s], result[u"border"_s], .5);
    result[u"disabled_fg"_s] = result[u"muted"_s];
    result[u"log_fg"_s] = isDark(result[u"log_bg"_s]) ? u"#E6E6EE"_s : u"#222222"_s;
    return result;
}

QJsonObject Settings::customColors(const Palette &palette)
{
    QJsonObject object;
    for (auto it = palette.constBegin(); it != palette.constEnd(); ++it) {
        object.insert(it.key(), it.value());
    }
    return object;
}

void Settings::setTheme(const QString &mode)
{
    if (mode == u"custom"_s && theme() != mode) {
        set(u"custom_colors"_s, customColors(presetPalette(theme())));
    }
    set(u"theme"_s, mode);
}

void Settings::setColor(const QString &key, const QColor &color)
{
    setTheme(u"custom"_s);
    auto custom = values_.value(u"custom_colors"_s).toObject();
    custom.insert(key, color.name().toUpper());
    set(u"custom_colors"_s, custom);
}

void Settings::resetColors()
{
    const auto mode = isDark(palette().value(u"bg"_s)) ? u"dark"_s : u"light"_s;
    set(u"custom_colors"_s, customColors(presetPalette(mode)));
    setTheme(mode);
}

}
