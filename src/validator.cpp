#include "validator.hpp"
#include <fstream>
#include <vector>
#include <algorithm>
static unsigned u32(const unsigned char* p){return p[0]|p[1]<<8|p[2]<<16|p[3]<<24;}
ValidationResult validateOsz(const std::wstring& path){
 ValidationResult r; std::ifstream f(path,std::ios::binary); if(!f){r.reason="cannot open";return r;}
 f.seekg(0,std::ios::end); auto n=f.tellg(); if(n<22){r.reason="too small";return r;} f.seekg(0); unsigned char sig[4];f.read((char*)sig,4);
 if(sig[0]!='P'||sig[1]!='K'||sig[2]!=3||sig[3]!=4){r.html=(sig[0]=='<'||sig[0]=='P');r.reason="not ZIP (HTML/captcha or HTTP error)";return r;}
 std::vector<unsigned char> b((size_t)n);f.seekg(0);f.read((char*)b.data(),n); size_t start=b.size()>65557?b.size()-65557:0, e=SIZE_MAX;
 for(size_t i=b.size()-22;i>=start;--i){if(u32(b.data()+i)==0x06054b50){e=i;break;}if(i==0)break;}
 if(e==SIZE_MAX){r.reason="missing ZIP end record";return r;} unsigned cd=u32(b.data()+e+12), off=u32(b.data()+e+16); if((uint64_t)off+cd>b.size()){r.reason="invalid ZIP directory";return r;}
 bool osu=false; for(size_t p=off;p+46<=off+cd;){if(u32(b.data()+p)!=0x02014b50){r.reason="invalid central directory";return r;} unsigned name=b[p+28]|b[p+29]<<8, extra=b[p+30]|b[p+31]<<8, comment=b[p+32]|b[p+33]<<8; if(p+46+name+extra+comment> b.size())break; std::string s((char*)b.data()+p+46,name); if(s.size()>=4&&s.substr(s.size()-4)==".osu")osu=true;p+=46+name+extra+comment;}
 r.ok=osu; r.reason=osu?"valid OSZ with .osu":"ZIP has no .osu"; return r;
}