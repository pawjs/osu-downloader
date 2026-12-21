#include "sources.h"

#include <QFile>
#include <QFileInfo>
#include <QRegularExpression>
#include <QStringDecoder>

#include <stdexcept>

namespace osu {
namespace {

QString canonicalId(const QString &digits)
{
    QString result;
    for (const auto digit : digits.toUcs4()) {
        const int value = QChar::digitValue(digit);
        if (value != 0 || !result.isEmpty()) {
            result += QChar(u'0' + value);
        }
    }
    return result.isEmpty() ? QStringLiteral("0") : result;
}

}

QStringList parseBeatmapIds(const QString &text, bool skipComments)
{
    constexpr auto unicode = QRegularExpression::UseUnicodePropertiesOption;
    static const QRegularExpression lines(QStringLiteral(R"([\r\n\v\f\x{001C}-\x{001E}\x{0085}\x{2028}\x{2029}]+)"));
    static const QRegularExpression setLink(QStringLiteral(R"(beatmapsets/(\d+))"), unicode);
    static const QRegularExpression oldLink(QStringLiteral(R"(/b/(\d+))"), unicode);
    static const QRegularExpression number(QStringLiteral(R"(^(\d+)$)"), unicode);

    QStringList ids;
    for (const QString &raw : text.split(lines, Qt::SkipEmptyParts)) {
        const QString line = raw.trimmed();
        if (skipComments && line.startsWith(u'#')) {
            continue;
        }
        for (const auto *pattern : {&setLink, &oldLink, &number}) {
            const auto match = pattern->match(line);
            if (match.hasMatch()) {
                ids.append(canonicalId(match.captured(1)));
                break;
            }
        }
    }
    ids.removeDuplicates();
    return ids;
}

QStringList readBeatmapIds(const QString &path)
{
    if (!QFileInfo(path).isFile()) {
        return {};
    }
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        throw std::runtime_error(file.errorString().toStdString());
    }
    const QByteArray bytes = file.readAll();
    if (file.error() != QFileDevice::NoError) {
        throw std::runtime_error(file.errorString().toStdString());
    }
    QStringDecoder decoder(QStringDecoder::Utf8, QStringConverter::Flag::ConvertInvalidToNull);
    QString text = decoder.decode(bytes);
    text.remove(QChar::Null);
    return parseBeatmapIds(text, true);
}

std::optional<QStringList> parseCollectionIds(const QString &text)
{
    static const QRegularExpression separators(QStringLiteral(R"([,;\s]+)"),
                                              QRegularExpression::UseUnicodePropertiesOption);
    static const QRegularExpression digits(QStringLiteral(R"(^[0-9]+$)"));
    const QString trimmed = text.trimmed();
    QStringList ids;
    if (!trimmed.isEmpty()) {
        for (const QString &part : trimmed.split(separators)) {
            if (!digits.match(part).hasMatch()) {
                return std::nullopt;
            }
            const auto id = canonicalId(part);
            if (id == QStringLiteral("0")) {
                return std::nullopt;
            }
            ids.append(id);
        }
    }
    ids.removeDuplicates();
    return ids;
}

QString collectionFolderName(QString name, const QString &id)
{
    static const QRegularExpression invalid(QStringLiteral(R"osu([<>:"/\\|?*\x{0000}-\x{001F}])osu"));
    static const QRegularExpression trailing(QStringLiteral(R"([. ]+$)"));
    static const QRegularExpression reserved(QStringLiteral(R"(^(CON|PRN|AUX|NUL|COM[1-9¹²³]|LPT[1-9¹²³])(?:\.|$))"),
                                            QRegularExpression::CaseInsensitiveOption);
    name.replace(invalid, QStringLiteral("_"));
    name = name.trimmed().remove(trailing);
    const auto characters = name.toStdU32String();
    if (characters.size() > 150) {
        name = QString::fromUcs4(characters.data(), 150).remove(trailing);
    }
    if (name.isEmpty()) {
        name = QStringLiteral("Collection");
    }
    if (reserved.match(name).hasMatch()) {
        name.prepend(u'_');
    }
    return QStringLiteral("%1 [%2]").arg(name, id);
}

}
