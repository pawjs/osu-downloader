#pragma once
#include <windows.h>
#include <string>
#include <array>

// Language enum: 0 = English, 1 = Russian
enum class Language { EN = 0, RU = 1 };

// Detect system UI language
inline Language detect_system_language() {
    LANGID langid = GetUserDefaultUILanguage();
    // LANG_RUSSIAN = 0x19 (primary language ID is the low 10 bits)
    if ((langid & 0x3FF) == 0x19) {
        return Language::RU;
    }
    return Language::EN;
}

// Localization strings
struct Loc {
    // Define string storage with EN/RU variants
    static constexpr const wchar_t* str(Language lang, int id) {
        return (lang == Language::RU) ? ru_strings[id] : en_strings[id];
    }

    // String IDs (enum values for indexing)
    enum ID {
        // Sections
        SOURCES = 0,
        LINKS_FILE = 1,
        BROWSE = 2,
        COLLECTOR_ID = 3,
        QUICK_PASTE = 4,
        DESTINATION = 5,
        SAVE_TO = 6,
        NETWORK = 7,
        PROXY_LABEL = 8,
        PROXY_HINT = 9,
        MIRROR = 10,
        MIRROR_HINT = 11,

        // Actions
        START = 12,
        STOP = 13,
        PAUSE = 14,
        RESUME = 15,
        OPEN_FOLDER = 16,
        LOG_BTN = 17,
        SETTINGS_BTN = 18,
        CLEAR = 19,

        // Status
        DOWNLOADING = 20,
        STOPPING = 21,
        FINISHED = 22,
        PROGRESS_DONE = 23,

        // Dialogs
        SELECT_LINKS = 24,
        SELECT_FOLDER = 25,
        NO_FOLDER = 26,
        NOTHING = 27,
        ERROR_WORD = 28,

        // Settings - Theme
        THEME_SECTION = 29,
        THEME_LIGHT = 30,
        THEME_DARK = 31,
        THEME_CUSTOM = 32,

        // Settings - Colors Section
        COLORS_SECTION = 33,
        COLOR_ACCENT = 34,
        COLOR_ACCENT_DARK = 35,
        COLOR_ACCENT_SOFT = 36,
        COLOR_BG = 37,
        COLOR_CARD = 38,
        COLOR_INPUT = 39,
        COLOR_BORDER = 40,
        COLOR_TEXT = 41,
        COLOR_MUTED = 42,
        COLOR_OK = 43,
        COLOR_ERR = 44,
        COLOR_LOG_BG = 45,
        COLOR_SLIDER_TRACK = 46,
        COLOR_SLIDER_THUMB = 47,

        // Settings - Background
        BG_SECTION = 48,
        BG_CHOOSE = 49,
        BG_CLEAR = 50,
        BG_NONE = 51,
        BG_DIM = 52,
        BG_BLUR = 53,

        // Other UI
        OK_WORD = 54,
        CLOSE = 55,
        RESET = 56,
        LOG_TITLE = 57,
        SETTINGS_TITLE = 58,
        SELECT_BG = 59,

        MAX_STRINGS = 60
    };

    // English strings
    static constexpr std::array<const wchar_t*, MAX_STRINGS> en_strings = {{
        // Sections
        L"1 · Sources",                                              // SOURCES
        L"Links file (.txt):",                                       // LINKS_FILE
        L"Browse",                                                   // BROWSE
        L"osu!collector IDs:",                                       // COLLECTOR_ID
        L"Paste URLs:",                                              // QUICK_PASTE
        L"2 · Destination",                                          // DESTINATION
        L"Save .osz to folder:",                                     // SAVE_TO
        L"3 · Network (VPN / proxy)",                               // NETWORK
        L"Proxy (optional):",                                        // PROXY_LABEL
        L"e.g. http://127.0.0.1:7890 or socks5://127.0.0.1:1080", // PROXY_HINT
        L"Mirror priority:",                                         // MIRROR
        L"(direct = osu.direct)",                                   // MIRROR_HINT

        // Actions
        L"▶  Start download",                                        // START
        L"■  Stop",                                                  // STOP
        L"Pause",                                                    // PAUSE
        L"Resume",                                                   // RESUME
        L"Open folder after download",                              // OPEN_FOLDER
        L"Log",                                                      // LOG_BTN
        L"Appearance",                                               // SETTINGS_BTN
        L"Clear",                                                    // CLEAR

        // Status
        L"Downloading...",                                           // DOWNLOADING
        L"Stopping after the current file...",                      // STOPPING
        L"Finished",                                                 // FINISHED
        L"done",                                                     // PROGRESS_DONE

        // Dialogs
        L"Select links file",                                        // SELECT_LINKS
        L"Select folder for .osz files",                            // SELECT_FOLDER
        L"Choose an output folder first.",                          // NO_FOLDER
        L"Nothing to download.\nAdd a txt file, paste URLs, or enter a collector ID.", // NOTHING
        L"Error",                                                    // ERROR_WORD

        // Settings - Theme
        L"Theme",                                                    // THEME_SECTION
        L"Light",                                                    // THEME_LIGHT
        L"Dark",                                                     // THEME_DARK
        L"Custom",                                                   // THEME_CUSTOM

        // Settings - Colors
        L"Colors",                                                   // COLORS_SECTION
        L"Accent",                                                   // COLOR_ACCENT
        L"Accent hover / titles",                                    // COLOR_ACCENT_DARK
        L"Soft button fill",                                         // COLOR_ACCENT_SOFT
        L"Background",                                               // COLOR_BG
        L"Cards",                                                    // COLOR_CARD
        L"Input fields",                                             // COLOR_INPUT
        L"Borders",                                                  // COLOR_BORDER
        L"Text",                                                     // COLOR_TEXT
        L"Muted text",                                               // COLOR_MUTED
        L"Success icon",                                             // COLOR_OK
        L"Error icon",                                               // COLOR_ERR
        L"Log background",                                           // COLOR_LOG_BG
        L"Slider track",                                             // COLOR_SLIDER_TRACK
        L"Slider thumb",                                             // COLOR_SLIDER_THUMB

        // Settings - Background
        L"Custom background",                                        // BG_SECTION
        L"Select file",                                              // BG_CHOOSE
        L"Remove image",                                             // BG_CLEAR
        L"No image selected",                                        // BG_NONE
        L"Dimming:",                                                 // BG_DIM
        L"Blur:",                                                    // BG_BLUR

        // Other UI
        L"OK",                                                       // OK_WORD
        L"Close",                                                    // CLOSE
        L"Reset colors",                                             // RESET
        L"Log",                                                      // LOG_TITLE
        L"Appearance",                                               // SETTINGS_TITLE
        L"Select background image",                                  // SELECT_BG
    }};

    // Russian strings
    static constexpr std::array<const wchar_t*, MAX_STRINGS> ru_strings = {{
        // Sections
        L"1 · Источники",                                            // SOURCES
        L"Файл со ссылками (.txt):",                                // LINKS_FILE
        L"Обзор",                                                    // BROWSE
        L"ID коллекций:",                                            // COLLECTOR_ID
        L"Вставить ссылки:",                                         // QUICK_PASTE
        L"2 · Папка сохранения",                                     // DESTINATION
        L"Папка для .osz:",                                          // SAVE_TO
        L"3 · Сеть (VPN / прокси)",                                 // NETWORK
        L"Прокси (необязательно):",                                  // PROXY_LABEL
        L"например http://127.0.0.1:7890 или socks5://127.0.0.1:1080", // PROXY_HINT
        L"Приоритет зеркала:",                                       // MIRROR
        L"(direct = osu.direct)",                                   // MIRROR_HINT

        // Actions
        L"▶  Начать загрузку",                                       // START
        L"■  Остановить",                                            // STOP
        L"Пауза",                                                    // PAUSE
        L"Возобновить",                                              // RESUME
        L"Автооткрытие папки",                                       // OPEN_FOLDER
        L"Логи",                                                     // LOG_BTN
        L"Оформление",                                               // SETTINGS_BTN
        L"Очистить",                                                 // CLEAR

        // Status
        L"Загрузка...",                                              // DOWNLOADING
        L"Остановка после текущего файла...",                        // STOPPING
        L"Завершено",                                                // FINISHED
        L"готово",                                                   // PROGRESS_DONE

        // Dialogs
        L"Выберите файл со ссылками",                               // SELECT_LINKS
        L"Выберите папку для .osz",                                 // SELECT_FOLDER
        L"Сначала выберите папку для сохранения.",                 // NO_FOLDER
        L"Нечего скачивать.\nДобавьте txt-файл, вставьте ссылки или введите ID коллекции.", // NOTHING
        L"Ошибка",                                                   // ERROR_WORD

        // Settings - Theme
        L"Тема",                                                     // THEME_SECTION
        L"Светлая",                                                  // THEME_LIGHT
        L"Тёмная",                                                   // THEME_DARK
        L"Своя",                                                     // THEME_CUSTOM

        // Settings - Colors
        L"Цвета",                                                    // COLORS_SECTION
        L"Акцент",                                                   // COLOR_ACCENT
        L"Акцент (наведение / заголовки)",                          // COLOR_ACCENT_DARK
        L"Фон доп. кнопок",                                          // COLOR_ACCENT_SOFT
        L"Фон окна",                                                 // COLOR_BG
        L"Карточки",                                                 // COLOR_CARD
        L"Поля ввода",                                               // COLOR_INPUT
        L"Рамки",                                                    // COLOR_BORDER
        L"Текст",                                                    // COLOR_TEXT
        L"Вторичный текст",                                          // COLOR_MUTED
        L"Цвет галочки",                                             // COLOR_OK
        L"Цвет крестика",                                            // COLOR_ERR
        L"Фон логов",                                                // COLOR_LOG_BG
        L"фон слайдеров",                                            // COLOR_SLIDER_TRACK
        L"ползунок слайдеров",                                       // COLOR_SLIDER_THUMB

        // Settings - Background
        L"Кастомный фон",                                            // BG_SECTION
        L"Выбрать файл",                                             // BG_CHOOSE
        L"Убрать картинку",                                          // BG_CLEAR
        L"Изображение не выбрано",                                   // BG_NONE
        L"Затемнение:",                                              // BG_DIM
        L"Блюр:",                                                    // BG_BLUR

        // Other UI
        L"ОК",                                                       // OK_WORD
        L"Закрыть",                                                  // CLOSE
        L"Сбросить цвета",                                           // RESET
        L"Логи",                                                     // LOG_TITLE
        L"Оформление",                                               // SETTINGS_TITLE
        L"Выберите изображение для фона",                           // SELECT_BG
    }};
};
