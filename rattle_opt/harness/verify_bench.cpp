// SPDX-License-Identifier: Apache-2.0
#include <cuttlefish/Color.h>
#include <cuttlefish/Image.h>
#include <cuttlefish/Texture.h>
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

using namespace cuttlefish;

struct FormatCase
{
	const char* name;
	Texture::Format format;
	Texture::Type type;
	bool isSigned;
	bool isUnorm;
	bool isUInt;
	bool isFloat;
};

static const FormatCase kFormats[] = {
	{"R4G4_UNorm", Texture::Format::R4G4, Texture::Type::UNorm, false, true, false, false},
	{"R4G4B4A4_UNorm", Texture::Format::R4G4B4A4, Texture::Type::UNorm, false, true, false, false},
	{"B4G4R4A4_UNorm", Texture::Format::B4G4R4A4, Texture::Type::UNorm, false, true, false, false},
	{"A4R4G4B4_UNorm", Texture::Format::A4R4G4B4, Texture::Type::UNorm, false, true, false, false},
	{"R5G6B5_UNorm", Texture::Format::R5G6B5, Texture::Type::UNorm, false, true, false, false},
	{"B5G6R5_UNorm", Texture::Format::B5G6R5, Texture::Type::UNorm, false, true, false, false},
	{"R5G5B5A1_UNorm", Texture::Format::R5G5B5A1, Texture::Type::UNorm, false, true, false, false},
	{"B5G5R5A1_UNorm", Texture::Format::B5G5R5A1, Texture::Type::UNorm, false, true, false, false},
	{"A1R5G5B5_UNorm", Texture::Format::A1R5G5B5, Texture::Type::UNorm, false, true, false, false},
	{"R8_UNorm", Texture::Format::R8, Texture::Type::UNorm, false, true, false, false},
	{"R8_SNorm", Texture::Format::R8, Texture::Type::SNorm, true, false, false, false},
	{"R8_UInt", Texture::Format::R8, Texture::Type::UInt, false, false, true, false},
	{"R8_Int", Texture::Format::R8, Texture::Type::Int, true, false, false, false},
	{"R8G8_UNorm", Texture::Format::R8G8, Texture::Type::UNorm, false, true, false, false},
	{"R8G8B8_UNorm", Texture::Format::R8G8B8, Texture::Type::UNorm, false, true, false, false},
	{"B8G8R8_UNorm", Texture::Format::B8G8R8, Texture::Type::UNorm, false, true, false, false},
	{"R8G8B8A8_UNorm", Texture::Format::R8G8B8A8, Texture::Type::UNorm, false, true, false, false},
	{"R8G8B8A8_SNorm", Texture::Format::R8G8B8A8, Texture::Type::SNorm, true, false, false, false},
	{"R8G8B8A8_UInt", Texture::Format::R8G8B8A8, Texture::Type::UInt, false, false, true, false},
	{"R8G8B8A8_Int", Texture::Format::R8G8B8A8, Texture::Type::Int, true, false, false, false},
	{"B8G8R8A8_UNorm", Texture::Format::B8G8R8A8, Texture::Type::UNorm, false, true, false, false},
	{"A8B8G8R8_UNorm", Texture::Format::A8B8G8R8, Texture::Type::UNorm, false, true, false, false},
	{"A2R10G10B10_UNorm", Texture::Format::A2R10G10B10, Texture::Type::UNorm, false, true, false, false},
	{"A2R10G10B10_UInt", Texture::Format::A2R10G10B10, Texture::Type::UInt, false, false, true, false},
	{"A2B10G10R10_UNorm", Texture::Format::A2B10G10R10, Texture::Type::UNorm, false, true, false, false},
	{"A2B10G10R10_UInt", Texture::Format::A2B10G10R10, Texture::Type::UInt, false, false, true, false},
	{"R16_UNorm", Texture::Format::R16, Texture::Type::UNorm, false, true, false, false},
	{"R16_SNorm", Texture::Format::R16, Texture::Type::SNorm, true, false, false, false},
	{"R16_Float", Texture::Format::R16, Texture::Type::Float, false, false, false, true},
	{"R16G16_Float", Texture::Format::R16G16, Texture::Type::Float, false, false, false, true},
	{"R16G16B16_Float", Texture::Format::R16G16B16, Texture::Type::Float, false, false, false, true},
	{"R16G16B16A16_UNorm", Texture::Format::R16G16B16A16, Texture::Type::UNorm, false, true, false, false},
	{"R16G16B16A16_Float", Texture::Format::R16G16B16A16, Texture::Type::Float, false, false, false, true},
	{"R32_Float", Texture::Format::R32, Texture::Type::Float, false, false, false, true},
	{"R32G32_Float", Texture::Format::R32G32, Texture::Type::Float, false, false, false, true},
	{"R32G32B32_Float", Texture::Format::R32G32B32, Texture::Type::Float, false, false, false, true},
	{"R32G32B32A32_Float", Texture::Format::R32G32B32A32, Texture::Type::Float, false, false, false, true},
	{"B10G11R11_UFloat", Texture::Format::B10G11R11_UFloat, Texture::Type::UFloat, false, false, false, true},
	{"E5B9G9R9_UFloat", Texture::Format::E5B9G9R9_UFloat, Texture::Type::UFloat, false, false, false, true},
};

static uint64_t fnv1a64(const void* data, size_t n)
{
	const auto* p = static_cast<const uint8_t*>(data);
	uint64_t h = 14695981039346656037ULL;
	for (size_t i = 0; i < n; ++i)
	{
		h ^= p[i];
		h *= 1099511628211ULL;
	}
	return h;
}

static uint32_t xorshift32(uint32_t& s)
{
	s ^= s << 13;
	s ^= s >> 17;
	s ^= s << 5;
	return s;
}

static Image makeTestImage(unsigned int w, unsigned int h, bool includeEdges)
{
	Image img(Image::Format::RGBAF, w, h, ColorSpace::Linear);
	static const float kEdgeVals[] = {
		-2.0f, -1.0f, -0.5f, -0.49999997f, -0.0f, 0.0f,
		0.49999997f / 31.0f, 0.5f / 31.0f, 1.5f / 31.0f, 16.5f / 31.0f, 30.5f / 31.0f,
		0.49999997f / 63.0f, 0.5f / 63.0f, 15.5f / 63.0f, 31.5f / 63.0f, 62.5f / 63.0f,
		0.5f / 15.0f, 7.5f / 15.0f, 14.5f / 15.0f,
		0.49999997f / 255.0f, 0.5f / 255.0f, 127.5f / 255.0f, 254.5f / 255.0f,
		0.49999997f, 0.5f, 0.50000006f, 1.0f, 1.5f, 2.0f,
		100.5f, 127.5f, 255.5f, 1022.5f, 1023.5f, 2000.0f
	};
	uint32_t rng = 0x12345678u ^ (w * 73856093u) ^ (h * 19349663u);
	size_t idx = 0;
	for (unsigned int y = 0; y < h; ++y)
	{
		auto* row = reinterpret_cast<ColorRGBAf*>(img.scanline(y));
		for (unsigned int x = 0; x < w; ++x)
		{
			if (includeEdges && idx < 40)
			{
				size_t ne = sizeof(kEdgeVals) / sizeof(kEdgeVals[0]);
				row[x].r = kEdgeVals[(idx * 4 + 0) % ne];
				row[x].g = kEdgeVals[(idx * 4 + 1) % ne];
				row[x].b = kEdgeVals[(idx * 4 + 2) % ne];
				row[x].a = kEdgeVals[(idx * 4 + 3) % ne];
				++idx;
			}
			else
			{
				float r = static_cast<float>(xorshift32(rng) & 0xFFFFFFu) / static_cast<float>(0xFFFFFFu);
				float g = static_cast<float>(xorshift32(rng) & 0xFFFFFFu) / static_cast<float>(0xFFFFFFu);
				float b = static_cast<float>(xorshift32(rng) & 0xFFFFFFu) / static_cast<float>(0xFFFFFFu);
				float a = static_cast<float>(xorshift32(rng) & 0xFFFFFFu) / static_cast<float>(0xFFFFFFu);
				// Spread some values slightly outside [0, 1] to exercise clamping.
				row[x].r = r * 1.4f - 0.2f;
				row[x].g = g * 1.4f - 0.2f;
				row[x].b = b * 1.4f - 0.2f;
				row[x].a = a * 1.4f - 0.2f;
			}
		}
	}
	return img;
}

static bool convertOne(const FormatCase& fc, const Image& src, std::vector<uint8_t>& out, double& msOut)
{
	Texture tex(Texture::Dimension::Dim2D, src.width(), src.height(), 0, 1, ColorSpace::Linear);
	if (!tex.setImage(src, 0, 0))
		return false;
	auto t0 = std::chrono::steady_clock::now();
	bool ok = tex.convert(fc.format, fc.type, Texture::Quality::Normal,
		Texture::Alpha::Standard, Texture::ColorMask(), 1);
	auto t1 = std::chrono::steady_clock::now();
	msOut = std::chrono::duration<double, std::milli>(t1 - t0).count();
	if (!ok)
		return false;
	size_t sz = tex.dataSize(0, 0);
	const void* p = tex.data(0, 0);
	out.assign(static_cast<const uint8_t*>(p), static_cast<const uint8_t*>(p) + sz);
	return true;
}

static void runVerify(const char* dumpPath)
{
	static const std::pair<unsigned int, unsigned int> kSizes[] = {
		{1, 1}, {1, 100}, {100, 1}, {31, 1}, {32, 1}, {33, 1},
		{3, 37}, {7, 19}, {33, 37}, {64, 64}, {127, 65}, {255, 17}
	};
	FILE* fp = dumpPath ? std::fopen(dumpPath, "w") : nullptr;
	int count = 0;
	for (const auto& fc : kFormats)
	{
		for (const auto& sz : kSizes)
		{
			Image img = makeTestImage(sz.first, sz.second, true);
			std::vector<uint8_t> out;
			double ms = 0.0;
			if (!convertOne(fc, img, out, ms))
			{
				std::fprintf(stderr, "FAIL convert %s %ux%u\n", fc.name, sz.first, sz.second);
				std::exit(1);
			}
			uint64_t h = fnv1a64(out.data(), out.size());
			if (fp)
				std::fprintf(fp, "%s %u %u %zu %016llx\n", fc.name, sz.first, sz.second,
					out.size(), static_cast<unsigned long long>(h));
			++count;
		}
	}
	if (fp)
		std::fclose(fp);
	std::printf("VERIFY_OK cases=%d\n", count);
}

static void runBench(int warmup, int rounds)
{
	static const char* kBenchFormats[] = {
		"R5G6B5_UNorm", "B5G6R5_UNorm", "R4G4B4A4_UNorm", "R5G5B5A1_UNorm",
		"B8G8R8_UNorm", "B8G8R8A8_UNorm", "R8G8B8A8_UNorm", "R8G8B8A8_SNorm",
		"A2R10G10B10_UNorm", "R16G16B16A16_UNorm", "R16G16B16A16_Float",
		"R32G32B32A32_Float", "B10G11R11_UFloat", "E5B9G9R9_UFloat"
	};
	static const std::pair<unsigned int, unsigned int> kBenchSizes[] = {
		{1024, 1024}, {1023, 1025}
	};
	for (const auto& sz : kBenchSizes)
	{
		Image img = makeTestImage(sz.first, sz.second, false);
		for (const char* name : kBenchFormats)
		{
			const FormatCase* fc = nullptr;
			for (const auto& c : kFormats)
			{
				if (std::strcmp(c.name, name) == 0)
				{
					fc = &c;
					break;
				}
			}
			if (!fc)
				continue;
			std::vector<uint8_t> out;
			double ms = 0.0;
			for (int i = 0; i < warmup; ++i)
				convertOne(*fc, img, out, ms);
			std::vector<double> samples;
			samples.reserve(static_cast<size_t>(rounds));
			uint64_t digest = 0;
			for (int i = 0; i < rounds; ++i)
			{
				convertOne(*fc, img, out, ms);
				samples.push_back(ms);
				digest = fnv1a64(out.data(), out.size());
			}
			std::sort(samples.begin(), samples.end());
			double med = samples[samples.size() / 2];
			double minv = samples.front();
			std::printf("BENCH %s %ux%u median_ms=%.4f min_ms=%.4f digest=%016llx\n",
				fc->name, sz.first, sz.second, med, minv,
				static_cast<unsigned long long>(digest));
		}
	}
}

int main(int argc, char** argv)
{
	if (argc >= 2 && std::strcmp(argv[1], "verify") == 0)
	{
		runVerify(argc >= 3 ? argv[2] : nullptr);
		return 0;
	}
	if (argc >= 2 && std::strcmp(argv[1], "bench") == 0)
	{
		int warmup = argc >= 3 ? std::atoi(argv[2]) : 5;
		int rounds = argc >= 4 ? std::atoi(argv[3]) : 25;
		runBench(warmup, rounds);
		return 0;
	}
	std::fprintf(stderr, "Usage: %s verify [out.txt] | bench [warmup] [rounds]\n", argv[0]);
	return 2;
}
