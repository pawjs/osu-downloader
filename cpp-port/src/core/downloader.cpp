#if defined(_WIN32) && !defined(NOMINMAX)
#define NOMINMAX
#endif

#include "downloader.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QScopeGuard>
#include <QTemporaryFile>

#include <curl/curl.h>
#include <nlohmann/json.hpp>
#include <zip.h>

#ifdef Q_OS_WIN
#include <qt_windows.h>
#else
#include <cstdio>
#endif

#include <algorithm>
#include <array>
#include <chrono>
#include <optional>
#include <stdexcept>
#include <thread>

namespace osu {
namespace {

struct Mirror {
    const char *name;
    const char *url;
};

constexpr std::array mirrors{
    Mirror{"direct", "https://osu.direct/api/d/%1"},
    Mirror{"nerinyan", "https://api.nerinyan.moe/d/%1"},
    Mirror{"catboy", "https://catboy.best/d/%1"},
    Mirror{"beatconnect", "https://beatconnect.io/b/%1"}
};

struct CurlGlobal {
    CurlGlobal()
    {
        if (curl_global_init(CURL_GLOBAL_DEFAULT) != CURLE_OK) {
            throw std::runtime_error("Could not initialize libcurl");
        }
    }
    ~CurlGlobal() { curl_global_cleanup(); }
};

CURL *createCurl()
{
    static const CurlGlobal global;
    auto *curl = curl_easy_init();
    if (!curl) {
        throw std::runtime_error("Could not create HTTP session");
    }
    return curl;
}

bool retryableStatus(long status)
{
    return status == 429 || status == 500 || status == 502 || status == 503 || status == 504;
}

bool retryableConnection(CURLcode code)
{
    return code == CURLE_COULDNT_RESOLVE_HOST || code == CURLE_COULDNT_RESOLVE_PROXY
        || code == CURLE_COULDNT_CONNECT || code == CURLE_OPERATION_TIMEDOUT
        || code == CURLE_SEND_ERROR || code == CURLE_RECV_ERROR || code == CURLE_GOT_NOTHING;
}

QString checkArchive(const QString &path, const CancelCheck &shuttingDown, int &osuCount)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        return QStringLiteral("File not found");
    }
    if (file.size() < 100) {
        return QStringLiteral("File too small");
    }
    const auto signature = file.read(4);
    file.close();
    if (signature.startsWith('<')) {
        return QStringLiteral("HTML page instead of OSZ (blocked/captcha)");
    }
    if (signature.startsWith('{')) {
        return QStringLiteral("JSON error instead of OSZ");
    }
    if (!signature.startsWith("PK")) {
        return QStringLiteral("Not a ZIP file");
    }

#ifdef ZIP_LENGTH_TO_END
    constexpr zip_int64_t archiveLength = ZIP_LENGTH_TO_END;
#else
    constexpr zip_int64_t archiveLength = -1; // libzip before 1.10.1
#endif

#ifdef Q_OS_WIN
    const auto widePath = QDir::toNativeSeparators(QFileInfo(path).absoluteFilePath()).toStdWString();
    auto *source = zip_source_win32w_create(widePath.c_str(), 0, archiveLength, nullptr);
#else
    const auto nativePath = QFile::encodeName(path);
    auto *source = zip_source_file_create(nativePath.constData(), 0, archiveLength, nullptr);
#endif
    if (!source) {
        return QStringLiteral("Corrupt ZIP archive");
    }
    std::unique_ptr<zip_t, decltype(&zip_discard)> archive(
        zip_open_from_source(source, ZIP_RDONLY, nullptr), zip_discard);
    if (!archive) {
        zip_source_free(source);
        return QStringLiteral("Corrupt ZIP archive");
    }
    const auto entries = zip_get_num_entries(archive.get(), 0);
    for (zip_int64_t i = 0; i < entries; ++i) {
        const auto name = QString::fromUtf8(zip_get_name(archive.get(), i, 0));
        if (name.endsWith(QStringLiteral(".osu"), Qt::CaseInsensitive)) {
            ++osuCount;
        }
    }
    if (osuCount == 0) {
        return QStringLiteral("No .osu files inside");
    }
    std::array<char, 65536> buffer;
    for (zip_int64_t i = 0; i < entries; ++i) {
        std::unique_ptr<zip_file_t, decltype(&zip_fclose)> entry(zip_fopen_index(archive.get(), i, 0), zip_fclose);
        if (shuttingDown()) {
            return QStringLiteral("Cancelled");
        }
        bool valid = bool(entry);
        if (entry) {
            zip_int64_t bytes;
            do {
                if (shuttingDown()) {
                    return QStringLiteral("Cancelled");
                }
                bytes = zip_fread(entry.get(), buffer.data(), buffer.size());
            } while (bytes > 0);
            valid = bytes == 0;
            valid = zip_fclose(entry.release()) == 0 && valid;
        }
        if (!valid) {
            return QStringLiteral("Corrupt entry: %1").arg(QString::fromUtf8(zip_get_name(archive.get(), i, 0)));
        }
    }
    return {};
}

bool replaceFile(const QString &from, const QString &to)
{
#ifdef Q_OS_WIN
    const auto source = QDir::toNativeSeparators(QFileInfo(from).absoluteFilePath()).toStdWString();
    const auto target = QDir::toNativeSeparators(QFileInfo(to).absoluteFilePath()).toStdWString();
    return MoveFileExW(source.c_str(), target.c_str(), MOVEFILE_REPLACE_EXISTING);
#else
    return std::rename(QFile::encodeName(from).constData(), QFile::encodeName(to).constData()) == 0;
#endif
}

}

struct BeatmapDownloader::Http {
    using Clock = std::chrono::steady_clock;

    struct Transfer {
        CURL *curl;
        QTemporaryFile *file;
        const DownloadProgress &progress;
        const CancelCheck &shuttingDown;
        QByteArray data;
        QString error;
        qint64 written = 0;
        Clock::time_point lastInput = Clock::now();
    };

    struct Response {
        QByteArray data;
        QString error;
    };

    std::unique_ptr<CURL, decltype(&curl_easy_cleanup)> curl{createCurl(), curl_easy_cleanup};
    std::unique_ptr<CURLM, decltype(&curl_multi_cleanup)> multi{curl_multi_init(), curl_multi_cleanup};

    static size_t receive(char *bytes, size_t size, size_t count, void *userdata)
    {
        auto &transfer = *static_cast<Transfer *>(userdata);
        transfer.lastInput = Clock::now();
        const auto length = size * count;
        long status = 0;
        curl_easy_getinfo(transfer.curl, CURLINFO_RESPONSE_CODE, &status);
        if (status < 200 || status >= 300 || (transfer.file && status != 200)) {
            return length;
        }
        if (!transfer.file) {
            if (transfer.data.size() + length > 64 * 1024 * 1024) {
                transfer.error = QStringLiteral("Collection response is too large");
                return 0;
            }
            transfer.data.append(bytes, qsizetype(length));
            return length;
        }
        char *type = nullptr;
        curl_easy_getinfo(transfer.curl, CURLINFO_CONTENT_TYPE, &type);
        const QByteArray contentType = QByteArray(type ? type : "").toLower();
        if (contentType.contains("html") || contentType.contains("json")) {
            transfer.error = QStringLiteral("Unexpected content-type %1").arg(QString::fromLatin1(contentType));
            return 0;
        }
        if (transfer.file->write(bytes, qint64(length)) != qint64(length)) {
            transfer.error = transfer.file->errorString();
            return 0;
        }
        transfer.written += qint64(length);
        return length;
    }

    static size_t receiveHeader(char *, size_t size, size_t count, void *userdata)
    {
        static_cast<Transfer *>(userdata)->lastInput = Clock::now();
        return size * count;
    }

    static int report(void *userdata, curl_off_t total, curl_off_t, curl_off_t, curl_off_t)
    {
        auto &transfer = *static_cast<Transfer *>(userdata);
        if (transfer.shuttingDown()) {
            return 1;
        }
        if (transfer.progress && transfer.written > 0 && total > 0) {
            transfer.progress(transfer.written, total);
        }
        return 0;
    }

    CURLcode perform(Transfer &transfer, int idleSeconds, const CancelCheck &stopping)
    {
        if (!multi || curl_multi_add_handle(multi.get(), transfer.curl) != CURLM_OK) {
            return CURLE_FAILED_INIT;
        }
        const auto detach = qScopeGuard([&] { curl_multi_remove_handle(multi.get(), transfer.curl); });
        std::optional<Clock::time_point> stopObserved;
        int running = 0;
        for (;;) {
            if (transfer.shuttingDown()) {
                return CURLE_ABORTED_BY_CALLBACK;
            }
            if (curl_multi_perform(multi.get(), &running) != CURLM_OK) {
                return CURLE_RECV_ERROR;
            }
            int messages = 0;
            while (const auto *message = curl_multi_info_read(multi.get(), &messages)) {
                if (message->msg == CURLMSG_DONE) {
                    return message->data.result;
                }
            }
            const auto now = Clock::now();
            if (stopping()) {
                if (!stopObserved) {
                    stopObserved = now;
                }
                // Finish a file that is still arriving, but don't wait out a stalled mirror on Stop.
                if (now - std::max(*stopObserved, transfer.lastInput) >= std::chrono::seconds(3)) {
                    return CURLE_ABORTED_BY_CALLBACK;
                }
            }
            if (now - transfer.lastInput >= std::chrono::seconds(idleSeconds)) {
                return CURLE_OPERATION_TIMEDOUT;
            }
            if (!running || curl_multi_poll(multi.get(), nullptr, 0, 100, nullptr) != CURLM_OK) {
                return CURLE_RECV_ERROR;
            }
        }
    }

    Response get(const DownloadConfig &config, const QString &url, QTemporaryFile *file,
                 const DownloadProgress &progress, const CancelCheck &stopping, const CancelCheck &shuttingDown)
    {
        auto *handle = curl.get();
        const QByteArray address = url.toUtf8();
        const QByteArray proxy = config.proxy.toUtf8();
        for (int attempt = 0; ; ++attempt) {
            if (stopping() || shuttingDown()) {
                return {{}, QStringLiteral("Cancelled")};
            }
            Transfer transfer{handle, file, progress, shuttingDown, {}, {}, 0};
            curl_easy_reset(handle);
            curl_easy_setopt(handle, CURLOPT_URL, address.constData());
            curl_easy_setopt(handle, CURLOPT_FOLLOWLOCATION, 1L);
            curl_easy_setopt(handle, CURLOPT_MAXREDIRS, 30L);
#if LIBCURL_VERSION_NUM >= 0x075500
            curl_easy_setopt(handle, CURLOPT_PROTOCOLS_STR, "http,https");
            curl_easy_setopt(handle, CURLOPT_REDIR_PROTOCOLS_STR, "http,https");
#else
            constexpr long protocols = CURLPROTO_HTTP | CURLPROTO_HTTPS;
            curl_easy_setopt(handle, CURLOPT_PROTOCOLS, protocols);
            curl_easy_setopt(handle, CURLOPT_REDIR_PROTOCOLS, protocols);
#endif
            curl_easy_setopt(handle, CURLOPT_CONNECTTIMEOUT, long(std::min(config.timeoutSeconds, 8)));
            curl_easy_setopt(handle, CURLOPT_FAILONERROR, 1L);
            curl_easy_setopt(handle, CURLOPT_NOSIGNAL, 1L);
            curl_easy_setopt(handle, CURLOPT_USERAGENT,
                             "Mozilla/5.0 (Windows NT 10.0; Win64; x64) "
                             "AppleWebKit/537.36 (KHTML, like Gecko) Chrome/131.0 Safari/537.36");
            curl_easy_setopt(handle, CURLOPT_ACCEPT_ENCODING, "");
            if (!proxy.isEmpty()) {
                curl_easy_setopt(handle, CURLOPT_PROXY, proxy.constData());
            }
            curl_easy_setopt(handle, CURLOPT_WRITEFUNCTION, &receive);
            curl_easy_setopt(handle, CURLOPT_WRITEDATA, &transfer);
            curl_easy_setopt(handle, CURLOPT_HEADERFUNCTION, &receiveHeader);
            curl_easy_setopt(handle, CURLOPT_HEADERDATA, &transfer);
            curl_easy_setopt(handle, CURLOPT_NOPROGRESS, 0L);
            curl_easy_setopt(handle, CURLOPT_XFERINFOFUNCTION, &report);
            curl_easy_setopt(handle, CURLOPT_XFERINFODATA, &transfer);

            const auto code = perform(transfer, config.timeoutSeconds, stopping);
            long status = 0;
            curl_easy_getinfo(handle, CURLINFO_RESPONSE_CODE, &status);
            if (shuttingDown()) {
                return {{}, QStringLiteral("Cancelled")};
            }
            if (!transfer.error.isEmpty()) {
                return {{}, transfer.error};
            }
            if (code == CURLE_OK && (file ? status == 200 : status >= 200 && status < 300)) {
                return {std::move(transfer.data), {}};
            }
            if (stopping()) {
                return {{}, QStringLiteral("Cancelled")};
            }
            const bool canRetryConnection = retryableConnection(code) && (!file || code != CURLE_OPERATION_TIMEDOUT);
            if (attempt < config.retries && transfer.written == 0 && (retryableStatus(status) || canRetryConnection)) {
                curl_off_t retryAfter = 0;
                if (status == 429 || status == 503) {
                    curl_easy_getinfo(handle, CURLINFO_RETRY_AFTER, &retryAfter);
                }
                const auto delay = std::clamp<curl_off_t>(
                    std::max<curl_off_t>(retryAfter, attempt == 0 ? 0 : (1 << attempt)), 0, 8);
                const auto until = std::chrono::steady_clock::now() + std::chrono::seconds(delay);
                while (!stopping() && !shuttingDown() && std::chrono::steady_clock::now() < until) {
                    std::this_thread::sleep_for(std::chrono::milliseconds(100));
                }
                continue;
            }
            if (status >= 400 || code == CURLE_OK) {
                return {{}, QStringLiteral("HTTP %1").arg(status)};
            }
            return {{}, QString::fromLatin1(curl_easy_strerror(code))};
        }
    }
};

QStringList mirrorNames()
{
    QStringList result;
    for (const auto &mirror : mirrors) {
        result.append(QString::fromLatin1(mirror.name));
    }
    return result;
}

void ensureFolder(const QString &path)
{
    if (!QDir().mkpath(path)) {
        throw std::runtime_error(QStringLiteral("Could not create folder: %1").arg(path).toStdString());
    }
}

BeatmapDownloader::BeatmapDownloader(DownloadConfig config, LogSink log, CancelCheck stopping, CancelCheck shuttingDown)
    : http_(std::make_unique<Http>()), config_(std::move(config)), log_(std::move(log)),
      stopping_(std::move(stopping)), shuttingDown_(std::move(shuttingDown))
{
    ensureFolder(config_.outputDir);
}

BeatmapDownloader::~BeatmapDownloader() = default;

Collection BeatmapDownloader::fetchCollection(const QString &id)
{
    const auto url = QStringLiteral("https://osucollector.com/api/collections/%1").arg(id);
    const auto response = http_->get(config_, url, nullptr, {}, stopping_, shuttingDown_);
    if (!response.error.isEmpty()) {
        throw std::runtime_error(response.error.toStdString());
    }
    using nlohmann::json;
    const auto data = json::parse(response.data.constBegin(), response.data.constEnd());
    if (!data.is_object() || !data.contains("name") || !data["name"].is_string()
        || !data.contains("beatmapsets") || !data["beatmapsets"].is_array()) {
        throw std::runtime_error("Invalid collection response");
    }
    Collection result{QString::fromStdString(data["name"].get<std::string>()), {}};
    if (result.name.trimmed().isEmpty()) {
        throw std::runtime_error("Invalid collection response");
    }
    for (const auto &map : data["beatmapsets"]) {
        if (!map.is_object() || !map.contains("id")) {
            continue;
        }
        const auto &mapId = map["id"];
        if (mapId.is_number_unsigned() && mapId.get<quint64>() > 0) {
            result.ids.append(QString::number(mapId.get<quint64>()));
        } else if (mapId.is_number_integer() && !mapId.is_number_unsigned() && mapId.get<qint64>() > 0) {
            result.ids.append(QString::number(mapId.get<qint64>()));
        }
    }
    result.ids.removeDuplicates();
    log_(LogLevel::Info, QStringLiteral("Collection %1 (%2): %3 maps").arg(id, result.name).arg(result.ids.size()));
    return result;
}

QString BeatmapDownloader::existingArchive(const QString &id, const QString &folder) const
{
    const auto path = QDir(folder).filePath(id + QStringLiteral(".osz"));
    int osuCount = 0;
    if (QFileInfo(path).isFile() && checkArchive(path, stopping_, osuCount).isEmpty()) {
        return path;
    }
    return {};
}

DownloadResult BeatmapDownloader::download(const QString &id, const QString &folder, const DownloadProgress &progress)
{
    ensureFolder(folder);
    const QDir output(folder);
    const auto destination = output.filePath(id + QStringLiteral(".osz"));
    auto ordered = mirrors;
    const auto preferred = std::find_if(ordered.begin(), ordered.end(), [this](const Mirror &mirror) {
        return config_.mirror == QLatin1StringView(mirror.name);
    });
    if (preferred != ordered.end()) {
        std::rotate(ordered.begin(), preferred, preferred + 1);
    }

    QString lastError;
    for (const auto &mirror : ordered) {
        if (stopping_() || shuttingDown_()) {
            return {DownloadResult::Outcome::Interrupted, {}, {}};
        }
        const auto url = QString::fromLatin1(mirror.url).arg(id);
        log_(LogLevel::Info, QStringLiteral("[%1] trying %2").arg(id, url));
        auto part = std::make_unique<QTemporaryFile>(output.filePath(id + QStringLiteral(".XXXXXX.part")));
        if (!part->open()) {
            throw std::runtime_error(part->errorString().toStdString());
        }
        const auto response = http_->get(config_, url, part.get(), progress, stopping_, shuttingDown_);
        if (!response.error.isEmpty()) {
            if (stopping_() || shuttingDown_()) {
                return {DownloadResult::Outcome::Interrupted, {}, {}};
            }
            lastError = response.error;
            log_(LogLevel::Warning, QStringLiteral("[%1] %2 -> %3").arg(id, url, lastError));
            continue;
        }
        if (!part->flush()) {
            throw std::runtime_error(part->errorString().toStdString());
        }
        const auto partPath = part->fileName();
        const auto cleanup = qScopeGuard([&partPath] { QFile::remove(partPath); });
        part->setAutoRemove(false);
        part.reset();
        int osuCount = 0;
        const auto error = checkArchive(partPath, shuttingDown_, osuCount);
        if (shuttingDown_()) {
            return {DownloadResult::Outcome::Interrupted, {}, {}};
        }
        if (!error.isEmpty()) {
            lastError = error;
            log_(LogLevel::Warning, QStringLiteral("[%1] invalid: %2 (from %3)").arg(id, error, url));
            continue;
        }
        if (!replaceFile(partPath, destination)) {
            throw std::runtime_error(QStringLiteral("Could not replace file: %1").arg(destination).toStdString());
        }
        const auto reason = QStringLiteral("Valid OSZ (%1 .osu files)").arg(osuCount);
        log_(LogLevel::Info, QStringLiteral("[%1] OK - %2").arg(id, reason));
        return {DownloadResult::Outcome::Downloaded, destination, reason};
    }
    if (stopping_() || shuttingDown_()) {
        return {DownloadResult::Outcome::Interrupted, {}, {}};
    }
    return {DownloadResult::Outcome::Failed, {}, QStringLiteral("All mirrors failed (%1)").arg(lastError)};
}

}
