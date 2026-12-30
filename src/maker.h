#pragma once
// What the window and the command line share: where things are, what the person chose, and making a line from start to end.
#include "engine.h"
#include "game.h"

#include <shlobj.h>

namespace maker
{
	namespace fs = std::filesystem;
	inline constexpr const wchar_t* NAME = L"Quality Voice Generator";

	inline fs::path Known(const KNOWNFOLDERID& a_id)
	{
		PWSTR p = nullptr;
		fs::path r;
		if (SUCCEEDED(SHGetKnownFolderPath(a_id, 0, nullptr, &p))) {
			r = p;
		}
		CoTaskMemFree(p);
		return r;
	}
	inline fs::path Program()
	{
		wchar_t t[2048]{};
		GetModuleFileNameW(nullptr, t, 2048);
		return fs::path(t).parent_path();
	}
	inline fs::path Personal() { return Known(FOLDERID_Documents) / NAME; }
	inline fs::path Temporary() { return fs::temp_directory_path() / (L"QualityVoiceGenerator-" + std::to_wstring(GetCurrentProcessId())); }

	// Other places where the engine and the model may be. Mod Organizer 2 keeps each download in a folder of its own, and only shows them together
	// inside the game's Data. The companion mod uses the same files, which are large and do not need to be downloaded again. And until version 1.1.1
	// the smaller Audio8 was in the folder that is now of the larger one.
	inline std::vector<fs::path> Elsewhere(const fs::path& a_game)
	{
		std::vector<fs::path> r{ Program() / "models" / "audio8-realistic", Known(FOLDERID_Documents) / "My Games" / "Fallout4" / "FullAICompanions" / "engine" };
		if (!a_game.empty()) {
			r.push_back(a_game / "Data" / "Tools" / "QualityVoiceGenerator" / "engine");
			r.push_back(a_game / "Data" / "Tools" / "QualityVoiceGenerator" / "models");
			r.push_back(a_game / "Data" / "F4SE" / "Plugins" / "FullAICompanions" / "framework" / "engine");
		}
		return r;
	}
	inline fs::path EngineFile(const fs::path& a_game)
	{
		std::error_code ec;
		const auto mine = Program() / "engine" / "audiocpp_server.exe";
		if (!fs::exists(mine, ec)) {
			for (const auto& e : Elsewhere(a_game)) {
				if (fs::exists(e / "audiocpp_server.exe", ec)) {
					return e / "audiocpp_server.exe";
				}
			}
		}
		return mine;
	}
	inline std::vector<engine::Model> Models(const fs::path& a_game)
	{
		std::error_code ec;
		const auto e = EngineFile(a_game);
		return engine::ReadModels(Program() / "models", Elsewhere(a_game), fs::exists(e, ec) ? e.parent_path() : fs::path{});
	}

	// ------------------------------------------------------------ what the person chose
	struct Settings
	{
		fs::path game, out;
		std::string model;
		std::map<std::string, std::string> presets;  // of each model, when it is not the first
		bool gpu{ true };

		void Read()
		{
			auto p = text::ReadPairs(util::Read(Personal() / "settings.ini").value_or(""));
			game = game::Folder(text::Wide(p["game"]));
			out = p["out"].empty() ? Personal() : fs::path(text::Wide(p["out"]));
			model = p["model"];
			gpu = p["run"] != "cpu";
			constexpr std::string_view PRESET = "preset.";
			for (const auto& [k, v] : p) {
				if (k.starts_with(PRESET) && !v.empty()) {
					presets[k.substr(PRESET.size())] = v;
				}
			}
			if (game.empty()) {
				game = Guess();
			}
		}
		bool Save() const
		{
			std::error_code ec;
			fs::create_directories(Personal(), ec);
			std::ofstream f(Personal() / "settings.ini", std::ios::binary | std::ios::trunc);
			f << "; Quality Voice Generator\ngame = " << text::Utf8(game.wstring()) << "\nout = " << text::Utf8(out.wstring()) << "\nmodel = " << model << "\nrun = " << (gpu ? "gpu" : "cpu") << "\n";
			for (const auto& [k, v] : presets) {
				f << "preset." << k << " = " << v << "\n";
			}
			return static_cast<bool>(f);
		}
		// Installed as a mod, the program is inside the game's Data. If not, the game says where it is.
		static fs::path Guess()
		{
			for (auto p = Program(); p.has_relative_path(); p = p.parent_path()) {
				if (const auto g = game::Folder(p); !g.empty()) {
					return g;
				}
			}
			for (const auto* k : { L"SOFTWARE\\WOW6432Node\\Bethesda Softworks\\Fallout4", L"SOFTWARE\\Bethesda Softworks\\Fallout4" }) {
				wchar_t t[1024]{};
				DWORD n = sizeof(t);
				if (RegGetValueW(HKEY_LOCAL_MACHINE, k, L"Installed Path", RRF_RT_REG_SZ, nullptr, t, &n) == ERROR_SUCCESS) {
					if (const auto g = game::Folder(t); !g.empty()) {
						return g;
					}
				}
			}
			return {};
		}
		void KeepPreset(const engine::Model& a_m)
		{
			if (a_m.preset) {
				presets[text::Lower(a_m.id)] = a_m.Now().name;
			} else {
				presets.erase(text::Lower(a_m.id));
			}
		}
		// Each model with the preset chosen for it. One that is gone becomes the first.
		void UsePresets(std::vector<engine::Model>& a_all) const
		{
			for (auto& m : a_all) {
				if (const auto i = presets.find(text::Lower(m.id)); i != presets.end()) {
					m.Use(i->second);
				}
			}
		}
		// The chosen model; if it is gone, the first that is ready. If its file is not here but another size of the same model is, that one,
		// unless a_exact: whoever updates only the program goes on with the file they have.
		const engine::Model* Choose(const std::vector<engine::Model>& a_all, bool a_exact = false) const
		{
			for (const auto& m : a_all) {
				if (m.id == model) {
					const auto same = std::find_if(a_all.begin(), a_all.end(), [&](const auto& x) { return x.Ready() && x.family == m.family; });
					return a_exact || m.Ready() || same == a_all.end() ? &m : &*same;
				}
			}
			return a_all.empty() ? nullptr : &a_all.front();
		}
	};

	// ------------------------------------------------------------ files
	// A name anyone recognizes in a folder: the first words of the line.
	inline std::wstring FileName(const std::string& a_t)
	{
		std::wstring r;
		for (const wchar_t c : text::Wide(a_t)) {
			if (iswalnum(c)) {
				r += c;
			} else if (!r.empty() && r.back() != L' ' && c != L'\'') {
				r += L' ';
			}
			if (r.size() > 44 && r.back() == L' ') {
				break;
			}
		}
		while (!r.empty() && r.back() == L' ') {
			r.pop_back();
		}
		return r.empty() ? L"line" : r.substr(0, 60);
	}
	inline fs::path Free(const fs::path& a_folder, const std::wstring& a_name)
	{
		std::error_code ec;
		auto p = a_folder / (a_name + L".wav");
		for (int i = 2; fs::exists(p, ec); ++i) {
			p = a_folder / (a_name + L" (" + std::to_wstring(i) + L").wav");
		}
		return p;
	}

	// The recording of the game, as the voice model receives it.
	inline util::Wav Original(const game::Line& a_l)
	{
		auto w = xwm::Read(a_l.file.Read());
		util::Gain(w);
		return w;
	}

	// Why this text cannot be made with this model. Empty = it can.
	inline std::string TextProblem(const std::string& a_t, const engine::Model& a_m)
	{
		const auto n = text::Letters(a_t);
		if (!std::any_of(a_t.begin(), a_t.end(), [](char c) { return isalnum(static_cast<unsigned char>(c)) || (c & 0x80); })) {
			return "Write what the character should say.";
		}
		return n > a_m.limit ? "The text has " + std::to_string(n) + " characters, and the limit of this model is " + std::to_string(a_m.limit) + ". Split it into two lines." : "";
	}
	inline std::string LineProblem(const game::Line& a_l, const engine::Model& a_m)
	{
		const auto s = game::Seconds(a_l.file);
		char t[120]{};
		if (s < a_m.shortest || s > a_m.longest) {
			std::snprintf(t, sizeof(t), "%s lasts %.1f s, and this model needs from %.1f to %.0f s.", a_l.Name().c_str(), s, a_m.shortest, a_m.longest);
		}
		return t;
	}

	struct Order
	{
		std::vector<const game::Line*> from;  // the first is the one the voice follows
		std::string says;
		unsigned seed{ 7 };
	};
	// a_card: null = on the processor. Empty = a_error says why.
	inline util::Wav Make(engine::Engine& a_engine, const fs::path& a_exe, const engine::Model& a_m, const engine::Card* a_card, const Order& a_o, std::string& a_error)
	{
		const auto says = text::Tidy(a_o.says);
		if (!a_m.Ready()) {
			a_error = a_m.problem;
			return {};
		}
		if (a_error = TextProblem(says, a_m); !a_error.empty()) {
			return {};
		}
		std::error_code ec;
		fs::create_directories(Temporary(), ec);
		std::vector<engine::Recording> from;
		for (const auto* l : a_o.from) {
			if (a_error = LineProblem(*l, a_m); !a_error.empty()) {
				return {};
			}
			const auto p = Temporary() / (text::Wide(l->Name()) + L"-" + std::to_wstring(l->file.stored.size()) + L".wav");
			if (!fs::exists(p, ec)) {
				const auto w = Original(*l);
				if (w.samples.empty() || !util::SaveWav(p, w)) {
					a_error = "The recording " + l->Name() + " could not be opened.";
					return {};
				}
			}
			from.push_back({ p, l->says });
			if (static_cast<int>(from.size()) == a_m.recordings) {
				break;
			}
		}
		if (from.empty()) {
			a_error = "Choose a line of the game for the voice to follow.";
			return {};
		}
		if (!a_engine.Open(a_exe, a_m, a_card, a_error)) {
			return {};
		}
		return a_engine.Say(a_m, says, from, a_o.seed, a_error);
	}
	inline void Clean()
	{
		std::error_code ec;
		fs::remove_all(Temporary(), ec);
	}
}
