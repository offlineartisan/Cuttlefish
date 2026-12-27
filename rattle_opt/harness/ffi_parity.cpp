// SPDX-License-Identifier: Apache-2.0
#include "../include/cuttlefish_rattle.h"
#include <cuttlefish/Color.h>
#include <cuttlefish/Image.h>
#include <cuttlefish/Texture.h>
#include <algorithm>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>

using namespace cuttlefish;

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
				row[x].r = r * 1.4f - 0.2f;
				row[x].g = g * 1.4f - 0.2f;
				row[x].b = b * 1.4f - 0.2f;
				row[x].a = a * 1.4f - 0.2f;
			}
		}
	}
	return img;
}

static std::vector<float> flattenImage(const Image& img)
{
	unsigned int w = img.width(), h = img.height();
	std::vector<float> buf(static_cast<size_t>(w) * h * 4);
	for (unsigned int y = 0; y < h; ++y)
		std::memcpy(buf.data() + static_cast<size_t>(y) * w * 4, img.scanline(y),
			static_cast<size_t>(w) * 4 * sizeof(float));
	return buf;
}

static void checkParity()
{
	static const std::pair<unsigned int, unsigned int> kSizes[] = {
		{1, 1}, {1, 100}, {100, 1}, {31, 1}, {32, 1}, {33, 1},
		{3, 37}, {7, 19}, {33, 37}, {64, 64}, {127, 65}, {255, 17}
	};
	constexpr size_t kBatch = 32;
	size_t totalPixels = 0;
	for (const auto& sz : kSizes)
	{
		unsigned int w = sz.first, h = sz.second;
		size_t nPix = static_cast<size_t>(w) * h;
		size_t nBatches = (nPix + kBatch - 1) / kBatch;
		Image img = makeTestImage(w, h, true);
		std::vector<float> src = flattenImage(img);

		// R5G6B5
		{
			Texture tex(Texture::Dimension::Dim2D, w, h, 0, 1, ColorSpace::Linear);
			tex.setImage(img, 0, 0);
			if (!tex.convert(Texture::Format::R5G6B5, Texture::Type::UNorm,
				Texture::Quality::Normal, Texture::Alpha::Standard, Texture::ColorMask(), 1))
			{
				std::fprintf(stderr, "Cuttlefish convert failed R5G6B5 %ux%u\n", w, h);
				std::exit(1);
			}
			const auto* ref = static_cast<const uint16_t*>(tex.data(0, 0));
			std::vector<uint16_t> outBase(nBatches * kBatch, 0), outOpt(nBatches * kBatch, 0);
			for (size_t b = 0; b < nBatches; ++b)
			{
				cuttlefish_rattle_r5g6b5_batch_base(src.data(), src.size(),
					outBase.data() + b * kBatch, kBatch, w, h, b, kBatch);
				cuttlefish_rattle_r5g6b5_batch_opt(src.data(), src.size(),
					outOpt.data() + b * kBatch, kBatch, w, h, b, kBatch);
			}
			for (size_t i = 0; i < nPix; ++i)
			{
				if (outBase[i] != ref[i] || outOpt[i] != ref[i])
				{
					std::fprintf(stderr, "MISMATCH R5G6B5 %ux%u px=%zu ref=%04x base=%04x opt=%04x\n",
						w, h, i, ref[i], outBase[i], outOpt[i]);
					std::exit(1);
				}
			}
		}

		// R8G8B8A8 UNorm
		{
			Texture tex(Texture::Dimension::Dim2D, w, h, 0, 1, ColorSpace::Linear);
			tex.setImage(img, 0, 0);
			if (!tex.convert(Texture::Format::R8G8B8A8, Texture::Type::UNorm,
				Texture::Quality::Normal, Texture::Alpha::Standard, Texture::ColorMask(), 1))
			{
				std::fprintf(stderr, "Cuttlefish convert failed R8G8B8A8 %ux%u\n", w, h);
				std::exit(1);
			}
			const auto* ref = static_cast<const uint8_t*>(tex.data(0, 0));
			std::vector<uint8_t> outBase(nBatches * kBatch * 4, 0), outOpt(nBatches * kBatch * 4, 0);
			for (size_t b = 0; b < nBatches; ++b)
			{
				cuttlefish_rattle_rgba_unorm8_batch_base(src.data(), src.size(),
					outBase.data() + b * kBatch * 4, kBatch * 4, w, h, b, kBatch);
				cuttlefish_rattle_rgba_unorm8_batch_opt(src.data(), src.size(),
					outOpt.data() + b * kBatch * 4, kBatch * 4, w, h, b, kBatch);
			}
			for (size_t i = 0; i < nPix * 4; ++i)
			{
				if (outBase[i] != ref[i] || outOpt[i] != ref[i])
				{
					std::fprintf(stderr, "MISMATCH RGBA8 %ux%u byte=%zu ref=%02x base=%02x opt=%02x\n",
						w, h, i, ref[i], outBase[i], outOpt[i]);
					std::exit(1);
				}
			}
		}
		totalPixels += nPix;
	}
	std::printf("FFI_PARITY_OK sizes=%zu total_pixels=%zu diffs=0\n",
		sizeof(kSizes) / sizeof(kSizes[0]), totalPixels);
}

static void benchRattle(int warmup, int rounds)
{
	static const std::pair<unsigned int, unsigned int> kSizes[] = {
		{1024, 1024}, {1023, 1025}
	};
	constexpr size_t kBatch = 32;
	for (const auto& sz : kSizes)
	{
		unsigned int w = sz.first, h = sz.second;
		size_t nPix = static_cast<size_t>(w) * h;
		size_t nBatches = (nPix + kBatch - 1) / kBatch;
		Image img = makeTestImage(w, h, false);
		std::vector<float> src = flattenImage(img);
		std::vector<uint16_t> out16(nBatches * kBatch, 0);
		std::vector<uint8_t> out8(nBatches * kBatch * 4, 0);

		auto timeIt = [&](auto fn) -> double {
			std::vector<double> ts;
			for (int r = 0; r < warmup + rounds; ++r)
			{
				auto t0 = std::chrono::steady_clock::now();
				fn();
				auto t1 = std::chrono::steady_clock::now();
				if (r >= warmup)
					ts.push_back(std::chrono::duration<double, std::milli>(t1 - t0).count());
			}
			std::sort(ts.begin(), ts.end());
			return ts[ts.size() / 2];
		};

		double r5b = timeIt([&] {
			for (size_t b = 0; b < nBatches; ++b)
				cuttlefish_rattle_r5g6b5_batch_base(src.data(), src.size(),
					out16.data() + b * kBatch, kBatch, w, h, b, kBatch);
		});
		double r5o = timeIt([&] {
			for (size_t b = 0; b < nBatches; ++b)
				cuttlefish_rattle_r5g6b5_batch_opt(src.data(), src.size(),
					out16.data() + b * kBatch, kBatch, w, h, b, kBatch);
		});
		double u8b = timeIt([&] {
			for (size_t b = 0; b < nBatches; ++b)
				cuttlefish_rattle_rgba_unorm8_batch_base(src.data(), src.size(),
					out8.data() + b * kBatch * 4, kBatch * 4, w, h, b, kBatch);
		});
		double u8o = timeIt([&] {
			for (size_t b = 0; b < nBatches; ++b)
				cuttlefish_rattle_rgba_unorm8_batch_opt(src.data(), src.size(),
					out8.data() + b * kBatch * 4, kBatch * 4, w, h, b, kBatch);
		});
		std::printf("RATTLE_BENCH %ux%u R5G6B5 base=%.4fms opt=%.4fms (%.2fx)\n",
			w, h, r5b, r5o, r5b / r5o);
		std::printf("RATTLE_BENCH %ux%u RGBA8  base=%.4fms opt=%.4fms (%.2fx)\n",
			w, h, u8b, u8o, u8b / u8o);
	}
}

int main(int argc, char** argv)
{
	checkParity();
	if (argc >= 2 && std::strcmp(argv[1], "bench") == 0)
		benchRattle(5, 25);
	return 0;
}
