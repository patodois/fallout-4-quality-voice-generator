#pragma once
// The game's lines are .fuz: lips + WMA sound inside a RIFF (xWMA). Windows can already open WMA; here it is only unwrapped.
#include "sound.h"

#include <cstring>
#include <string>
#include <string_view>
#include <mfapi.h>
#include <mftransform.h>
#include <wmcodecdsp.h>
#include <wrl/client.h>
#pragma comment(lib, "mfplat.lib")
#pragma comment(lib, "mfuuid.lib")
#pragma comment(lib, "wmcodecdspuuid.lib")
#pragma comment(lib, "ole32.lib")

namespace xwm
{
	inline std::uint32_t U4(std::string_view b, std::size_t i)
	{
		std::uint32_t v = 0;
		if (i + 4 <= b.size()) {
			std::memcpy(&v, b.data() + i, 4);
		}
		return v;
	}

	// Only the sound part of a .fuz; any other file comes back as it was.
	inline std::string_view WithoutLips(std::string_view b)
	{
		if (!b.starts_with("FUZE")) {
			return b;
		}
		const std::size_t i = 12 + static_cast<std::size_t>(U4(b, 8));
		return i < b.size() ? b.substr(i) : std::string_view{};
	}

	struct Parts
	{
		WAVEFORMATEX f{};
		std::string_view sound;
	};

	inline Parts Open(std::string_view b)
	{
		Parts p;
		if (b.size() < 12 || !b.starts_with("RIFF") || b.substr(8, 4) != "XWMA") {
			return p;
		}
		for (std::size_t i = 12; i + 8 <= b.size();) {
			const auto name = b.substr(i, 4);
			const std::size_t n = U4(b, i + 4), here = std::min(n, b.size() - i - 8);
			if (name == "fmt " && here >= 16) {
				std::memcpy(&p.f, b.data() + i + 8, std::min<std::size_t>(here, sizeof(WAVEFORMATEX)));
				p.f.cbSize = 0;
			} else if (name == "data") {
				p.sound = b.substr(i + 8, here);
			}
			i += 8 + here + (here & 1);
		}
		return p;
	}

	// Empty = it is not a line of the game or Windows did not open it.
	inline util::Wav Read(std::string_view a_b)
	{
		using Microsoft::WRL::ComPtr;
		const auto b = WithoutLips(a_b);
		if (auto w = util::ReadWav(std::string(b))) {
			return *w;  // mods tend to bring .wav
		}
		const auto p = Open(b);
		util::Wav w;
		if (p.f.wFormatTag != 0x161 || p.f.nChannels != 1 || p.f.nBlockAlign < 16 || p.f.nSamplesPerSec < 8000 || p.f.nSamplesPerSec > 48000 || p.sound.empty() || p.sound.size() > 4 * 1024 * 1024) {
			return w;
		}
		const bool comStarted = SUCCEEDED(CoInitializeEx(nullptr, COINIT_MULTITHREADED));
		if (FAILED(MFStartup(MF_VERSION, MFSTARTUP_LITE))) {
			return w;
		}
		[&] {
#pragma pack(push, 1)
			struct
			{
				WAVEFORMATEX f;
				DWORD samples{ 0 };
				WORD options{ 31 };  // xWMA does not keep this; it is always 31
				DWORD super{ 0 };
			} e{ p.f };
#pragma pack(pop)
			e.f.cbSize = 10;
			ComPtr<IMFTransform> t;
			ComPtr<IMFMediaType> origin, stop;
			if (FAILED(CoCreateInstance(CLSID_CWMADecMediaObject, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&t))) ||
				FAILED(MFCreateMediaType(&origin)) || FAILED(MFInitMediaTypeFromWaveFormatEx(origin.Get(), &e.f, sizeof(e))) || FAILED(t->SetInputType(0, origin.Get(), 0))) {
				return;
			}
			WAVEFORMATEX s{ WAVE_FORMAT_PCM, 1, p.f.nSamplesPerSec, p.f.nSamplesPerSec * 2, 2, 16, 0 };
			if (FAILED(MFCreateMediaType(&stop)) || FAILED(MFInitMediaTypeFromWaveFormatEx(stop.Get(), &s, sizeof(s))) || FAILED(t->SetOutputType(0, stop.Get(), 0))) {
				return;
			}
			const auto takeOut = [&] {
				for (;;) {
					ComPtr<IMFSample> o;
					ComPtr<IMFMediaBuffer> m;
					if (FAILED(MFCreateSample(&o)) || FAILED(MFCreateMemoryBuffer(256 * 1024, &m)) || FAILED(o->AddBuffer(m.Get()))) {
						return;
					}
					MFT_OUTPUT_DATA_BUFFER d{ 0, o.Get(), 0, nullptr };
					DWORD st = 0;
					const auto h = t->ProcessOutput(0, 1, &d, &st);
					if (d.pEvents) {
						d.pEvents->Release();
					}
					BYTE* q = nullptr;
					DWORD n = 0;
					if (FAILED(h) || FAILED(m->Lock(&q, nullptr, &n))) {
						return;
					}
					const auto i = w.samples.size();
					w.samples.resize(i + n / 2);
					std::memcpy(w.samples.data() + i, q, n / 2 * 2);
					m->Unlock();
					if (!n) {
						return;
					}
				}
			};
			LONGLONG when = 0;
			for (std::size_t i = 0; i + p.f.nBlockAlign <= p.sound.size(); i += p.f.nBlockAlign) {
				ComPtr<IMFSample> a;
				ComPtr<IMFMediaBuffer> m;
				BYTE* q = nullptr;
				if (FAILED(MFCreateSample(&a)) || FAILED(MFCreateMemoryBuffer(p.f.nBlockAlign, &m)) || FAILED(m->Lock(&q, nullptr, nullptr))) {
					return;
				}
				std::memcpy(q, p.sound.data() + i, p.f.nBlockAlign);
				m->Unlock();
				m->SetCurrentLength(p.f.nBlockAlign);
				a->AddBuffer(m.Get());
				a->SetSampleTime(when);
				when += static_cast<LONGLONG>(p.f.nBlockAlign) * 10000000 / std::max<DWORD>(p.f.nAvgBytesPerSec, 1);
				if (FAILED(t->ProcessInput(0, a.Get(), 0))) {
					break;
				}
				takeOut();
			}
			t->ProcessMessage(MFT_MESSAGE_COMMAND_DRAIN, 0);
			takeOut();
		}();
		w.rate = p.f.nSamplesPerSec;
		MFShutdown();
		if (comStarted) {
			CoUninitialize();
		}
		return w;
	}
}
