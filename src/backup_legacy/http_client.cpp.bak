#include "http_client.hpp"
#include <windows.h>
#include <winhttp.h>
#include <algorithm>

static std::wstring header(HINTERNET r, const wchar_t* name) {
    DWORD n=0; WinHttpQueryHeaders(r, WINHTTP_QUERY_CUSTOM, name, nullptr, &n, nullptr);
    if (GetLastError()!=ERROR_INSUFFICIENT_BUFFER) return {};
    std::wstring v(n/sizeof(wchar_t), L'\0');
    if (!WinHttpQueryHeaders(r, WINHTTP_QUERY_CUSTOM, name, v.data(), &n, nullptr)) return {};
    if (!v.empty() && v.back()==L'\0') v.pop_back(); return v;
}
HttpResponse HttpClient::get(const std::wstring& url) const {
    HttpResponse out;
    URL_COMPONENTS c{}; c.dwStructSize=sizeof(c); wchar_t host[256]{}, path[4096]{};
    c.lpszHostName=host; c.dwHostNameLength=256; c.lpszUrlPath=path; c.dwUrlPathLength=4096;
    if (!WinHttpCrackUrl(url.c_str(),0,0,&c)) { out.error=L"invalid URL"; return out; }
    for(int attempt=0; attempt<=options_.retries; ++attempt) {
        DWORD access=WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY; WINHTTP_PROXY_INFO pi{}; bool hasProxy=false;
        if (!options_.proxy.empty()) { access=WINHTTP_ACCESS_TYPE_NAMED_PROXY; pi.dwAccessType=access; pi.lpszProxy=const_cast<wchar_t*>(options_.proxy.c_str()); hasProxy=true; }
        HINTERNET ses=WinHttpOpen(L"OsuDownloader/1.0",access,nullptr,nullptr,0); if(!ses){out.error=L"WinHttpOpen";continue;}
        if(hasProxy) WinHttpSetOption(ses,WINHTTP_OPTION_PROXY,&pi,sizeof(pi));
        WinHttpSetTimeouts(ses,options_.timeoutMs,options_.timeoutMs,options_.timeoutMs,options_.timeoutMs);
        HINTERNET con=WinHttpConnect(ses,host,c.nPort,0); HINTERNET req=nullptr;
        if(con) req=WinHttpOpenRequest(con,L"GET",path,nullptr,WINHTTP_NO_REFERER,WINHTTP_DEFAULT_ACCEPT_TYPES, c.nScheme==INTERNET_SCHEME_HTTPS?WINHTTP_FLAG_SECURE:0);
        bool ok=req && WinHttpSendRequest(req,WINHTTP_NO_ADDITIONAL_HEADERS,0,nullptr,0,0,0) && WinHttpReceiveResponse(req,nullptr);
        if(ok){ out.status=0; DWORD sz=sizeof(out.status); WinHttpQueryHeaders(req,WINHTTP_QUERY_STATUS_CODE|WINHTTP_QUERY_FLAG_NUMBER,nullptr,&out.status,&sz,nullptr); out.contentType=header(req,L"Content-Type");
            DWORD hs=0; WinHttpQueryHeaders(req,WINHTTP_QUERY_RAW_HEADERS_CRLF,nullptr,nullptr,&hs,nullptr); if(GetLastError()==ERROR_INSUFFICIENT_BUFFER){std::wstring h(hs/sizeof(wchar_t),L'\0'); if(WinHttpQueryHeaders(req,WINHTTP_QUERY_RAW_HEADERS_CRLF,nullptr,h.data(),&hs,nullptr)) out.headers[L"raw"]=h;}
            unsigned char buf[16384]; DWORD got=0; while(WinHttpReadData(req,buf,sizeof(buf),&got)&&got) out.body.insert(out.body.end(),buf,buf+got);
            WinHttpCloseHandle(req); if(con)WinHttpCloseHandle(con); WinHttpCloseHandle(ses); return out;
        }
        out.error=L"request failed"; if(req)WinHttpCloseHandle(req); if(con)WinHttpCloseHandle(con); WinHttpCloseHandle(ses); Sleep(250*(attempt+1));
    } return out;
}