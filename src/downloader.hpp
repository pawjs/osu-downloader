#pragma once
#include "http_client.hpp"
#include "validator.hpp"
#include <filesystem>
#include <functional>
#include <fstream>
#include <set>
namespace fs=std::filesystem;
struct DownloadOptions { fs::path folder; std::wstring mirror=L"auto"; HttpOptions http; };
class Downloader {
public:
 explicit Downloader(DownloadOptions o): opt_(std::move(o)) { fs::create_directories(opt_.folder); fs::create_directories(L"logs"); }
 std::vector<int> collection(int id, std::wstring& diagnostic);
 bool download(int setId, std::wstring& message, std::function<void(int)> progress={});
 bool diagnostic(int setId, const std::vector<int>& collectionIds, std::wstring& out);
private: DownloadOptions opt_; void log(const std::wstring& s) const; std::vector<std::wstring> urls(int id) const;
};