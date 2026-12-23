#include <settings.hpp>
#include <Windows.h>

#include <cwctype>
#include <filesystem>
#include <stdexcept>
#include <unordered_set>
#include <algorithm>
#include <cctype>


namespace
{

    /**
     * @brief Converts a UTF-8 narrow string to a wide string for use with
     *        Windows wide-character APIs and std::filesystem::path.
     *
     * On Windows, std::filesystem::path(std::string) interprets the bytes
     * as the system ANSI/ACP codepage, which corrupts multi-byte UTF-8
     * sequences.  This helper bridges the gap.
     */
    std::wstring Utf8ToWide(const std::string& utf8)
    {
        if (utf8.empty()) return {};
        const int len = MultiByteToWideChar(
            CP_UTF8, 0, utf8.c_str(), -1, nullptr, 0);
        if (len <= 1) return {};
        std::wstring result(len - 1, L'\0');
        MultiByteToWideChar(
            CP_UTF8, 0, utf8.c_str(), -1, &result[0], len);
        return result;
    }

    const std::unordered_set<std::wstring> SUPPORTED_EXTENSIONS =
    {
        L".mp4",  L".avi",  L".mkv",  L".mov",
        L".wmv",  L".webm", L".flv",  L".m4v",
        L".mpg",  L".mpeg", L".ts",   L".m2ts",
        L".ogv",  L".3gp",  L".3g2",  L".f4v",
        L".divx", L".xvid", L".vob",  L".asf",
    };


    bool isVideoExtension(const std::wstring& path)
    {
        namespace fs = std::filesystem;

        fs::path filePath(path);
        std::wstring ext = filePath.extension().wstring();

        std::transform(ext.begin(), ext.end(), ext.begin(),
            [](wchar_t c) { return static_cast<wchar_t>(std::towlower(c)); });

        return SUPPORTED_EXTENSIONS.contains(ext) || SUPPORTED_EXTENSIONS.contains(filePath.filename()); // the entire file name might just be an extension
    }


    void validateVideoPath(const std::string& path)
    {
        if (path.empty())
        {
            MessageBoxA(nullptr, "video-path is empty", "video path", MB_OK | MB_ICONINFORMATION);
            throw std::runtime_error("video-path is empty");
        }

        // Convert from UTF-8 to wide before constructing a filesystem::path.
        // On Windows, path(string) interprets bytes as ANSI/ACP, mangling
        // multi-byte UTF-8 sequences like CJK characters.
        const std::wstring widePath = Utf8ToWide(path);
        const std::filesystem::path filePath(widePath);

        if (!std::filesystem::exists(filePath))
        {
            MessageBoxA(nullptr, ("video-path does not exist: \"" + path + "\"").c_str(), "video path", MB_OK | MB_ICONINFORMATION);
            throw std::runtime_error(
                "video-path does not exist: \"" + path + "\""
            );
        }

        if (!std::filesystem::is_regular_file(filePath))
        {
            MessageBoxA(nullptr, ("video-path is not a file: \"" + path + "\"").c_str(), "video path", MB_OK | MB_ICONINFORMATION);
            throw std::runtime_error(
                "video-path is not a file: \"" + path + "\""
            );
        }

        if (!isVideoExtension(filePath.wstring()))
        {
            MessageBoxA(nullptr, ("video-path has unsupported file extension: \"" + path + "\"").c_str(), "video path", MB_OK | MB_ICONINFORMATION);
            throw std::runtime_error(
                "video-path has unsupported file extension: \"" + path + "\""
            );
        }
    }

} // namespace


Settings::Settings(const nlohmann::json& j)
{
    loadFromJson(j);
}


Settings& Settings::Instance(const nlohmann::json& j)
{
    static Settings instance(j);
    return instance;
}


void Settings::loadFromJson(const nlohmann::json& j)
{
    videoPath = j.value("video-path", "");
    validateVideoPath(videoPath);

    scalingMode = j.value("scaling-mode", "fit");

    if (scalingMode != "fit" && scalingMode != "fill")
    {
        scalingMode = "fit";
    }

    audioAmplitude = j.value("audio-amplitude", 1.0);

    if (audioAmplitude < 0.0) audioAmplitude = 0.0;
    if (audioAmplitude > 1.0) audioAmplitude = 1.0;

    audioChunkSize = j.value("audio-chunk-size", 512);
}
