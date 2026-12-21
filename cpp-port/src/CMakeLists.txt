qt_add_executable(osu_downloader
    app/main.cpp
    app/main_window.cpp
    app/backdrop.cpp
    app/dialogs.cpp
    app/messages.cpp
    app/palette.cpp
    app/settings.cpp
    app/widgets.cpp
    core/downloader.cpp
    core/download_queue.cpp
    core/download_worker.cpp
    core/sources.cpp
)

set_target_properties(osu_downloader PROPERTIES AUTOMOC ON)

qt_add_resources(osu_downloader "social_icons"
    PREFIX "/social"
    BASE assets
    FILES assets/github.png assets/telegram.png
)

qt_add_resources(osu_downloader "app_icon"
    PREFIX "/app"
    BASE assets
    FILES assets/osu.png
)

target_link_libraries(osu_downloader PRIVATE
    Qt6::Widgets
    ${OSU_CURL_TARGET}
    nlohmann_json::nlohmann_json
    ${OSU_ZIP_TARGET}
    Threads::Threads
)

if(MSVC)
    target_compile_options(osu_downloader PRIVATE /utf-8)
endif()

if(WIN32)
    set_target_properties(osu_downloader PROPERTIES WIN32_EXECUTABLE ON)
    target_sources(osu_downloader PRIVATE assets/app_icon.rc)
    target_link_libraries(osu_downloader PRIVATE dwmapi)
    find_package(libjpeg-turbo CONFIG REQUIRED)
    find_package(WebP CONFIG REQUIRED)

    set(app_dir "$<TARGET_FILE_DIR:osu_downloader>")
    foreach(plugin IN ITEMS
        Qt6::QWindowsIntegrationPlugin
        Qt6::QModernWindowsStylePlugin
        Qt6::QJpegPlugin
        Qt6::QWebpPlugin
    )
        get_target_property(plugin_type ${plugin} QT_PLUGIN_TYPE)
        set(plugin_dir "${app_dir}/${plugin_type}")
        add_custom_command(TARGET osu_downloader POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E make_directory "${plugin_dir}"
            COMMAND ${CMAKE_COMMAND} -E copy_if_different
                "$<TARGET_FILE:${plugin}>" "${plugin_dir}"
            VERBATIM
        )
    endforeach()

    add_custom_command(TARGET osu_downloader POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "$<TARGET_FILE:libjpeg-turbo::jpeg>"
            "$<TARGET_FILE:WebP::webp>"
            "$<TARGET_FILE:WebP::webpdemux>"
            "$<TARGET_FILE:WebP::libwebpmux>"
            "$<TARGET_FILE:WebP::sharpyuv>"
            "${app_dir}"
        VERBATIM
    )
endif()
