#pragma once

#include <Windows.h>

#include <filesystem>
#include <string>

inline std::filesystem::path getModuleDirectory() {
  HMODULE module = nullptr;
  GetModuleHandleExW(
      GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS |
          GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
      reinterpret_cast<LPCWSTR>(&getModuleDirectory), &module);

  wchar_t path[MAX_PATH];
  GetModuleFileNameW(module, path, MAX_PATH);
  return std::filesystem::path(path).parent_path();
}

inline std::string resolveResourcePath(const std::string &relativePath) {
  std::filesystem::path path(relativePath);
  if (path.is_absolute()) {
    return relativePath;
  }

  static const std::filesystem::path moduleDir = getModuleDirectory();
  return (moduleDir / path).string();
}
