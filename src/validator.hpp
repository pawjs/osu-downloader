#pragma once
#include <string>
struct ValidationResult { bool ok=false; bool html=false; std::string reason; };
ValidationResult validateOsz(const std::wstring& path);