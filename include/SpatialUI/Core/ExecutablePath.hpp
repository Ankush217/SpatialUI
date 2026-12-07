#pragma once
#include <filesystem>
#include <string>
#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

namespace spatialui::core {
inline std::filesystem::path executableDirectory(const char* arg) {
 namespace fs=std::filesystem;
#ifdef _WIN32
 // The loader supplies the absolute UTF-16 path even when argv[0] is bare.
 std::wstring buffer(512,L'\0');
 while(buffer.size()<=32768){
  const auto n=GetModuleFileNameW(nullptr,buffer.data(),static_cast<DWORD>(buffer.size()));
  if(!n)break;
  if(n<buffer.size()){buffer.resize(n);return fs::path(buffer).parent_path();}
  buffer.resize(buffer.size()*2);
 }
#elif defined(__linux__)
 std::error_code ec;
 auto path=fs::read_symlink("/proc/self/exe",ec);
 if(!ec)return path.parent_path();
#endif
 return arg&&*arg?fs::absolute(arg).parent_path():fs::current_path();
}
}
