#include "video_export_controller.hpp"

#include "ffmpeg_video_exporter.hpp"
#include "lyrics_document.hpp"
#include <mfapi.h>

namespace kg {

VideoExportController::~VideoExportController() {
    cancelRequested_ = true;
    if (worker_.joinable()) worker_.join();
}

bool VideoExportController::Start(VideoExportJob job, std::wstring& error) {
    if (running_) {
        error = L"Es läuft bereits ein Videoexport.";
        return false;
    }
    if (worker_.joinable()) worker_.join();
    if (job.preset.container != VideoContainer::Mp4) {
        error = L"WebM ist für v1.4 vorgesehen. Bitte MP4 verwenden.";
        return false;
    }
    const bool hasVisualTimeline = !job.visualTimeline.Empty();
    const bool hasLegacyCover = !job.coverPath.empty() && fs::exists(job.coverPath);
    if (!job.movie.path.empty()) {
        if (!fs::is_regular_file(job.movie.path) || job.movie.Frames()<=0 || fs::exists(job.outputPath)) {
            error=L"Film fehlt oder Ziel existiert bereits. Bitte ein neues Ziel wählen.";
            return false;
        }
    } else if (!fs::exists(job.audioPath) || !fs::exists(job.lyricsJsonPath) || (!hasVisualTimeline && !hasLegacyCover)) {
        error = L"Audio, Lyrics-JSON oder Bildquelle fehlt.";
        return false;
    }
    if (hasVisualTimeline) {
        for (const auto& clip : job.visualTimeline.clips) {
            if (clip.imagePath.empty() || !fs::exists(clip.imagePath)) {
                error = L"Ein Bild der visuellen Timeline fehlt: " + clip.imagePath.wstring();
                return false;
            }
        }
    }
    if (job.outputPath.empty()) {
        error = L"Kein Video-Ausgabepfad festgelegt.";
        return false;
    }
    cancelRequested_ = false;
    running_ = true;
    worker_ = std::jthread(&VideoExportController::WorkerMain, this, std::move(job));
    return true;
}

void VideoExportController::Cancel() noexcept {
    cancelRequested_ = true;
}

void VideoExportController::Post(ExportState state, double progress, std::wstring message,
                                 const fs::path& output) const {
    auto* event = new ExportProgress{state, progress, std::move(message), output};
    if (!PostMessageW(notifyWindow_, WM_KG_EXPORT_EVENT, 0, reinterpret_cast<LPARAM>(event))) delete event;
}

void VideoExportController::WorkerMain(VideoExportJob job) {
    const HRESULT comResult = CoInitializeEx(nullptr, COINIT_MULTITHREADED);
    const bool comInitialized = SUCCEEDED(comResult);
    const HRESULT mfResult = MFStartup(MF_VERSION, MFSTARTUP_LITE);
    const bool mfStarted = SUCCEEDED(mfResult);

    fs::path temporary = job.outputPath.parent_path() /
        (job.outputPath.stem().wstring() + L".tmp" + job.outputPath.extension().wstring());
    if (!job.movie.path.empty())
        temporary += L"." + std::to_wstring(GetCurrentProcessId()) + L"." + std::to_wstring(GetTickCount64()) + L".mp4";
    auto finish = [&] {
        running_ = false;
        if (mfStarted) MFShutdown();
        if (comInitialized) CoUninitialize();
    };
    auto fail = [&](std::wstring message) {
        std::error_code ec;
        fs::remove(temporary, ec);
        Post(ExportState::Error, 0.0, std::move(message), job.outputPath);
        finish();
    };
    auto cancelled = [&] {
        std::error_code ec;
        fs::remove(temporary, ec);
        Post(ExportState::Cancelled, 0.0, L"Videoexport abgebrochen.", job.outputPath);
        finish();
    };

    if (!comInitialized || !mfStarted) {
        fail(L"COM oder Media Foundation konnte im Export-Thread nicht gestartet werden.");
        return;
    }

    Post(ExportState::Preparing, 0.0, job.movie.path.empty()?L"Cover, Lyrics und Encoder werden vorbereitet …":L"FAST FFmpeg bereitet das Video vor …", job.outputPath);
    std::error_code ec;
    fs::create_directories(job.outputPath.parent_path(), ec);
    if (ec) {
        fail(L"Video-Ausgabeordner konnte nicht erstellt werden.");
        return;
    }
    fs::remove(temporary, ec);

    LyricsDocument document;
    std::wstring error;
    if (job.movie.path.empty()) {
        Post(ExportState::Preparing, 0.0, L"Lyrics-Timeline wird geladen …", job.outputPath);
        if (!document.Load(job.lyricsJsonPath, job.audioPath.parent_path(), error)) {
            fail(L"Lyrics konnten nicht geladen werden: " + error);
            return;
        }
        if (document.Duration() <= 0.0) {
            fail(L"Die Lyrics-Datei enthält keine gültige Songdauer.");
            return;
        }
    }
    const fs::path ffmpeg = FfmpegVideoExporter::FindExecutable(ExeDirectory());
    if (ffmpeg.empty()) {
        fail(L"Der schnelle FFmpeg-Renderer fehlt. Bitte Klanggeist reparieren oder neu installieren.");
        return;
    }

    Post(ExportState::Preparing, 0.0, L"FAST FFmpeg-Timeline-Renderer wird gestartet …", job.outputPath);
    VideoExportJob fastJob = job;
    fastJob.outputPath = temporary;
    FfmpegVideoExporter fastExporter;
    if (!fastExporter.Export(ffmpeg, fastJob, document, cancelRequested_,
        [&](double value, std::wstring message) {
            Post(ExportState::Rendering, value, std::move(message), job.outputPath);
        }, error)) {
        if (cancelRequested_ || error == L"CANCELLED") {
            cancelled();
            return;
        }
        fail(L"FAST Render fehlgeschlagen: " + error);
        return;
    }

    Post(ExportState::Finalizing, 1.0, L"MP4 wird atomar veröffentlicht …", job.outputPath);
    if (!MoveFileExW(temporary.c_str(), job.outputPath.c_str(),
                     (job.movie.path.empty()?MOVEFILE_REPLACE_EXISTING:0) | MOVEFILE_WRITE_THROUGH)) {
        fail(L"Die fertige MP4-Datei konnte nicht an den Zielpfad verschoben werden.");
        return;
    }
    Post(ExportState::Done, 1.0, L"Video fertig: " + job.outputPath.wstring(),
         job.outputPath);
    finish();
}

} // namespace kg
