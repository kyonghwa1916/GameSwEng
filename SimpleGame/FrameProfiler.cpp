#include "stdafx.h"
#include "FrameProfiler.h"
#include "RuntimePaths.h"
#include <algorithm>
#include <cstdio>
#include <cwchar>
#include <iomanip>
#include <locale>

namespace game
{
void FrameProfiler::Initialize(const std::wstring &baseDirectory)
{
    sessionStart_ = Clock::now();
    const auto directory = baseDirectory + L"/performance_logs";
    if (!EnsureDirectory(directory))
    {
        std::printf("[성능] 로그 디렉터리를 만들 수 없어 콘솔 출력만 사용합니다.\n");
        return;
    }

    SYSTEMTIME time;
    GetLocalTime(&time);
    wchar_t session[128];
    swprintf_s(session,
               L"/%04u%02u%02u_%02u%02u%02u_%03u_%lu",
               time.wYear,
               time.wMonth,
               time.wDay,
               time.wHour,
               time.wMinute,
               time.wSecond,
               time.wMilliseconds,
               GetCurrentProcessId());
    const auto prefix = directory + session;
    frames_.open((prefix + L"_frames.csv").c_str());
    events_.open((prefix + L"_events.log").c_str());
    summaries_.open((prefix + L"_summary.csv").c_str());
    frames_.imbue(std::locale::classic());
    summaries_.imbue(std::locale::classic());
    frames_ << std::fixed << std::setprecision(6);
    summaries_ << std::fixed << std::setprecision(6);
    wchar_t detailMode[8] = {};
    GetEnvironmentVariableW(L"GAME_PROFILE_DETAILS", detailMode, 8);
    detailed_ = static_cast<bool>(frames_) && std::wcscmp(detailMode, L"0") != 0;

    frames_
        << "frame,elapsed_s,frame_interval_ms,display_callback_ms,world_cpu_ms,post_cpu_ms,"
           "overlay_cpu_ms,swap_cpu_ms,draw_calls,world_batches,overlay_batches,post_draws,"
           "rectangles,mesh_instances,upload_bytes,max_batch,flush_end,flush_text,flush_capacity,"
           "glyph_list_calls,cache_hits_total,cache_loads_total,cache_builds_total,"
           "cache_invalid_total,cache_writes_total,cache_failures_total,cache_resident_bytes,"
           "district,tutorial,rain,post_fx,memory,width,height\n";
    summaries_ << "elapsed_s,frames,window_s,fps,draws_per_frame_avg,draws_min,draws_max\n";
    std::printf("[성능] 분석 로그 위치: %s\n", Utf8Path(directory).c_str());
    if (!frames_ || !events_ || !summaries_)
    {
        std::printf("[성능] 일부 로그 파일을 열지 못했습니다. 콘솔 계측은 계속합니다.\n");
    }
    Event("session_start schema=1 build=" __DATE__ " " __TIME__
          " detail_limit_bytes=268435456 timings=cpu_wall_clock");
    Event(std::string("detailed_frames=") + (detailed_ ? "enabled" : "disabled"));
}

void FrameProfiler::Event(const std::string &message)
{
    if (!events_.is_open() || !events_)
    {
        return;
    }
    events_ << std::chrono::duration<double>(Clock::now() - sessionStart_).count() << " " << message
            << "\n";
    events_.flush();
}

void FrameProfiler::BeginFrame()
{
    frameStart_ = Clock::now();
    frameDrawCalls_ = 0;
    textCalls_ = 0;
    if (!started_)
    {
        intervalStart_ = frameStart_;
        started_ = true;
    }
}

void FrameProfiler::RecordDrawCall()
{
    ++frameDrawCalls_;
}

void FrameProfiler::RecordTextCall()
{
    ++textCalls_;
}

void FrameProfiler::EndFrame(const BatchStats &batch,
                             const MeshCacheStats &cache,
                             const FrameContext &context)
{
    const auto now = Clock::now();
    const double elapsed = std::chrono::duration<double>(now - sessionStart_).count();
    const double callbackMs = std::chrono::duration<double, std::milli>(now - frameStart_).count();
    const double frameMs =
        havePreviousEnd_ ? std::chrono::duration<double, std::milli>(now - previousEnd_).count()
                         : callbackMs;
    previousEnd_ = now;
    havePreviousEnd_ = true;

    const std::uint64_t draws = frameDrawCalls_ + batch.batches;
    ++frameNumber_;
    if (detailed_)
    {
        frames_ << frameNumber_ << ',' << elapsed << ',' << frameMs << ',' << callbackMs << ','
                << context.worldMs << ',' << context.postMs << ',' << context.overlayMs << ','
                << context.swapMs << ',' << draws << ',' << batch.worldBatches << ','
                << batch.overlayBatches << ',' << frameDrawCalls_ << ',' << batch.rectangles << ','
                << batch.meshInstances << ',' << batch.uploadBytes << ',' << batch.maxBatch << ','
                << batch.endFlushes << ',' << batch.textFlushes << ',' << batch.capacityFlushes
                << ',' << textCalls_ << ',' << cache.hits << ',' << cache.loads << ','
                << cache.builds << ',' << cache.invalid << ',' << cache.writes << ','
                << cache.failures << ',' << cache.residentBytes << ',' << context.district << ','
                << context.tutorial << ',' << context.rain << ',' << context.postFx << ','
                << context.memory << ',' << context.width << ',' << context.height << '\n';

        // Never delete older sessions automatically. Cap detailed output for this session.
        if (!frames_)
        {
            detailed_ = false;
            Event("frame_log_stopped reason=size_limit_or_write_failure summary_continues=true");
            std::printf("[성능] 상세 프레임 로그 기록을 중단합니다(크기 제한 또는 쓰기 실패). "
                        "요약은 계속됩니다.\n");
            frames_.close();
        }
    }

    intervalMin_ = intervalFrames_ ? (std::min)(intervalMin_, draws) : draws;
    intervalMax_ = (std::max)(intervalMax_, draws);
    ++intervalFrames_;
    intervalDrawCalls_ += draws;
    const double seconds = std::chrono::duration<double>(now - intervalStart_).count();
    if (seconds < 1.0)
    {
        return;
    }

    const double fps = static_cast<double>(intervalFrames_) / seconds;
    const double average = static_cast<double>(intervalDrawCalls_) / intervalFrames_;
    std::printf("[성능] FPS %.1f | 드로우콜/프레임 %llu (최근), %.1f (평균) | "
                "월드/화면 %llu/%llu | 사각형 %llu | 전송 %llu 바이트\n",
                fps,
                static_cast<unsigned long long>(draws),
                average,
                static_cast<unsigned long long>(batch.worldBatches),
                static_cast<unsigned long long>(batch.overlayBatches),
                static_cast<unsigned long long>(batch.rectangles),
                static_cast<unsigned long long>(batch.uploadBytes));
    std::fflush(stdout);
    if (summaries_)
    {
        summaries_ << elapsed << ',' << intervalFrames_ << ',' << seconds << ',' << fps << ','
                   << average << ',' << intervalMin_ << ',' << intervalMax_ << '\n';
        summaries_.flush();
    }
    if (detailed_)
    {
        frames_.flush();
        // Checking the file position once per second avoids per-frame file seeks.
        if (!frames_ || frames_.tellp() >= std::streampos(256ll * 1024 * 1024))
        {
            detailed_ = false;
            Event("frame_log_stopped reason=size_limit_or_write_failure summary_continues=true");
            std::printf("[성능] 상세 로그 크기 제한 또는 쓰기 실패로 요약 기록만 계속합니다.\n");
            frames_.close();
        }
    }

    intervalStart_ = now;
    intervalFrames_ = intervalDrawCalls_ = intervalMin_ = intervalMax_ = 0;
}

void FrameProfiler::Shutdown()
{
    Event("session_end frames=" + std::to_string(frameNumber_));
    frames_.close();
    summaries_.close();
    events_.close();
}
} // namespace game
