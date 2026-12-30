// The pieces that do not need the game nor a model. test.bat, or "build.bat tests".
#include "maker.h"

#include <cstdio>

namespace
{
	int g_wrong = 0;
	void Check(const char* a_what, bool a_ok)
	{
		g_wrong += !a_ok;
		if (!a_ok) {
			std::printf("WRONG: %s\n", a_what);
		}
	}
	void Put4(std::string& a_b, std::uint32_t a_v) { a_b.append(reinterpret_cast<const char*>(&a_v), 4); }
	void Put2(std::string& a_b, std::uint16_t a_v) { a_b.append(reinterpret_cast<const char*>(&a_v), 2); }
	void Put8(std::string& a_b, std::uint64_t a_v) { a_b.append(reinterpret_cast<const char*>(&a_v), 8); }
	std::string Field(const char* a_k, const std::string& a_v)
	{
		std::string r(a_k, 4);
		Put2(r, static_cast<std::uint16_t>(a_v.size()));
		return r + a_v;
	}
	std::string Four(std::uint32_t a_v)
	{
		std::string r;
		Put4(r, a_v);
		return r;
	}
	std::string Record(const char* a_k, std::uint32_t a_flags, std::uint32_t a_form, const std::string& a_v)
	{
		std::string r(a_k, 4);
		Put4(r, static_cast<std::uint32_t>(a_v.size()));
		Put4(r, a_flags);
		Put4(r, a_form);
		Put8(r, 0);
		return r + a_v;
	}
	std::string Group(const char* a_k, const std::string& a_v)
	{
		std::string r = "GRUP";
		Put4(r, static_cast<std::uint32_t>(a_v.size() + 24));
		r.append(a_k, 4);
		Put4(r, 0);
		Put8(r, 0);
		return r + a_v;
	}
	std::string Archive(const std::vector<std::pair<std::string, std::string>>& a_files)
	{
		std::string head = "BTDX", names, body;
		std::uint64_t at = 24 + 36 * a_files.size();
		Put4(head, 1);
		head += "GNRL";
		Put4(head, static_cast<std::uint32_t>(a_files.size()));
		std::string entries;
		for (const auto& [n, b] : a_files) {
			Put8(entries, 0);
			Put8(entries, 0);
			Put8(entries, at + body.size());
			Put4(entries, 0);
			Put4(entries, static_cast<std::uint32_t>(b.size()));
			Put4(entries, 0xBAADF00D);
			body += b;
			Put2(names, static_cast<std::uint16_t>(n.size()));
			names += n;
		}
		Put8(head, at + body.size());
		return head + entries + body + names;
	}
	void Save(const std::filesystem::path& a_p, const std::string& a_b)
	{
		std::filesystem::create_directories(a_p.parent_path());
		std::ofstream(a_p, std::ios::binary) << a_b;
	}

	void Compressed()
	{
		// Made by the zlib of Python: "the game, " four times with fixed codes, and 400 random letters with codes of their own.
		const std::string a("\x78\x9c\x2b\xc9\x48\x55\x48\x4f\xcc\x4d\xd5\x51\x28\xc1\xc3\xd2\x03\x00\x07\x48\x0c\xff", 22);
		Check("compressed, fixed codes", inflate::Open(a, 39) == "the game, the game, the game, the game.");
		const std::string b(
			"\x78\xda\x25\x90\x89\x11\xc4\x30\x08\x03\x5b\x51\x6b\x3c\x02\xfa\xaf\xe0\xd6\xb9\xc9\xc4\x09\x9f\xb4\xa6\xa5\x1a\x9d\x95"
			"\x0a\xce\x6e\x9f\x74\xeb\x6a\x97\xd6\x61\x67\x59\x7c\x82\x82\xd7\x5e\x5e\x5d\x4d\x46\x5d\xfb\x65\xbc\x5a\x8d\x38\x7a\x68"
			"\x93\x5d\x26\x54\xda\xfd\xa2\xcc\xf3\xe5\x38\xb7\x82\xfe\xcd\x90\x1c\x6b\x66\x30\x0c\x47\xa6\x14\x4d\x82\xc1\x98\x99\xda"
			"\x3d\xbd\x10\x28\x7f\xa6\x08\x7d\xf1\x20\xc0\xb1\x08\xa0\xe5\xb9\xc1\x89\xf2\x05\x88\x31\xfc\x58\x9a\xe2\xf9\xe7\x37\x1d"
			"\x1f\x8f\xfa\x89\x4c\x3d\x31\xec\x66\xdc\xe7\x02\xca\xcd\xe5\xdb\x30\x01\x2f\xc0\xa9\x3f\xb2\x7a\x7e\x46\x7f\xdf\xf5\x62"
			"\xab\xe3\xde\x15\x0d\xf0\xa1\xf5\x60\x1a\xbc\x24\x01\x89\x7a\x15\x2c\x30\x8b\x0e\x3c\x19\x51\x62\x87\x38\x5c\x4d\x67\xd6"
			"\x43\xa8\xb7\xe4\x8d\x6f\x33\xaf\x09\x03\xc6\x2b\x32\xf2\xc2\xec\xe1\x07\xc6\xfa\x89\x0a", 202);
		const auto o = inflate::Open(b, 400);
		std::uint32_t sum = 0;
		for (const char c : o) {
			sum = sum * 31 + static_cast<unsigned char>(c);
		}
		Check("compressed, its own codes", o.size() == 400 && sum == 2184275199U);
		Check("compressed, wrong size", inflate::Open(a, 40).empty() && inflate::Open(a, 38).empty());
		Check("compressed, cut short", inflate::Open(a.substr(0, 9), 39).empty());
		const std::string stored("\x78\x01\x01\x03\x00\xfc\xff" "abc" "\x02\x4d\x01\x27", 14);
		Check("stored as it is", inflate::Open(stored, 3) == "abc");
	}
	void Words()
	{
		Check("one line, single spaces", text::Tidy("  a\r\n b\t c ") == "a b c");
		Check("letters, not bytes", text::Letters("caf\xC3\xA9") == 4);
		Check("western page", text::FromGame("caf\xE9") == "caf\xC3\xA9" && text::FromGame("caf\xC3\xA9") == "caf\xC3\xA9");
		Check("quotes", text::Quotes("a\"b\\c\n") == "\"a\\\"b\\\\c\\u000a\"");
		const auto p = text::ReadPairs("\xEF\xBB\xBF; note\nName =  A  B \n#x=1\nbad\nlimit=5\n");
		Check("pairs", p.size() == 2 && p.at("name") == "A B" && p.at("limit") == "5");
		Check("readable names", game::Readable("NPCFPiper") == "Piper" && game::Readable("DLC04NPCMGage") == "Gage" && game::Readable("MaleEvenToned") == "Male Even Toned" && game::Readable("CrSwan") == "Swan" && game::Readable("RobotMrHandy") == "Robot Mr Handy");
		Check("what teaches", game::Teaches("Of course.") && !game::Teaches("Ah.") && !game::Teaches("<Alias=Player>, come here") && !game::Teaches("(grunts loudly)"));
		Check("file names", maker::FileName("I don't know: \"what?\" / no") == L"I dont know what no" && maker::FileName("...") == L"line" && maker::FileName(std::string(300, 'a')).size() == 60);
	}
	void TheGame()
	{
		const auto root = maker::Temporary() / "game";
		std::string dpds;
		Put4(dpds, 44100 * 2 * 3);
		std::string fmt;
		Put2(fmt, 0x161);
		Put2(fmt, 1);
		Put4(fmt, 44100);
		Put8(fmt, 0);
		const auto chunk = [](const char* k, const std::string& v) { return std::string(k, 4) + Four(static_cast<std::uint32_t>(v.size())) + v; };
		const auto riff = "RIFF" + Four(0) + "XWMA" + chunk("fmt ", fmt) + chunk("dpds", dpds);
		const auto fuz = "FUZE" + Four(1) + Four(5) + "12345" + riff;
		const auto table = [](std::uint32_t a_id, const std::string& a_t, bool a_sized) {
			const auto t = (a_sized ? Four(static_cast<std::uint32_t>(a_t.size() + 1)) : "") + a_t + '\0';
			return Four(1) + Four(static_cast<std::uint32_t>(t.size())) + Four(a_id) + Four(0) + t;
		};
		Save(root / "Data" / "Fallout4 - Voices.ba2", Archive({ { "Sound\\Voice\\Fallout4.esm\\NPCFTester\\0000ABCD_1.fuz", fuz }, { "Sound\\Voice\\Fallout4.esm\\NPCFTester\\0000ABCD_2.fuz", fuz }, { "Sound\\Voice\\Somebody.esp\\NPCFTester\\0000ABCD_1.fuz", fuz } }));
		Save(root / "Data" / "Fallout4 - Interface.ba2", Archive({ { "Strings/Fallout4_en.ILSTRINGS", table(9, "Hello there, neighbor.", true) }, { "Strings/Fallout4_en.STRINGS", table(9, "Test Person", false) } }));
		const auto trda = Four(0) + std::string("\1\0\0\0", 4);
		const auto info = Field("TRDA", trda) + Field("NAM1", Four(9)) + Field("TRDA", Four(0) + std::string("\2\0\0\0", 4)) + Field("NAM1", Four(77));
		Save(root / "Data" / "Fallout4.esm", Record("TES4", 0x80, 0, "") + Group("QUST", Record("QUST", 0, 1, "") + Group("ABCD", Record("INFO", 0, 0xABCD, info))) + Group("VTYP", Record("VTYP", 0, 5, Field("EDID", std::string("npcftester\0", 11)))) +
												  Group("NPC_", Record("NPC_", 0, 6, Field("ACBS", Four(0x20)) + Field("FULL", Four(9)) + Field("VTCK", Four(5)))));
		game::Library l;
		std::string error;
		const bool ok = game::Load(root / "Data", l, error);  // pointing at Data is fine too
		Check("the game opens", ok);
		Check("one voice, with the name of who has it", ok && l.voices.size() == 1 && l.voices[0].label == "Test Person" && l.voices[0].type == "NPCFTester");
		Check("only the line that has words", ok && l.voices[0].lines.size() == 1 && l.voices[0].lines[0].says == "Hello there, neighbor." && l.voices[0].lines[0].Name() == "0000ABCD_1");
		Check("its length", ok && std::abs(game::Seconds(l.voices[0].lines[0].file) - 3) < 0.01F);
		Check("found by any of its names", ok && l.Find("test per").size() == 1 && l.Find("NPCFTESTER").size() == 1 && l.Find("nobody").empty());
		Check("another folder is refused", !game::Load(root / "no" / "thing", l, error) && !error.empty());
	}
	void Models()
	{
		const auto root = maker::Temporary() / "models";
		Save(root / "good" / "model.ini", "name = Good\nfile = a.gguf\nfamily = x_tts\nlimit = 120\nrecordings = 9\npauses = 35\ntemperature = 1.8\ntop_p = 0.95\npage = javascript:x\n");
		Save(root / "good" / "a.gguf", "abc");
		Save(root / "half" / "model.ini", "name = A half\nfile = a.gguf\nfamily = x_tts\nsize = 10\nalso = b.gguf\n");
		Save(root / "half" / "a.gguf", "abc");
		Save(root / "empty" / "model.ini", "name = Empty\n");
		Save(root / "not a model" / "x.txt", "");
		auto m = engine::ReadModels(root);
		Check("three models, the ready one first", m.size() == 3 && m[0].id == "good" && m[0].Ready() && !m[1].Ready() && !m[2].Ready());
		Check("its card", m.size() == 3 && m[0].limit == 120 && m[0].recordings == 5 && std::abs(m[0].Now().pauses - 0.35F) < 0.001F && m[0].page.empty());
		Check("a download that stopped", m.size() == 3 && m[1].problem.find("not complete") != std::string::npos);
		Save(maker::Temporary() / "elsewhere" / "b.gguf", "0123456789");
		m = engine::ReadModels(root, { maker::Temporary() / "elsewhere" });
		Check("the same file in another place", std::count_if(m.begin(), m.end(), [](const auto& x) { return x.Ready(); }) == 2);
		std::filesystem::remove(maker::Temporary() / "elsewhere" / "b.gguf");
		Save(maker::Temporary() / "elsewhere" / "half" / "a.gguf", "0123456789");
		m = engine::ReadModels(root, { maker::Temporary() / "elsewhere" });
		Check("the same folder in another place", std::count_if(m.begin(), m.end(), [](const auto& x) { return x.Ready(); }) == 2);
		std::vector<engine::Model> sizes(3);
		sizes[0].id = "small", sizes[0].family = "x_tts";
		sizes[1].id = "other", sizes[1].family = "y_tts";
		sizes[2].id = "large", sizes[2].family = "x_tts", sizes[2].problem = "not here";
		maker::Settings pick;
		pick.model = "large";
		Check("another size of the chosen model, while its own file is not here", pick.Choose(sizes)->id == "small");
		Check("but not when it was asked for by name", pick.Choose(sizes, true)->id == "large");
		sizes[2].problem.clear();
		Check("and the chosen one as soon as it is", pick.Choose(sizes)->id == "large");
		sizes[1].problem = "not here", pick.model = "other";
		Check("never a different model", pick.Choose(sizes)->id == "other");
		engine::Model q;
		q.limit = 5;
		Check("the limit", maker::TextProblem("12345", q).empty() && !maker::TextProblem("123456", q).empty() && !maker::TextProblem(" ... ", q).empty());
		q.presets[0].temperature = 1.8;
		const auto one = engine::Request(q, "Hi", { { "a.wav", "A" } }, 7), two = engine::Request(q, "Hi", { { "a.wav", "A" }, { "b.wav", "B" } }, 7),
			three = engine::Request(q, "Hi", { { "a.wav", "A" }, { "b.wav", "B" }, { "c.wav", "C" } }, 7);
		Check("request with one line", one.find("\"voice_ref\":\"a.wav\",\"reference_text\":\"A\"") != std::string::npos && one.find("\"temperature\":1.80") != std::string::npos && one.find("top_p") == std::string::npos);
		q.transcript = false;
		q.presets[0].request = "\"speaking_rate\":4";
		const auto bare = engine::Request(q, "Hi", { { "a.wav", "A" } }, 7), both = engine::Request(q, "Hi", { { "a.wav", "A" }, { "b.wav", "B" } }, 7);
		Check("request without the words of the game line, and with its own options", bare.find("reference_text") == std::string::npos && bare.find("\"options\":{\"speaking_rate\":4}") != std::string::npos);
		Check("its own options together with two lines", both.find("\"options\":{\"speaking_rate\":4,\"multi_reference_cond\":") != std::string::npos);
		Save(root / "more" / "model.ini", "name = Z more\nfile = a.gguf\nfamily = y_tts\ntranscript = no\nneeds = parts\\p.dll\nenvironment = A_B=1\nrequest.speaking_rate = 4\nrequest.normalize = true\nrequest.word = 4 of\nrequest.empty =\n");
		Save(root / "more" / "a.gguf", "abc");
		const auto more = [&](const std::filesystem::path& a_e) {
			for (auto& x : engine::ReadModels(root, {}, a_e)) {
				if (x.id == "more") {
					return x;
				}
			}
			return engine::Model{};
		};
		Save(root / "sets" / "model.ini", "file = a.gguf\nfamily = x_tts\ntemperature = 0.9\nrequest.rate = 0\nrequest.size = 2\npreset.1 = Steady pace | request.rate = 4\npreset.2 = Wild | request.rate = 5, temperature = 1.5, pauses = 50\npreset.3 = no bar\n");
		Save(root / "sets" / "a.gguf", "abc");
		auto sets = engine::ReadModels(root);
		std::erase_if(sets, [](const auto& x) { return x.id != "sets"; });
		Check("the presets of a model", sets.size() == 1 && sets[0].presets.size() == 3 && sets[0].Now().name == "Standard" && sets[0].Now().request == R"("rate":0,"size":2)");
		if (sets.size() == 1) {
			auto& s = sets[0];
			Check("a preset changes only what it says", s.Use("steady PACE") && s.Now().request == R"("rate":4,"size":2)" && s.Now().temperature == 0.9 && s.Now().pauses == 1);
			Check("a preset with several changes", s.Use("Wild") && s.Now().request == R"("rate":5,"size":2)" && s.Now().temperature == 1.5 && s.Now().pauses == 0.5F);
			Check("a preset that does not exist", !s.Use("Other") && s.Now().name == "Wild");
			maker::Settings kept;
			kept.KeepPreset(s);
			s.preset = 0;
			kept.UsePresets(sets);
			Check("the preset is remembered", s.Now().name == "Wild" && kept.presets.size() == 1);
			s.preset = 0;
			kept.KeepPreset(s);
			Check("the first one is not written down", kept.presets.empty());
		}
		std::filesystem::remove_all(root / "sets");
		const auto e = maker::Temporary() / "engine";
		Check("the keys of a request", more({}).Now().request == R"("normalize":true,"speaking_rate":4,"word":"4 of")" && !more({}).transcript && more({}).environment == "A_B=1" && more({}).Ready());
		Save(e / "model_specs" / "x_tts.json", "{}");
		Check("an engine older than the model", more(e).problem.find("older") != std::string::npos);
		Save(e / "model_specs" / "y_tts.json", "{}");
		Check("a part that is missing", more(e).problem.find("p.dll") != std::string::npos);
		Save(e / "parts" / "p.dll", "x");
		Check("and with everything", more(e).Ready());
		SetEnvironmentVariableW(L"A_B", L"old");
		const auto v = engine::Environment(L"A_B=1", L"C:\\parts");
		Check("the variables of the engine", v.find(std::wstring(L"\0A_B=1\0", 7)) != v.npos && v.find(L"A_B=old") == v.npos && text::Lower(text::Utf8(v)).find("path=c:\\parts;") != std::string::npos && v.ends_with(std::wstring(2, L'\0')));
		Check("request with two, the main one last", two.find("b.wav") < two.find("a.wav") && two.find("multi_reference_cond") != std::string::npos);
		Check("request with three, the others in their order", three.find("b.wav") < three.find("c.wav") && three.find("c.wav") < three.find("a.wav"));
	}
	void Cards()
	{
		const std::string two = R"({"devices":[{"backend":"vulkan","index":0,"description":"Small","type":"igpu","memory":{"total_bytes":17000000000}},{"backend":"vulkan","index":1,"description":"Big","type":"gpu","memory":{"total_bytes":8000000000}},{"backend":"cpu","index":0,"description":"CPU","type":"cpu","memory":{"total_bytes":34000000000}}]})";
		const auto c = engine::BestCard(two);
		Check("the real card wins", c.index == 1 && c.name == "Big");
		Check("no card", engine::BestCard(R"({"devices":[{"backend":"cpu","index":0,"description":"CPU","type":"cpu","memory":{"total_bytes":1}}]})").index == -1 && engine::BestCard("").index == -1);
	}
	void Sound()
	{
		util::Wav w{ 44100, std::vector<std::int16_t>(44100 * 3) };
		for (std::size_t i = 0; i < w.samples.size(); ++i) {
			const bool silent = i > 44100 && i < 88200;
			w.samples[i] = static_cast<std::int16_t>(silent ? 0 : 5000 * std::sin(static_cast<double>(i) * 0.05));
		}
		auto same = util::ReadWav(util::MakeWav(w));
		Check("written and read", same && same->samples == w.samples && same->rate == 44100);
		util::Pauses(w, 0.35F);
		Check("one second of pause becomes 0.45", std::abs(w.SecondsOf() - 2.45F) < 0.05F);
		util::Gain(w);
		util::Wav low{ 24000, std::vector<std::int16_t>(24000) };
		for (std::size_t i = 0; i < low.samples.size(); ++i) {
			low.samples[i] = static_cast<std::int16_t>(10000 * std::sin(static_cast<double>(i) / 24000 * 2 * 3.14159265358979 * 1000));
		}
		util::Rate(low, 44100);
		double off = 0;
		for (std::size_t i = 100; i + 100 < low.samples.size(); ++i) {
			off = std::max(off, std::abs(low.samples[i] - 10000 * std::sin(static_cast<double>(i) / 44100 * 2 * 3.14159265358979 * 1000)));
		}
		Check("the same sound at the game's rate", low.rate == 44100 && low.samples.size() == 44100 && off < 30);
		Check("full volume", *std::max_element(w.samples.begin(), w.samples.end()) > 26000);
	}
}

int main()
{
	maker::Clean();
	Compressed();
	Words();
	TheGame();
	Models();
	Cards();
	Sound();
	maker::Clean();
	std::printf(g_wrong ? "%d WRONG\n" : "TESTS OK\n", g_wrong);
	return g_wrong != 0;
}
