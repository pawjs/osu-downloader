#include "messages.h"

#include <QLocale>

#ifdef Q_OS_WIN
#include <qt_windows.h>
#endif

#include <array>

namespace osu {
namespace {

using namespace Qt::StringLiterals;

constexpr std::array english{
    u"1 · Sources",
    u"Links file (.txt):",
    u"Browse",
    u"osu!collector IDs:",
    u"Paste URLs:",
    u"2 · Destination",
    u"Save .osz to folder:",
    u"3 · Network (VPN / proxy)",
    u"Proxy (optional):",
    u"e.g. http://127.0.0.1:7890 or socks5://127.0.0.1:1080",
    u"Mirror priority:",
    u"(direct = osu.direct)",
    u"▶  Start download",
    u"■  Stop",
    u"Pause",
    u"Resume",
    u"Open folder after download",
    u"Log",
    u"Log",
    u"Appearance",
    u"Appearance",
    u"Clear",
    u"Downloading...",
    u"Stopping after the current file...",
    u"done",
    u"Finished",
    u"Select links file",
    u"Select folder for .osz files",
    u"Select background image",
    u"Choose an output folder first.",
    u"Nothing to download.\nAdd a txt file, paste URLs, or enter a collector ID.",
    u"OK",
    u"Error",
    u"Theme",
    u"Light",
    u"Dark",
    u"Custom",
    u"Colors",
    u"Accent",
    u"Accent hover / titles",
    u"Soft button fill",
    u"Background",
    u"Cards",
    u"Input fields",
    u"Borders",
    u"Text",
    u"Muted text",
    u"Log background",
    u"Slider track",
    u"Slider thumb",
    u"Custom background",
    u"Select file",
    u"Remove image",
    u"No image selected",
    u"Dimming:",
    u"Blur:",
    u"Could not load image",
    u"Close",
    u"Reset colors",
    u"Invalid collection ID",
    u"Retry errors",
    u"Could not save the pending download queue.",
    u"Create a copy",
};

constexpr std::array russian{
    u"1 · Источники",
    u"Файл со ссылками (.txt):",
    u"Обзор",
    u"ID коллекций:",
    u"Вставить ссылки:",
    u"2 · Папка сохранения",
    u"Папка для .osz:",
    u"3 · Сеть (VPN / прокси)",
    u"Прокси (необязательно):",
    u"например http://127.0.0.1:7890 или socks5://127.0.0.1:1080",
    u"Приоритет зеркала:",
    u"(direct = osu.direct)",
    u"▶  Начать загрузку",
    u"■  Остановить",
    u"Пауза",
    u"Продолжить",
    u"Автооткрытие папки",
    u"Логи",
    u"Логи",
    u"Оформление",
    u"Оформление",
    u"Очистить",
    u"Загрузка...",
    u"Остановка после текущего файла...",
    u"готово",
    u"Завершено",
    u"Выберите файл со ссылками",
    u"Выберите папку для .osz",
    u"Выберите изображение для фона",
    u"Сначала выберите папку для сохранения.",
    u"Нечего скачивать.\nДобавьте txt-файл, вставьте ссылки или введите ID коллекции.",
    u"ОК",
    u"Ошибка",
    u"Тема",
    u"Светлая",
    u"Тёмная",
    u"Своя",
    u"Цвета",
    u"Акцент",
    u"Акцент (наведение / заголовки)",
    u"Фон доп. кнопок",
    u"Фон окна",
    u"Карточки",
    u"Поля ввода",
    u"Рамки",
    u"Текст",
    u"Вторичный текст",
    u"Фон логов",
    u"фон слайдеров",
    u"ползунок слайдеров",
    u"Кастомный фон",
    u"Выбрать файл",
    u"Убрать картинку",
    u"Изображение не выбрано",
    u"Затемнение:",
    u"Блюр:",
    u"Не удалось загрузить картинку",
    u"Закрыть",
    u"Сбросить цвета",
    u"Некорректный ID коллекции",
    u"Повторить ошибки",
    u"Не удалось сохранить оставшуюся очередь загрузок.",
    u"Создавать копию",
};

}

bool russianUi()
{
#ifdef Q_OS_WIN
    return PRIMARYLANGID(GetUserDefaultUILanguage()) == LANG_RUSSIAN;
#else
    return QLocale::system().language() == QLocale::Russian;
#endif
}

QString label(Text key)
{
    const auto index = static_cast<std::size_t>(key);
    return QString::fromUtf16((russianUi() ? russian : english)[index]);
}

QString finishedStatus(int ok, int errors, bool russian, int skipped, bool stopped)
{
    const auto suffix = skipped ? u" · SKIP: %1"_s.arg(skipped) : QString{};
    if (!russian) {
        const auto word = errors == 1 ? u"error"_s : u"errors"_s;
        const auto title = stopped ? u"Stopped"_s : u"Finished"_s;
        return u"%1: %2 OK · %3 %4"_s.arg(title).arg(ok).arg(errors).arg(word) + suffix;
    }
    const int units = errors % 10;
    const int tens = errors % 100;
    QString word = u"ошибок"_s;
    if (tens < 11 || tens > 14) {
        if (units == 1) {
            word = u"ошибка"_s;
        } else if (units >= 2 && units <= 4) {
            word = u"ошибки"_s;
        }
    }
    const auto title = stopped ? u"Остановлено"_s : u"Завершено"_s;
    return u"%1: %2 OK · %3 %4"_s.arg(title).arg(ok).arg(errors).arg(word) + suffix;
}

}
