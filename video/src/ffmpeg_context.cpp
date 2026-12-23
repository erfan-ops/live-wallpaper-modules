#include <ffmpeg_context.hpp>

#include <cstdio>
#include <Windows.h>
#include <algorithm>

// ── UTF-8 path helper ──

/**
 * @brief Converts a UTF-8 path to a wide string for use with Windows APIs.
 *
 * FFmpeg's `avformat_open_input()` on Windows interprets narrow strings as
 * the system ANSI codepage, which corrupts multi-byte UTF-8 sequences.
 * To work around this, we convert to a wide string first, then use
 * `GetShortPathNameW()` to obtain an ASCII-safe alias when the path
 * contains non-ASCII characters.  If short-name generation is unavailable
 * (e.g. disabled for the volume), we fall back to giving FFmpeg the
 * original UTF-8 bytes — recent FFmpeg builds (5.0+) detect UTF-8 paths
 * via `AreFileApisANSI()` on Windows 10 1903+.
 */
static std::string WidePathForFFmpeg(const std::wstring& wide)
{
    // Try short‑path first (safe for any FFmpeg version).
    const DWORD shortLen = GetShortPathNameW(wide.c_str(), nullptr, 0);
    if (shortLen > 0) {
        std::wstring shortPath(shortLen, L'\0');
        const DWORD actual = GetShortPathNameW(
            wide.c_str(), &shortPath[0], shortLen);
        if (actual > 0 && actual < shortLen) {
            shortPath.resize(actual);
            // Convert back to narrow — short paths are always ASCII.
            const int narrowLen = WideCharToMultiByte(
                CP_UTF8, 0, shortPath.c_str(), -1, nullptr, 0, nullptr, nullptr);
            if (narrowLen > 1) {
                std::string result(narrowLen - 1, '\0');
                WideCharToMultiByte(
                    CP_UTF8, 0, shortPath.c_str(), -1,
                    &result[0], narrowLen, nullptr, nullptr);
                return result;
            }
        }
    }

    // Fallback: keep the UTF‑8 bytes.  FFmpeg ≥ 5.0 on Windows 10 1903+
    // handles these natively; older builds may fail on non‑ASCII paths.
    const int narrowLen = WideCharToMultiByte(
        CP_UTF8, 0, wide.c_str(), -1, nullptr, 0, nullptr, nullptr);
    if (narrowLen > 1) {
        std::string result(narrowLen - 1, '\0');
        WideCharToMultiByte(
            CP_UTF8, 0, wide.c_str(), -1,
            &result[0], narrowLen, nullptr, nullptr);
        return result;
    }
    return {};
}


FFmpegContext::FFmpegContext()
    : formatContext_(nullptr)
    , codecContext_(nullptr)
    , videoStream_(nullptr)
    , codec_(nullptr)
    , videoStreamIndex_(-1)
    , hwDeviceCtx_(nullptr)
    , usesHwDecoding_(false)
{
}


FFmpegContext::~FFmpegContext()
{
    close();
}


bool FFmpegContext::open(const std::string& path)
{
    close();

    // If the path contains non-ASCII bytes, convert through wide so
    // FFmpeg receives a clean path it can open on Windows.
    const bool hasNonAscii = std::any_of(
        path.begin(), path.end(),
        [](char c) { return static_cast<unsigned char>(c) > 127; });

    std::string openPath = path;  // default: use as-is (ASCII or fallback)

    if (hasNonAscii) {
        // Proper UTF-8 → wide conversion.
        const int wideLen = MultiByteToWideChar(
            CP_UTF8, 0, path.c_str(), -1, nullptr, 0);
        if (wideLen > 1) {
            std::wstring wide(wideLen - 1, L'\0');
            MultiByteToWideChar(
                CP_UTF8, 0, path.c_str(), -1, &wide[0], wideLen);
            openPath = WidePathForFFmpeg(wide);
        }
    }

    if (avformat_open_input(
            &formatContext_, openPath.c_str(), nullptr, nullptr) < 0)
    {
        return false;
    }

    if (avformat_find_stream_info(formatContext_, nullptr) < 0)
    {
        close();
        return false;
    }

    videoStreamIndex_ = av_find_best_stream(
        formatContext_, AVMEDIA_TYPE_VIDEO, -1, -1, &codec_, 0
    );

    if (videoStreamIndex_ < 0)
    {
        close();
        return false;
    }

    videoStream_ = formatContext_->streams[videoStreamIndex_];

    codecContext_ = avcodec_alloc_context3(codec_);
    if (!codecContext_)
    {
        close();
        return false;
    }

    if (avcodec_parameters_to_context(codecContext_, videoStream_->codecpar) < 0)
    {
        close();
        return false;
    }

    codecContext_->pkt_timebase = videoStream_->time_base;

    if (tryInitHardwareDevice())
    {
        if (tryOpenCodec())
        {
            usesHwDecoding_ = true;
            return true;
        }

        av_buffer_unref(&hwDeviceCtx_);
        hwDeviceCtx_ = nullptr;
        codecContext_->hw_device_ctx = nullptr;
    }

    if (tryOpenCodec())
    {
        return true;
    }

    close();
    return false;
}


bool FFmpegContext::tryInitHardwareDevice()
{
    int err = av_hwdevice_ctx_create(
        &hwDeviceCtx_,
        AV_HWDEVICE_TYPE_D3D11VA,
        nullptr,
        nullptr,
        0
    );

    if (err < 0)
    {
        hwDeviceCtx_ = nullptr;
        return false;
    }

    codecContext_->hw_device_ctx = av_buffer_ref(hwDeviceCtx_);
    if (!codecContext_->hw_device_ctx)
    {
        av_buffer_unref(&hwDeviceCtx_);
        hwDeviceCtx_ = nullptr;
        return false;
    }

    return true;
}


bool FFmpegContext::tryOpenCodec()
{
    return avcodec_open2(codecContext_, codec_, nullptr) >= 0;
}


void FFmpegContext::close()
{
    if (codecContext_)
    {
        avcodec_free_context(&codecContext_);
        codecContext_ = nullptr;
    }

    if (hwDeviceCtx_)
    {
        av_buffer_unref(&hwDeviceCtx_);
        hwDeviceCtx_ = nullptr;
    }

    if (formatContext_)
    {
        avformat_close_input(&formatContext_);
        formatContext_ = nullptr;
    }

    videoStream_ = nullptr;
    codec_ = nullptr;
    videoStreamIndex_ = -1;
    usesHwDecoding_ = false;
}


AVFormatContext* FFmpegContext::format()
{
    return formatContext_;
}


const AVFormatContext* FFmpegContext::format() const
{
    return formatContext_;
}


AVCodecContext* FFmpegContext::codec()
{
    return codecContext_;
}


const AVCodecContext* FFmpegContext::codec() const
{
    return codecContext_;
}


AVStream* FFmpegContext::stream()
{
    return videoStream_;
}


const AVStream* FFmpegContext::stream() const
{
    return videoStream_;
}


int FFmpegContext::streamIndex() const
{
    return videoStreamIndex_;
}


AVBufferRef* FFmpegContext::hwDeviceContext() const
{
    return hwDeviceCtx_;
}


bool FFmpegContext::usesHardwareDecoding() const
{
    return usesHwDecoding_;
}
