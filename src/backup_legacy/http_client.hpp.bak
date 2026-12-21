#pragma once
#include <windows.h>
#include <winhttp.h>
#include <string>
#include <map>
#include <vector>
#include <utility>
struct HttpResponse { DWORD status = 0; std::wstring contentType; std::map<std::wstring,std::wstring> headers; std::vector<unsigned char> body; std::wstring error; };
struct HttpOptions { std::wstring proxy; int timeoutMs=20000; int retries=2; };
class HttpClient { public: explicit HttpClient(HttpOptions o={}): options_(std::move(o)) {} HttpResponse get(const std::wstring& url) const; private: HttpOptions options_; };