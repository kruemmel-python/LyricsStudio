#pragma once

#include "common.hpp"
#include "cinema.hpp"
#include "movie_edit.hpp"
#include "visual_timeline.hpp"

#include <cstdint>

namespace kg {

enum class VideoContainer { Mp4, WebM };
enum class LyricsLayout { Centered, LowerThird, Subtitle };
enum class MotionMode { None, SlowZoom, Atmospheric };

struct VideoSize {
    std::uint32_t width{1920};
    std::uint32_t height{1080};
};

struct VideoTextColor {
    float red{0.24f};
    float green{0.88f};
    float blue{1.0f};
};

struct VideoExportPreset {
    std::wstring name{L"Klanggeist Lyrics Video"};
    VideoSize size{1920, 1080};
    std::uint32_t fps{30};
    VideoContainer container{VideoContainer::Mp4};
    LyricsLayout lyricsLayout{LyricsLayout::Centered};
    MotionMode motion{MotionMode::Atmospheric};
    std::uint32_t videoBitrate{12'000'000};
    std::uint32_t audioBitrate{192'000};
    // Preserve the source artwork's luminance. Lyrics already use outline/shadow
    // for contrast, so a global black overlay is unnecessary and changed the cover.
    float coverDarkening{0.0f};
    float vignetteStrength{0.0f};
    float zoomMin{1.000f};
    float zoomMax{1.035f};
    float driftPixelsX{16.0f};
    float driftPixelsY{9.0f};
    float fadeDuration{0.20f};
    bool showPreviousLine{true};
    bool showNextLine{true};
    bool highlightCurrentLine{true};
    float lyricsScale{1.0f};
    VideoTextColor lyricsColor{};
    float lyricsPosition{0.50f};
};

struct VideoExportJob {
    fs::path audioPath;
    fs::path lyricsJsonPath;
    fs::path coverPath; // Legacy/single-image fallback.
    VisualTimeline visualTimeline;
    fs::path outputPath;
    VideoExportPreset preset;
    MovieEdit movie;
    Cinema cinema;
};

inline VideoExportPreset KlanggeistDefaultPreset() { return {}; }

} // namespace kg
