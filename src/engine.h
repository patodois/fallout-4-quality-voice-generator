#pragma once
// The voice models of the "models" folder and the engine that runs them (audio.cpp), which stays open on this PC and talks to nobody else.
#include "sound.h"
#include "text.h"

#include <atomic>
#include <functional>
#include <cmath>
#include <mutex>
#include <vector>
#include <winhttp.h>
#include <winsock2.h>
#pragma comment(lib, "winhttp")
#pragma comment(lib, "ws2_32")

namespace engine
{
	namespace fs = std::filesystem;

	// ------------------------------------------------------------ models: one folder each, with a model.ini. See docs/MODELS.md.
	// A ready-made set of choices for a model: "preset.1 = Steady pace | request.speaking_rate = 4". The first one, Standard, is the file as it is.
	struct Preset
	{
		std::string name, request;  // request: the "request." keys, as the inside of a JSON object
		double temperature{ 0 }, topP{ 0 };  // 0 = what the engine does by itself
		float pauses{ 1 };
	};
	struct Model
	{
		std::string id, name, note, page, family, options, problem;  // problem: why it cannot be used now; empty = ready
		fs::path file;
		std::size_t limit{ 200 };
		int recordings{ 1 };
		float shortest{ 0.8F }, longest{ 15 };
		std::vector<Preset> presets{ { "Standard", {} } };  // never empty
		std::size_t preset{ 0 };
		bool transcript{ true };             // whether it wants to know what the game line says
		std::string environment;             // NAME=VALUE, for the engine alone
		std::string needs;                   // another file of the engine folder it cannot do without; its folder goes in the engine's PATH
		bool Ready() const { return problem.empty(); }
		const Preset& Now() const { return presets[preset]; }
		// False = there is no preset with this name, and the choice stays as it was.
		bool Use(const std::string& a_name)
		{
			for (std::size_t i = 0; i < presets.size(); ++i) {
				if (text::Lower(presets[i].name) == text::Lower(a_name)) {
					preset = i;
					return true;
				}
			}
			return false;
		}
	};

	// Numbers, true and false go as they are; anything else goes between quotes.
	inline std::string Json(const std::string& a_v)
	{
		char* end = nullptr;
		const auto n = std::strtod(a_v.c_str(), &end);
		const bool plain = !a_v.empty() && !*end && std::isfinite(n) && a_v.find_first_not_of("0123456789.-") == a_v.npos;
		return plain || a_v == "true" || a_v == "false" ? a_v : text::Quotes(a_v);
	}

	inline double Number(text::Pairs& a_p, const char* a_k, double a_else, double a_min, double a_max)
	{
		const auto& t = a_p[a_k];
		return t.empty() ? a_else : std::clamp(std::strtod(t.c_str(), nullptr), a_min, a_max);
	}
	inline Preset ReadPreset(const std::string& a_name, text::Pairs a_p)
	{
		Preset r{ a_name, {} };
		constexpr std::string_view REQUEST = "request.";
		for (const auto& [k, v] : a_p) {
			if (k.starts_with(REQUEST) && k.size() > REQUEST.size() && !v.empty()) {
				r.request += (r.request.empty() ? "" : ",") + text::Quotes(k.substr(REQUEST.size())) + ":" + Json(v);
			}
		}
		r.temperature = Number(a_p, "temperature", 0, 0, 5);
		r.topP = Number(a_p, "top_p", 0, 0, 1);
		r.pauses = static_cast<float>(Number(a_p, "pauses", 100, 0, 100)) / 100;
		return r;
	}

	inline Model ReadModel(const fs::path& a_folder, const std::vector<fs::path>& a_elsewhere)
	{
		auto p = text::ReadPairs(util::Read(a_folder / "model.ini").value_or(""));
		Model m;
		m.id = text::Utf8(a_folder.filename().wstring());
		m.name = p["name"].empty() ? m.id : p["name"];
		m.note = p["note"];
		m.page = p["page"].starts_with("https://") ? p["page"] : "";
		m.family = p["family"];
		m.options = p["options"];
		m.transcript = text::Lower(p["transcript"]) != "no";
		m.environment = p["environment"];
		m.needs = p["needs"];
		m.presets = { ReadPreset("Standard", p) };
		for (int i = 1; i < 10; ++i) {
			const auto& t = p["preset." + std::to_string(i)];
			const auto bar = t.find('|');
			const auto name = text::Tidy(t.substr(0, bar));
			if (bar == t.npos || name.empty()) {
				continue;
			}
			auto changes = t.substr(bar + 1);
			std::replace(changes.begin(), changes.end(), ',', '\n');
			auto with = p;
			for (const auto& [k, v] : text::ReadPairs(changes)) {
				with[k] = v;
			}
			m.presets.push_back(ReadPreset(name, std::move(with)));
		}
		const auto number = [&](const char* a_k, double a_else, double a_min, double a_max) { return Number(p, a_k, a_else, a_min, a_max); };
		m.limit = static_cast<std::size_t>(number("limit", 200, 20, 2000));
		m.recordings = static_cast<int>(number("recordings", 1, 1, 5));
		m.shortest = static_cast<float>(number("shortest", 0.8, 0.3, 30));
		m.longest = static_cast<float>(number("longest", 15, 1, 60));
		const auto file = p["file"];
		std::error_code ec;
		if (file.empty() || m.family.empty() || m.family.find_first_of("\" ") != m.family.npos) {
			m.problem = "Its model.ini needs a \"file\" and a \"family\".";
			return m;
		}
		m.file = a_folder / text::Wide(file);
		const auto size = std::strtoull(p["size"].c_str(), nullptr, 10);
		const auto whole = [&](const fs::path& a_p) { return fs::is_regular_file(a_p, ec) && (!size || fs::file_size(a_p, ec) == size); };
		if (whole(m.file)) {
			return m;
		}
		for (const auto& e : a_elsewhere) {  // the same file may already be on this PC, with another name
			if (size && whole(e / text::Wide(m.id) / text::Wide(file))) {
				m.file = e / text::Wide(m.id) / text::Wide(file);
				return m;
			}
			for (const auto& n : { file, p["also"] }) {
				if (size && !n.empty() && whole(e / text::Wide(n))) {
					m.file = e / text::Wide(n);
					return m;
				}
			}
		}
		m.problem = fs::exists(m.file, ec) ? "The file " + file + " is not complete. Download it again." : "The file " + file + " is not in models\\" + m.id + " yet.";
		return m;
	}
	// What is missing in this engine for this model. Empty = nothing.
	inline std::string EngineProblem(const Model& a_m, const fs::path& a_engine)
	{
		std::error_code ec;
		const auto specs = a_engine / "model_specs";
		if (fs::exists(specs, ec) && !fs::exists(specs / text::Wide(a_m.family + ".json"), ec)) {
			return "This voice engine is older than this model.";
		}
		return !a_m.needs.empty() && !fs::exists(a_engine / text::Wide(a_m.needs), ec) ? "The file " + a_m.needs + " is not in the \"engine\" folder." : "";
	}
	// The ready ones first, then by name. a_engine: the folder of the engine, when there is one.
	inline std::vector<Model> ReadModels(const fs::path& a_models, const std::vector<fs::path>& a_elsewhere = {}, const fs::path& a_engine = {})
	{
		std::vector<Model> r;
		std::error_code ec;
		for (const auto& d : fs::directory_iterator(a_models, ec)) {
			if (std::error_code e; fs::exists(d.path() / "model.ini", e)) {
				r.push_back(ReadModel(d.path(), a_elsewhere));
				if (r.back().Ready() && !a_engine.empty()) {
					r.back().problem = EngineProblem(r.back(), a_engine);
				}
			}
		}
		std::sort(r.begin(), r.end(), [](const Model& a, const Model& b) { return std::pair(!a.Ready(), a.name) < std::pair(!b.Ready(), b.name); });
		return r;
	}

	// ------------------------------------------------------------ the graphics card
	// Runs the engine once and returns what it says.
	inline std::string Output(const fs::path& a_exe, const std::wstring& a_arguments, DWORD a_wait)
	{
		SECURITY_ATTRIBUTES s{ sizeof(s), nullptr, TRUE };
		HANDLE in = nullptr, out = nullptr;
		if (!CreatePipe(&in, &out, &s, 1 << 20)) {
			return {};
		}
		SetHandleInformation(in, HANDLE_FLAG_INHERIT, 0);
		STARTUPINFOW si{};
		si.cb = sizeof(si);
		si.dwFlags = STARTF_USESTDHANDLES;
		si.hStdOutput = out;
		PROCESS_INFORMATION pi{};
		auto line = L"\"" + a_exe.wstring() + L"\" " + a_arguments;
		const bool ok = CreateProcessW(a_exe.c_str(), line.data(), nullptr, nullptr, TRUE, CREATE_NO_WINDOW, nullptr, a_exe.parent_path().c_str(), &si, &pi);
		CloseHandle(out);
		std::string r;
		if (ok) {
			if (WaitForSingleObject(pi.hProcess, a_wait) != WAIT_OBJECT_0) {
				TerminateProcess(pi.hProcess, 1);
			}
			char b[4096];
			for (DWORD n = 0; ReadFile(in, b, sizeof(b), &n, nullptr) && n;) {
				r.append(b, n);
			}
			CloseHandle(pi.hThread);
			CloseHandle(pi.hProcess);
		}
		CloseHandle(in);
		return r;
	}
	struct Card
	{
		int index{ -1 };  // -1 = none the engine can use
		std::string name;
		std::uint64_t memory{ 0 };
	};
	// From "--list-devices --json": of the cards, the one with most memory, so a laptop does not use the weak one.
	inline Card BestCard(const std::string& a_json)
	{
		Card best;
		const auto field = [](std::string_view a_t, const char* a_k) {
			const auto k = "\"" + std::string(a_k) + "\":";
			const auto i = a_t.find(k);
			auto r = i == a_t.npos ? std::string_view{} : a_t.substr(i + k.size());
			if (r.starts_with('"')) {
				r = r.substr(1);
				return std::string(r.substr(0, r.find('"')));
			}
			return std::string(r.substr(0, r.find_first_of(",}")));
		};
		constexpr const char* START = "{\"backend\":";
		for (auto i = a_json.find(START); i != a_json.npos;) {
			const auto j = a_json.find(START, i + 1);
			const auto d = std::string_view(a_json).substr(i, j == a_json.npos ? j : j - i);
			const auto memory = std::strtoull(field(d, "total_bytes").c_str(), nullptr, 10);
			// A processor's own graphics count only when there is nothing else.
			const auto weight = memory / (field(d, "type") == "gpu" ? 1 : 1000);
			if (field(d, "backend") == "vulkan" && field(d, "type") != "cpu" && (best.index < 0 || weight > best.memory)) {
				best = { std::atoi(field(d, "index").c_str()), field(d, "description"), weight };
			}
			i = j;
		}
		return best;
	}
	inline Card FindCard(const fs::path& a_engine)
	{
		std::error_code ec;
		return fs::exists(a_engine, ec) ? BestCard(Output(a_engine, L"--list-devices --json", 15000)) : Card{};
	}

	// ------------------------------------------------------------ the engine, open
	// Sends a request to this PC. 0 = nobody answered.
	inline int Ask(int a_port, const wchar_t* a_verb, const wchar_t* a_path, const std::string& a_body, int a_wait, std::string& a_answer)
	{
		int code = 0;
		const auto s = WinHttpOpen(L"QualityVoiceGenerator", WINHTTP_ACCESS_TYPE_NO_PROXY, nullptr, nullptr, 0);
		WinHttpSetTimeouts(s, 3000, 3000, 30000, a_wait);
		const auto c = WinHttpConnect(s, L"127.0.0.1", static_cast<INTERNET_PORT>(a_port), 0);
		const auto r = c ? WinHttpOpenRequest(c, a_verb, a_path, nullptr, nullptr, nullptr, 0) : nullptr;
		const auto n = static_cast<DWORD>(a_body.size());
		if (r && WinHttpSendRequest(r, L"Content-Type: application/json\r\n", static_cast<DWORD>(-1), n ? const_cast<char*>(a_body.data()) : nullptr, n, n, 0) && WinHttpReceiveResponse(r, nullptr)) {
			DWORD v = 0, t = sizeof(v);
			WinHttpQueryHeaders(r, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER, nullptr, &v, &t, nullptr);
			code = static_cast<int>(v);
			char b[16384];
			for (DWORD l = 0; WinHttpReadData(r, b, sizeof(b), &l) && l && a_answer.size() < (64U << 20);) {
				a_answer.append(b, l);
			}
		}
		for (const auto h : { r, c, s }) {
			if (h) {
				WinHttpCloseHandle(h);
			}
		}
		return code;
	}

	struct Recording
	{
		fs::path wav;
		std::string says;
	};

	inline std::string Request(const Model& a_m, const std::string& a_text, const std::vector<Recording>& a_from, unsigned a_seed)
	{
		auto b = "{\"model\":\"voice\",\"input\":" + text::Quotes(a_text) + ",\"response_format\":\"wav\",\"seed\":" + std::to_string(a_seed);
		const auto path = [](const Recording& r) { return text::Quotes(text::Utf8(r.wav.wstring())); };
		const auto& preset = a_m.Now();
		auto options = preset.request;
		if (a_from.size() > 1) {
			// The main one last: it is the one the model follows most closely. The others go before it in the order they were chosen.
			std::string l;
			for (std::size_t i = 1; i <= a_from.size(); ++i) {
				const auto& r = a_from[i % a_from.size()];
				l += (l.empty() ? "[" : ",") + ("{\"audio\":" + path(r)) + ",\"text\":" + text::Quotes(r.says) + "}";
			}
			options += (options.empty() ? "" : ",") + ("\"multi_reference_cond\":" + text::Quotes(l + "]"));
		} else {
			b += ",\"voice_ref\":" + path(a_from.front());
			if (a_m.transcript) {
				b += ",\"reference_text\":" + text::Quotes(a_from.front().says);
			}
		}
		if (!options.empty()) {
			b += ",\"options\":{" + options + "}";
		}
		char n[40]{};
		if (preset.temperature > 0) {
			std::snprintf(n, sizeof(n), ",\"temperature\":%.2f", preset.temperature);
			b += n;
		}
		if (preset.topP > 0) {
			std::snprintf(n, sizeof(n), ",\"top_p\":%.2f", preset.topP);
			b += n;
		}
		return b + "}";
	}

	// The variables of this program, plus one, and with one more folder at the start of PATH. As CreateProcess wants them.
	inline std::wstring Environment(const std::wstring& a_one, const std::wstring& a_folder)
	{
		std::vector<std::wstring> all;
		const auto is = [](const std::wstring& a_v, const std::wstring& a_name) { return a_v.size() > a_name.size() && a_v[a_name.size()] == L'=' && _wcsnicmp(a_v.c_str(), a_name.c_str(), a_name.size()) == 0; };
		const auto name = a_one.substr(0, a_one.find(L'='));
		if (const auto mine = GetEnvironmentStringsW()) {
			for (auto p = mine; *p; p += wcslen(p) + 1) {
				std::wstring v = p;
				if (!name.empty() && is(v, name)) {
					continue;
				}
				if (!a_folder.empty() && is(v, L"PATH")) {
					v.insert(5, a_folder + L";");
				}
				all.push_back(std::move(v));
			}
			FreeEnvironmentStringsW(mine);
		}
		if (!name.empty() && a_one.find(L'=') != a_one.npos) {
			all.push_back(a_one);
		}
		std::sort(all.begin(), all.end(), [](const auto& a, const auto& b) { return _wcsicmp(a.c_str(), b.c_str()) < 0; });
		std::wstring r;
		for (const auto& v : all) {
			r += v + L'\0';
		}
		return r + L'\0';
	}

	class Engine
	{
	public:
		~Engine() { Close(); }

		// Opens the engine with this model, or keeps the one that is open if it is the same.
		bool Open(const fs::path& a_exe, const Model& a_m, const Card* a_card, std::string& a_error)
		{
			const auto wants = a_m.id + "|" + text::Utf8(a_m.file.wstring()) + "|" + (a_card ? std::to_string(a_card->index) : "cpu");
			if (process && wants == now && WaitForSingleObject(process, 0) == WAIT_TIMEOUT) {
				return true;
			}
			Close();
			std::error_code ec;
			if (!fs::exists(a_exe, ec)) {
				a_error = "The voice engine is missing: engine\\audiocpp_server.exe.";
				return false;
			}
			if (a_error = EngineProblem(a_m, a_exe.parent_path()); !a_error.empty()) {
				return false;
			}
			if (!group) {
				group = CreateJobObjectW(nullptr, nullptr);
				JOBOBJECT_EXTENDED_LIMIT_INFORMATION l{};
				l.BasicLimitInformation.LimitFlags = JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE;
				SetInformationJobObject(group, JobObjectExtendedLimitInformation, &l, sizeof(l));
			}
			port = FreePort();
			auto line = L"\"" + a_exe.wstring() + L"\" --no-ui --host 127.0.0.1 --port " + std::to_wstring(port) +
			            (a_card ? L" --backend vulkan --device " + std::to_wstring(a_card->index) + L" --threads 4" : L" --backend cpu --threads " + std::to_wstring(Threads())) +
			            L" --model \"" + a_m.file.wstring() + L"\" --model-id voice --task clon --mode offline --family " + text::Wide(a_m.family) + L" " + text::Wide(a_m.options);
			auto variables = Environment(text::Wide(a_m.environment), a_m.needs.empty() ? L"" : (a_exe.parent_path() / text::Wide(a_m.needs)).parent_path().wstring());
			STARTUPINFOW si{};
			si.cb = sizeof(si);
			PROCESS_INFORMATION pi{};
			if (!CreateProcessW(a_exe.c_str(), line.data(), nullptr, nullptr, FALSE, CREATE_NO_WINDOW | CREATE_SUSPENDED | CREATE_UNICODE_ENVIRONMENT | BELOW_NORMAL_PRIORITY_CLASS, variables.data(), a_exe.parent_path().c_str(), &si, &pi)) {
				a_error = "Windows could not open the voice engine (error " + std::to_string(GetLastError()) + ").";
				return false;
			}
			AssignProcessToJobObject(group, pi.hProcess);  // it dies together with this program
			ResumeThread(pi.hThread);
			CloseHandle(pi.hThread);
			process = pi.hProcess;
			for (const auto start = GetTickCount64(); GetTickCount64() - start < 180000 && WaitForSingleObject(process, 100) == WAIT_TIMEOUT;) {
				if (std::string b; Ask(port, L"GET", L"/health", "", 2000, b) == 200) {
					now = wants;
					return true;
				}
			}
			Close();
			a_error = "The voice engine closed while opening \"" + a_m.name + "\".";
			a_error += a_card ? " The graphics card may be out of memory: close the game, or choose CPU." : " The model file may be damaged, or the \"family\" in its model.ini may be wrong.";
			return false;
		}

		// The line, already with the volume and the pauses right. Empty = a_error says why.
		util::Wav Say(const Model& a_m, const std::string& a_text, const std::vector<Recording>& a_from, unsigned a_seed, std::string& a_error)
		{
			std::string b;
			const int c = Ask(port, L"POST", L"/v1/audio/speech", Request(a_m, a_text, a_from, a_seed), 600000, b);
			auto w = c == 200 ? util::ReadWav(b).value_or(util::Wav{}) : util::Wav{};
			if (w.samples.empty()) {
				const bool closed = process && WaitForSingleObject(process, 300) == WAIT_OBJECT_0;
				a_error = closed ? "The voice engine closed before the line was ready. The memory may have run out." : "The voice engine did not make this line (code " + std::to_string(c) + "). " + text::Tidy(b.substr(0, 200));
				return {};
			}
			// Far more sound than there is text: the voice got lost.
			if (w.SecondsOf() > 40 || w.SecondsOf() > static_cast<float>(text::Letters(a_text)) / 5 + 8) {
				a_error = "The voice lost its way in this line. Try again, or change the text a little.";
				return {};
			}
			util::Rate(w, 44100);
			util::Level(w);
			util::Pauses(w, a_m.Now().pauses);
			return w;
		}

		void Close()
		{
			if (process) {
				TerminateProcess(process, 0);
				WaitForSingleObject(process, 3000);
				CloseHandle(process);
				process = nullptr;
			}
			now.clear();
		}

	private:
		static int Threads()
		{
			SYSTEM_INFO s{};
			GetSystemInfo(&s);
			return std::clamp(static_cast<int>(s.dwNumberOfProcessors) / 2, 2, 8);
		}
		static int FreePort()
		{
			WSADATA d;
			WSAStartup(MAKEWORD(2, 2), &d);
			const auto s = socket(AF_INET, SOCK_STREAM, 0);
			sockaddr_in a{};
			a.sin_family = AF_INET;
			a.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
			int n = sizeof(a), p = 0;
			if (bind(s, reinterpret_cast<sockaddr*>(&a), sizeof(a)) == 0 && getsockname(s, reinterpret_cast<sockaddr*>(&a), &n) == 0) {
				p = ntohs(a.sin_port);
			}
			closesocket(s);
			return p;
		}
		HANDLE process{ nullptr }, group{ nullptr };
		int port{ 0 };
		std::string now;
	};
}
