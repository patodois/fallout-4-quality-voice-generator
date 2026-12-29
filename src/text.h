#pragma once
// Text: UTF-8 to and from Windows, simple key = value files, and JSON strings.
#include <algorithm>
#include <cstdint>
#include <filesystem>
#include <map>
#include <sstream>
#include <string>
#include <string_view>

#ifndef NOMINMAX
#	define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#	define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>

namespace text
{
	inline std::wstring Wide(std::string_view a_t, UINT a_page = CP_UTF8)
	{
		const int n = MultiByteToWideChar(a_page, 0, a_t.data(), static_cast<int>(a_t.size()), nullptr, 0);
		std::wstring r(static_cast<std::size_t>(n), L'\0');
		MultiByteToWideChar(a_page, 0, a_t.data(), static_cast<int>(a_t.size()), r.data(), n);
		return r;
	}
	inline std::string Utf8(std::wstring_view a_t)
	{
		const int n = WideCharToMultiByte(CP_UTF8, 0, a_t.data(), static_cast<int>(a_t.size()), nullptr, 0, nullptr, nullptr);
		std::string r(static_cast<std::size_t>(n), '\0');
		WideCharToMultiByte(CP_UTF8, 0, a_t.data(), static_cast<int>(a_t.size()), r.data(), n, nullptr, nullptr);
		return r;
	}

	inline std::string Lower(std::string a_t)
	{
		for (auto& c : a_t) {
			c = static_cast<char>(c >= 'A' && c <= 'Z' ? c + 32 : c);
		}
		return a_t;
	}

	// The game's texts are UTF-8 or, in older files, the western page of Windows. Comes back as UTF-8, on a single line.
	inline std::string FromGame(std::string_view a_t)
	{
		const bool utf8 = !MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, a_t.data(), static_cast<int>(a_t.size()), nullptr, 0) ? a_t.empty() : true;
		return utf8 ? std::string(a_t) : Utf8(Wide(a_t, 1252));
	}

	// Single spaces, none at the ends. What the voice reads has no line breaks.
	inline std::string Tidy(std::string_view a_t)
	{
		std::string r;
		for (const char c : a_t) {
			if (static_cast<unsigned char>(c) > 0x20) {
				r += c;
			} else if (!r.empty() && r.back() != ' ') {
				r += ' ';
			}
		}
		if (r.ends_with(' ')) {
			r.pop_back();
		}
		return r;
	}

	// How many characters a person sees, not how many bytes.
	inline std::size_t Letters(std::string_view a_t)
	{
		return static_cast<std::size_t>(std::count_if(a_t.begin(), a_t.end(), [](char c) { return (c & 0xC0) != 0x80; }));
	}

	using Pairs = std::map<std::string, std::string>;
	// "key = value", one per line. A line starting with ; or # is a note.
	inline Pairs ReadPairs(const std::string& a_t)
	{
		Pairs r;
		std::istringstream f(a_t.starts_with("\xEF\xBB\xBF") ? a_t.substr(3) : a_t);
		for (std::string l; std::getline(f, l);) {
			const auto i = l.find('=');
			if (i == l.npos || l.starts_with(';') || l.starts_with('#')) {
				continue;
			}
			r[Lower(Tidy(l.substr(0, i)))] = Tidy(l.substr(i + 1));
		}
		return r;
	}

	inline std::string Quotes(std::string_view a_t)
	{
		static constexpr char HEX[] = "0123456789abcdef";
		std::string r = "\"";
		for (const char ch : a_t) {
			const auto c = static_cast<unsigned char>(ch);
			if (c == '"' || c == '\\') {
				r += '\\';
				r += ch;
			} else if (c < 0x20) {
				r += "\\u00";
				r += HEX[c >> 4];
				r += HEX[c & 15];
			} else {
				r += ch;
			}
		}
		return r + '"';
	}
}
