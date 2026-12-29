#pragma once
// Opens what the game's files keep compressed (zlib). Only reads; about as small as it can be, so the program needs no library.
#include <array>
#include <cstdint>
#include <string>
#include <string_view>

namespace inflate
{
	class Reader
	{
	public:
		Reader(std::string_view a_in, std::size_t a_size) :
			in(a_in), limit(a_size) { out.reserve(a_size); }

		bool Run()
		{
			for (bool last = false; !last;) {
				last = Bits(1) != 0;
				const auto kind = Bits(2);
				if (bad || kind == 3 || !(kind == 0 ? Stored() : kind == 1 ? Fixed() : Dynamic())) {
					return false;
				}
			}
			return out.size() == limit;
		}
		std::string out;

	private:
		struct Codes
		{
			std::array<std::uint16_t, 16> count{};
			std::array<std::uint16_t, 288> symbol{};
			void Build(const std::uint8_t* a_length, int a_n)
			{
				count.fill(0);
				for (int i = 0; i < a_n; ++i) {
					++count[a_length[i]];
				}
				std::array<std::uint16_t, 16> at{};
				for (std::size_t i = 1; i < 15; ++i) {
					at[i + 1] = static_cast<std::uint16_t>(at[i] + count[i]);
				}
				for (int i = 0; i < a_n; ++i) {
					if (a_length[i]) {
						symbol[at[a_length[i]]++] = static_cast<std::uint16_t>(i);
					}
				}
				count[0] = 0;
			}
		};

		std::uint32_t Bits(int a_n)
		{
			while (have < a_n) {
				if (pos >= in.size()) {
					bad = true;
					return 0;
				}
				hold |= static_cast<std::uint64_t>(static_cast<std::uint8_t>(in[pos++])) << have;
				have += 8;
			}
			const auto v = static_cast<std::uint32_t>(hold & ((1ULL << a_n) - 1));
			hold >>= a_n;
			have -= a_n;
			return v;
		}
		int Symbol(const Codes& a_c)
		{
			int code = 0, first = 0, index = 0;
			for (std::size_t n = 1; n < 16 && !bad; ++n) {
				code |= static_cast<int>(Bits(1));
				const int c = a_c.count[n];
				if (code - c < first) {
					return a_c.symbol[static_cast<std::size_t>(index + code - first)];
				}
				index += c;
				first = (first + c) << 1;
				code <<= 1;
			}
			return -1;
		}
		bool Stored()
		{
			hold = 0;
			have = 0;
			if (pos + 4 > in.size()) {
				return false;
			}
			const std::size_t n = static_cast<std::uint8_t>(in[pos]) | static_cast<std::size_t>(static_cast<std::uint8_t>(in[pos + 1])) << 8;
			pos += 4;
			if (pos + n > in.size() || out.size() + n > limit) {
				return false;
			}
			out.append(in.substr(pos, n));
			pos += n;
			return true;
		}
		bool Fixed()
		{
			std::array<std::uint8_t, 288> l{};
			for (std::size_t i = 0; i < 288; ++i) {
				l[i] = static_cast<std::uint8_t>(i < 144 ? 8 : i < 256 ? 9 : i < 280 ? 7 : 8);
			}
			std::array<std::uint8_t, 30> d{};
			d.fill(5);
			Codes a, b;
			a.Build(l.data(), 288);
			b.Build(d.data(), 30);
			return Block(a, b);
		}
		bool Dynamic()
		{
			static constexpr std::uint8_t ORDER[]{ 16, 17, 18, 0, 8, 7, 9, 6, 10, 5, 11, 4, 12, 3, 13, 2, 14, 1, 15 };
			const auto nl = Bits(5) + 257, nd = Bits(5) + 1, nc = Bits(4) + 4;
			std::array<std::uint8_t, 320> l{};
			if (bad || nl > 286 || nd > 30) {
				return false;
			}
			for (std::uint32_t i = 0; i < nc; ++i) {
				l[ORDER[i]] = static_cast<std::uint8_t>(Bits(3));
			}
			Codes c;
			c.Build(l.data(), 19);
			l.fill(0);
			for (std::uint32_t i = 0; i < nl + nd;) {
				const int s = Symbol(c);
				if (s < 0) {
					return false;
				}
				if (s < 16) {
					l[i++] = static_cast<std::uint8_t>(s);
					continue;
				}
				if (s == 16 && !i) {
					return false;
				}
				const std::uint8_t v = s == 16 ? l[i - 1] : std::uint8_t{ 0 };
				auto n = s == 16 ? 3 + Bits(2) : s == 17 ? 3 + Bits(3) : 11 + Bits(7);
				if (bad || i + n > nl + nd) {
					return false;
				}
				while (n--) {
					l[i++] = v;
				}
			}
			Codes a, b;
			a.Build(l.data(), static_cast<int>(nl));
			b.Build(l.data() + nl, static_cast<int>(nd));
			return Block(a, b);
		}
		bool Block(const Codes& a_l, const Codes& a_d)
		{
			static constexpr std::uint16_t LEN[]{ 3, 4, 5, 6, 7, 8, 9, 10, 11, 13, 15, 17, 19, 23, 27, 31, 35, 43, 51, 59, 67, 83, 99, 115, 131, 163, 195, 227, 258 };
			static constexpr std::uint8_t LEN_MORE[]{ 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 2, 2, 2, 2, 3, 3, 3, 3, 4, 4, 4, 4, 5, 5, 5, 5, 0 };
			static constexpr std::uint16_t DIST[]{ 1, 2, 3, 4, 5, 7, 9, 13, 17, 25, 33, 49, 65, 97, 129, 193, 257, 385, 513, 769, 1025, 1537, 2049, 3073, 4097, 6145, 8193, 12289, 16385, 24577 };
			static constexpr std::uint8_t DIST_MORE[]{ 0, 0, 0, 0, 1, 1, 2, 2, 3, 3, 4, 4, 5, 5, 6, 6, 7, 7, 8, 8, 9, 9, 10, 10, 11, 11, 12, 12, 13, 13 };
			for (;;) {
				const int s = Symbol(a_l);
				if (s < 0 || bad) {
					return false;
				}
				if (s == 256) {
					return true;
				}
				if (s < 256) {
					if (out.size() >= limit) {
						return false;
					}
					out += static_cast<char>(s);
					continue;
				}
				if (s > 285) {
					return false;
				}
				const std::size_t n = LEN[s - 257] + Bits(LEN_MORE[s - 257]);
				const int d = Symbol(a_d);
				if (d < 0 || d > 29) {
					return false;
				}
				const std::size_t back = DIST[d] + Bits(DIST_MORE[d]);
				if (bad || back > out.size() || out.size() + n > limit) {
					return false;
				}
				for (std::size_t i = 0; i < n; ++i) {
					out += out[out.size() - back];
				}
			}
		}

		std::string_view in;
		std::size_t limit, pos{ 0 };
		std::uint64_t hold{ 0 };
		int have{ 0 };
		bool bad{ false };
	};

	// a_in is a whole zlib stream. Empty = damaged.
	inline std::string Open(std::string_view a_in, std::size_t a_size)
	{
		if (a_in.size() < 6 || (a_in[0] & 15) != 8 || a_size > (1U << 30)) {
			return {};
		}
		Reader r(a_in.substr(2), a_size);
		return r.Run() ? std::move(r.out) : std::string{};
	}
}
