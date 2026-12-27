#include "ffmpeg_video_exporter.hpp"

#include <algorithm>
#include <atomic>
#include <iostream>
#include <set>

using namespace kg;

namespace {

bool IsImage(const fs::path& path) {
    std::wstring extension = path.extension().wstring();
    std::transform(extension.begin(), extension.end(), extension.begin(), towlower);
    static const std::set<std::wstring> extensions{
        L".jpg", L".jpeg", L".png", L".bmp", L".webp"
    };
    return extensions.contains(extension);
}

} // namespace

int wmain(int argc, wchar_t** argv) {
    if (argc != 4) {
        std::wcerr << L"Usage: KlanggeistFfmpegLongTimelineSmoke <lyrics.json> <image-directory> <output.mp4>\n";
        return 2;
    }

    const fs::path lyricsPath = argv[1];
    const fs::path imageDirectory = argv[2];
    const fs::path outputPath = argv[3];
    std::wstring error;
    LyricsDocument document;
    if (!document.Load(lyricsPath, lyricsPath.parent_path(), error)) {
        std::wcerr << error << L"\n";
        return 3;
    }

    std::vector<fs::path> images;
    std::error_code ec;
    for (const auto& entry : fs::directory_iterator(imageDirectory, ec)) {
        if (entry.is_regular_file(ec) && IsImage(entry.path())) images.push_back(entry.path());
        ec.clear();
    }
    std::sort(images.begin(), images.end());
    if (images.size() < 2) {
        std::wcerr << L"Mindestens zwei Testbilder werden benötigt.\n";
        return 4;
    }

    VideoExportJob job;
    job.audioPath = document.AudioPath();
    job.lyricsJsonPath = lyricsPath;
    job.coverPath = images.front();
    job.outputPath = outputPath;
    job.preset = KlanggeistDefaultPreset();
    job.preset.size = {320, 180};
    job.preset.fps = 10;
    job.preset.lyricsScale = 1.25f;
    job.preset.lyricsPosition = 0.58f;
    job.preset.lyricsColor = {1.0f, 0.72f, 0.20f};

    constexpr std::size_t clipCount = 150;
    const double clipDuration = document.Duration() / static_cast<double>(clipCount);
    job.visualTimeline.clips.reserve(clipCount);
    for (std::size_t i = 0; i < clipCount; ++i) {
        const double start = clipDuration * static_cast<double>(i);
        const double end = i + 1 == clipCount ? document.Duration() :
            clipDuration * static_cast<double>(i + 1);
        const auto transition = i + 1 < clipCount && i % 3 != 0 ?
            VisualTransition::CrossFade : VisualTransition::Cut;
        job.visualTimeline.clips.push_back(VisualClip{
            images[i % images.size()], start, end, transition, 0.35, {1.0f, 1.0f, 1.0f}
        });
    }

    const fs::path executable = FfmpegVideoExporter::FindExecutable(fs::current_path());
    if (executable.empty()) {
        std::wcerr << L"Test-FFmpeg wurde nicht gefunden.\n";
        return 5;
    }
    std::atomic_bool cancelRequested{false};
    int lastBucket = -1;
    FfmpegVideoExporter exporter;
    const bool success = exporter.Export(executable, job, document, cancelRequested,
        [&](double progress, const std::wstring& message) {
            const int bucket = static_cast<int>(progress * 10.0);
            if (bucket != lastBucket) {
                lastBucket = bucket;
                std::wcout << message << L"\n";
            }
        }, error);
    if (!success) {
        std::wcerr << error << L"\n";
        return 6;
    }
    if (!fs::is_regular_file(outputPath, ec) || fs::file_size(outputPath, ec) < 100'000) {
        std::wcerr << L"Die Test-MP4 wurde nicht korrekt erzeugt.\n";
        return 7;
    }
    std::wcout << L"FFMPEG_LONG_TIMELINE_OK clips=" << clipCount
               << L" images=" << images.size() << L"\n";
    return 0;
}
