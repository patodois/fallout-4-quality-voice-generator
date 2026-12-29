#pragma once
// Reads the player's own copy of Fallout 4: who speaks, what each line says and the recording of it. Nothing is ever written there.
//   the archives (.ba2)   Sound\Voice\<plugin>\<voice type>\<form>_<number>.fuz and Strings\<plugin>_<language>.ILSTRINGS
//   the plugins (.esm)    INFO = a line and its sentences, VTYP = a voice type, NPC_ = who has it
// Only the official files are read, those of the base game and its add-ons: the voices of a mod belong to who made it.
#include "inflate.h"
#include "text.h"
#include "xwm.h"

#include <functional>
#include <memory>
#include <set>
#include <unordered_map>
#include <vector>

namespace game
{
	namespace fs = std::filesystem;

	// A whole file seen as text, without loading it: Windows brings only the parts that are looked at.
	class Mapped
	{
	public:
		explicit Mapped(const fs::path& a_p)
		{
			const auto f = CreateFileW(a_p.c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr, OPEN_EXISTING, 0, nullptr);
			if (f == INVALID_HANDLE_VALUE) {
				return;
			}
			LARGE_INTEGER n{};
			GetFileSizeEx(f, &n);
			if (const auto m = n.QuadPart ? CreateFileMappingW(f, nullptr, PAGE_READONLY, 0, 0, nullptr) : nullptr) {
				data = static_cast<const char*>(MapViewOfFile(m, FILE_MAP_READ, 0, 0, 0));
				size = data ? static_cast<std::size_t>(n.QuadPart) : 0;
				CloseHandle(m);
			}
			CloseHandle(f);
		}
		~Mapped()
		{
			if (data) {
				UnmapViewOfFile(data);
			}
		}
		Mapped(const Mapped&) = delete;
		Mapped& operator=(const Mapped&) = delete;
		std::string_view All() const { return { data, size }; }

	private:
		const char* data{ nullptr };
		std::size_t size{ 0 };
	};

	template <class T>
	T Get(std::string_view a_b, std::size_t a_i)
	{
		T v{};
		if (a_i <= a_b.size() && a_b.size() - a_i >= sizeof(T)) {
			std::memcpy(&v, a_b.data() + a_i, sizeof(T));
		}
		return v;
	}
	inline std::uint32_t U4(std::string_view a_b, std::size_t a_i) { return Get<std::uint32_t>(a_b, a_i); }
	inline std::string_view Part(std::string_view a_b, std::size_t a_i, std::size_t a_n) { return a_i <= a_b.size() ? a_b.substr(a_i, a_n) : std::string_view{}; }

	// ------------------------------------------------------------ archives
	struct Entry
	{
		std::string_view stored;
		std::uint32_t size{ 0 };
		bool packed{ false };
		std::string Read() const { return packed ? inflate::Open(stored, size) : std::string(stored); }
	};

	// a_each receives the name of every file inside, in lowercase, and the file.
	inline bool Archive(std::string_view a_b, const std::function<void(const std::string&, const std::string&, const Entry&)>& a_each)
	{
		if (!a_b.starts_with("BTDX") || Part(a_b, 8, 4) != "GNRL") {
			return false;  // textures have another shape, and no voice
		}
		const auto n = U4(a_b, 12);
		auto name = static_cast<std::size_t>(Get<std::uint64_t>(a_b, 16));
		for (std::size_t i = 0; i < n; ++i) {
			const std::size_t e = 24 + i * 36;
			const auto t = Part(a_b, name + 2, Get<std::uint16_t>(a_b, name));
			name += 2 + t.size();
			if (t.empty()) {
				return false;
			}
			const auto packed = U4(a_b, e + 24), size = U4(a_b, e + 28);
			std::string called(t);
			std::replace(called.begin(), called.end(), '/', '\\');
			a_each(text::Lower(called), called, Entry{ Part(a_b, static_cast<std::size_t>(Get<std::uint64_t>(a_b, e + 16)), packed ? packed : size), size, packed != 0 });
		}
		return true;
	}

	// ------------------------------------------------------------ texts
	class Strings
	{
	public:
		Strings() = default;
		Strings(std::string a_b, bool a_sized) :
			b(std::move(a_b)), sized(a_sized)
		{
			const std::size_t n = U4(b, 0);
			if (8 + n * 8 > b.size()) {
				return;
			}
			for (std::size_t i = 0; i < n; ++i) {
				where[U4(b, 8 + i * 8)] = 8 + n * 8 + U4(b, 12 + i * 8);
			}
		}
		std::string Of(std::uint32_t a_id) const
		{
			const auto i = where.find(a_id);
			if (i == where.end() || i->second >= b.size()) {
				return {};
			}
			auto t = std::string_view(b).substr(i->second);
			t = sized ? Part(t, 4, U4(t, 0)) : t;
			return text::Tidy(text::FromGame(t.substr(0, t.find('\0'))));
		}

	private:
		std::string b;
		bool sized{ false };
		std::unordered_map<std::uint32_t, std::size_t> where;
	};

	// ------------------------------------------------------------ plugins
	struct Record
	{
		std::string_view kind, data;
		std::uint32_t flags, form;
	};

	// The records of the wanted groups, whatever is inside them. a_want: the four letters of each, together.
	inline void Records(std::string_view a_b, std::string_view a_want, const std::function<void(const Record&)>& a_each)
	{
		const std::function<void(std::size_t, std::size_t, bool)> walk = [&](std::size_t i, std::size_t a_end, bool a_top) {
			while (i + 24 <= a_end) {
				const auto kind = a_b.substr(i, 4);
				const std::size_t n = U4(a_b, i + 4);
				if (kind == "GRUP") {
					if (n < 24 || i + n > a_end) {
						return;
					}
					if (!a_top || a_want.find(a_b.substr(i + 8, 4)) != a_want.npos) {
						walk(i + 24, i + n, false);
					}
					i += n;
				} else {
					if (i + 24 + n > a_end) {
						return;
					}
					a_each({ kind, a_b.substr(i + 24, n), U4(a_b, i + 8), U4(a_b, i + 12) });
					i += 24 + n;
				}
			}
		};
		walk(0, a_b.size(), true);
	}
	inline void Fields(const Record& a_r, const std::function<void(std::string_view, std::string_view)>& a_each)
	{
		std::string opened;
		auto b = a_r.data;
		if (a_r.flags & 0x40000) {
			opened = inflate::Open(Part(b, 4, b.npos), U4(b, 0));
			b = opened;
		}
		std::size_t big = 0;
		for (std::size_t i = 0; i + 6 <= b.size();) {
			const auto kind = b.substr(i, 4);
			std::size_t n = Get<std::uint16_t>(b, i + 4);
			i += 6;
			if (kind == "XXXX") {
				big = U4(b, i);
			} else {
				n = big ? std::exchange(big, 0) : n;
				a_each(kind, Part(b, i, n));
			}
			i += n;
		}
	}
	inline std::string_view Plain(std::string_view a_t) { return a_t.substr(0, a_t.find('\0')); }

	// ------------------------------------------------------------ the library
	struct Line
	{
		std::uint32_t form;    // without the number of the plugin
		std::uint8_t number;   // which sentence of the line
		std::uint8_t plugin;
		Entry file;
		std::string says;
		float seconds{ -1 };  // -1 = not measured yet
		std::string Name() const
		{
			char t[16]{};
			std::snprintf(t, sizeof(t), "%08X_%u", form, static_cast<unsigned>(number));
			return t;
		}
	};
	struct Voice
	{
		std::string type;                // the folder of its recordings, as the game writes it
		std::string label;               // what a person reads
		std::vector<std::string> names;  // who has it
		std::vector<Line> lines;
	};

	// Length without decoding: the last number of "dpds" is how many bytes of sound there are.
	inline float Seconds(const Entry& a_f)
	{
		if (a_f.packed) {
			return xwm::Read(a_f.Read()).SecondsOf();
		}
		const auto b = xwm::WithoutLips(a_f.stored);
		std::uint32_t rate = 0, channels = 0, bytes = 0;
		for (std::size_t i = 12; b.starts_with("RIFF") && i + 8 <= b.size();) {
			const auto kind = b.substr(i, 4);
			const std::size_t n = U4(b, i + 4);
			if (kind == "fmt ") {
				channels = Get<std::uint16_t>(b, i + 10);
				rate = U4(b, i + 12);
			} else if (kind == "dpds" && n >= 4) {
				bytes = U4(b, i + 8 + n - 4);
			}
			if (rate && bytes) {
				break;
			}
			i += 8 + n + (n & 1);
		}
		return rate && channels ? static_cast<float>(bytes) / static_cast<float>(rate * channels * 2) : 0.0F;
	}

	// A line the voice can learn from says words, and only words.
	inline bool Teaches(std::string_view a_t)
	{
		if (a_t.find_first_of("<>[]{}*") != a_t.npos) {
			return false;
		}
		std::size_t letters = 0;
		int inside = 0;
		for (const char c : a_t) {
			inside += c == '(' ? 1 : c == ')' ? -1 : 0;
			letters += !inside && ((c | 32) >= 'a' && (c | 32) <= 'z');
		}
		return letters >= 6 && a_t.find('(') == a_t.npos;
	}

	// "NPCFPiper" -> "Piper", "DLC04NPCMGage" -> "Gage", "MaleEvenToned" -> "Male Even Toned".
	inline std::string Readable(std::string a_t)
	{
		if (a_t.starts_with("DLC") && a_t.size() > 5 && isdigit(static_cast<unsigned char>(a_t[3]))) {
			a_t.erase(0, 5);
		}
		for (const auto* p : { "NPCF", "NPCM", "NPC", "Cr" }) {
			const auto n = std::strlen(p);
			if (a_t.size() > n + 1 && a_t.starts_with(p) && isupper(static_cast<unsigned char>(a_t[n]))) {
				a_t.erase(0, n);
				break;
			}
		}
		if (a_t.size() > 7 && a_t.ends_with("Voice")) {
			a_t.erase(a_t.size() - 5);
		}
		std::string r;
		for (std::size_t i = 0; i < a_t.size(); ++i) {
			const auto up = [&](std::size_t k) { return k < a_t.size() && isupper(static_cast<unsigned char>(a_t[k])); };
			const auto digit = [&](std::size_t k) { return k < a_t.size() && isdigit(static_cast<unsigned char>(a_t[k])); };
			if (i && ((up(i) && (!up(i - 1) || (i + 1 < a_t.size() && !up(i + 1) && !digit(i + 1)))) || (digit(i) && !digit(i - 1)))) {
				r += ' ';
			}
			r += a_t[i] == '_' ? ' ' : a_t[i];
		}
		return text::Tidy(r);
	}

	// The game folder, from whatever the person points at: the folder itself or its Data. Empty = it is not Fallout 4.
	inline fs::path Folder(const fs::path& a_p)
	{
		std::error_code ec;
		for (const auto& p : { a_p, a_p.parent_path() }) {
			if (!p.empty() && fs::exists(p / "Data" / "Fallout4.esm", ec)) {
				return p;
			}
		}
		return {};
	}

	// The same, and also one level below: the person may point at the folder that holds all the games.
	inline fs::path Near(const fs::path& a_p)
	{
		auto r = Folder(a_p);
		std::error_code ec;
		for (fs::directory_iterator i(a_p, fs::directory_options::skip_permission_denied, ec), end; r.empty() && !ec && i != end; i.increment(ec)) {
			std::error_code own;
			if (i->is_directory(own) && fs::exists(i->path() / "Data" / "Fallout4.esm", own)) {
				r = i->path();
			}
		}
		return r;
	}

	struct Library
	{
		fs::path folder;
		std::vector<std::string> plugins;
		std::vector<Voice> voices;  // in alphabetical order
		std::vector<std::unique_ptr<Mapped>> open;

		// Which voices have this in the name, the voice type or who has it. An exact match comes alone.
		std::vector<const Voice*> Find(const std::string& a_t) const
		{
			const auto t = text::Lower(a_t);
			std::vector<const Voice*> r;
			for (const auto& v : voices) {
				if (text::Lower(v.type) == t || text::Lower(v.label) == t) {
					return { &v };
				}
			}
			for (const auto& v : voices) {
				if (text::Lower(v.label).find(t) != t.npos || text::Lower(v.type).find(t) != t.npos || std::any_of(v.names.begin(), v.names.end(), [&](const auto& n) { return text::Lower(n).find(t) != n.npos; })) {
					r.push_back(&v);
				}
			}
			return r;
		}
	};

	// Everything, in a second or two. False = a_error says why.
	inline bool Load(const fs::path& a_folder, Library& a_r, std::string& a_error)
	{
		a_r = {};
		a_r.folder = Folder(a_folder);
		if (a_r.folder.empty()) {
			a_error = "Fallout4.esm was not found. Choose the folder where Fallout 4 is installed.";
			return false;
		}
		const auto data = a_r.folder / "Data";
		std::error_code ec;
		std::vector<fs::path> archives;
		for (const auto& d : fs::directory_iterator(data, ec)) {
			const auto n = text::Lower(text::Utf8(d.path().filename().wstring()));
			if (n == "fallout4.esm" || (n.starts_with("dlc") && n.ends_with(".esm")) || (n.starts_with("cc") && (n.ends_with(".esm") || n.ends_with(".esl")))) {
				a_r.plugins.push_back(text::Utf8(d.path().filename().wstring()));
			} else if (n.ends_with(".ba2") && (n.starts_with("fallout4 - ") || n.starts_with("dlc") || n.starts_with("cc")) && n.find("textures") == n.npos) {
				archives.push_back(d.path());
			}
		}
		std::sort(a_r.plugins.begin(), a_r.plugins.end(), [](const auto& a, const auto& b) {
			const auto k = [](const std::string& s) { const auto l = text::Lower(s); return (l[0] == 'f' ? "0" : l[0] == 'd' ? "1" : "2") + l; };
			return k(a) < k(b);
		});
		std::unordered_map<std::string, std::uint8_t> number;
		for (std::size_t i = 0; i < a_r.plugins.size() && i < 250; ++i) {
			number[text::Lower(a_r.plugins[i])] = static_cast<std::uint8_t>(i);
		}

		// The recordings, and the texts in each language.
		std::map<std::string, Voice> byType;
		std::map<std::string, Entry> texts;
		std::set<std::uint64_t> have;
		for (const auto& p : archives) {
			auto m = std::make_unique<Mapped>(p);
			bool useful = false;
			Archive(m->All(), [&](const std::string& a_low, const std::string& a_name, const Entry& a_e) {
				if (a_low.starts_with("strings\\")) {
					texts[a_low.substr(8)] = a_e;
					useful = true;
					return;
				}
				if (!a_low.starts_with("sound\\voice\\") || !(a_low.ends_with(".fuz") || a_low.ends_with(".xwm"))) {
					return;
				}
				const auto i = a_low.find('\\', 12), j = i == a_low.npos ? i : a_low.find('\\', i + 1);
				if (j == a_low.npos || a_low.size() < j + 15 || a_low[j + 9] != '_') {
					return;
				}
				const auto k = number.find(a_low.substr(12, i - 12));
				char* end = nullptr;
				const auto form = std::strtoul(a_low.substr(j + 1, 8).c_str(), &end, 16);
				if (k == number.end() || *end) {
					return;
				}
				const auto type = a_low.substr(i + 1, j - i - 1);
				auto& v = byType[type];
				if (v.type.empty()) {
					v.type = a_name.substr(i + 1, j - i - 1);
				}
				v.lines.push_back({ static_cast<std::uint32_t>(form & 0xFFFFFF), static_cast<std::uint8_t>(std::strtoul(a_low.c_str() + j + 10, nullptr, 10)), k->second, a_e, {} });
				useful = true;
			});
			if (useful) {
				a_r.open.push_back(std::move(m));
			}
		}
		if (byType.empty()) {
			a_error = "The voice files of the game were not found. \"Fallout4 - Voices.ba2\" has to be in its Data folder.";
			return false;
		}
		std::string language = "en";
		if (!texts.contains("fallout4_en.ilstrings")) {
			for (const auto& [n, e] : texts) {
				if (n.starts_with("fallout4_") && n.ends_with(".ilstrings")) {
					language = n.substr(9, n.size() - 19);
				}
			}
		}

		// What each line says and who has each voice.
		std::unordered_map<std::uint64_t, std::string> says;
		std::unordered_map<std::uint64_t, std::string> typeOf;
		std::map<std::string, std::map<std::string, bool>> who;  // voice type -> name -> is there only one of them
		std::vector<std::pair<std::uint64_t, std::pair<std::string, bool>>> people;
		for (const auto& name : a_r.plugins) {
			const auto low = text::Lower(name), stem = low.substr(0, low.size() - 4);
			const auto table = [&](const char* a_kind, bool a_sized) {
				const auto i = texts.find(stem + "_" + language + a_kind);
				return i == texts.end() ? Strings{} : Strings(i->second.Read(), a_sized);
			};
			const Mapped file(data / text::Wide(name));
			const auto b = file.All();
			if (!b.starts_with("TES4")) {
				continue;
			}
			const auto lines = table(".ilstrings", true), names = table(".strings", false);
			std::vector<std::uint8_t> masters;
			const Record top{ "TES4", Part(b, 24, U4(b, 4)), 0, 0 };
			Fields(top, [&](std::string_view k, std::string_view v) {
				if (k == "MAST") {
					const auto i = number.find(text::Lower(std::string(Plain(v))));
					masters.push_back(i == number.end() ? std::uint8_t{ 255 } : i->second);
				}
			});
			const auto key = [&](std::uint32_t a_form) {
				const std::size_t i = a_form >> 24;
				return (static_cast<std::uint64_t>(i < masters.size() ? masters[i] : number.at(low)) << 32) | (a_form & 0xFFFFFF);
			};
			const bool outside = U4(b, 8) & 0x80;  // the texts are in the tables
			const auto word = [&](const Strings& a_t, std::string_view v) { return outside ? a_t.Of(U4(v, 0)) : text::Tidy(text::FromGame(Plain(v))); };
			Records(b, "QUST VTYP NPC_ ", [&](const Record& r) {
				if (r.kind == "INFO") {
					std::uint64_t sentence = 0;
					Fields(r, [&](std::string_view k, std::string_view v) {
						if (k == "TRDA") {
							sentence = v.size() >= 5 ? static_cast<std::uint8_t>(v[4]) : 0;
						} else if (k == "NAM1" && sentence) {
							says[(key(r.form) << 8) | sentence] = word(lines, v);
						}
					});
				} else if (r.kind == "VTYP") {
					Fields(r, [&](std::string_view k, std::string_view v) {
						if (k == "EDID") {
							typeOf[key(r.form)] = text::Lower(std::string(Plain(v)));
						}
					});
				} else if (r.kind == "NPC_") {
					std::string full;
					std::uint64_t voice = 0;
					bool only = false;
					Fields(r, [&](std::string_view k, std::string_view v) {
						if (k == "FULL") {
							full = word(names, v);
						} else if (k == "VTCK") {
							voice = key(U4(v, 0));
						} else if (k == "ACBS") {
							only = U4(v, 0) & 0x20;
						}
					});
					if (!full.empty() && voice) {
						people.push_back({ voice, { std::move(full), only } });
					}
				}
			});
		}
		for (auto& [voice, one] : people) {
			if (const auto i = typeOf.find(voice); i != typeOf.end() && one.first.find("Template") == one.first.npos) {
				who[i->second][one.first] |= one.second;
			}
		}

		for (auto& [type, v] : byType) {
			std::erase_if(v.lines, [&](Line& l) {
				const auto i = says.find((((static_cast<std::uint64_t>(l.plugin) << 32) | l.form) << 8) | l.number);
				if (i == says.end() || !Teaches(i->second) || !have.insert(std::hash<std::string>{}(type + l.Name() + char(l.plugin))).second) {
					return true;
				}
				l.says = i->second;
				return false;
			});
			if (v.lines.empty()) {
				continue;
			}
			std::sort(v.lines.begin(), v.lines.end(), [](const Line& a, const Line& b) { return std::tie(a.plugin, a.form, a.number) < std::tie(b.plugin, b.form, b.number); });
			for (const bool only : { true, false }) {
				for (const auto& [n, o] : who[type]) {
					if (o == only) {
						v.names.push_back(n);
					}
				}
			}
			v.label = v.names.size() == 1 ? v.names[0] : Readable(v.type);
			a_r.voices.push_back(std::move(v));
		}
		// Two voices with the same name need to be told apart.
		std::map<std::string, int> same;
		for (const auto& v : a_r.voices) {
			++same[v.label];
		}
		for (auto& v : a_r.voices) {
			if (same[v.label] > 1) {
				v.label += " (" + v.type + ")";
			}
		}
		std::sort(a_r.voices.begin(), a_r.voices.end(), [](const Voice& a, const Voice& b) { return text::Lower(a.label) < text::Lower(b.label); });
		return true;
	}
}
