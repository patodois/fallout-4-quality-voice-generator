#pragma once
// Files and sound: reading and writing WAV, the volume and the pauses of a line. No Windows here.
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace util
{
	inline std::optional<std::string> Read(const std::filesystem::path& a_p)
	{
		std::ifstream f(a_p, std::ios::binary);
		if (!f) {
			return std::nullopt;
		}
		return std::string(std::istreambuf_iterator<char>(f), {});
	}

	struct Wav
	{
		std::uint32_t rate{ 0 };
		std::vector<std::int16_t> samples;
		float SecondsOf() const { return rate ? static_cast<float>(samples.size()) / static_cast<float>(rate) : 0.0F; }
	};

	// Only 16-bit PCM, one channel: what the Creation Kit and the game accept.
	inline std::optional<Wav> ReadWav(const std::string& a_b)
	{
		const auto u32 = [&](std::size_t i) { std::uint32_t v; std::memcpy(&v, a_b.data() + i, 4); return v; };
		const auto u16 = [&](std::size_t i) { std::uint16_t v; std::memcpy(&v, a_b.data() + i, 2); return v; };
		if (a_b.size() < 12 || a_b.compare(0, 4, "RIFF") != 0 || a_b.compare(8, 4, "WAVE") != 0) {
			return std::nullopt;
		}
		Wav w;
		bool formatOf = false;
		for (std::size_t i = 12; i + 8 <= a_b.size();) {
			const std::size_t n = u32(i + 4);
			const std::size_t d = i + 8;
			if (a_b.compare(i, 4, "fmt ") == 0) {
				if (n < 16 || d + 16 > a_b.size() || u16(d) != 1 || u16(d + 2) != 1 || u16(d + 14) != 16) {
					return std::nullopt;
				}
				w.rate = u32(d + 4);
				formatOf = w.rate >= 8000 && w.rate <= 48000;
			} else if (a_b.compare(i, 4, "data") == 0) {
				if (!formatOf) {
					return std::nullopt;
				}
				const std::size_t c = (std::min)(n, a_b.size() - d) / 2;
				w.samples.resize(c);
				std::memcpy(w.samples.data(), a_b.data() + d, c * 2);
				return c ? std::optional(std::move(w)) : std::nullopt;
			}
			i = d + n + (n & 1);
		}
		return std::nullopt;
	}

	inline std::string MakeWav(const Wav& a_w)
	{
		std::string b(44, '\0');
		const auto p32 = [&](std::size_t i, std::uint32_t v) { std::memcpy(b.data() + i, &v, 4); };
		const auto p16 = [&](std::size_t i, std::uint16_t v) { std::memcpy(b.data() + i, &v, 2); };
		const auto n = static_cast<std::uint32_t>(a_w.samples.size() * 2);
		std::memcpy(b.data(), "RIFF", 4);
		p32(4, 36 + n);
		std::memcpy(b.data() + 8, "WAVEfmt ", 8);
		p32(16, 16);
		p16(20, 1);
		p16(22, 1);
		p32(24, a_w.rate);
		p32(28, a_w.rate * 2);
		p16(32, 2);
		p16(34, 16);
		std::memcpy(b.data() + 36, "data", 4);
		p32(40, n);
		b.append(reinterpret_cast<const char*>(a_w.samples.data()), n);
		return b;
	}

	inline bool SaveWav(const std::filesystem::path& a_p, const Wav& a_w)
	{
		const auto b = MakeWav(a_w);
		std::ofstream f(a_p, std::ios::binary | std::ios::trunc);
		f.write(b.data(), static_cast<std::streamsize>(b.size()));
		f.close();
		return !f.fail();
	}

	// The recordings of the game come at many volumes; the model works best with a full one.
	inline void Gain(Wav& a_w)
	{
		int peak = 1;
		for (const auto s : a_w.samples) {
			peak = std::max(peak, std::abs(static_cast<int>(s)));
		}
		for (auto& s : a_w.samples) {
			s = static_cast<std::int16_t>(s * 26214 / peak);
		}
	}

	// Another number of samples per second: the game's own is 44,100, and some models speak at 24,000. A sinc of 32 points, enough to add nothing audible.
	inline void Rate(Wav& a_w, std::uint32_t a_rate)
	{
		if (!a_w.rate || !a_rate || a_w.rate == a_rate || a_w.samples.empty()) {
			return;
		}
		constexpr double PI = 3.14159265358979323846;
		constexpr int SIDE = 16;
		const double step = static_cast<double>(a_w.rate) / a_rate, cut = std::min(1.0, 1 / step), side = SIDE / cut;
		const auto n = static_cast<std::ptrdiff_t>(a_w.samples.size());
		std::vector<std::int16_t> r(static_cast<std::size_t>(std::llround(static_cast<double>(n) / step)));
		for (std::size_t i = 0; i < r.size(); ++i) {
			const double at = static_cast<double>(i) * step;
			double sum = 0, weight = 0;
			for (auto k = static_cast<std::ptrdiff_t>(std::ceil(at - side)); static_cast<double>(k) <= at + side; ++k) {
				const double d = (static_cast<double>(k) - at) * cut, x = PI * d;
				const double g = (std::abs(x) < 1e-9 ? 1 : std::sin(x) / x) * (0.5 + 0.5 * std::cos(PI * d / SIDE));
				sum += g * a_w.samples[static_cast<std::size_t>(std::clamp<std::ptrdiff_t>(k, 0, n - 1))];
				weight += g;
			}
			r[i] = static_cast<std::int16_t>(std::clamp(std::round(sum / weight), -32768.0, 32767.0));
		}
		a_w.samples = std::move(r);
		a_w.rate = a_rate;
	}

	// The same volume in every line that is made. Only gain, limited by the peak: flattening the peaks breaks the voice.
	inline void Level(Wav& a_w)
	{
		auto& e = a_w.samples;
		const int n = static_cast<int>(e.size());
		const std::vector<float> s(e.begin(), e.end());
		// Volume of the spoken part (20 ms blocks above 10% of the strongest).
		std::vector<float> b;
		float bigger = 0;
		const int step = std::max(1, static_cast<int>(a_w.rate / 50));
		for (int i = 0; i + step <= n; i += step) {
			float q = 0;
			for (int k = i; k < i + step; ++k) {
				q += s[static_cast<std::size_t>(k)] * s[static_cast<std::size_t>(k)];
			}
			q /= static_cast<float>(step);
			b.push_back(q);
			bigger = std::max(bigger, q);
		}
		float sum = 0;
		int c = 0;
		for (const float q : b) {
			if (q > bigger * 0.01F) {
				sum += q;
				++c;
			}
		}
		if (!c || sum <= 0) {
			return;
		}
		float peak = 1;
		for (const float v : s) {
			peak = std::max(peak, std::abs(v));
		}
		const float g = std::min({ 7200.0F / std::sqrt(sum / static_cast<float>(c)), 31500.0F / peak, 8.0F });
		for (int i = 0; i < n; ++i) {
			e[static_cast<std::size_t>(i)] = static_cast<std::int16_t>(s[static_cast<std::size_t>(i)] * g);
		}
	}

	// Pauses: the voice model stops twice as long as the actor does. Only the silence shrinks; the voice passes as it came.
	// a_p = how much is left of what goes over 0.15 s (1 = all). Also takes out the click the model sometimes leaves in the last 46 ms.
	inline void Pauses(Wav& a_w, float a_p)
	{
		auto& x = a_w.samples;
		const std::size_t q = a_w.rate / 100;  // 10 ms blocks
		if (!q || x.size() < q * 30) {
			return;
		}
		const auto strength = [&](std::size_t origin, std::size_t until) {
			double s = 0;
			for (std::size_t i = origin; i < until; ++i) {
				s += static_cast<double>(x[i]) * x[i];
			}
			return std::sqrt(s / static_cast<double>(until - origin));
		};
		std::vector<double> f;
		for (std::size_t i = 0; i + q <= x.size(); i += q) {
			f.push_back(strength(i, i + q));
		}
		auto o = f;
		std::sort(o.begin(), o.end());
		const double ground = o[o.size() * 95 / 100] * 0.025;  // 32 dB below the voice
		const std::size_t tail = a_w.rate * 46 / 1000, finishAt = x.size() - tail, before = finishAt - 2 * tail;
		if (const double a = strength(before, finishAt); a < ground && strength(finishAt, x.size()) > 3 * a) {
			x.resize(finishAt);
			f.resize(x.size() / q);
		}
		if (a_p >= 1) {
			return;
		}
		const std::size_t shortOne = 15 * q;
		std::vector<std::int16_t> s;
		s.reserve(x.size());
		std::size_t done = 0;
		for (std::size_t i = 0; i < f.size();) {
			std::size_t j = i;
			while (j < f.size() && f[j] < ground) {
				++j;
			}
			const std::size_t n = (j - i) * q;
			if (n > shortOne) {
				const auto stay = shortOne + static_cast<std::size_t>(static_cast<float>(n - shortOne) * (std::max)(a_p, 0.0F));
				// Cuts in the middle of the silence and joins in 10 ms.
				const std::size_t a = i * q + stay / 2, b = a + (n - stay);
				if (b > a) {
					s.insert(s.end(), x.begin() + static_cast<std::ptrdiff_t>(done), x.begin() + static_cast<std::ptrdiff_t>(a));
					for (std::size_t k = 0; k < q; ++k) {
						const float g = static_cast<float>(k) / static_cast<float>(q);
						s.push_back(static_cast<std::int16_t>(static_cast<float>(x[a + k]) * (1 - g) + static_cast<float>(x[b + k]) * g));
					}
					done = b + q;
				}
			}
			i = (std::max)(j, i + 1);
		}
		s.insert(s.end(), x.begin() + static_cast<std::ptrdiff_t>(done), x.end());
		x = std::move(s);
	}
}
