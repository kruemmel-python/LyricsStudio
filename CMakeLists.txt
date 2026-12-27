cmake_minimum_required(VERSION 3.24)
project(KlanggeistLyricsStudio VERSION 2.2.6 LANGUAGES CXX)

# Qualitätsregel: Warnungen sind Fehler. Keine Suppression, kein stilles Durchwinken.
set(CMAKE_COMPILE_WARNING_AS_ERROR ON)

add_executable(KlanggeistLyricsStudio WIN32
    src/KlanggeistLyricsStudio.rc
    src/main.cpp
    src/mini_json.cpp
    src/job_controller.cpp
    src/lyrics_document.cpp
    src/audio_player.cpp
    src/audio_analysis.cpp
    src/image_analysis.cpp
    src/song_structure.cpp
    src/production_planner.cpp
    src/tatarus_visual_brain.cpp
    src/video_export_controller.cpp
    src/ffmpeg_video_exporter.cpp
    src/video_renderer.cpp
    src/cover_image.cpp
    src/cover_motion.cpp
    src/lyrics_compositor.cpp
    src/mp4_encoder.cpp
)

target_compile_features(KlanggeistLyricsStudio PRIVATE cxx_std_20)
target_compile_definitions(KlanggeistLyricsStudio PRIVATE
    UNICODE _UNICODE NOMINMAX WIN32_LEAN_AND_MEAN
)

if(MSVC)
    target_compile_options(KlanggeistLyricsStudio PRIVATE
        /W4 /WX /permissive- /EHsc /utf-8 /Zc:__cplusplus
    )
endif()

target_include_directories(KlanggeistLyricsStudio PRIVATE src)

target_link_libraries(KlanggeistLyricsStudio PRIVATE
    d2d1
    dwrite
    windowscodecs
    ole32
    shell32
    shlwapi
    mf
    mfplat
    mfreadwrite
    mfuuid
    xaudio2
    comdlg32
)

add_custom_command(TARGET KlanggeistLyricsStudio POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
            "${CMAKE_SOURCE_DIR}/backend"
            "$<TARGET_FILE_DIR:KlanggeistLyricsStudio>/backend"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "${CMAKE_SOURCE_DIR}/requirements.txt"
            "$<TARGET_FILE_DIR:KlanggeistLyricsStudio>/requirements.txt"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "${CMAKE_SOURCE_DIR}/INSTALL_BACKEND.bat"
            "$<TARGET_FILE_DIR:KlanggeistLyricsStudio>/INSTALL_BACKEND.bat"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "${CMAKE_SOURCE_DIR}/README.md"
            "$<TARGET_FILE_DIR:KlanggeistLyricsStudio>/README.md"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "${CMAKE_SOURCE_DIR}/LICENSE"
            "$<TARGET_FILE_DIR:KlanggeistLyricsStudio>/LICENSE"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "${CMAKE_SOURCE_DIR}/THIRD_PARTY_NOTICES.md"
            "$<TARGET_FILE_DIR:KlanggeistLyricsStudio>/THIRD_PARTY_NOTICES.md"
    COMMAND ${CMAKE_COMMAND} -E copy_directory
            "${CMAKE_SOURCE_DIR}/docs"
            "$<TARGET_FILE_DIR:KlanggeistLyricsStudio>/docs"
    COMMAND ${CMAKE_COMMAND} -E copy_directory
            "${CMAKE_SOURCE_DIR}/assets"
            "$<TARGET_FILE_DIR:KlanggeistLyricsStudio>/assets"
    COMMAND ${CMAKE_COMMAND} -E copy_directory
            "${CMAKE_SOURCE_DIR}/presets"
            "$<TARGET_FILE_DIR:KlanggeistLyricsStudio>/presets"
    COMMAND ${CMAKE_COMMAND} -E copy_directory
            "${CMAKE_SOURCE_DIR}/tools"
            "$<TARGET_FILE_DIR:KlanggeistLyricsStudio>/tools"
)

add_executable(KlanggeistVideoSmoke EXCLUDE_FROM_ALL
    tests/video_smoke.cpp
    src/lyrics_document.cpp
    src/mini_json.cpp
    src/video_renderer.cpp
    src/cover_image.cpp
    src/cover_motion.cpp
    src/lyrics_compositor.cpp
    src/mp4_encoder.cpp
)
target_compile_features(KlanggeistVideoSmoke PRIVATE cxx_std_20)
target_compile_definitions(KlanggeistVideoSmoke PRIVATE UNICODE _UNICODE NOMINMAX WIN32_LEAN_AND_MEAN)
target_include_directories(KlanggeistVideoSmoke PRIVATE src)
target_link_libraries(KlanggeistVideoSmoke PRIVATE d2d1 dwrite windowscodecs ole32 mf mfplat mfreadwrite mfuuid)
if(MSVC)
    target_compile_options(KlanggeistVideoSmoke PRIVATE /W4 /WX /permissive- /EHsc /utf-8 /Zc:__cplusplus)
endif()

add_executable(KlanggeistExportControllerSmoke EXCLUDE_FROM_ALL
    tests/export_controller_smoke.cpp
    src/video_export_controller.cpp
    src/ffmpeg_video_exporter.cpp
    src/lyrics_document.cpp
    src/mini_json.cpp
    src/video_renderer.cpp
    src/cover_image.cpp
    src/cover_motion.cpp
    src/lyrics_compositor.cpp
    src/mp4_encoder.cpp
)
target_compile_features(KlanggeistExportControllerSmoke PRIVATE cxx_std_20)
target_compile_definitions(KlanggeistExportControllerSmoke PRIVATE UNICODE _UNICODE NOMINMAX WIN32_LEAN_AND_MEAN)
target_include_directories(KlanggeistExportControllerSmoke PRIVATE src)
target_link_libraries(KlanggeistExportControllerSmoke PRIVATE d2d1 dwrite windowscodecs ole32 mf mfplat mfreadwrite mfuuid)
if(MSVC)
    target_compile_options(KlanggeistExportControllerSmoke PRIVATE /W4 /WX /permissive- /EHsc /utf-8 /Zc:__cplusplus)
endif()
add_custom_command(TARGET KlanggeistExportControllerSmoke POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
            "${CMAKE_SOURCE_DIR}/tools"
            "$<TARGET_FILE_DIR:KlanggeistExportControllerSmoke>/tools"
)

add_executable(KlanggeistLyricsRefreshSmoke EXCLUDE_FROM_ALL
    tests/lyrics_refresh_smoke.cpp
    src/lyrics_document.cpp
    src/mini_json.cpp
)
target_compile_features(KlanggeistLyricsRefreshSmoke PRIVATE cxx_std_20)
target_compile_definitions(KlanggeistLyricsRefreshSmoke PRIVATE UNICODE _UNICODE NOMINMAX WIN32_LEAN_AND_MEAN)
target_include_directories(KlanggeistLyricsRefreshSmoke PRIVATE src)
if(MSVC)
    target_compile_options(KlanggeistLyricsRefreshSmoke PRIVATE /W4 /WX /permissive- /EHsc /utf-8 /Zc:__cplusplus)
endif()

add_executable(KlanggeistFfmpegLongTimelineSmoke EXCLUDE_FROM_ALL
    tests/ffmpeg_long_timeline_smoke.cpp
    src/ffmpeg_video_exporter.cpp
    src/lyrics_document.cpp
    src/mini_json.cpp
)
target_compile_features(KlanggeistFfmpegLongTimelineSmoke PRIVATE cxx_std_20)
target_compile_definitions(KlanggeistFfmpegLongTimelineSmoke PRIVATE UNICODE _UNICODE NOMINMAX WIN32_LEAN_AND_MEAN)
target_include_directories(KlanggeistFfmpegLongTimelineSmoke PRIVATE src)
if(MSVC)
    target_compile_options(KlanggeistFfmpegLongTimelineSmoke PRIVATE /W4 /WX /permissive- /EHsc /utf-8 /Zc:__cplusplus)
endif()
add_custom_command(TARGET KlanggeistFfmpegLongTimelineSmoke POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
            "${CMAKE_SOURCE_DIR}/tools"
            "$<TARGET_FILE_DIR:KlanggeistFfmpegLongTimelineSmoke>/tools"
)

add_executable(KlanggeistMovieSmoke EXCLUDE_FROM_ALL
    tests/movie_smoke.cpp
    src/video_export_controller.cpp
    src/ffmpeg_video_exporter.cpp
    src/lyrics_document.cpp
    src/mini_json.cpp
)
target_compile_features(KlanggeistMovieSmoke PRIVATE cxx_std_20)
target_compile_definitions(KlanggeistMovieSmoke PRIVATE UNICODE _UNICODE NOMINMAX WIN32_LEAN_AND_MEAN)
target_include_directories(KlanggeistMovieSmoke PRIVATE src)
target_link_libraries(KlanggeistMovieSmoke PRIVATE ole32 mfplat xaudio2)
if(MSVC)
    target_compile_options(KlanggeistMovieSmoke PRIVATE /W4 /WX /permissive- /EHsc /utf-8 /Zc:__cplusplus /MP)
endif()
add_custom_command(TARGET KlanggeistMovieSmoke POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
            "${CMAKE_SOURCE_DIR}/tools"
            "$<TARGET_FILE_DIR:KlanggeistMovieSmoke>/tools"
)

add_executable(KlanggeistCinemaGpuSmoke EXCLUDE_FROM_ALL tests/cinema_gpu_smoke.cpp)
target_compile_features(KlanggeistCinemaGpuSmoke PRIVATE cxx_std_20)
target_compile_definitions(KlanggeistCinemaGpuSmoke PRIVATE UNICODE _UNICODE NOMINMAX WIN32_LEAN_AND_MEAN)
target_include_directories(KlanggeistCinemaGpuSmoke PRIVATE src)
target_compile_options(KlanggeistCinemaGpuSmoke PRIVATE /W4 /WX /permissive- /EHsc /utf-8 /Zc:__cplusplus)
add_custom_command(TARGET KlanggeistCinemaGpuSmoke POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory "${CMAKE_SOURCE_DIR}/assets" "$<TARGET_FILE_DIR:KlanggeistCinemaGpuSmoke>/assets")

add_executable(KlanggeistCinemaSmoke EXCLUDE_FROM_ALL tests/cinema_smoke.cpp src/cinema_dialog.rc
    src/ffmpeg_video_exporter.cpp src/lyrics_document.cpp src/mini_json.cpp)
target_compile_features(KlanggeistCinemaSmoke PRIVATE cxx_std_20)
target_compile_definitions(KlanggeistCinemaSmoke PRIVATE UNICODE _UNICODE NOMINMAX WIN32_LEAN_AND_MEAN)
target_include_directories(KlanggeistCinemaSmoke PRIVATE src)
target_link_libraries(KlanggeistCinemaSmoke PRIVATE ole32 xaudio2 comdlg32)
target_compile_options(KlanggeistCinemaSmoke PRIVATE /W4 /WX /permissive- /EHsc /utf-8 /Zc:__cplusplus)
add_custom_command(TARGET KlanggeistCinemaSmoke POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory "${CMAKE_SOURCE_DIR}/assets" "$<TARGET_FILE_DIR:KlanggeistCinemaSmoke>/assets"
    COMMAND ${CMAKE_COMMAND} -E copy_directory "${CMAKE_SOURCE_DIR}/tools" "$<TARGET_FILE_DIR:KlanggeistCinemaSmoke>/tools")

foreach(app KlanggeistFfmpegLongTimelineSmoke KlanggeistMovieSmoke KlanggeistCinemaSmoke)
    target_sources(${app} PRIVATE src/lyrics_compositor.cpp)
    target_link_libraries(${app} PRIVATE d2d1 dwrite windowscodecs ole32)
endforeach()
add_custom_command(TARGET KlanggeistMovieSmoke POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory "${CMAKE_SOURCE_DIR}/assets" "$<TARGET_FILE_DIR:KlanggeistMovieSmoke>/assets")
