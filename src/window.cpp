// QualityVoiceGenerator.exe: the window. Choose who speaks, a line of the game for the voice to follow, and write what to say.
#include "maker.h"

#include <commctrl.h>
#include <dwmapi.h>
#include <shellapi.h>
#include <shobjidl.h>
#include <thread>
#include <uxtheme.h>
#include <windowsx.h>
#include <mmsystem.h>
#pragma comment(lib, "dwmapi")
#pragma comment(lib, "uxtheme")
#pragma comment(lib, "winmm")

namespace
{
	namespace fs = std::filesystem;
	using text::Utf8;
	using text::Wide;

	enum Page { kMake, kSetup, kTips, kPages, kWelcome = kPages };  // the welcome has no tab: it is only there the first time
	constexpr const wchar_t* PAGES[kPages]{ L"New line", L"Setup", L"Tips" };
	enum Id
	{
		TAB = 100,  // and the number of the page
		WHO_FIND = 201, WHO_LIST, LINE_FIND, LINE_LIST, PLAY_GAME, SAY, RUN_ON, MAKE, PLAY, FOLDER,
		GAME_CHOOSE = 301, MODEL_LIST, MODEL_FOLDER, MODEL_PAGE, MODEL_AGAIN, OUT_CHOOSE, OUT_OPEN, START, PRESET_LIST
	};
	constexpr UINT WM_LOADED = WM_APP + 1, WM_MADE = WM_APP + 2;
	constexpr int WIDE = 940, TALL = 760;

	// The green of the game's menus, softer: here there is much more to read. Everything else comes from it.
	constexpr COLORREF Shade(int a_p) { return RGB(84 * a_p / 100, 186 * a_p / 100, 92 * a_p / 100); }
	constexpr COLORREF ACCENT = Shade(100), BACKGROUND = RGB(15, 18, 15), BOX = RGB(27, 32, 28), EDGE = RGB(58, 70, 60), TEXTS = Shade(100), CHOSEN = Shade(34), DARK = RGB(0, 14, 0);
	constexpr COLORREF READING = RGB(245, 248, 245), READING_WEAK = RGB(214, 221, 214), DIM = RGB(128, 142, 128);  // what is read is white; green only shows where you are, what is chosen and what to press

	HWND g_window, g_tab[kPages], g_who, g_whoFind, g_line, g_lineFind, g_lineNote, g_playGame, g_say, g_count, g_limit, g_run, g_make, g_play, g_state, g_game, g_gameNote, g_model, g_preset, g_modelNote, g_modelPage, g_out, g_tips, g_firstGame, g_firstNote, g_firstVoice, g_start;
	std::vector<HWND> g_page[kPages + 1];
	Page g_here = kMake;
	HFONT g_font, g_bold, g_title, g_strong;
	HBRUSH g_background, g_box;
	int g_dpi = 96;
	int P(int a_v) { return MulDiv(a_v, g_dpi, 96); }

	maker::Settings g_settings;
	std::vector<engine::Model> g_models;
	const engine::Model* g_chosen = nullptr;
	game::Library g_library;
	engine::Card g_card;
	engine::Engine g_engine;
	const game::Voice* g_voice = nullptr;
	std::vector<const game::Voice*> g_whoShown;
	std::vector<const game::Line*> g_lineShown;
	std::vector<const game::Line*> g_from;  // the chosen lines; the first is the one the voice follows
	std::vector<float> g_seconds;           // of each line of g_voice
	fs::path g_last;                        // the last file made
	unsigned g_seed = 7;
	bool g_busy = false, g_loading = false;

	// ------------------------------------------------------------ drawing
	void Fill(HDC a_dc, const RECT& a_r, COLORREF a_c)
	{
		const auto b = CreateSolidBrush(a_c);
		FillRect(a_dc, &a_r, b);
		DeleteObject(b);
	}
	void Frame(HDC a_dc, const RECT& a_r, COLORREF a_c)
	{
		const auto b = CreateSolidBrush(a_c);
		FrameRect(a_dc, &a_r, b);
		DeleteObject(b);
	}
	std::wstring TextOf(HWND a_h)
	{
		std::wstring t(static_cast<std::size_t>(GetWindowTextLengthW(a_h)) + 1, L'\0');
		t.resize(static_cast<std::size_t>(GetWindowTextW(a_h, t.data(), static_cast<int>(t.size()))));
		return t;
	}

	void PaintTab(const DRAWITEMSTRUCT& a_d)
	{
		const auto dc = a_d.hDC;
		auto r = a_d.rcItem;
		const bool here = static_cast<int>(a_d.CtlID) - TAB == g_here, focus = (a_d.itemState & ODS_FOCUS) && !(a_d.itemState & ODS_NOFOCUSRECT);
		const int g = P(2), top = r.top + P(10);
		const auto pen = [&](int x0, int y0, int x1, int y1) { Fill(dc, { x0, y0, x1, y1 }, TEXTS); };
		if (here) {  // the line below opens around the open page
			pen(r.left, top, r.left + g, r.bottom);
			pen(r.right - g, top, r.right, r.bottom);
			pen(r.left, top, r.left + P(9), top + g);
			pen(r.right - P(9), top, r.right, top + g);
		} else {
			pen(r.left, r.bottom - g, r.right, r.bottom);
		}
		auto t = TextOf(a_d.hwndItem);
		CharUpperW(t.data());
		SelectObject(dc, g_strong);
		SetTextColor(dc, here || focus ? TEXTS : READING_WEAK);
		r.bottom -= P(4);
		DrawTextW(dc, t.c_str(), -1, &r, DT_SINGLELINE | DT_VCENTER | DT_CENTER | DT_NOPREFIX);
		if (focus) {
			SIZE q{};
			GetTextExtentPoint32W(dc, t.c_str(), static_cast<int>(t.size()), &q);
			const int x = (r.left + r.right - q.cx) / 2, y = (r.top + r.bottom + q.cy) / 2;
			Fill(dc, { x, y, x + q.cx, y + P(1) }, TEXTS);
		}
	}
	void PaintButton(const DRAWITEMSTRUCT& a_d)
	{
		const auto dc = a_d.hDC;
		auto r = a_d.rcItem;
		const int id = static_cast<int>(a_d.CtlID);
		const bool dim = a_d.itemState & ODS_DISABLED, down = a_d.itemState & ODS_SELECTED, focus = (a_d.itemState & ODS_FOCUS) && !(a_d.itemState & ODS_NOFOCUSRECT);
		const bool strong = !dim && (id == MAKE || id == START);
		if (!dim) {
			Fill(dc, r, strong ? (down ? TEXTS : ACCENT) : down ? EDGE : BOX);
		}
		Frame(dc, r, dim ? RGB(40, 47, 41) : strong ? ACCENT : EDGE);
		if (focus) {
			RECT m = r;
			InflateRect(&m, -P(3), -P(3));
			Frame(dc, m, strong ? DARK : TEXTS);
		}
		auto t = TextOf(a_d.hwndItem);
		SelectObject(dc, g_font);
		SetTextColor(dc, dim ? DIM : strong ? DARK : READING);
		SelectObject(dc, strong ? g_bold : g_font);
		InflateRect(&r, -P(8), 0);
		DrawTextW(dc, t.c_str(), -1, &r, DT_SINGLELINE | DT_VCENTER | DT_CENTER | DT_NOPREFIX | DT_END_ELLIPSIS);
	}
	void PaintRow(const DRAWITEMSTRUCT& a_d)
	{
		if (a_d.itemID == static_cast<UINT>(-1)) {
			return;
		}
		const auto dc = a_d.hDC;
		auto r = a_d.rcItem;
		const bool on = a_d.itemState & ODS_SELECTED;
		Fill(dc, r, on ? CHOSEN : BOX);
		if (on) {
			Fill(dc, { r.left, r.top, r.left + P(4), r.bottom }, ACCENT);
		}
		std::wstring left, right;
		if (a_d.CtlID == WHO_LIST && a_d.itemID < g_whoShown.size()) {
			left = TextOf(a_d.hwndItem);
			left.resize(static_cast<std::size_t>(SendMessageW(a_d.hwndItem, LB_GETTEXTLEN, a_d.itemID, 0)) + 1);
			SendMessageW(a_d.hwndItem, LB_GETTEXT, a_d.itemID, reinterpret_cast<LPARAM>(left.data()));
			left.pop_back();
			right = std::to_wstring(g_whoShown[a_d.itemID]->lines.size());
		} else if (a_d.CtlID == LINE_LIST && a_d.itemID < g_lineShown.size()) {
			const auto* l = g_lineShown[a_d.itemID];
			left = Wide(l->says);
			if (const auto i = std::find(g_from.begin(), g_from.end(), l); i != g_from.end() && g_from.size() > 1) {
				left = std::to_wstring(i - g_from.begin() + 1) + L".  " + left;  // the order matters: the voice follows the first one most
			}
			wchar_t t[16]{};
			swprintf_s(t, L"%.1f s", l->seconds);
			right = t;
		} else if (a_d.CtlID == MODEL_LIST && a_d.itemID < g_models.size()) {
			left = Wide(g_models[a_d.itemID].name);
			right = g_models[a_d.itemID].Ready() ? L"" : L"not downloaded";
		} else if (a_d.CtlID == PRESET_LIST && g_chosen && a_d.itemID < g_chosen->presets.size()) {
			left = Wide(g_chosen->presets[a_d.itemID].name);
		} else if (a_d.CtlID == RUN_ON) {
			const bool card = g_card.index >= 0 && a_d.itemID == 0;
			left = card ? L"GPU: " + Wide(g_card.name) : L"CPU";
			right = card ? L"" : L"slower";
		}
		SelectObject(dc, g_font);
		SetBkMode(dc, TRANSPARENT);
		SetTextColor(dc, READING_WEAK);
		RECT s{ r.right - P(110), r.top, r.right - P(8), r.bottom };
		SIZE q{};
		GetTextExtentPoint32W(dc, right.c_str(), static_cast<int>(right.size()), &q);
		DrawTextW(dc, right.c_str(), -1, &s, DT_SINGLELINE | DT_VCENTER | DT_RIGHT | DT_NOPREFIX);
		SetTextColor(dc, READING);
		r.left += P(10);
		r.right -= q.cx + P(20);
		DrawTextW(dc, left.c_str(), -1, &r, DT_SINGLELINE | DT_VCENTER | DT_NOPREFIX | DT_END_ELLIPSIS);
		if (a_d.itemState & ODS_FOCUS && !on) {
			Frame(dc, a_d.rcItem, EDGE);
		}
	}

	// A hint while the field is empty.
	LRESULT CALLBACK Field(HWND a_w, UINT a_m, WPARAM a_wp, LPARAM a_lp, UINT_PTR, DWORD_PTR a_hint)
	{
		if (a_m == WM_CHAR && a_wp == 1 && GetKeyState(VK_CONTROL) < 0) {  // Ctrl+A, which a field of several rows does not know
			SendMessageW(a_w, EM_SETSEL, 0, -1);
			return 0;
		}
		const auto r = DefSubclassProc(a_w, a_m, a_wp, a_lp);
		if (a_m == WM_SETFOCUS || a_m == WM_KILLFOCUS) {
			InvalidateRect(g_window, nullptr, FALSE);
		}
		if (a_m == WM_PAINT && !GetWindowTextLengthW(a_w)) {
			const auto dc = GetDC(a_w);
			RECT q;
			GetClientRect(a_w, &q);
			q.left += P(2);
			const auto before = SelectObject(dc, g_font);
			SetBkMode(dc, TRANSPARENT);
			SetTextColor(dc, RGB(168, 178, 168));
			DrawTextW(dc, reinterpret_cast<const wchar_t*>(a_hint), -1, &q, DT_NOPREFIX | DT_WORDBREAK);
			SelectObject(dc, before);
			ReleaseDC(a_w, dc);
		}
		return r;
	}
	// The choice box of Windows takes no color: the closed part is painted here.
	LRESULT CALLBACK Choice(HWND a_w, UINT a_m, WPARAM a_wp, LPARAM a_lp, UINT_PTR, DWORD_PTR)
	{
		if (a_m != WM_PAINT) {
			const auto r = DefSubclassProc(a_w, a_m, a_wp, a_lp);
			if (a_m == WM_SETFOCUS || a_m == WM_KILLFOCUS || a_m == CB_SETCURSEL || a_m == WM_ENABLE) {
				InvalidateRect(a_w, nullptr, FALSE);
			}
			return r;
		}
		PAINTSTRUCT q;
		const auto dc = BeginPaint(a_w, &q);
		RECT r;
		GetClientRect(a_w, &r);
		Fill(dc, r, BOX);
		if (GetFocus() == a_w) {
			Frame(dc, r, TEXTS);
		}
		SetBkMode(dc, TRANSPARENT);
		SetTextColor(dc, IsWindowEnabled(a_w) ? READING : DIM);
		SelectObject(dc, g_font);
		RECT l{ r.left + P(10), r.top, r.right - P(32), r.bottom };
		DrawTextW(dc, TextOf(a_w).c_str(), -1, &l, DT_SINGLELINE | DT_VCENTER | DT_NOPREFIX | DT_END_ELLIPSIS);
		const int x = r.right - P(18), y = (r.top + r.bottom) / 2, d = P(4);
		const POINT s[]{ { x - d, y - d / 2 }, { x + d, y - d / 2 }, { x, y + d / 2 + 1 } };
		const auto b = CreateSolidBrush(TEXTS);
		const auto b0 = SelectObject(dc, b), c0 = SelectObject(dc, GetStockObject(NULL_PEN));
		Polygon(dc, s, 3);
		SelectObject(dc, b0);
		SelectObject(dc, c0);
		DeleteObject(b);
		EndPaint(a_w, &q);
		return 0;
	}

	// ------------------------------------------------------------ state
	void Write(HWND a_h, const std::wstring& a_t)
	{
		if (TextOf(a_h) != a_t) {
			SetWindowTextW(a_h, a_t.c_str());
			InvalidateRect(a_h, nullptr, TRUE);
		}
	}
	void State(const std::wstring& a_t) { Write(g_state, a_t); }
	void Enable(HWND a_h, bool a_on)
	{
		if (!a_on && GetFocus() == a_h) {
			SetFocus(g_here == kWelcome ? g_page[kWelcome][4] : g_tab[g_here]);  // the keyboard cannot stay on a dimmed button
		}
		EnableWindow(a_h, a_on);
		InvalidateRect(a_h, nullptr, TRUE);
	}
	std::string Says() { return text::Tidy(Utf8(TextOf(g_say))); }

	// The counter, the limit and which buttons can be pressed.
	// The line just clicked, if it is one of the chosen: the one to hear and to read whole.
	const game::Line* Current()
	{
		const auto i = static_cast<std::size_t>(SendMessageW(g_line, LB_GETCARETINDEX, 0, 0));
		return i < g_lineShown.size() && std::find(g_from.begin(), g_from.end(), g_lineShown[i]) != g_from.end() ? g_lineShown[i] : g_from.front();
	}
	void Refresh()
	{
		const auto n = text::Letters(Says());
		const auto limit = g_chosen ? g_chosen->limit : 0;
		Write(g_count, std::to_wstring(n) + L" / " + std::to_wstring(limit));
		std::wstring t;
		if (n > limit) {
			t = std::to_wstring(n - limit) + L" characters over the limit. Split it into two lines.";
		} else if (g_chosen) {
			t = L"Up to " + std::to_wstring(limit) + L" characters" + (g_chosen->id.starts_with("audio8-realistic") || g_chosen->id == "voxtream3" ? L": the longest text that came out whole in our tests. Past it, words get lost." : L", the limit written in the card of this model.");
		}
		Write(g_limit, t);
		Enable(g_make, !g_busy && !g_loading && g_chosen && g_chosen->Ready() && !g_from.empty() && n && n <= limit);
		Enable(g_playGame, !g_from.empty());
		std::error_code ec;
		Enable(g_play, !g_busy && !g_last.empty() && fs::exists(g_last, ec));
		Enable(g_run, !g_busy);
		std::wstring note = L"Click the line of the game that sounds the way you want: the new one follows its voice and its mood.";
		if (g_chosen && g_chosen->recordings > 2) {
			note = L"Best: three lines with the mood you want. Click the closest one first, then Ctrl+click two more.";
		} else if (g_chosen && g_chosen->recordings > 1) {
			note += L" Ctrl+click adds one more.";
		}
		if (!g_from.empty()) {
			note = L"\x201C" + Wide(Current()->says) + L"\x201D";
			if (g_from.size() > 1) {
				note += L"  + " + std::to_wstring(g_from.size() - 1) + L" more";
			}
		}
		Write(g_lineNote, note);
	}

	std::wstring Matching(const game::Voice& a_v, const std::string& a_find)
	{
		if (!a_find.empty() && text::Lower(a_v.label).find(a_find) == std::string::npos) {
			for (const auto& n : a_v.names) {  // found by the name of someone who shares this voice
				if (text::Lower(n).find(a_find) != std::string::npos) {
					return Wide(n + " (" + a_v.label + ")");
				}
			}
		}
		return Wide(a_v.label);
	}
	// The chosen lines stay when the search changes, at the top of the list: each mood needs its own search.
	void ShowLines()
	{
		const auto suits = [](const game::Line& l) { return l.seconds >= g_chosen->shortest && l.seconds <= g_chosen->longest; };
		std::erase_if(g_from, [&](const auto* l) { return !g_voice || !g_chosen || !suits(*l); });
		if (g_chosen && g_from.size() > static_cast<std::size_t>(g_chosen->recordings)) {
			g_from.resize(static_cast<std::size_t>(g_chosen->recordings));
		}
		g_lineShown.clear();
		const auto find = text::Lower(text::Tidy(Utf8(TextOf(g_lineFind))));
		SendMessageW(g_line, WM_SETREDRAW, FALSE, 0);
		SendMessageW(g_line, LB_RESETCONTENT, 0, 0);
		if (g_voice && g_chosen) {
			SendMessageW(g_line, LB_INITSTORAGE, g_voice->lines.size(), static_cast<LPARAM>(g_voice->lines.size() * 200));
			const auto add = [](const game::Line& l) {
				g_lineShown.push_back(&l);
				SendMessageW(g_line, LB_ADDSTRING, 0, reinterpret_cast<LPARAM>(Wide(l.says).c_str()));
			};
			for (const auto* l : g_from) {
				add(*l);
				SendMessageW(g_line, LB_SETSEL, TRUE, static_cast<LPARAM>(g_lineShown.size() - 1));
			}
			for (const auto& l : g_voice->lines) {
				if (std::find(g_from.begin(), g_from.end(), &l) == g_from.end() && suits(l) && (find.empty() || text::Lower(l.says).find(find) != std::string::npos)) {
					add(l);
				}
			}
			SendMessageW(g_line, LB_SETTOPINDEX, 0, 0);
		}
		SendMessageW(g_line, WM_SETREDRAW, TRUE, 0);
		InvalidateRect(g_line, nullptr, TRUE);
		Refresh();
	}
	void ShowWho()
	{
		const auto find = text::Lower(text::Tidy(Utf8(TextOf(g_whoFind))));
		g_whoShown.clear();
		SendMessageW(g_who, WM_SETREDRAW, FALSE, 0);
		SendMessageW(g_who, LB_RESETCONTENT, 0, 0);
		int same = -1;
		for (const auto& v : g_library.voices) {
			const auto t = Matching(v, find);
			if (find.empty() || text::Lower(Utf8(t)).find(find) != std::string::npos || text::Lower(v.type).find(find) != std::string::npos) {
				same = &v == g_voice ? static_cast<int>(g_whoShown.size()) : same;
				g_whoShown.push_back(&v);
				SendMessageW(g_who, LB_ADDSTRING, 0, reinterpret_cast<LPARAM>(t.c_str()));
			}
		}
		SendMessageW(g_who, LB_SETCURSEL, static_cast<WPARAM>(same), 0);
		SendMessageW(g_who, WM_SETREDRAW, TRUE, 0);
		InvalidateRect(g_who, nullptr, TRUE);
	}
	void ChooseWho()
	{
		const auto i = static_cast<std::size_t>(SendMessageW(g_who, LB_GETCURSEL, 0, 0));
		if (i < g_whoShown.size() && g_whoShown[i] != g_voice) {
			auto* v = const_cast<game::Voice*>(g_whoShown[i]);
			for (auto& l : v->lines) {
				l.seconds = l.seconds < 0 ? game::Seconds(l.file) : l.seconds;
			}
			g_voice = v;
			g_from.clear();
			State(L"");
			SetWindowTextW(g_lineFind, L"");
			ShowLines();
		}
	}
	void ChooseLines()
	{
		const auto caret = static_cast<int>(SendMessageW(g_line, LB_GETCARETINDEX, 0, 0));
		std::vector<int> on(static_cast<std::size_t>(std::max<LRESULT>(0, SendMessageW(g_line, LB_GETSELCOUNT, 0, 0))));
		on.resize(static_cast<std::size_t>(std::max<LRESULT>(0, SendMessageW(g_line, LB_GETSELITEMS, on.size(), reinterpret_cast<LPARAM>(on.data())))));
		std::vector<const game::Line*> now;
		for (const int i : on) {
			now.push_back(g_lineShown[static_cast<std::size_t>(i)]);
		}
		// The order of the clicks stays: the first one is the main line.
		std::erase_if(g_from, [&](const auto* l) { return std::find(now.begin(), now.end(), l) == now.end(); });
		for (const auto* l : now) {
			if (std::find(g_from.begin(), g_from.end(), l) == g_from.end()) {
				g_from.push_back(l);
			}
		}
		const auto most = static_cast<std::size_t>(g_chosen ? g_chosen->recordings : 1);
		if (g_from.size() > most) {  // one too many: the one just clicked takes the place of the last
			const auto* l = g_lineShown[static_cast<std::size_t>(std::clamp(caret, 0, static_cast<int>(g_lineShown.size()) - 1))];
			g_from.resize(most);
			if (std::find(g_from.begin(), g_from.end(), l) == g_from.end()) {
				g_from.back() = l;
			}
			for (std::size_t i = 0; i < g_lineShown.size(); ++i) {
				if (const bool stays = std::find(g_from.begin(), g_from.end(), g_lineShown[i]) != g_from.end(); stays != (SendMessageW(g_line, LB_GETSEL, i, 0) > 0)) {
					SendMessageW(g_line, LB_SETSEL, stays, static_cast<LPARAM>(i));
				}
			}
		}
		InvalidateRect(g_line, nullptr, FALSE);  // the numbers of the order
		Refresh();
	}

	// ------------------------------------------------------------ sound
	void PlayFile(const fs::path& a_p)
	{
		PlaySoundW(nullptr, nullptr, 0);
		if (!PlaySoundW(a_p.c_str(), nullptr, SND_FILENAME | SND_ASYNC | SND_NODEFAULT)) {
			State(L"Windows could not play this sound.");
		}
	}
	void PlayGame()
	{
		std::error_code ec;
		fs::create_directories(maker::Temporary(), ec);
		PlaySoundW(nullptr, nullptr, 0);
		const auto p = maker::Temporary() / "game.wav";
		if (!g_from.empty() && util::SaveWav(p, maker::Original(*Current()))) {
			PlayFile(p);
		}
	}

	// ------------------------------------------------------------ work outside the window
	void LoadGame()
	{
		if (g_settings.game.empty()) {
			State(L"Choose the folder of Fallout 4 in Setup.");
			return;
		}
		g_loading = true;
		State(L"Reading the voices of the game...");
		Refresh();
		std::thread([folder = g_settings.game] {
			auto* l = new game::Library;
			std::string error;
			CoInitializeEx(nullptr, COINIT_MULTITHREADED);
			const bool ok = game::Load(folder, *l, error);
			const auto card = engine::FindCard(maker::EngineFile(folder));
			g_card = card;  // the window only looks at it after the message below
			CoUninitialize();
			PostMessageW(g_window, WM_LOADED, reinterpret_cast<WPARAM>(new std::string(ok ? "" : error)), reinterpret_cast<LPARAM>(l));
		}).detach();
	}
	struct Made
	{
		util::Wav sound;
		std::string error;
		fs::path file;
		float took;
		bool gpu;
	};
	void Make()
	{
		if (!IsWindowEnabled(g_make)) {
			return;
		}
		g_busy = true;
		PlaySoundW(nullptr, nullptr, 0);
		const bool gpu = g_settings.gpu && g_card.index >= 0;
		State(gpu ? L"Making the line on the graphics card. The first one takes longer, while the model opens..." : L"Making the line on the processor. It can take a minute or more...");
		Refresh();
		maker::Order o{ g_from, Says(), g_seed++ };
		std::thread([o, model = *g_chosen, gpu, card = g_card, exe = maker::EngineFile(g_settings.game), folder = g_settings.out / maker::FileName(g_voice->label)] {
			auto* m = new Made{ {}, {}, {}, 0, gpu };
			const auto start = GetTickCount64();
			m->sound = maker::Make(g_engine, exe, model, gpu ? &card : nullptr, o, m->error);
			if (!m->sound.samples.empty()) {
				std::error_code ec;
				fs::create_directories(folder, ec);
				m->file = maker::Free(folder, maker::FileName(o.says));
				if (!util::SaveWav(m->file, m->sound)) {
					m->error = "The file could not be saved in " + Utf8(folder.wstring()) + ".";
				}
			}
			m->took = static_cast<float>(GetTickCount64() - start) / 1000;
			PostMessageW(g_window, WM_MADE, 0, reinterpret_cast<LPARAM>(m));
		}).detach();
	}

	// ------------------------------------------------------------ setup
	void ShowSetup()
	{
		for (const auto h : { g_game, g_firstGame }) {
			Write(h, g_settings.game.empty() ? L"Not found yet" : g_settings.game.wstring());
		}
		std::size_t lines = 0;
		for (const auto& v : g_library.voices) {
			lines += v.lines.size();
		}
		const std::wstring found = std::to_wstring(g_library.voices.size()) + L" voices and " + std::to_wstring(lines) + L" lines found.";
		Write(g_firstNote, g_loading ? L"Reading the voices..." : !g_library.voices.empty() ? L"This is the right folder: " + found : L"Choose the folder that has Fallout4.exe inside. With Steam it is usually C:\\Program Files (x86)\\Steam\\steamapps\\common\\Fallout 4.");
		Enable(g_start, !g_loading && !g_library.voices.empty());
		Write(g_gameNote, g_loading ? L"Reading..." : g_library.voices.empty() ? L"The folder where Fallout 4 is installed. The program only reads it, and never changes anything there." : found + L" The program only reads this folder, and never changes anything in it.");
		Write(g_out, g_settings.out.wstring());
		std::wstring t = L"No model yet. Each one is a folder in \"models\", beside this program. See docs\\MODELS.md.";
		if (g_chosen) {
			const std::string get = g_chosen->id == "audio8-realistic" ? "get-voice.bat" : g_chosen->id == "audio8-realistic-small" ? "get-voice-small.bat" : g_chosen->id == "voxtream3" ? "get-voxtream3.bat" : "";
			t = Wide(g_chosen->Ready() ? g_chosen->note : g_chosen->problem + (!get.empty() ? " Run " + get + " in the folder of this program, then press Look again." : g_chosen->page.empty() ? "" : " Press Model page to get it, then Look again."));
			t += L" Up to " + std::to_wstring(g_chosen->limit) + L" characters a line, " + (g_chosen->recordings > 1 ? L"up to " + std::to_wstring(g_chosen->recordings) + L" game lines at once." : L"one game line at a time.");
		}
		std::error_code ec;
		if (const auto e = maker::EngineFile(g_settings.game); !fs::exists(e, ec)) {
			t = L"The voice engine is missing: run get-voice.bat in the folder of this program, then press Look again.";
		}
		Write(g_modelNote, t);
		Write(g_firstVoice, g_chosen && g_chosen->Ready() && fs::exists(maker::EngineFile(g_settings.game), ec) ? L"Ready: " + Wide(g_chosen->name) + L"." : L"Not here yet. Run get-voice.bat in the folder of this program, and press Look again in Setup when it ends. You can go on without it for now.");
		// Each model brings its own: what works in one is read aloud by another.
		const auto tips = g_chosen ? util::Read(maker::Program() / "models" / Wide(g_chosen->id) / "tips.txt") : std::nullopt;
		Write(g_tips, tips ? Wide(*tips) : L"The folder of this model has no tips.txt.\n\nWhat helps in any model: choose a clean line of the game, spoken in the mood you want, between 3 and 12 seconds long. Punctuation is part of the acting. If a line does not come out right, make it again.");
		Enable(g_modelPage, g_chosen && !g_chosen->page.empty());
		SendMessageW(g_preset, CB_RESETCONTENT, 0, 0);
		if (g_chosen) {
			for (const auto& p : g_chosen->presets) {
				SendMessageW(g_preset, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(Wide(p.name).c_str()));
			}
			SendMessageW(g_preset, CB_SETCURSEL, g_chosen->preset, 0);
		}
		SendMessageW(g_run, CB_RESETCONTENT, 0, 0);
		if (g_card.index >= 0) {
			SendMessageW(g_run, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>((L"GPU: " + Wide(g_card.name)).c_str()));
		}
		SendMessageW(g_run, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(L"CPU"));
		SendMessageW(g_run, CB_SETCURSEL, g_card.index >= 0 && !g_settings.gpu ? 1 : 0, 0);
		InvalidateRect(g_window, nullptr, FALSE);
	}
	void ShowModels()
	{
		g_models = maker::Models(g_settings.game);
		g_settings.UsePresets(g_models);
		g_chosen = g_settings.Choose(g_models);
		SendMessageW(g_model, CB_RESETCONTENT, 0, 0);
		for (const auto& m : g_models) {
			SendMessageW(g_model, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(Wide(m.name).c_str()));
		}
		SendMessageW(g_model, CB_SETCURSEL, g_chosen ? static_cast<WPARAM>(g_chosen - g_models.data()) : static_cast<WPARAM>(-1), 0);
		ShowSetup();
		ShowLines();
	}
	fs::path PickFolder(const wchar_t* a_title, const fs::path& a_from)
	{
		IFileOpenDialog* d = nullptr;
		fs::path r;
		if (FAILED(CoCreateInstance(CLSID_FileOpenDialog, nullptr, CLSCTX_ALL, IID_PPV_ARGS(&d)))) {
			return r;
		}
		d->SetOptions(FOS_PICKFOLDERS | FOS_FORCEFILESYSTEM | FOS_PATHMUSTEXIST);
		d->SetTitle(a_title);
		IShellItem* i = nullptr;
		if (!a_from.empty() && SUCCEEDED(SHCreateItemFromParsingName(a_from.c_str(), nullptr, IID_PPV_ARGS(&i)))) {
			d->SetFolder(i);
			i->Release();
		}
		if (SUCCEEDED(d->Show(g_window)) && SUCCEEDED(d->GetResult(&i))) {
			PWSTR p = nullptr;
			if (SUCCEEDED(i->GetDisplayName(SIGDN_FILESYSPATH, &p))) {
				r = p;
				CoTaskMemFree(p);
			}
			i->Release();
		}
		d->Release();
		return r;
	}
	void OpenFolder(const fs::path& a_p)
	{
		std::error_code ec;
		fs::create_directories(a_p, ec);
		ShellExecuteW(g_window, L"open", a_p.c_str(), nullptr, nullptr, SW_SHOWNORMAL);
	}

	void Show(Page a_p)
	{
		g_here = a_p;
		for (int i = 0; i <= kPages; ++i) {
			for (const auto h : g_page[i]) {
				ShowWindow(h, i == a_p ? SW_SHOW : SW_HIDE);
			}
		}
		for (const auto h : g_tab) {
			ShowWindow(h, a_p == kWelcome ? SW_HIDE : SW_SHOW);
			InvalidateRect(h, nullptr, TRUE);
		}
		InvalidateRect(g_window, nullptr, TRUE);
	}

	void Command(int a_id, int a_what)
	{
		switch (a_id) {
		case IDOK:
			if (g_here == kMake && GetFocus() == g_say) {
				Make();
			} else if (const auto f = GetFocus(); f && (GetWindowLongPtrW(f, GWL_STYLE) & BS_TYPEMASK) == BS_OWNERDRAW && GetDlgCtrlID(f) >= TAB) {
				Command(GetDlgCtrlID(f), BN_CLICKED);
			}
			break;
		case WHO_FIND:
			if (a_what == EN_CHANGE) {
				ShowWho();
			}
			break;
		case LINE_FIND:
			if (a_what == EN_CHANGE) {
				ShowLines();
			}
			break;
		case SAY:
			if (a_what == EN_CHANGE) {
				Refresh();
			}
			break;
		case WHO_LIST:
			if (a_what == LBN_SELCHANGE) {
				ChooseWho();
			}
			break;
		case LINE_LIST:
			if (a_what == LBN_SELCHANGE) {
				ChooseLines();
			} else if (a_what == LBN_DBLCLK) {
				PlayGame();
			}
			break;
		case PLAY_GAME:
			PlayGame();
			break;
		case RUN_ON:
			if (a_what == CBN_SELCHANGE && g_card.index >= 0) {  // with no card there is only one choice, and what the person chose before stays
				g_settings.gpu = SendMessageW(g_run, CB_GETCURSEL, 0, 0) == 0;
				g_settings.Save();
			}
			break;
		case MAKE:
			Make();
			break;
		case PLAY:
			PlayFile(g_last);
			break;
		case FOLDER:
			if (std::error_code ec; !g_last.empty() && fs::exists(g_last, ec)) {
				ShellExecuteW(g_window, L"open", L"explorer.exe", (L"/select,\"" + g_last.wstring() + L"\"").c_str(), nullptr, SW_SHOWNORMAL);
			} else {
				OpenFolder(g_settings.out);
			}
			break;
		case GAME_CHOOSE:
			if (const auto p = PickFolder(L"Where is Fallout 4 installed?", g_settings.game.empty() ? fs::path(L"C:\\Program Files (x86)\\Steam\\steamapps\\common") : g_settings.game); !p.empty()) {
				if (const auto g = game::Near(p); g.empty()) {
					for (const auto h : { g_gameNote, g_firstNote }) {
						Write(h, L"Fallout 4 is not in \"" + p.wstring() + L"\". Choose the folder that has Fallout4.exe and Data inside.");
					}
				} else {
					g_settings.game = g;
					g_settings.Save();
					LoadGame();
					ShowSetup();
				}
			}
			break;
		case MODEL_LIST:
			if (const auto i = static_cast<std::size_t>(SendMessageW(g_model, CB_GETCURSEL, 0, 0)); a_what == CBN_SELCHANGE && i < g_models.size()) {
				g_chosen = &g_models[i];
				g_settings.model = g_chosen->id;
				g_settings.Save();
				ShowSetup();
				ShowLines();
			}
			break;
		case PRESET_LIST:
			if (const auto i = static_cast<std::size_t>(SendMessageW(g_preset, CB_GETCURSEL, 0, 0)); a_what == CBN_SELCHANGE && g_chosen && i < g_chosen->presets.size()) {
				auto& m = g_models[static_cast<std::size_t>(g_chosen - g_models.data())];
				m.preset = i;
				g_settings.KeepPreset(m);
				g_settings.Save();
			}
			break;
		case MODEL_FOLDER:
			OpenFolder(maker::Program() / "models");
			break;
		case MODEL_PAGE:
			if (g_chosen && !g_chosen->page.empty()) {
				ShellExecuteW(g_window, L"open", Wide(g_chosen->page).c_str(), nullptr, nullptr, SW_SHOWNORMAL);
			}
			break;
		case MODEL_AGAIN:
			if (!g_loading && !g_busy) {
				ShowModels();
				LoadGame();
				ShowSetup();
			}
			break;
		case OUT_CHOOSE:
			if (const auto p = PickFolder(L"Where should the new lines be saved?", g_settings.out); !p.empty()) {
				g_settings.out = p;
				g_settings.Save();
				ShowSetup();
			}
			break;
		case OUT_OPEN:
			OpenFolder(g_settings.out);
			break;
		case START:
			g_settings.Save();
			Show(kMake);
			SetFocus(g_whoFind);
			break;
		default:
			if (a_id >= TAB && a_id < TAB + int{ kPages }) {
				Show(static_cast<Page>(a_id - TAB));
			}
		}
	}

	void PaintWindow(HDC a_dc)
	{
		RECT r;
		GetClientRect(g_window, &r);
		FillRect(a_dc, &r, g_background);
		for (const auto h : { g_whoFind, g_lineFind, g_say, g_who, g_line, g_game, g_out, g_firstGame }) {  // the boxes around what is written or chosen
			if (IsWindowVisible(h)) {
				RECT m;
				GetWindowRect(h, &m);
				MapWindowPoints(nullptr, g_window, reinterpret_cast<POINT*>(&m), 2);
				const bool list = h == g_who || h == g_line;
				InflateRect(&m, list ? 1 : P(8), list ? 1 : P(6));
				FillRect(a_dc, &m, g_box);
				if (GetFocus() == h) {
					Frame(a_dc, m, TEXTS);
				}
			}
		}
		if (g_here != kWelcome) {
			const int y = P(18) + P(38);
			RECT last;
			GetWindowRect(g_tab[kPages - 1], &last);
			MapWindowPoints(nullptr, g_window, reinterpret_cast<POINT*>(&last), 2);
			Fill(a_dc, { 0, y - P(2), P(32), y }, TEXTS);
			Fill(a_dc, { last.right, y - P(2), r.right, y }, TEXTS);
		}
	}

	LRESULT CALLBACK Window(HWND a_w, UINT a_m, WPARAM a_wp, LPARAM a_lp)
	{
		switch (a_m) {
		case WM_COMMAND:
			Command(LOWORD(a_wp), HIWORD(a_wp));
			return 0;
		case WM_LOADED:
			{
				const std::unique_ptr<std::string> error(reinterpret_cast<std::string*>(a_wp));
				const std::unique_ptr<game::Library> l(reinterpret_cast<game::Library*>(a_lp));
				g_loading = false;
				g_voice = nullptr;
				g_from.clear();
				g_lineShown.clear();
				g_library = std::move(*l);
				ShowWho();
				ShowLines();
				State(!error->empty() ? Wide(*error) : g_chosen && g_chosen->Ready() ? L"Choose who speaks." : L"The voice model is not ready yet. See Setup.");
				ShowSetup();
				if (!error->empty()) {
					Write(g_firstNote, Wide(*error));
				}
				Refresh();
				return 0;
			}
		case WM_MADE:
			{
				const std::unique_ptr<Made> m(reinterpret_cast<Made*>(a_lp));
				g_busy = false;
				if (m->error.empty()) {
					g_last = m->file;
					wchar_t t[80]{};
					swprintf_s(t, L"Done in %.0f s. Not quite right? Make it again: each time comes out different. ", m->took);
					State(t + (L"Saved as \"" + g_last.filename().wstring() + L"\"."));
					PlayFile(g_last);
				} else {
					State(Wide(m->error));
				}
				Refresh();
				return 0;
			}
		case WM_MEASUREITEM:
			reinterpret_cast<MEASUREITEMSTRUCT*>(a_lp)->itemHeight = static_cast<UINT>(P(31));
			return TRUE;
		case WM_DRAWITEM:
			{
				const auto& d = *reinterpret_cast<const DRAWITEMSTRUCT*>(a_lp);
				const auto before = SaveDC(d.hDC);
				if (d.CtlType == ODT_BUTTON) {
					FillRect(d.hDC, &d.rcItem, g_background);
					SetBkMode(d.hDC, TRANSPARENT);
					static_cast<int>(d.CtlID) < TAB + int{ kPages } ? PaintTab(d) : PaintButton(d);
				} else {
					PaintRow(d);
				}
				RestoreDC(d.hDC, before);
				return TRUE;
			}
		case WM_PAINT:
			{
				PAINTSTRUCT q;
				const auto dc = BeginPaint(a_w, &q);
				const auto before = SaveDC(dc);
				PaintWindow(dc);
				RestoreDC(dc, before);
				EndPaint(a_w, &q);
				return 0;
			}
		case WM_ERASEBKGND:
			return 1;
		case WM_CTLCOLORSTATIC:
		case WM_CTLCOLOREDIT:
		case WM_CTLCOLORLISTBOX:
			{
				const auto dc = reinterpret_cast<HDC>(a_wp);
				const auto h = reinterpret_cast<HWND>(a_lp);
				const bool title = reinterpret_cast<HFONT>(SendMessageW(h, WM_GETFONT, 0, 0)) == g_title;
				const bool over = (h == g_count || h == g_limit) && g_chosen && text::Letters(Says()) > g_chosen->limit;
				SetTextColor(dc, over ? RGB(255, 176, 66) : title ? RGB(255, 255, 255) : h == g_count || h == g_limit || h == g_gameNote || h == g_firstNote || h == g_firstVoice || h == g_modelNote || h == g_lineNote ? READING_WEAK : READING);
				if (a_m == WM_CTLCOLORSTATIC && h != g_game && h != g_out && h != g_firstGame) {
					SetBkMode(dc, TRANSPARENT);
					return reinterpret_cast<LRESULT>(g_background);
				}
				SetBkColor(dc, BOX);
				return reinterpret_cast<LRESULT>(g_box);
			}
		case WM_DESTROY:
			PostQuitMessage(0);
			return 0;
		default:
			return DefWindowProcW(a_w, a_m, a_wp, a_lp);
		}
	}

	HICON Icon(int a_l)  // three bars of sound, drawn here
	{
		const auto screen = GetDC(nullptr);
		BITMAPINFO bi{};
		bi.bmiHeader = { sizeof(BITMAPINFOHEADER), a_l, -a_l, 1, 32, BI_RGB, 0, 0, 0, 0, 0 };
		std::uint32_t* p = nullptr;
		const auto color = CreateDIBSection(screen, &bi, DIB_RGB_COLORS, reinterpret_cast<void**>(&p), nullptr, 0);
		const auto mask = CreateBitmap(a_l, a_l, 1, 1, nullptr);
		ReleaseDC(nullptr, screen);
		constexpr double TALLS[]{ 0.3, 0.62, 0.95, 0.5, 0.78 };
		for (int y = 0; p && y < a_l; ++y) {
			for (int x = 0; x < a_l; ++x) {
				const double u = (x + 0.5) / a_l * 5, v = std::abs((y + 0.5) / a_l * 2 - 1);
				const bool in = u - static_cast<int>(u) < 0.62 && v <= TALLS[static_cast<int>(u)];
				p[y * a_l + x] = in ? 0xFF000000U | (ACCENT & 0xFF) << 16 | (ACCENT & 0xFF00) | ACCENT >> 16 : 0;
			}
		}
		ICONINFO i{ TRUE, 0, 0, mask, color };
		const auto h = CreateIconIndirect(&i);
		DeleteObject(color);
		DeleteObject(mask);
		return h;
	}
	void DarkScrollBars(HWND a_h)
	{
		// Windows only darkens them for programs that ask, and the request has a number instead of a name.
		using mode_t = int(WINAPI*)(int);
		static const auto ask = reinterpret_cast<mode_t>(reinterpret_cast<void*>(GetProcAddress(GetModuleHandleW(L"uxtheme.dll"), reinterpret_cast<LPCSTR>(ULONG_PTR{ 135 }))));
		if (ask) {
			ask(2);
		}
		SetWindowTheme(a_h, L"DarkMode_Explorer", nullptr);
	}
}

int WINAPI wWinMain(HINSTANCE a_i, HINSTANCE, PWSTR a_said, int)
{
	SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_SYSTEM_AWARE);
	CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
	const INITCOMMONCONTROLSEX cc{ sizeof(cc), ICC_STANDARD_CLASSES };
	InitCommonControlsEx(&cc);
	std::error_code none;
	const bool again = std::wstring_view(a_said).find(L"--first-time") != std::wstring_view::npos, first = again || !fs::exists(maker::Personal() / "settings.ini", none);
	g_settings.Read();
	if (again) {  // as on a PC where the game was not found
		g_settings.game.clear();
	}

	RECT screen{};  // on a small screen everything shrinks a little, so the window always fits
	SystemParametersInfoW(SPI_GETWORKAREA, 0, &screen, 0);
	g_dpi = std::clamp(std::min(MulDiv(screen.bottom - screen.top, 96, TALL + 40), MulDiv(screen.right - screen.left, 96, WIDE + 20)), 64, static_cast<int>(GetDpiForSystem()));
	g_background = CreateSolidBrush(BACKGROUND);
	g_box = CreateSolidBrush(BOX);
	const auto letter = [](int a_t, int a_weight, const wchar_t* a_f) { return CreateFontW(-P(a_t), 0, 0, 0, a_weight, 0, 0, 0, DEFAULT_CHARSET, 0, 0, CLEARTYPE_QUALITY, 0, a_f); };
	g_font = letter(16, FW_NORMAL, L"Segoe UI");
	g_bold = letter(16, FW_SEMIBOLD, L"Segoe UI");
	g_title = letter(19, FW_SEMIBOLD, L"Segoe UI");
	g_strong = letter(21, FW_SEMIBOLD, L"Bahnschrift SemiCondensed");

	WNDCLASSW c{};
	c.lpfnWndProc = Window;
	c.hInstance = a_i;
	c.lpszClassName = L"QualityVoiceGenerator";
	c.hCursor = LoadCursorW(nullptr, IDC_ARROW);
	c.hIcon = Icon(GetSystemMetrics(SM_CXICON));
	RegisterClassW(&c);
	RECT r{ 0, 0, P(WIDE), P(TALL) };
	constexpr DWORD STYLE = WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX | WS_CLIPCHILDREN;
	AdjustWindowRectExForDpi(&r, STYLE, FALSE, 0, static_cast<UINT>(g_dpi));
	const int lw = r.right - r.left, lh = r.bottom - r.top;
	g_window = CreateWindowW(c.lpszClassName, maker::NAME, STYLE, screen.left + (screen.right - screen.left - lw) / 2, screen.top + std::max(0L, (screen.bottom - screen.top - lh) / 2), lw, lh, nullptr, nullptr, a_i, nullptr);
	SendMessageW(g_window, WM_SETICON, ICON_SMALL, reinterpret_cast<LPARAM>(Icon(GetSystemMetrics(SM_CXSMICON))));
	const BOOL dark = TRUE;
	DwmSetWindowAttribute(g_window, 20, &dark, sizeof(dark));  // Windows 11: a dark top bar, with the colors of the window
	DwmSetWindowAttribute(g_window, 34, &EDGE, sizeof(EDGE));
	DwmSetWindowAttribute(g_window, 35, &BACKGROUND, sizeof(BACKGROUND));
	DwmSetWindowAttribute(g_window, 36, &TEXTS, sizeof(TEXTS));

	int page = kMake;
	const auto put = [&](const wchar_t* a_c, const wchar_t* a_t, DWORD a_s, int x, int y, int l, int a, int a_id, HFONT a_f) {
		const auto h = CreateWindowExW(0, a_c, a_t, WS_CHILD | a_s, P(x), P(y), P(l), P(a), g_window, reinterpret_cast<HMENU>(static_cast<INT_PTR>(a_id)), a_i, nullptr);
		SendMessageW(h, WM_SETFONT, reinterpret_cast<WPARAM>(a_f), TRUE);
		g_page[page].push_back(h);
		return h;
	};
	constexpr DWORD BUTTON = WS_TABSTOP | BS_OWNERDRAW, LIST = WS_TABSTOP | WS_VSCROLL | LBS_NOTIFY | LBS_OWNERDRAWFIXED | LBS_HASSTRINGS | LBS_NOINTEGRALHEIGHT;
	const auto title = [&](const wchar_t* a_t, int x, int y, int l) { return put(L"STATIC", a_t, SS_NOPREFIX, x, y, l, 28, 0, g_title); };
	const auto words = [&](const wchar_t* a_t, int x, int y, int l, int a, DWORD a_s = 0) { return put(L"STATIC", a_t, SS_NOPREFIX | a_s, x, y, l, a, 0, g_font); };
	const auto field = [&](const wchar_t* a_hint, DWORD a_s, int x, int y, int l, int a, int a_id) {
		const auto h = put(L"EDIT", L"", WS_TABSTOP | a_s, x + 8, y + 6, l - 16, a - 12, a_id, g_font);
		SetWindowSubclass(h, Field, 1, reinterpret_cast<DWORD_PTR>(a_hint));
		return h;
	};
	for (int i = 0; i < kPages; ++i) {
		g_tab[i] = put(L"BUTTON", PAGES[i], BUTTON | WS_VISIBLE, 32 + i * 160, 18, 160, 38, TAB + i, g_strong);
	}
	g_page[kMake].clear();  // the tabs are always there

	const auto choice = [&](int a_x, int a_y, int a_w, int a_h, int a_id) {
		const auto h = put(L"COMBOBOX", L"", WS_TABSTOP | WS_VSCROLL | CBS_DROPDOWNLIST | CBS_OWNERDRAWFIXED | CBS_HASSTRINGS, a_x, a_y, a_w, 300, a_id, g_font);
		SendMessageW(h, CB_SETITEMHEIGHT, static_cast<WPARAM>(-1), P(a_h));
		SetWindowSubclass(h, Choice, 1, 0);
		return h;
	};
	constexpr int A = 32, W = WIDE - 64, AL = 300, B = A + AL + 20, BL = W - AL - 20;
	title(L"1. Who speaks", A, 76, AL);
	title(L"2. The game lines to follow", B, 76, BL);
	g_whoFind = field(L"Search: Piper, Codsworth...", ES_AUTOHSCROLL, A, 110, AL, 36, WHO_FIND);
	g_who = put(L"LISTBOX", L"", LIST, A + 1, 155, AL - 2, 248, WHO_LIST, g_font);
	g_lineFind = field(L"Search the words of a line", ES_AUTOHSCROLL, B, 110, BL, 36, LINE_FIND);
	g_line = put(L"LISTBOX", L"", LIST | LBS_EXTENDEDSEL, B + 1, 155, BL - 2, 248, LINE_LIST, g_font);
	g_lineNote = words(L"", A, 414, W - 190, 46);
	g_playGame = put(L"BUTTON", L"Hear the original", BUTTON, A + W - 170, 414, 170, 38, PLAY_GAME, g_font);
	title(L"3. What they say", A, 484, 300);
	g_count = put(L"STATIC", L"", SS_NOPREFIX | SS_RIGHT, A + W - 200, 488, 200, 24, 0, g_font);
	g_say = field(L"Write the new line here", ES_MULTILINE | ES_AUTOVSCROLL, A, 518, W, 68, SAY);
	g_limit = words(L"", A, 594, W, 24);
	g_make = put(L"BUTTON", L"Make line", BUTTON, A, 640, 150, 40, MAKE, g_font);
	g_run = choice(A + 162, 640, 340, 33, RUN_ON);
	g_play = put(L"BUTTON", L"Play", BUTTON, A + W - 232, 640, 90, 40, PLAY, g_font);
	put(L"BUTTON", L"Open folder", BUTTON, A + W - 130, 640, 130, 40, FOLDER, g_font);
	g_state = words(L"", A, 694, W, 46);

	page = kTips;
	title(L"How to get the line you want", A, 76, W);
	g_tips = words(L"", A, 114, W, 630);

	page = kSetup;
	title(L"Fallout 4 folder", A, 76, 500);
	g_game = words(L"", A + 8, 117, W - 196, 24, SS_PATHELLIPSIS);
	put(L"BUTTON", L"Choose folder", BUTTON, A + W - 170, 110, 170, 38, GAME_CHOOSE, g_font);
	g_gameNote = words(L"", A, 158, W, 46);
	title(L"Voice model", A, 226, 500);
	g_model = choice(A, 260, W, 31, MODEL_LIST);
	words(L"Preset", A + 8, 308, 80, 24);
	g_preset = choice(A + 90, 302, W - 90, 31, PRESET_LIST);
	g_modelNote = words(L"", A, 349, W, 46);
	put(L"BUTTON", L"Models folder", BUTTON, A, 402, 150, 38, MODEL_FOLDER, g_font);
	g_modelPage = put(L"BUTTON", L"Model page", BUTTON, A + 162, 402, 130, 38, MODEL_PAGE, g_font);
	put(L"BUTTON", L"Look again", BUTTON, A + 304, 402, 130, 38, MODEL_AGAIN, g_font);
	title(L"New lines are saved in", A, 474, 500);
	g_out = words(L"", A + 8, 515, W - 288, 24, SS_PATHELLIPSIS);
	put(L"BUTTON", L"Choose folder", BUTTON, A + W - 262, 508, 150, 38, OUT_CHOOSE, g_font);
	put(L"BUTTON", L"Open", BUTTON, A + W - 100, 508, 100, 38, OUT_OPEN, g_font);
	title(L"Before you share a line", A, 580, 500);
	words(L"These voices belong to the actors and to the game. Say on your mod's page that its lines were made with AI, follow the rules of the site, and never use a voice to make it seem that a real person said something.", A, 616, W, 70);

	page = kWelcome;  // Choose folder is the fifth thing here, and where the keyboard starts
	put(L"STATIC", L"WELCOME", SS_NOPREFIX, A, 60, W, 34, 0, g_strong);
	words(L"This program makes new lines for your mod in the voice of a character of the game. It only needs to know where the game is.", A, 104, W, 50);
	title(L"Where is Fallout 4 installed?", A, 190, W);
	g_firstGame = words(L"", A + 8, 231, W - 196, 24, SS_PATHELLIPSIS);
	put(L"BUTTON", L"Choose folder", BUTTON, A + W - 170, 224, 170, 38, GAME_CHOOSE, g_font);
	g_firstNote = words(L"", A, 274, W, 50);
	words(L"The program only reads this folder. Nothing in the game is changed.", A, 328, W, 24);
	title(L"Voice model", A, 396, W);
	g_firstVoice = words(L"", A, 430, W, 50);
	g_start = put(L"BUTTON", L"Start", BUTTON, A, 516, 170, 44, START, g_font);
	for (const auto h : { g_who, g_line }) {
		DarkScrollBars(h);
	}
	for (const auto h : { g_model, g_preset, g_run }) {
		COMBOBOXINFO ci{ sizeof(ci), {}, {}, 0, nullptr, nullptr, nullptr };
		if (GetComboBoxInfo(h, &ci)) {
			DarkScrollBars(ci.hwndList);
		}
	}

	ShowModels();
	Show(first ? kWelcome : g_settings.game.empty() ? kSetup : kMake);
	ShowWindow(g_window, SW_SHOW);
	SetFocus(g_here == kMake ? g_whoFind : g_here == kWelcome ? g_page[kWelcome][4] : g_tab[kSetup]);
	LoadGame();
	for (MSG m; GetMessageW(&m, nullptr, 0, 0) > 0;) {
		if (!IsDialogMessageW(g_window, &m)) {
			TranslateMessage(&m);
			DispatchMessageW(&m);
		}
	}
	PlaySoundW(nullptr, nullptr, 0);
	g_engine.Close();
	maker::Clean();
	ExitProcess(0);  // a line may still be in the making: it ends here
}
