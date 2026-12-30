// QualityVoiceGeneratorCli.exe: the same as the window, for scripts and agents. See AGENTS.md.
// What it found goes to the normal output, one JSON object per line. What went wrong goes to the error output.
// Exit codes: 0 = done, 1 = it did not work, 2 = the command is wrong, 3 = something is not installed or not chosen.
#include "maker.h"

#include <cstdio>
#include <iostream>

namespace
{
	namespace fs = std::filesystem;
	using text::Quotes;

	constexpr const char* HELP = R"(Quality Voice Generator, command line

  check                              what is ready and what is missing
  set   [--game <folder>] [--model <id>] [--preset <name>] [--run gpu|cpu] [--out <folder>]
                                     remember a choice; the window uses the same ones
  models                             the voice models in the "models" folder
  characters [--find <text>]         who can speak
  lines --character <name> [--find <text>] [--limit <n>]
                                     the game's lines of that character
  original --character <name> --line <id> --out <file.wav>
                                     a recording of the game, as a WAV
  make  --character <name> --line <id> [--line <id>] --text <text> [--out <file.wav>]
                                     make a new line; the first --line is the one the voice follows
  batch --file <list.tsv>            many at once: character, line, text and output file, separated by tabs

  For make and batch: [--model <id>] [--preset <name>] [--run gpu|cpu] [--seed <number>] [--replace]
  Everywhere: [--game <folder>]
)";

	int Fail(int a_code, const std::string& a_t)
	{
		std::fflush(stdout);
		std::fprintf(stderr, "error: %s\n", a_t.c_str());
		return a_code;
	}
	void Put(const std::string& a_t) { std::printf("%s\n", a_t.c_str()); }
	std::string Path(const fs::path& a_p) { return Quotes(text::Utf8(a_p.wstring())); }
	std::string Number(float a_v)
	{
		char t[24]{};
		std::snprintf(t, sizeof(t), "%.2f", a_v);
		return t;
	}

	struct Arguments
	{
		std::string command, wrong;
		std::multimap<std::string, std::string> all;
		bool Has(const char* a_k) const { return all.contains(a_k); }
		std::string Of(const char* a_k) const
		{
			const auto i = all.find(a_k);
			return i == all.end() ? std::string{} : i->second;
		}
		std::vector<std::string> Each(const char* a_k) const
		{
			std::vector<std::string> r;
			for (auto [i, end] = all.equal_range(a_k); i != end; ++i) {
				r.push_back(i->second);
			}
			return r;
		}
	};
	Arguments Read(int a_n, wchar_t** a_v)
	{
		static const std::map<std::string, std::string> TAKES{ { "check", "game" }, { "set", "game model preset run out" }, { "models", "game" }, { "characters", "game find" }, { "lines", "game character find limit" },
			{ "original", "game character line out replace" }, { "make", "game character line text out model preset run seed replace" }, { "batch", "game file model preset run seed replace" } };
		Arguments r;
		r.command = a_n > 1 ? text::Utf8(std::wstring_view(a_v[1])) : "help";
		const auto takes = TAKES.find(r.command);
		if (takes == TAKES.end()) {
			r.wrong = r.command == "help" || r.command == "--help" || r.command == "/?" ? "" : "there is no command \"" + r.command + "\"";
			r.command = "help";
			return r;
		}
		for (int i = 2; i < a_n; ++i) {
			const auto k = text::Utf8(std::wstring_view(a_v[i]));
			if (!k.starts_with("--") || (" " + takes->second + " ").find(" " + k.substr(2) + " ") == std::string::npos) {
				r.wrong = "\"" + r.command + "\" does not take " + k;
				return r;
			}
			if (k == "--replace") {
				r.all.emplace("replace", "1");
			} else if (++i < a_n) {
				r.all.emplace(k.substr(2), text::Utf8(std::wstring_view(a_v[i])));
			} else {
				r.wrong = k + " needs a value";
			}
		}
		return r;
	}

	// One voice, or why not.
	const game::Voice* One(const game::Library& a_l, const std::string& a_t, std::string& a_error)
	{
		const auto f = a_t.empty() ? std::vector<const game::Voice*>{} : a_l.Find(a_t);
		if (f.size() == 1) {
			return f[0];
		}
		a_error = a_t.empty() ? "--character is missing" : f.empty() ? "no character is called \"" + a_t + "\"" : "\"" + a_t + "\" could be";
		for (std::size_t i = 0; i < f.size() && i < 8; ++i) {
			a_error += (i ? ", " : " ") + f[i]->type;
		}
		return nullptr;
	}
	// "0016FC02_1", or with the plugin in front when two of them have the same number: "DLCCoast.esm/00008A71_1".
	const game::Line* Which(const game::Library& a_l, const game::Voice& a_v, const std::string& a_id)
	{
		const auto id = text::Lower(a_id);
		for (const auto& l : a_v.lines) {
			if (const auto n = text::Lower(l.Name()); n == id || text::Lower(a_l.plugins[l.plugin]) + "/" + n == id) {
				return &l;
			}
		}
		return nullptr;
	}

	struct Job
	{
		std::string character, says;
		std::vector<std::string> lines;
		fs::path out;
	};

	int Work(const Arguments& a)
	{
		maker::Settings s;
		s.Read();
		if (a.Has("game")) {
			s.game = game::Folder(text::Wide(a.Of("game")));
			if (s.game.empty()) {
				return Fail(3, "Fallout4.esm was not found in the Data folder of " + a.Of("game"));
			}
		}
		if (a.Has("run")) {
			if (a.Of("run") != "gpu" && a.Of("run") != "cpu") {
				return Fail(2, "--run is gpu or cpu");
			}
			s.gpu = a.Of("run") == "gpu";
		}
		auto models = maker::Models(s.game);
		if (a.Has("model")) {
			s.model = a.Of("model");
			if (std::none_of(models.begin(), models.end(), [&](const auto& m) { return m.id == s.model; })) {
				return Fail(3, "there is no folder models\\" + s.model + " with a model.ini");
			}
		}
		s.UsePresets(models);
		const auto* model = s.Choose(models, a.Has("model"));
		if (a.Has("preset")) {
			const auto m = std::find_if(models.begin(), models.end(), [&](const auto& x) { return &x == model; });
			if (m == models.end() || !m->Use(a.Of("preset"))) {
				return Fail(3, (model ? model->id : "this model") + " has no preset \"" + a.Of("preset") + "\"; the command \"models\" lists them");
			}
			s.KeepPreset(*m);
		}
		const auto exe = maker::EngineFile(s.game);
		std::error_code ec;

		if (a.command == "set") {
			if (a.Has("out") && !a.Has("text")) {
				s.out = fs::absolute(text::Wide(a.Of("out")), ec);
			}
			return s.Save() ? 0 : Fail(1, "the settings could not be saved");
		}
		if (a.command == "models") {
			for (const auto& m : models) {
				std::string presets;
				for (const auto& p : m.presets) {
					presets += (presets.empty() ? "" : ",") + Quotes(p.name);
				}
				Put("{\"id\":" + Quotes(m.id) + ",\"name\":" + Quotes(m.name) + ",\"chosen\":" + (&m == model ? "true" : "false") + ",\"ready\":" + (m.Ready() ? "true" : "false") + ",\"limit\":" + std::to_string(m.limit) +
					",\"recordings\":" + std::to_string(m.recordings) + ",\"presets\":[" + presets + "],\"preset\":" + Quotes(m.Now().name) + ",\"note\":" + Quotes(m.note) + ",\"page\":" + Quotes(m.page) + ",\"problem\":" + Quotes(m.problem) + "}");
			}
			return models.empty() ? Fail(3, "the \"models\" folder beside the program is empty") : 0;
		}

		game::Library lib;
		std::string error;
		const bool loaded = !s.game.empty() && game::Load(s.game, lib, error);
		if (s.game.empty()) {
			error = "Fallout 4 was not found: say where it is with --game";
		}
		if (a.command == "check") {
			const bool has = fs::exists(exe, ec);
			const auto card = has ? engine::FindCard(exe) : engine::Card{};
			std::size_t lines = 0;
			for (const auto& v : lib.voices) {
				lines += v.lines.size();
			}
			const bool ready = loaded && has && model && model->Ready();
			Put(std::string("{\"ready\":") + (ready ? "true" : "false") + ",\"game\":" + Path(s.game) + ",\"characters\":" + std::to_string(lib.voices.size()) + ",\"lines\":" + std::to_string(lines) + ",\"engine\":" + Path(has ? exe : fs::path{}) +
				",\"model\":" + Quotes(model ? model->id : "") + ",\"limit\":" + std::to_string(model ? model->limit : 0) + ",\"gpu\":" + Quotes(card.name) + ",\"run\":" + Quotes(s.gpu && card.index >= 0 ? "gpu" : "cpu") + ",\"out\":" + Path(s.out) + "}");
			if (!loaded) {
				Fail(3, error);
			}
			if (!has) {
				Fail(3, "the voice engine is missing: " + text::Utf8(exe.wstring()));
			}
			if (!model || !model->Ready()) {
				Fail(3, model ? model->problem : "the \"models\" folder beside the program is empty");
			}
			return ready ? 0 : 3;
		}
		if (!loaded) {
			return Fail(3, error);
		}
		if (a.command == "characters") {
			for (const auto& v : lib.voices) {
				const auto f = text::Lower(a.Of("find"));
				std::string names;
				bool shows = f.empty() || text::Lower(v.label + " " + v.type).find(f) != std::string::npos;
				for (const auto& n : v.names) {
					names += (names.empty() ? "" : ",") + Quotes(n);
					shows = shows || text::Lower(n).find(f) != std::string::npos;
				}
				if (shows) {
					Put("{\"character\":" + Quotes(v.type) + ",\"name\":" + Quotes(v.label) + ",\"who\":[" + names + "],\"lines\":" + std::to_string(v.lines.size()) + "}");
				}
			}
			return 0;
		}

		if (a.command == "lines" || a.command == "original") {
			const auto* v = One(lib, a.Of("character"), error);
			if (!v) {
				return Fail(2, error);
			}
			if (a.command == "lines") {
				const auto f = text::Lower(a.Of("find"));
				auto left = a.Has("limit") ? std::strtoul(a.Of("limit").c_str(), nullptr, 10) : ~0UL;
				for (const auto& l : v->lines) {
					if (left && (f.empty() || text::Lower(l.says).find(f) != std::string::npos) && (!model || maker::LineProblem(l, *model).empty())) {
						--left;
						Put("{\"line\":" + Quotes(l.Name()) + ",\"plugin\":" + Quotes(lib.plugins[l.plugin]) + ",\"seconds\":" + Number(game::Seconds(l.file)) + ",\"says\":" + Quotes(l.says) + "}");
					}
				}
				return 0;
			}
			const auto* l = Which(lib, *v, a.Of("line"));
			const fs::path out = text::Wide(a.Of("out"));
			if (!l || out.empty()) {
				return Fail(2, !l ? v->type + " has no line \"" + a.Of("line") + "\"" : "--out is missing");
			}
			if (fs::exists(out, ec) && !a.Has("replace")) {
				return Fail(1, "the file already exists; use --replace: " + a.Of("out"));
			}
			const auto w = maker::Original(*l);
			return !w.samples.empty() && util::SaveWav(out, w) ? 0 : Fail(1, "the recording could not be saved");
		}

		// make and batch
		std::vector<Job> jobs;
		if (a.command == "make") {
			jobs.push_back({ a.Of("character"), a.Of("text"), a.Each("line"), text::Wide(a.Of("out")) });
		} else {
			const auto t = util::Read(text::Wide(a.Of("file")));
			if (!t) {
				return Fail(2, "--file could not be read");
			}
			std::istringstream f(t->starts_with("\xEF\xBB\xBF") ? t->substr(3) : *t);
			int n = 0;
			for (std::string l; std::getline(f, l);) {
				++n;
				if (text::Tidy(l).empty() || l.starts_with('#')) {
					continue;
				}
				std::vector<std::string> c(1);
				for (const char x : l) {
					if (x == '\t') {
						c.emplace_back();
					} else if (x != '\r') {
						c.back() += x;
					}
				}
				if (c.size() != 4) {
					return Fail(2, "row " + std::to_string(n) + " needs four columns separated by tabs: character, line, text, output file");
				}
				Job j{ c[0], c[2], {}, text::Wide(c[3]) };
				std::istringstream ids(c[1]);
				for (std::string x; ids >> x;) {
					j.lines.push_back(x);
				}
				jobs.push_back(std::move(j));
			}
		}
		if (!model || !model->Ready()) {
			return Fail(3, model ? model->problem : "the \"models\" folder beside the program is empty");
		}
		// Everything is checked before the first one: a mistake in the last row does not cost the wait of the others.
		std::vector<maker::Order> orders;
		const auto seed = a.Has("seed") ? static_cast<unsigned>(std::strtoul(a.Of("seed").c_str(), nullptr, 10)) : 7U;
		for (std::size_t i = 0; i < jobs.size(); ++i) {
			auto& j = jobs[i];
			const auto here = jobs.size() > 1 ? "order " + std::to_string(i + 1) + ": " : std::string{};
			const auto* v = One(lib, j.character, error);
			if (!v) {
				return Fail(2, here + error);
			}
			maker::Order o{ {}, text::Tidy(j.says), seed };
			for (const auto& id : j.lines) {
				const auto* l = Which(lib, *v, id);
				if (error = l ? maker::LineProblem(*l, *model) : v->type + " has no line \"" + id + "\""; !error.empty()) {
					return Fail(2, here + error);
				}
				o.from.push_back(l);
			}
			error = o.from.empty() ? "--line is missing" : static_cast<int>(o.from.size()) > model->recordings ? "this model follows up to " + std::to_string(model->recordings) + " lines" : maker::TextProblem(o.says, *model);
			if (!error.empty()) {
				return Fail(2, here + error);
			}
			if (j.out.empty()) {
				j.out = maker::Free(s.out / maker::FileName(v->label), maker::FileName(o.says));
			} else if (fs::exists(j.out, ec) && !a.Has("replace")) {
				return Fail(1, here + "the file already exists; use --replace: " + text::Utf8(j.out.wstring()));
			}
			orders.push_back(std::move(o));
		}
		if (!fs::exists(exe, ec)) {
			return Fail(3, "the voice engine is missing: " + text::Utf8(exe.wstring()));
		}
		const auto card = s.gpu ? engine::FindCard(exe) : engine::Card{};
		engine::Engine e;
		int wrong = 0;
		for (std::size_t i = 0; i < orders.size(); ++i) {
			const auto start = GetTickCount64();
			error.clear();
			const auto w = maker::Make(e, exe, *model, card.index >= 0 ? &card : nullptr, orders[i], error);
			fs::create_directories(jobs[i].out.parent_path(), ec);
			if (w.samples.empty() || !util::SaveWav(jobs[i].out, w)) {
				Fail(1, error.empty() ? "the file could not be saved: " + text::Utf8(jobs[i].out.wstring()) : error);
				++wrong;
				continue;
			}
			Put("{\"file\":" + Path(fs::absolute(jobs[i].out, ec)) + ",\"seconds\":" + Number(w.SecondsOf()) + ",\"took\":" + Number(static_cast<float>(GetTickCount64() - start) / 1000) + ",\"model\":" + Quotes(model->id) + ",\"preset\":" + Quotes(model->Now().name) + ",\"run\":" + Quotes(card.index >= 0 ? "gpu" : "cpu") +
				",\"seed\":" + std::to_string(orders[i].seed) + "}");
			std::fflush(stdout);
		}
		return wrong ? 1 : 0;
	}
}

int wmain(int a_n, wchar_t** a_v)
{
	SetConsoleOutputCP(CP_UTF8);
	const auto a = Read(a_n, a_v);
	if (a.command == "help" || !a.wrong.empty()) {
		std::fputs(HELP, a.wrong.empty() ? stdout : stderr);
		return a.wrong.empty() ? 0 : Fail(2, a.wrong);
	}
	const int r = Work(a);
	maker::Clean();
	return r;
}
