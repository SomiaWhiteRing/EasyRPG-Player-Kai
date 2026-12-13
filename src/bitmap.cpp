/*
 * This file is part of EasyRPG Player.
 *
 * EasyRPG Player is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * EasyRPG Player is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with EasyRPG Player. If not, see <http://www.gnu.org/licenses/>.
 */

// Headers
#include <cmath>
#include <cstdlib>
#include <cstddef>
#include <cstring>
#include <type_traits>
#include <algorithm>
#include <iostream>
#include <unordered_map>

#include "utils.h"
#include "cache.h"
#include "bitmap.h"
#ifdef PLAYER_WEB
#include <emscripten.h>
#endif
#include "filefinder.h"
#include "options.h"
#include <lcf/data.h>
#include "output.h"
#include "image_xyz.h"
#include "image_bmp.h"
#include "image_png.h"
#include "transform.h"
#include "font.h"
#include "output.h"
#include "util_macro.h"
#include "bitmap_hslrgb.h"
#include <iostream>

BitmapRef Bitmap::Create(int width, int height, const Color& color) {
	BitmapRef surface = Bitmap::Create(width, height, true);
	surface->Fill(color);
	return surface;
}

BitmapRef Bitmap::Create(Filesystem_Stream::InputStream stream, bool transparent, uint32_t flags) {
	BitmapRef bmp = std::make_shared<Bitmap>(std::move(stream), transparent, flags);

	if (!static_cast<const Bitmap&>(*bmp).pixels()) {
		return BitmapRef();
	}

	return bmp;
}

BitmapRef Bitmap::Create(const uint8_t* data, unsigned bytes, bool transparent, uint32_t flags) {
	BitmapRef bmp = std::make_shared<Bitmap>(data, bytes, transparent, flags);

	if (!static_cast<const Bitmap&>(*bmp).pixels()) {
		return BitmapRef();
	}

	return bmp;
}

BitmapRef Bitmap::Create(Bitmap const& source, Rect const& src_rect, bool transparent) {
	return std::make_shared<Bitmap>(source, src_rect, transparent);
}

BitmapRef Bitmap::CreateReadOnlyView(const BitmapRef& source, Rect const& src_rect) {
	Rect rect = src_rect;
	rect.Adjust(source->GetRect());
	if (rect.IsEmpty()) {
		return {};
	}
	auto* pixels = static_cast<uint8_t*>(source->pixels())
		+ static_cast<size_t>(rect.y) * source->pitch()
		+ static_cast<size_t>(rect.x) * source->format.bytes;
	auto view = Create(pixels, rect.width, rect.height, source->pitch(), source->format);
	view->pixel_owner = source;
	view->maniac_view_origin = {rect.x, rect.y};
	view->read_only = true;
	view->image_opacity = source->GetImageOpacity();
	view->original_bpp = source->original_bpp;
	view->SetId(fmt::format("{}:view:{}:{},{},{},{}", source->GetId(),
		static_cast<void*>(source.get()), rect.x, rect.y, rect.width, rect.height));
	return view;
}

BitmapRef Bitmap::Create(int width, int height, bool transparent, int /* bpp */) {
	return std::make_shared<Bitmap>(width, height, transparent);
}

BitmapRef Bitmap::Create(void *pixels, int width, int height, int pitch, const DynamicFormat& format) {
	return std::make_shared<Bitmap>(pixels, width, height, pitch, format);
}

Bitmap::Bitmap(int width, int height, bool transparent) {
	format = (transparent ? pixel_format : opaque_pixel_format);
	pixman_format = find_format(format);
	Init(width, height, (void *) NULL);
}

Bitmap::Bitmap(void *pixels, int width, int height, int pitch, const DynamicFormat& _format) {
	format = _format;
	pixman_format = find_format(format);
	Init(width, height, pixels, pitch, false);
}

Bitmap::Bitmap(Filesystem_Stream::InputStream stream, bool transparent, uint32_t flags) {
	format = (transparent ? pixel_format : opaque_pixel_format);
	pixman_format = find_format(format);

	if (!stream) {
		Output::Error("Couldn't read image file {}", stream.GetName());
		return;
	}

	ImageOut image_out;

	uint8_t data[4] = {};
	size_t bytes = stream.read(reinterpret_cast<char*>(data),  4).gcount();
	stream.seekg(0, std::ios::ios_base::beg);

	bool img_okay = false;

	if (bytes >= 4 && strncmp((char*)data, "XYZ1", 4) == 0) {
		img_okay = ImageXYZ::Read(stream, transparent, image_out);
	} else if (bytes > 2 && strncmp((char*)data, "BM", 2) == 0) {
		img_okay = ImageBMP::Read(stream, transparent, image_out);
	} else if (bytes >= 4 && strncmp((char*)(data + 1), "PNG", 3) == 0) {
		img_okay = ImagePNG::Read(stream, transparent, image_out);
	} else
		Output::Warning("Unsupported image file {} (Magic: {:02X})", stream.GetName(), *reinterpret_cast<uint32_t*>(data));

	if (!img_okay) {
		free(image_out.pixels);
		return;
	}

	Init(image_out.width, image_out.height, nullptr);
	if (flags & Flag_ManiacPicture) {
		const auto* rgba = static_cast<const uint8_t*>(image_out.pixels);
		maniac_pixels.resize(static_cast<size_t>(image_out.width) * image_out.height);
		for (auto& pixel : maniac_pixels) {
			pixel = Color(rgba[0], rgba[1], rgba[2], rgba[3]);
			rgba += 4;
		}
	}

	ConvertImage(image_out.width, image_out.height, image_out.pixels, transparent);

	CheckPixels(flags);

	original_bpp = image_out.bpp;

	id = ToString(stream.GetName());
}

Bitmap::Bitmap(const uint8_t* data, unsigned bytes, bool transparent, uint32_t flags) {
	format = (transparent ? pixel_format : opaque_pixel_format);
	pixman_format = find_format(format);

	ImageOut image_out;

	bool img_okay = false;

	if (bytes > 4 && strncmp((char*) data, "XYZ1", 4) == 0)
		img_okay = ImageXYZ::Read(data, bytes, transparent, image_out);
	else if (bytes > 2 && strncmp((char*) data, "BM", 2) == 0)
		img_okay = ImageBMP::Read(data, bytes, transparent, image_out);
	else if (bytes > 4 && strncmp((char*)(data + 1), "PNG", 3) == 0)
		img_okay = ImagePNG::Read((const void*) data, transparent, image_out);
	else
		Output::Warning("Unsupported image (Magic: {:02X})", bytes >= 4 ? *reinterpret_cast<const uint32_t*>(data) : 0);

	if (!img_okay) {
		free(image_out.pixels);
		return;
	}

	Init(image_out.width, image_out.height, nullptr);
	if (flags & Flag_ManiacPicture) {
		const auto* rgba = static_cast<const uint8_t*>(image_out.pixels);
		maniac_pixels.resize(static_cast<size_t>(image_out.width) * image_out.height);
		for (auto& pixel : maniac_pixels) {
			pixel = Color(rgba[0], rgba[1], rgba[2], rgba[3]);
			rgba += 4;
		}
	}

	ConvertImage(image_out.width, image_out.height, image_out.pixels, transparent);

	original_bpp = image_out.bpp;

	CheckPixels(flags);
}

Bitmap::Bitmap(Bitmap const& source, Rect const& src_rect, bool transparent) {
	format = (transparent ? pixel_format : opaque_pixel_format);
	pixman_format = find_format(format);

	Init(src_rect.width, src_rect.height, (void *) NULL);

	if (source.width() > max_composite_dimension || source.height() > max_composite_dimension) {
		CopyLargeBitmap(0, 0, source, src_rect);
	} else {
		Blit(0, 0, source, src_rect, Opacity::Opaque());
	}
	const Bitmap* raw_source = &source;
	while (raw_source->maniac_pixels.empty() && raw_source->pixel_owner) raw_source = raw_source->pixel_owner.get();
	if (!raw_source->maniac_pixels.empty()) {
		EnableManiacPixels();
		for (int y = 0; y < height(); ++y) for (int x = 0; x < width(); ++x)
			SetManiacColorAt(x, y, source.GetManiacColorAt(src_rect.x + x, src_rect.y + y));
	}
}

bool Bitmap::WritePNG(std::ostream& os, bool include_alpha, bool force_opaque) const {
	size_t const width = GetWidth(), height = GetHeight();
	size_t const stride = width * 4;
	if (width == 0 || height == 0) return false;

	std::vector<uint32_t> data(width * height);
	if (include_alpha) {
		// Preserve raw channels, including RGB under transparent pixels, on either endian.
		auto* bytes = reinterpret_cast<uint8_t*>(data.data());
		for (size_t y = 0; y < height; ++y) {
			for (size_t x = 0; x < width; ++x) {
				const Color color = GetManiacColorAt(x, y);
				*bytes++ = color.red;
				*bytes++ = color.green;
				*bytes++ = color.blue;
				*bytes++ = force_opaque ? 255 : color.alpha;
			}
		}
		return ImagePNG::Write(os, width, height, data.data(), true);
	}

#ifdef WORDS_BIGENDIAN
	auto format = PIXMAN_r8g8b8;
#else
	auto format = PIXMAN_b8g8r8;
#endif

	auto dst = PixmanImagePtr{pixman_image_create_bits(format, width, height, &data.front(), stride)};
	pixman_image_composite32(PIXMAN_OP_SRC, bitmap.get(), NULL, dst.get(),
							 0, 0, 0, 0, 0, 0, width, height);

	return ImagePNG::Write(os, width, height, &data.front());
}

size_t Bitmap::GetSize() const {
	if (!bitmap) {
		return 0;
	}

	return pitch() * height() + maniac_pixels.size() * sizeof(Color);
}

ImageOpacity Bitmap::ComputeImageOpacity() const {
	bool all_opaque = true;
	bool all_transp = true;
	bool alpha_1bit = true;

	auto* p = reinterpret_cast<const uint32_t*>(pixels());
	const auto mask = pixel_format.rgba_to_uint32_t(0, 0, 0, 0xFF);

	int n = static_cast<size_t>(pitch()) * height() / sizeof(uint32_t);
	for (int i = 0; i < n; ++i ) {
		auto px = p[i] & mask;
		bool transp = (px == 0);
		bool opaque = (px == mask);
		all_transp &= transp;
		all_opaque &= opaque;
		alpha_1bit &= (transp | opaque);
	}

	return
		all_transp ? ImageOpacity::Transparent :
		all_opaque ? ImageOpacity::Opaque :
		alpha_1bit ? ImageOpacity::Alpha_1Bit :
		ImageOpacity::Alpha_8Bit;
}

ImageOpacity Bitmap::ComputeImageOpacity(Rect rect) const {
	bool all_opaque = true;
	bool all_transp = true;
	bool alpha_1bit = true;

	const auto full_rect = GetRect();
	rect = full_rect.GetSubRect(rect);

	auto* p = reinterpret_cast<const uint32_t*>(pixels());
	const int stride = pitch() / sizeof(uint32_t);
	const auto mask = pixel_format.rgba_to_uint32_t(0, 0, 0, 0xFF);

	int xend = (rect.x + rect.width);
	int yend = (rect.y + rect.height);
	for (int y = rect.y * stride; y < yend * stride; y += stride) {
		for (int x = rect.x; x < xend; ++x) {
			auto px = p[x + y] & mask;
			bool transp = (px == 0);
			bool opaque = (px == mask);
			all_transp &= transp;
			all_opaque &= opaque;
			alpha_1bit &= (transp | opaque);
		}
	}

	return
		all_transp ? ImageOpacity::Transparent :
		all_opaque ? ImageOpacity::Opaque :
		alpha_1bit ? ImageOpacity::Alpha_1Bit :
		ImageOpacity::Alpha_8Bit;
}

void Bitmap::CheckPixels(uint32_t flags) {
	if (flags & Flag_System) {
		DynamicFormat format(32,8,24,8,16,8,8,8,0,PF::Alpha);
		uint32_t pixel;
		Bitmap bmp(reinterpret_cast<void*>(&pixel), 1, 1, 4, format);
		pixman_image_composite32(PIXMAN_OP_SRC, bitmap.get(), (pixman_image_t*) NULL, bmp.bitmap.get(),
								 0, 32,  0, 0,  0, 0,  1, 1);
		bg_color = Color((int)(pixel>>24)&0xFF, (int)(pixel>>16)&0xFF, (int)(pixel>>8)&0xFF, (int)pixel&0xFF);
		pixman_image_composite32(PIXMAN_OP_SRC, bitmap.get(), (pixman_image_t*) NULL, bmp.bitmap.get(),
								 16, 32,  0, 0,  0, 0,  1, 1);
		sh_color = Color((int)(pixel>>24)&0xFF, (int)(pixel>>16)&0xFF, (int)(pixel>>8)&0xFF, (int)pixel&0xFF);
	}

	if (flags & Flag_Chipset) {
		const int h = height() / TILE_SIZE;
		const int w = width() / TILE_SIZE;
		tile_opacity = TileOpacity(w, h);

		for (int ty = 0; ty < h; ++ty) {
			for (int tx = 0; tx < w; ++tx) {
				Rect rect(tx * TILE_SIZE, ty * TILE_SIZE, TILE_SIZE, TILE_SIZE);
				auto op = ComputeImageOpacity(rect);
				tile_opacity.Set(tx, ty, op);
			}
		}
	}

	if (flags & Flag_ReadOnly) {
		read_only = true;

		image_opacity = ComputeImageOpacity();
	}
}

Color Bitmap::GetColorAt(int x, int y) const {
	if (x < 0 || x >= width() || y < 0 || y >= height()) {
		return {};
	}

	Color color;

	const uint8_t* pos = &reinterpret_cast<const uint8_t*>(pixels())[y * pitch() + x * format.bytes];
	uint32_t pixel = *reinterpret_cast<const uint32_t*>(pos);
	format.uint32_to_rgba(pixel, color.red, color.green, color.blue, color.alpha);

	return color;
}

namespace {
void StorePixel(uint8_t* destination, uint32_t pixel, int bytes) {
	// The platform display surfaces use 32-bit pixels. A constant-size copy
	// becomes a single unaligned-safe store even when the format is dynamic.
	if (bytes == sizeof(pixel)) std::memcpy(destination, &pixel, sizeof(pixel));
	else std::memcpy(destination, &pixel, bytes);
}
}

void Bitmap::SetColorAt(int x, int y, const Color& color) {
	if (x < 0 || y < 0 || x >= width() || y >= height()) return;
	const uint32_t pixel = format.rgba_to_uint32_t(color.red, color.green, color.blue, color.alpha);
	uint8_t* pos = static_cast<uint8_t*>(RasterWritePixels()) + static_cast<size_t>(y) * pitch() + x * format.bytes;
	StorePixel(pos, pixel, format.bytes);
	if (!maniac_pixels.empty()) {
		maniac_pixels[static_cast<size_t>(y) * width() + x] = color;
		++maniac_revision;
	}
}

Color Bitmap::GetManiacColorAt(int x, int y) const {
	if (x < 0 || y < 0 || x >= width() || y >= height()) return {};
	if (!maniac_pixels.empty()) {
		auto color = maniac_pixels[static_cast<size_t>(y) * width() + x];
		if (maniac_presentation) {
			const auto visible = GetColorAt(x, y);
			color.red = visible.red; color.green = visible.green; color.blue = visible.blue;
		}
		return color;
	}
	if (pixel_owner) return pixel_owner->GetManiacColorAt(x + maniac_view_origin.x, y + maniac_view_origin.y);
	return GetColorAt(x, y);
}

void Bitmap::EnableManiacPixels() {
	if (!maniac_pixels.empty()) return;
	const int bitmap_width = width(), bitmap_height = height();
	maniac_pixels.resize(static_cast<size_t>(bitmap_width) * bitmap_height);
	if (pixel_owner) {
		for (int y = 0; y < bitmap_height; ++y) for (int x = 0; x < bitmap_width; ++x)
			maniac_pixels[static_cast<size_t>(y) * bitmap_width + x] =
				pixel_owner->GetManiacColorAt(x + maniac_view_origin.x, y + maniac_view_origin.y);
	} else {
		const auto* data = static_cast<const uint8_t*>(static_cast<const Bitmap&>(*this).pixels());
		const int image_pitch = pitch();
		// Use fixed channel layouts for the common 32-bit formats. This also
		// lets the compiler combine the packed reads and straight color writes.
		const bool rgba = format.bytes == 4 && format.r.mask == 0x000000ff && format.g.mask == 0x0000ff00
			&& format.b.mask == 0x00ff0000 && format.a.mask == 0xff000000;
		const bool bgra = format.bytes == 4 && format.r.mask == 0x00ff0000 && format.g.mask == 0x0000ff00
			&& format.b.mask == 0x000000ff && format.a.mask == 0xff000000;
		for (int y = 0; y < bitmap_height; ++y) {
			const auto* pixel = data + y * image_pitch;
			auto* output = maniac_pixels.data() + static_cast<size_t>(y) * bitmap_width;
#ifndef WORDS_BIGENDIAN
			if (rgba) {
				static_assert(sizeof(Color) == 4);
				std::memcpy(output, pixel, static_cast<size_t>(bitmap_width) * 4);
				continue;
			}
#endif
			if (rgba || bgra) {
				const int red = bgra ? 16 : 0;
				const int blue = bgra ? 0 : 16;
				for (int x = 0; x < bitmap_width; ++x, pixel += 4) {
					uint32_t packed;
					std::memcpy(&packed, pixel, sizeof(packed));
					output[x] = Color(packed >> red, packed >> 8, packed >> blue, packed >> 24);
				}
				continue;
			}
			for (int x = 0; x < bitmap_width; ++x, pixel += format.bytes) {
				uint32_t packed;
				std::memcpy(&packed, pixel, sizeof(packed));
				format.uint32_to_rgba(packed, output[x].red, output[x].green, output[x].blue, output[x].alpha);
			}
		}
	}
}

void Bitmap::SetManiacColorAt(int x, int y, Color color, bool presentation) {
	if (x < 0 || y < 0 || x >= width() || y >= height()) return;
	EnableManiacPixels();
	const Color straight = color;
	if (presentation) { color.alpha = 255; maniac_presentation = true; }
	MultiplyAlpha(color.red, color.green, color.blue, color.alpha);
	SetColorAt(x, y, color);
	maniac_pixels[static_cast<size_t>(y) * width() + x] = straight;
}

namespace {
bool IsManiac8888(const DynamicFormat& f) {
	return f.bits == 32 && f.bytes == 4 && f.alpha_type == PF::Alpha &&
		f.r.bits == 8 && f.g.bits == 8 && f.b.bits == 8 && f.a.bits == 8 && f.a.mask == 0xff000000 &&
		f.g.mask == 0x0000ff00 && ((f.r.mask == 0x00ff0000 && f.b.mask == 0x000000ff) ||
			(f.r.mask == 0x000000ff && f.b.mask == 0x00ff0000));
}

// Raw packed word access is only equivalent to the legacy unpack/pack for
// the exact 32-bit byte layouts. Format alpha_type does not affect those
// operations: a display target can store a physical high byte as XRGB.
int ManiacOpaqueLayout(const DynamicFormat& format) {
#ifdef WORDS_BIGENDIAN
	return 0;
#else
	auto f = format;
	f.alpha_type = PF::Alpha;
	if (!IsManiac8888(f)) return 0;
	return f.r.mask == 0x00ff0000 ? 2 : 1;
#endif
}

constexpr uint32_t SwapManiacRB(uint32_t value) {
	return (value & 0xff00ff00u) | ((value & 0xffu) << 16) | ((value >> 16) & 0xffu);
}

template <bool indexed>
size_t BlitOpaqueManiacWords(const void* source, Color* logical, uint8_t* display, size_t length,
		int source_layout, int target_layout, bool chromakey, const int* columns = nullptr,
		unsigned source_width = 0) {
	static_assert(sizeof(Color) == 4 && offsetof(Color, red) == 0 && offsetof(Color, green) == 1 &&
		offsetof(Color, blue) == 2 && offsetof(Color, alpha) == 3);
	const auto* source_bytes = static_cast<const uint8_t*>(source);
	size_t written = 0;
	const auto layout = [&](auto source_bgra, auto target_bgra, auto key) {
		for (size_t x = 0; x < length; ++x) {
			size_t i = x;
			if constexpr (indexed) {
				i = static_cast<unsigned>(columns[x]);
				if (i >= source_width) continue;
			}
			uint32_t word;
			std::memcpy(&word, source_bytes + 4 * i, sizeof(word));
			if constexpr (decltype(key)::value) if (!(word & 0xff000000u)) continue;
			const uint32_t straight = decltype(source_bgra)::value ? SwapManiacRB(word) : word;
			const uint32_t visible = (decltype(source_bgra)::value != decltype(target_bgra)::value
				? SwapManiacRB(word) : word) | 0xff000000u;
			std::memcpy(logical + x, &straight, sizeof(straight));
			std::memcpy(display + x * 4, &visible, sizeof(visible));
			++written;
		}
	};
	const auto key = [&](auto sb, auto db) {
		if (chromakey) layout(sb, db, std::true_type{});
		else layout(sb, db, std::false_type{});
	};
	const auto target = [&](auto sb) {
		if (target_layout == 2) key(sb, std::true_type{});
		else key(sb, std::false_type{});
	};
	if (source_layout == 2) target(std::true_type{});
	else target(std::false_type{});
	return written;
}

template <bool bgra>
uint32_t PackManiacDisplay(Color color) {
	const unsigned a = color.alpha;
	const unsigned r = color.red * a / 255;
	const unsigned g = color.green * a / 255;
	const unsigned b = color.blue * a / 255;
	return a << 24 | (bgra ? r : b) << 16 | g << 8 | (bgra ? b : r);
}
}

#ifdef PLAYER_WEB
bool Bitmap::TryWriteManiacArgbRectangle(int x, int y, int cols, int rows,
		int stride, const int32_t* slots, bool opaque, bool skip_transparent) {
	// Keep keyed writes and lazy logical initialization on the exact row path.
	// This primitive never changes state before the side module accepts it.
	const int w = width(), h = height(), disp_pitch = pitch();
	const auto area = int64_t(cols) * rows;
	if (!slots || (skip_transparent && !opaque) || pixel_owner || read_only ||
			mutable_pixels_escaped || maniac_presentation ||
			x < 0 || y < 0 || cols < 16 || rows <= 0 || cols > w - x || rows > h - y ||
			stride < cols || area < 512 || area > INT32_MAX ||
			maniac_pixels.size() != uint64_t(w) * h || !IsManiac8888(format) ||
			disp_pitch % 4 || disp_pitch < int64_t(w) * 4) return false;
	// One check per ordinary game Wasm instance. An old worker or an engine
	// without SIMD support continues on the original loop without repeat calls.
	static const bool has_pack = EM_ASM_INT({
		return !!(Module.tryAttachManiacArgbPack && typeof wasmMemory !== 'undefined' &&
			Module.tryAttachManiacArgbPack(wasmMemory));
	});
	if (!has_pack) return false;
	static_assert(sizeof(Color) == 4 && offsetof(Color, red) == 0 && offsetof(Color, green) == 1 &&
		offsetof(Color, blue) == 2 && offsetof(Color, alpha) == 3);
	auto* display_base = static_cast<uint8_t*>(CanonicalWritePixels());
	if (!display_base) return false;
	auto* logical = maniac_pixels.data() + static_cast<size_t>(y) * w + x;
	auto* display = display_base + static_cast<size_t>(y) * disp_pitch + x * 4;
	const int flags = (opaque ? 1 : 0) | (format.r.mask == 0x00ff0000 ? 2 : 0);
	const int written = EM_ASM_INT({
		return Module.runManiacArgbPack($0 >>> 0, $1, $2 >>> 0, $3, $4 >>> 0, $5, $6, $7, $8);
	}, slots, stride, logical, w, display, disp_pitch / 4, cols, rows, flags);
	if (written < 0) return false;
	// A trusted call may not report a partial write: unlike -1, that is not
	// a guarantee of a pristine surface and cannot trigger a scalar retry.
	if (written != area)
		Output::Error("Maniac ARGB SIMD wrote {} pixels, expected {}", written, area);
	maniac_revision += written;
	// Exactly the same canonical prefix extension as repeated full-width
	// unkeyed or forced rows, including a rectangle starting inside the prefix.
	if (x == 0 && cols == w && y <= maniac_canonical_rows)
		maniac_canonical_rows = std::max(maniac_canonical_rows, y + rows);
	return true;
}
#endif

void Bitmap::WriteManiacArgbRow(int x, int y, Span<const int32_t> row, bool opaque, bool skip_transparent) {
	assert(x >= 0 && y >= 0 && y < height() && static_cast<size_t>(x) + row.size() <= static_cast<size_t>(width()));
	size_t first = 0;
	if (!opaque && skip_transparent) {
		while (first < row.size() && !(static_cast<uint32_t>(row[first]) >> 24)) ++first;
	}
	if (first == row.size()) return;
	EnableManiacPixels();
	auto* logical = maniac_pixels.data() + static_cast<size_t>(y) * width() + x;
	auto* display = static_cast<uint8_t*>(CanonicalWritePixels()) + static_cast<size_t>(y) * pitch() + x * format.bytes;
	size_t written = 0;
	const auto write = [&](auto layout, auto force, auto skip) {
		for (size_t i = first; i < row.size(); ++i) {
			const uint32_t raw = static_cast<uint32_t>(row[i]);
			if constexpr (decltype(skip)::value) {
				if (!(raw >> 24)) continue;
			}
			const auto a = decltype(force)::value ? uint8_t{255} : static_cast<uint8_t>(raw >> 24);
			Color color(raw >> 16, raw >> 8, raw, a);
			logical[i] = color;
			if constexpr (decltype(layout)::value != 0) {
				const auto packed = PackManiacDisplay<(decltype(layout)::value == 1)>(color);
				std::memcpy(display + 4 * i, &packed, sizeof(packed));
			} else {
				MultiplyAlpha(color.red, color.green, color.blue, color.alpha);
				const auto packed = format.rgba_to_uint32_t(color.red, color.green, color.blue, color.alpha);
				StorePixel(display + format.bytes * i, packed, format.bytes);
			}
			if constexpr (decltype(skip)::value) ++written;
		}
		if constexpr (!decltype(skip)::value) written = row.size();
	};
	const auto mode = [&](auto layout) {
		if (opaque) write(layout, std::true_type{}, std::false_type{});
		else if (skip_transparent) write(layout, std::false_type{}, std::true_type{});
		else write(layout, std::false_type{}, std::false_type{});
	};
	if (!IsManiac8888(format)) mode(std::integral_constant<int, 0>{});
	else if (format.r.mask == 0x00ff0000) mode(std::integral_constant<int, 1>{});
	else mode(std::integral_constant<int, 2>{});
	maniac_revision += written;
	if (!mutable_pixels_escaped && !maniac_presentation && IsManiac8888(format) &&
			written == row.size() && x == 0 && row.size() == static_cast<size_t>(width()) &&
			y == maniac_canonical_rows)
		++maniac_canonical_rows;
}

namespace {
template <bool bgra>
Color BlendManiacColor(Color source, const uint8_t* pixel, const DynamicFormat& format, int blend, int opacity) {
	if (blend == 0 && opacity >= 255) return source;

	uint32_t packed;
	std::memcpy(&packed, pixel, sizeof(packed));
	Color previous;
	if constexpr (bgra) {
		previous = Color(packed >> 16, packed >> 8, packed, packed >> 24);
	} else {
		format.uint32_to_rgba(packed, previous.red, previous.green, previous.blue, previous.alpha);
	}
	const auto channel = [blend, opacity](int color, int background) {
		int value = color;
		if (blend == 1) value = color * background / 255;
		else if (blend == 2) value = std::min(color + background, 255);
		else if (blend == 3) value = background < 128 ? 2 * color * background / 255
			: 2 * (background - color * background / 255 + color) - 255;
		if (opacity >= 0 && opacity < 255) {
			value = (value * (opacity + 1) + background * (256 - opacity)) / 256;
		} else if (opacity < 0) {
			value = static_cast<int>((static_cast<int64_t>(value) * (static_cast<int64_t>(opacity) + 1)
				+ static_cast<int64_t>(background) * (256ll - opacity)) / 256);
		}
		return static_cast<uint8_t>(value);
	};
	return Color(channel(source.red, previous.red), channel(source.green, previous.green),
		channel(source.blue, previous.blue), 0);
}
}

void Bitmap::CompositeManiacPixel(int x, int y, Color source, int blend, int opacity) {
	if (x < 0 || y < 0 || x >= width() || y >= height()) return;
	EnableManiacPixels();
	auto* pixel = static_cast<uint8_t*>(RasterWritePixels()) + static_cast<size_t>(y) * pitch() + x * format.bytes;
	const Color color = BlendManiacColor<false>(source, pixel, format, blend, opacity);
	const uint32_t packed = format.rgba_to_uint32_t(color.red, color.green, color.blue, 255);
	StorePixel(pixel, packed, format.bytes);
	maniac_pixels[static_cast<size_t>(y) * width() + x] = color;
	maniac_presentation = true;
	++maniac_revision;
}

bool Bitmap::TryCompositeManiacDouble(const Bitmap& source, Rect dest, int source_x, int source_y,
		bool odd_x, bool odd_y, bool chromakey) {
	if (&source == this || source.pixel_owner || source.maniac_pixels.empty() || source.maniac_presentation)
		return false;
	return TryCompositeManiacDouble(MakeSpan(source.maniac_pixels), source.width(), source.height(),
		dest, source_x, source_y, odd_x, odd_y, chromakey);
}

bool Bitmap::TryCompositeManiacDouble(Span<const Color> input, int sw, int sh, Rect dest, int source_x, int source_y,
		bool odd_x, bool odd_y, bool chromakey) {
	const int w = width(), h = height();
	auto packed_format = format;
	// An XRGB target still stores the manufactured 255 alpha byte.
	packed_format.alpha_type = PF::Alpha;
	if (sw <= 0 || sh <= 0 || input.size() != size_t(sw) * sh ||
			!IsManiac8888(packed_format) || dest.x < 0 || dest.y < 0 || dest.width <= 0 || dest.height <= 0 ||
			dest.width > w - dest.x || dest.height > h - dest.y || source_x < 0 || source_y < 0 ||
			(int64_t(dest.width) - 1 + odd_x) / 2 >= int64_t(sw) - source_x ||
			(int64_t(dest.height) - 1 + odd_y) / 2 >= int64_t(sh) - source_y) return false;
	EnableManiacPixels();
	auto* display = static_cast<uint8_t*>(RasterWritePixels()) + static_cast<size_t>(dest.y) * pitch() + dest.x * 4;
	auto* logical = maniac_pixels.data() + static_cast<size_t>(dest.y) * w + dest.x;
	const int display_pitch = pitch();
	const auto* in = input.data() + static_cast<size_t>(source_y) * sw + source_x;
	size_t written = 0;
	const auto draw = [&](auto bgra, auto key) {
		auto* disp = display;
		auto* out = logical;
		const auto* row = in;
		for (int y = 0; y < dest.height;) {
			const int dy = std::min(((y + odd_y) & 1) ? 1 : 2, dest.height - y);
			const auto write = [&](int x, const Color& c, auto twin) {
				if constexpr (decltype(key)::value) {
					if (!c.alpha) return;
				}
				const uint32_t word = 0xff000000u |
					(uint32_t(decltype(bgra)::value ? c.red : c.blue) << 16) |
					(uint32_t(c.green) << 8) | (decltype(bgra)::value ? c.blue : c.red);
				static_assert(sizeof(Color) == 4);
				if constexpr (decltype(twin)::value) {
					uint32_t straight;
					std::memcpy(&straight, &c, sizeof(straight));
					const uint64_t dword = uint64_t(word) << 32 | word;
					const uint64_t logical_word = uint64_t(straight) << 32 | straight;
					std::memcpy(disp + 4 * x, &dword, sizeof(dword));
					std::memcpy(out + x, &logical_word, sizeof(logical_word));
					if (dy == 2) {
						std::memcpy(disp + display_pitch + 4 * x, &dword, sizeof(dword));
						std::memcpy(out + w + x, &logical_word, sizeof(logical_word));
					}
				} else {
					std::memcpy(disp + 4 * x, &word, sizeof(word));
					out[x] = c;
					if (dy == 2) {
						std::memcpy(disp + display_pitch + 4 * x, &word, sizeof(word));
						out[w + x] = c;
					}
				}
				written += (decltype(twin)::value ? 2 : 1) * dy;
			};
			int x = 0;
			auto* pixel = row;
			if (odd_x) write(x++, *pixel++, std::false_type{});
			for (; x < dest.width - 1; x += 2) write(x, *pixel++, std::true_type{});
			if (x < dest.width) write(x, *pixel, std::false_type{});
			y += dy;
			if (y == dest.height) break;
			disp += dy * size_t(display_pitch);
			out += dy * size_t(w);
			row += sw;
		}
	};
	const auto key = [&](auto bgra) {
		if (chromakey) draw(bgra, std::true_type{});
		else draw(bgra, std::false_type{});
	};
	if (format.r.mask == 0x00ff0000) key(std::true_type{});
	else key(std::false_type{});
	if (written) maniac_presentation = true;
	maniac_revision += written;
	return true;
}

bool Bitmap::CaptureManiacStraight(Rect rect, std::vector<Color>& out) const {
	if (pixel_owner || maniac_presentation || maniac_pixels.size() != size_t(width()) * height()
			|| rect.x < 0 || rect.y < 0 || rect.width <= 0 || rect.height <= 0
			|| rect.width > width() - rect.x || rect.height > height() - rect.y
			|| rect.width > max_composite_dimension || rect.height > max_composite_dimension) return false;
	const auto rw = size_t(rect.width);
	out.resize(rw * rect.height);
	const auto* first = maniac_pixels.data() + size_t(rect.y) * width() + rect.x;
	if (rect.width == width()) {
		std::memcpy(out.data(), first, out.size() * sizeof(Color));
	} else {
		for (int y=0;y<rect.height;++y)
			std::memcpy(out.data() + size_t(y) * rw, first + size_t(y) * width(), rw * sizeof(Color));
	}
	return true;
}

void Bitmap::InstallNeutralManiacStraight(const std::vector<Color>& input) {
	assert(input.size() == size_t(width()) * height());
	InvalidateManiacCanonicalPixels();
	maniac_pixels = input;
	maniac_presentation = false;
	auto* display = static_cast<uint8_t*>(CanonicalWritePixels());
	const int stride = pitch();
	for (int y=0;y<height();++y) {
		auto* dst=display+size_t(y)*stride;
		const auto* source=input.data()+size_t(y)*width();
		for (int x=0; x<width(); ++x) {
			Color p=source[x];
			MultiplyAlpha(p.red,p.green,p.blue,p.alpha);
			const uint32_t word=format.rgba_to_uint32_t(p.red,p.green,p.blue,p.alpha);
			StorePixel(dst+size_t(x)*format.bytes,word,format.bytes);
		}
	}
	if (!mutable_pixels_escaped && IsManiac8888(format)) maniac_canonical_rows = height();
	++maniac_revision;
}

bool Bitmap::TryCopyManiacStraight(const std::vector<Color>& input, int sw, int sh, int x, int y, bool chromakey, int opacity) {
	const int target_layout=ManiacOpaqueLayout(format);
	if (!target_layout || pixel_owner || sw<=0 || sh<=0 || input.size()!=size_t(sw)*sh) return false;
	Rect src(0,0,sw,sh), dest(x,y,sw,sh);
	if (!Rect::AdjustRectangles(dest,src,GetRect())) return true;
	EnableManiacPixels();
	auto* display=static_cast<uint8_t*>(RasterWritePixels());
	// The Maniac blend uses /256 and weights summing to 257. Each
	// channel fits in 16 bits (255 * 257), so red and blue can share
	// one multiply without carrying into the other channel.
	if (opacity >= 0 && opacity < 255) {
		const uint32_t fg = opacity + 1, bg = 256 - opacity;
		constexpr uint32_t rb = 0x00ff00ffu;
		size_t written = 0;
		for (int i = 0; i < dest.height; ++i) {
			const auto* row = input.data() + size_t(src.y + i) * sw + src.x;
			auto* logical = maniac_pixels.data() + size_t(dest.y + i) * width() + dest.x;
			auto* visible = display + size_t(dest.y + i) * pitch() + dest.x * 4;
			for (int j = 0; j < dest.width; ++j) {
				uint32_t color, prev;
				std::memcpy(&color, row + j, 4);
				if (chromakey && !(color >> 24)) continue;
				std::memcpy(&prev, visible + j * 4, 4);
				if (target_layout == 2) color = SwapManiacRB(color);
				const uint32_t result = ((((color & rb) * fg + (prev & rb) * bg) >> 8) & rb)
					| ((((color >> 8) & 255) * fg + ((prev >> 8) & 255) * bg) & 0xff00u);
				const uint32_t straight = target_layout == 2 ? SwapManiacRB(result) : result;
				const uint32_t packed = result | 0xff000000u;
				std::memcpy(logical + j, &straight, 4);
				std::memcpy(visible + j * 4, &packed, 4);
				++written;
			}
		}
		if (written) {
			maniac_revision += written;
			maniac_presentation = true;
		}
		return true;
	}
	bool written=false;
	for(int i=0; i<dest.height; ++i) {
		const auto* row=input.data()+size_t(src.y+i)*sw+src.x;
		auto* logical=maniac_pixels.data()+size_t(dest.y+i)*width()+dest.x;
		auto* visible=display+size_t(dest.y+i)*pitch()+size_t(dest.x)*4;
		written |= BlitOpaqueManiacWords<false>(row,logical,visible,dest.width,1,target_layout,chromakey)!=0;
	}
	if(written) {
		maniac_presentation=true;
		++maniac_revision;
	}
	return true;
}

void Bitmap::CompositeManiacRow(int x, int y, const Bitmap& source, int source_y, Span<const int> columns,
		int blend, int opacity, bool chromakey, bool reflect_x) {
	// The scaled renderer has already clipped the destination row.
	assert(x >= 0 && y >= 0 && y < height() && static_cast<size_t>(x) + columns.size() <= static_cast<size_t>(width()));
	EnableManiacPixels();
	const Bitmap* logical_source = &source;
	int source_x = 0;
	while (logical_source->maniac_pixels.empty() && logical_source->pixel_owner) {
		source_x += logical_source->maniac_view_origin.x;
		source_y += logical_source->maniac_view_origin.y;
		logical_source = logical_source->pixel_owner.get();
	}
	const auto* input = !logical_source->maniac_pixels.empty() && !logical_source->maniac_presentation
		? logical_source->maniac_pixels.data() + static_cast<size_t>(source_y) * logical_source->width() + source_x : nullptr;
	const auto* source_row = static_cast<const uint8_t*>(logical_source->pixels()) + static_cast<size_t>(source_y) * logical_source->pitch();
	auto* display_row = static_cast<uint8_t*>(RasterWritePixels()) + static_cast<size_t>(y) * pitch();
	auto* logical_row = maniac_pixels.data() + static_cast<size_t>(y) * width();
	const int source_width = source.width();
	if (blend == 0 && opacity >= 255 && !reflect_x
			&& logical_source != this && !pixel_owner && !logical_source->pixel_owner
			&& !logical_source->maniac_presentation && source_x >= 0 && source_y >= 0
			&& source_width <= logical_source->width() - source_x && source_y < logical_source->height()) {
		const int source_layout = input ? 1 : ManiacOpaqueLayout(logical_source->format);
		const int target_layout = ManiacOpaqueLayout(format);
		if (source_layout && target_layout) {
			const void* in_words = input ? static_cast<const void*>(input) : source_row + source_x * size_t(4);
			const size_t n = BlitOpaqueManiacWords<true>(in_words, logical_row + x, display_row + size_t(x) * 4,
				columns.size(), source_layout, target_layout, chromakey, columns.data(), source_width);
			maniac_revision += n;
			if (n) maniac_presentation = true;
			return;
		}
	}
	int destination_x = reflect_x ? width() - 1 - x : x;
	const int destination_step = reflect_x ? -1 : 1;
	const auto* source_alpha = logical_source->maniac_pixels.empty() ? nullptr :
		logical_source->maniac_pixels.data() + static_cast<size_t>(source_y) * logical_source->width() + source_x;
	const auto composite = [&](auto bgra) {
		for (int column : columns) {
			const int target = destination_x;
			destination_x += destination_step;
			if (static_cast<unsigned>(column) >= static_cast<unsigned>(source_width)) continue;
			Color color;
			if (input) {
				color = input[column];
			} else {
				uint32_t packed;
				std::memcpy(&packed, source_row + (source_x + column) * logical_source->format.bytes, sizeof(packed));
				logical_source->format.uint32_to_rgba(packed, color.red, color.green, color.blue, color.alpha);
				if (source_alpha) color.alpha = source_alpha[column].alpha;
			}
			if (chromakey && !color.alpha) continue;
			auto* pixel = display_row + target * format.bytes;
			color = BlendManiacColor<decltype(bgra)::value>(color, pixel, format, blend, opacity);
			if constexpr (decltype(bgra)::value) {
				const uint32_t packed = 0xff000000u | (uint32_t(color.red) << 16) | (uint32_t(color.green) << 8) | color.blue;
				std::memcpy(pixel, &packed, sizeof(packed));
			} else {
				const uint32_t packed = format.rgba_to_uint32_t(color.red, color.green, color.blue, 255);
				StorePixel(pixel, packed, format.bytes);
			}
			logical_row[target] = color;
			maniac_presentation = true;
			++maniac_revision;
		}
	};
	if (format.bytes == 4 && format.r.mask == 0x00ff0000 && format.g.mask == 0x0000ff00
			&& format.b.mask == 0x000000ff && format.a.mask == 0xff000000) {
		composite(std::true_type{});
	} else {
		composite(std::false_type{});
	}
}

namespace {
void ApplyManiacSaturation(int& r, int& g, int& b, int saturation) {
	if (saturation < 100) {
		const int luminance = 3 * (r + g + b) / 10;
		r = (r * saturation + luminance * (100 - saturation)) / 100;
		g = (g * saturation + luminance * (100 - saturation)) / 100;
		b = (b * saturation + luminance * (100 - saturation)) / 100;
	} else if (saturation > 100) {
		const int luminance = (b + 3 * (g + r)) / 10;
		r = std::clamp(((3 * r - 2 * luminance) * (saturation - 100) + r * (200 - saturation)) / 100, 0, 255);
		g = std::clamp(((3 * g - 2 * luminance) * (saturation - 100) + g * (200 - saturation)) / 100, 0, 255);
		b = std::clamp(((3 * b - 2 * luminance) * (saturation - 100) + b * (200 - saturation)) / 100, 0, 255);
	}
}

int ApplyManiacToneChannel(int value, int tone) {
	return tone < 100 ? value * tone / 100 : value + (255 - value) * (tone - 100) / 100;
}
}

void Bitmap::PrepareManiacFrame(const Bitmap& source, const Rect& frame, const std::array<int, 4>& tone,
		bool flip_x, bool flip_y, int flash, const std::array<int, 3>& flash_color, bool chromakey) {
	// The complete destination is overwritten. Do not read/convert its previous
	// display pixels through EnableManiacPixels, or allocate again on every frame.
	InvalidateManiacCanonicalPixels();
	maniac_pixels.resize(static_cast<size_t>(frame.width) * frame.height);
	maniac_presentation = false;
	const Bitmap* logical_source = &source;
	int source_x = frame.x, source_y = frame.y;
	while (logical_source->maniac_pixels.empty() && logical_source->pixel_owner) {
		source_x += logical_source->maniac_view_origin.x;
		source_y += logical_source->maniac_view_origin.y;
		logical_source = logical_source->pixel_owner.get();
	}
	const bool straight = !logical_source->maniac_pixels.empty() && !logical_source->maniac_presentation;
	auto* display = static_cast<uint8_t*>(CanonicalWritePixels());
	const bool can_prove_output = !mutable_pixels_escaped && IsManiac8888(format) &&
		frame.width == width() && frame.height == height();
	if (straight && !flip_x && !flip_y && flash <= 0 &&
			tone == std::array<int, 4>{100, 100, 100, 100} && IsManiac8888(format) &&
			logical_source != this && source_x >= 0 && source_y >= 0 &&
			frame.width <= logical_source->width() - source_x && frame.height <= logical_source->height() - source_y) {
		if (can_prove_output && !logical_source->mutable_pixels_escaped &&
				logical_source->maniac_canonical_rows >= source_y + frame.height &&
				IsManiac8888(logical_source->format) && logical_source->pixman_format == pixman_format &&
				logical_source->format.code_alpha() == format.code_alpha()) {
			const auto row_pixels = static_cast<size_t>(frame.width);
			const auto source_width = static_cast<size_t>(logical_source->width());
			const auto source_pitch = static_cast<size_t>(logical_source->pitch());
			const auto display_pitch = static_cast<size_t>(pitch());
			const auto* source_display = static_cast<const uint8_t*>(logical_source->pixels())
				+ static_cast<size_t>(source_y) * source_pitch + static_cast<size_t>(source_x) * 4;
			for (int y = 0; y < frame.height; ++y) {
				std::memcpy(maniac_pixels.data() + static_cast<size_t>(y) * row_pixels,
					logical_source->maniac_pixels.data() + static_cast<size_t>(source_y + y) * source_width + source_x,
					row_pixels * sizeof(Color));
				std::memcpy(display + static_cast<size_t>(y) * display_pitch,
					source_display + static_cast<size_t>(y) * source_pitch, row_pixels * 4);
			}
			maniac_canonical_rows = frame.height;
			++maniac_revision;
			return;
		}
		const auto pack = [&](auto bgra) {
			for (int y = 0; y < frame.height; ++y) {
				const auto* in = logical_source->maniac_pixels.data()
					+ static_cast<size_t>(source_y + y) * logical_source->width() + source_x;
				auto* out = maniac_pixels.data() + static_cast<size_t>(y) * frame.width;
				auto* dst = display + static_cast<size_t>(y) * pitch();
				std::memcpy(out, in, static_cast<size_t>(frame.width) * sizeof(Color));
				for (int x = 0; x < frame.width; ++x) {
					const auto pixel = PackManiacDisplay<decltype(bgra)::value>(in[x]);
					std::memcpy(dst + 4 * x, &pixel, sizeof(pixel));
				}
			}
		};
		if (format.r.mask == 0x00ff0000) pack(std::true_type{});
		else pack(std::false_type{});
		if (can_prove_output) maniac_canonical_rows = frame.height;
		++maniac_revision;
		return;
	}
	std::array<std::array<uint8_t, 256>, 3> channels;
	for (size_t c = 0; c < channels.size(); ++c) {
		for (int value = 0; value < 256; ++value) {
			int result = ApplyManiacToneChannel(value, tone[c]);
			if (flash > 0) result = static_cast<int>((static_cast<int64_t>(256 - flash) * result
				+ static_cast<int64_t>(flash) * flash_color[c]) / 256);
			channels[c][value] = static_cast<uint8_t>(result);
		}
	}
	const int display_pitch = pitch(), bytes = format.bytes;
	const int saturation = tone[3];
	for (int y = 0; y < frame.height; ++y) {
		const int sy = flip_y ? frame.height - y - 1 : y;
		const Color* input = straight ? logical_source->maniac_pixels.data()
			+ static_cast<size_t>(source_y + sy) * logical_source->width() + source_x : nullptr;
		auto* output = maniac_pixels.data() + static_cast<size_t>(y) * frame.width;
		auto* pixel = display + static_cast<size_t>(y) * display_pitch;
		for (int x = 0; x < frame.width; ++x, pixel += bytes) {
			const int sx = flip_x ? frame.width - x - 1 : x;
			Color color = input ? input[sx] : source.GetManiacColorAt(frame.x + sx, frame.y + sy);
			if (color.alpha || !chromakey) {
				int r = color.red, g = color.green, b = color.blue;
				ApplyManiacSaturation(r, g, b, saturation);
				color.red = channels[0][r]; color.green = channels[1][g]; color.blue = channels[2][b];
			}
			output[x] = color;
			MultiplyAlpha(color.red, color.green, color.blue, color.alpha);
			const uint32_t packed = format.rgba_to_uint32_t(color.red, color.green, color.blue, color.alpha);
			StorePixel(pixel, packed, bytes);
		}
	}
	if (can_prove_output) maniac_canonical_rows = frame.height;
	++maniac_revision;
}

void Bitmap::RecordManiacFrame(const Bitmap& source) {
	// Freshly prepared frames have exact premultiplied display pixels. Keep
	// independent history storage and leave everything outside the frame alone.
	if (&source == this || source.width() > width() || source.height() > height() ||
			mutable_pixels_escaped || source.mutable_pixels_escaped ||
			source.maniac_pixels.empty() || source.maniac_presentation ||
			source.maniac_canonical_rows != source.height() ||
			!IsManiac8888(format) || !IsManiac8888(source.format) ||
			source.pixman_format != pixman_format || source.format.code_alpha() != format.code_alpha()) {
		CopyManiacPixels(0, 0, source, source.GetRect());
		return;
	}
	EnableManiacPixels();
	const auto n = static_cast<size_t>(source.width());
	auto* display = static_cast<uint8_t*>(CanonicalWritePixels());
	// A partially overwritten row is only proven if it was already proven.
	if (!maniac_presentation && source.width() == width())
		maniac_canonical_rows = std::max(maniac_canonical_rows, source.height());
	for (int y = 0; y < source.height(); ++y) {
		std::memcpy(maniac_pixels.data() + static_cast<size_t>(y) * width(),
			source.maniac_pixels.data() + static_cast<size_t>(y) * n, n * sizeof(Color));
		std::memcpy(display + static_cast<size_t>(y) * pitch(),
			static_cast<const uint8_t*>(source.pixels()) + static_cast<size_t>(y) * source.pitch(), n * 4);
	}
	++maniac_revision;
}

void Bitmap::ResetManiacPresentation() {
	if (maniac_presentation) {
		InvalidateManiacCanonicalPixels();
		maniac_pixels.clear();
		maniac_presentation = false;
	}
}

void Bitmap::CopyManiacPixels(int x, int y, const Bitmap& source, Rect source_rect,
		bool chromakey, bool presentation) {
	Rect destination(x, y, source_rect.width, source_rect.height);
	if (!Rect::AdjustRectangles(source_rect, destination, source.GetRect())
			|| !Rect::AdjustRectangles(destination, source_rect, GetRect())) return;

	EnableManiacPixels();
	const Bitmap* logical_source = &source;
	int source_x = source_rect.x, source_y = source_rect.y;
	while (logical_source->maniac_pixels.empty() && logical_source->pixel_owner) {
		source_x += logical_source->maniac_view_origin.x;
		source_y += logical_source->maniac_view_origin.y;
		logical_source = logical_source->pixel_owner.get();
	}
	const bool straight = !logical_source->maniac_pixels.empty() && !logical_source->maniac_presentation;
	const int destination_width = width(), source_width = logical_source->width();
	auto* display = static_cast<uint8_t*>(RasterWritePixels());
	const int display_pitch = pitch(), bytes = format.bytes;
	bool written = false;
	if (presentation && logical_source != this && !pixel_owner && !logical_source->pixel_owner
			&& !logical_source->maniac_presentation && source_x >= 0 && source_y >= 0
			&& source_rect.width <= source_width - source_x
			&& source_rect.height <= logical_source->height() - source_y) {
		const int source_layout = straight ? 1 : ManiacOpaqueLayout(logical_source->format);
		const int target_layout = ManiacOpaqueLayout(format);
		if (source_layout && target_layout) {
			const auto* raw = static_cast<const uint8_t*>(logical_source->pixels());
			for (int row = 0; row < source_rect.height; ++row) {
				const int sy = source_y + row;
				const void* in_words = straight ? static_cast<const void*>(logical_source->maniac_pixels.data() +
					size_t(sy) * source_width + source_x) : raw + size_t(sy) * logical_source->pitch() + size_t(source_x) * 4;
				auto* output = maniac_pixels.data() + size_t(destination.y + row) * destination_width + destination.x;
				auto* pixel = display + size_t(destination.y + row) * display_pitch + size_t(destination.x) * 4;
				written |= BlitOpaqueManiacWords<false>(in_words, output, pixel, source_rect.width,
					source_layout, target_layout, chromakey) != 0;
			}
			if (written) {
				maniac_presentation = true;
				++maniac_revision;
			}
			return;
		}
	}
	for (int row = 0; row < source_rect.height; ++row) {
		const auto* input = straight ? logical_source->maniac_pixels.data()
			+ static_cast<size_t>(source_y + row) * source_width + source_x : nullptr;
		auto* output = maniac_pixels.data() + static_cast<size_t>(destination.y + row) * destination_width + destination.x;
		auto* pixel = display + static_cast<size_t>(destination.y + row) * display_pitch + destination.x * bytes;
		for (int column = 0; column < source_rect.width; ++column, pixel += bytes) {
			auto color = input ? input[column] : source.GetManiacColorAt(source_rect.x + column, source_rect.y + row);
			if (chromakey && color.alpha == 0) continue;
			written = true;
			output[column] = color;
			if (presentation) color.alpha = 255;
			else MultiplyAlpha(color.red, color.green, color.blue, color.alpha);
			const uint32_t packed = format.rgba_to_uint32_t(color.red, color.green, color.blue, color.alpha);
			StorePixel(pixel, packed, bytes);
		}
	}
	if (written) {
		if (presentation) maniac_presentation = true;
		++maniac_revision;
	}
}

void Bitmap::HueChangeBlit(int x, int y, Bitmap const& src, Rect const& src_rect_, double hue_) {
	Rect dst_rect(x, y, 0, 0), src_rect = src_rect_;

	if (!Rect::AdjustRectangles(src_rect, dst_rect, src.GetRect()))
		return;
	if (!Rect::AdjustRectangles(dst_rect, src_rect, GetRect()))
		return;

	int hue  = (int) (hue_ / 60.0 * 0x100);
	if (hue < 0)
		hue += ((-hue + 0x5FF) / 0x600) * 0x600;
	else if (hue > 0x600)
		hue -= (hue / 0x600) * 0x600;

	DynamicFormat format(32,8,24,8,16,8,8,8,0,PF::Alpha);
	std::vector<uint32_t> pixels;
	pixels.resize(src_rect.width * src_rect.height);
	Bitmap bmp(reinterpret_cast<void*>(&pixels.front()), src_rect.width, src_rect.height, src_rect.width * 4, format);
	bmp.Blit(0, 0, src, src_rect, Opacity::Opaque());

	for (std::vector<uint32_t>::iterator p = pixels.begin(); p != pixels.end(); ++p) {
		uint32_t pixel = *p;
		uint8_t r = (pixel>>24) & 0xFF;
		uint8_t g = (pixel>>16) & 0xFF;
		uint8_t b = (pixel>> 8) & 0xFF;
		uint8_t a = pixel & 0xFF;
		if (a > 0)
			RGB_adjust_HSL(r, g, b, hue);
		*p = ((uint32_t) r << 24) | ((uint32_t) g << 16) | ((uint32_t) b << 8) | (uint32_t) a;
	}

	Blit(dst_rect.x, dst_rect.y, bmp, bmp.GetRect(), Opacity::Opaque());
}

Point Bitmap::TextDraw(Rect const& rect, int color, std::string_view text, Text::Alignment align) {
	switch (align) {
	case Text::AlignLeft:
		return TextDraw(rect.x, rect.y, color, text);
		break;
	case Text::AlignCenter: {
		auto f = font ? font : Font::Default();
		Rect text_rect = Text::GetSize(*f, text);
		int dx = rect.x + (rect.width - text_rect.width) / 2;
		return TextDraw(dx, rect.y, color, text);
		break;
	}
	case Text::AlignRight: {
		auto f = font ? font : Font::Default();
		Rect text_rect = Text::GetSize(*f, text);
		int dx = rect.x + rect.width - text_rect.width;
		return TextDraw(dx, rect.y, color, text);
		break;
	}
	default: assert(false);
	}

	return {};
}

Point Bitmap::TextDraw(int x, int y, int color, std::string_view text, Text::Alignment align) {
	auto f = font ? font : Font::Default();
	auto system = Cache::SystemOrBlack();
	return Text::Draw(*this, x, y, *f, *system, color, text, align);
}

Point Bitmap::TextDraw(Rect const& rect, Color color, std::string_view text, Text::Alignment align) {
	switch (align) {
	case Text::AlignLeft:
		return TextDraw(rect.x, rect.y, color, text);
		break;
	case Text::AlignCenter: {
		auto f = font ? font : Font::Default();
		Rect text_rect = Text::GetSize(*f, text);
		int dx = rect.x + (rect.width - text_rect.width) / 2;
		return TextDraw(dx, rect.y, color, text);
		break;
	}
	case Text::AlignRight: {
		auto f = font ? font : Font::Default();
		Rect text_rect = Text::GetSize(*f, text);
		int dx = rect.x + rect.width - text_rect.width;
		return TextDraw(dx, rect.y, color, text);
		break;
	}
	default: assert(false);
	}

	return {};
}

Point Bitmap::TextDraw(int x, int y, Color color, std::string_view text) {
	auto f = font ? font : Font::Default();
	return Text::Draw(*this, x, y, *f, color, text);
}

Rect Bitmap::TransformRectangle(const Transform& xform, const Rect& rect) {
	pixman_box16 bounds = {
		static_cast<int16_t>(rect.x),
		static_cast<int16_t>(rect.y),
		static_cast<int16_t>(rect.x + rect.width),
		static_cast<int16_t>(rect.y + rect.height)
	};

	pixman_transform_bounds(&xform.matrix, &bounds);
	return Rect(bounds.x1, bounds.y1, bounds.x2 - bounds.x1, bounds.y2 - bounds.y1);
}

static constexpr std::array<std::pair<int,pixman_format_code_t>, 27> formats_map = {{
		{ DynamicFormat(32,8,24,8,16,8,8,8,0,PF::Alpha).code_alpha(), PIXMAN_r8g8b8a8 },
		{ DynamicFormat(32,8,24,8,16,8,8,8,0,PF::NoAlpha).code_alpha(), PIXMAN_r8g8b8x8 },

		{ DynamicFormat(32,8,16,8,8,8,0,8,24,PF::Alpha).code_alpha(), PIXMAN_a8r8g8b8 },
		{ DynamicFormat(32,8,16,8,8,8,0,0,0,PF::NoAlpha).code_alpha(), PIXMAN_x8r8g8b8 },
		{ DynamicFormat(32,8,0,8,8,8,16,8,24,PF::Alpha).code_alpha(), PIXMAN_a8b8g8r8 },
		{ DynamicFormat(32,8,0,8,8,8,16,0,0,PF::NoAlpha).code_alpha(), PIXMAN_x8b8g8r8 },
		{ DynamicFormat(32,8,8,8,16,8,24,8,0,PF::Alpha).code_alpha(), PIXMAN_b8g8r8a8 },
		{ DynamicFormat(32,8,8,8,16,8,24,0,0,PF::NoAlpha).code_alpha(), PIXMAN_b8g8r8x8 },

		{ DynamicFormat(32,6,12,6,6,6,0,0,0,PF::NoAlpha).code_alpha(), PIXMAN_x14r6g6b6 },
		{ DynamicFormat(32,10,20,10,10,10,0,0,0,PF::NoAlpha).code_alpha(), PIXMAN_x2r10g10b10 },
		{ DynamicFormat(32,10,20,10,10,10,0,2,30,PF::Alpha).code_alpha(), PIXMAN_a2r10g10b10 },
		{ DynamicFormat(32,10,0,10,10,10,20,0,0,PF::NoAlpha).code_alpha(), PIXMAN_x2b10g10r10 },
		{ DynamicFormat(32,10,0,10,10,10,20,2,30,PF::Alpha).code_alpha(), PIXMAN_a2b10g10r10 },

		{ DynamicFormat(24,8,16,8,8,8,0,0,0,PF::NoAlpha).code_alpha(), PIXMAN_r8g8b8 },
		{ DynamicFormat(24,8,0,8,8,8,16,0,0,PF::NoAlpha).code_alpha(), PIXMAN_b8g8r8 },

		{ DynamicFormat(16,5,11,6,5,5,0,0,0,PF::NoAlpha).code_alpha(), PIXMAN_r5g6b5 },
		{ DynamicFormat(16,5,0,6,5,5,11,0,0,PF::NoAlpha).code_alpha(), PIXMAN_b5g6r5 },
		{ DynamicFormat(16,5,10,5,5,5,0,1,15,PF::Alpha).code_alpha(), PIXMAN_a1r5g5b5 },
		{ DynamicFormat(16,5,10,5,5,5,0,0,0,PF::NoAlpha).code_alpha(), PIXMAN_x1r5g5b5 },
		{ DynamicFormat(16,5,0,5,5,5,10,1,15,PF::Alpha).code_alpha(), PIXMAN_a1b5g5r5 },
		{ DynamicFormat(16,5,0,5,5,5,10,0,0,PF::NoAlpha).code_alpha(), PIXMAN_x1b5g5r5 },
		{ DynamicFormat(16,4,8,4,4,4,0,4,12,PF::Alpha).code_alpha(), PIXMAN_a4r4g4b4 },
		{ DynamicFormat(16,4,8,4,4,4,0,0,0,PF::NoAlpha).code_alpha(), PIXMAN_x4r4g4b4 },
		{ DynamicFormat(16,4,0,4,4,4,8,4,12,PF::Alpha).code_alpha(), PIXMAN_a4b4g4r4 },
		{ DynamicFormat(16,4,0,4,4,4,8,0,0,PF::NoAlpha).code_alpha(), PIXMAN_x4b4g4r4 },
		{ DynamicFormat(8,8,0,8,0,8,0,8,0,PF::Alpha).code_alpha(), PIXMAN_g8 },
		{ DynamicFormat(8,8,0,8,0,8,0,0,0,PF::NoAlpha).code_alpha(), PIXMAN_g8 }
}};

pixman_format_code_t Bitmap::find_format(const DynamicFormat& format) {
	auto dcode = format.code_alpha();
	auto iter = std::find_if(formats_map.begin(), formats_map.end(), [dcode](const auto& p) { return p.first == dcode; });
	if (iter == formats_map.end()) {
		// To fix add a pair to initialize_formats that maps the outputted
		// DynamicFormat to a pixman format
		Output::Error("{}\nDynamicFormat({}, {}, {}, {}, {}, {}, {}, {}, {}, {})",
		"Couldn't find Pixman format for",
		format.bits,
		format.r.bits, format.r.shift,
		format.g.bits, format.g.shift,
		format.b.bits, format.b.shift,
		format.a.bits, format.a.shift,
		format.alpha_type == PF::Alpha ? "PF::Alpha" : "PF::NoAlpha");
	}
	return iter->second;
}

DynamicFormat Bitmap::pixel_format;
DynamicFormat Bitmap::opaque_pixel_format;
DynamicFormat Bitmap::image_format;
DynamicFormat Bitmap::opaque_image_format;

void Bitmap::SetFormat(const DynamicFormat& format) {
	pixel_format = format;
	opaque_pixel_format = format;
	opaque_pixel_format.alpha_type = PF::NoAlpha;
	image_format = format_R8G8B8A8_a().format();
	opaque_image_format = format_R8G8B8A8_n().format();
}

DynamicFormat Bitmap::ChooseFormat(const DynamicFormat& format) {
	uint32_t amask;
	amask = (format.a.mask == 0)
		? ((~0U >> (32 - format.bits)) ^ (format.r.mask | format.g.mask | format.b.mask))
		: format.a.mask;
	if (amask != 0)
		return DynamicFormat(format.bits,
							 format.r.mask, format.g.mask, format.b.mask,
							 amask, PF::Alpha);
	switch (format.bits) {
		case 16:
			return (format.r.shift > format.b.shift)
				? DynamicFormat(16,5,10,5,5,5,0,1,15,PF::Alpha)
				: DynamicFormat(16,5,0,5,5,5,10,1,15,PF::Alpha);
		case 24:
			return (format.r.shift > format.b.shift)
				? DynamicFormat(32,8,16,8,8,8,0,8,24,PF::Alpha)
				: DynamicFormat(32,8,0,8,8,8,16,8,24,PF::Alpha);
		default:
			return format_B8G8R8A8_a().format();
	}
}

static void destroy_func(pixman_image_t * /* image */, void *data) {
	free(data);
}

static pixman_indexed_t palette;
static bool palette_initialized = false;

static void initialize_palette() {
	if (palette_initialized)
		return;
	palette.color = false;
	palette.rgba[0] = 0U;
	for (int i = 1; i < PIXMAN_MAX_INDEXED; i++)
		palette.rgba[i] = ~0U;
	palette_initialized = true;
}

void Bitmap::Init(int width, int height, void* data, int pitch, bool destroy) {
	InvalidateManiacCanonicalPixels();
	mutable_pixels_escaped |= data && !destroy;
	if (!pitch)
		pitch = width * format.bytes;

	bitmap.reset(pixman_image_create_bits(pixman_format, width, height, (uint32_t*) data, pitch));

	if (bitmap == NULL) {
		Output::Error("Couldn't create {}x{} image.", width, height);
	}

	if (format.bits == 8) {
		initialize_palette();
		pixman_image_set_indexed(bitmap.get(), &palette);
	}

	if (data != NULL && destroy)
		pixman_image_set_destroy_function(bitmap.get(), destroy_func, data);
}

void Bitmap::ConvertImage(int& width, int& height, void*& pixels, bool transparent) {
	const DynamicFormat& img_format = transparent ? image_format : opaque_image_format;

	// premultiply alpha
	for (int y = 0; y < height; y++) {
		uint8_t* dst = (uint8_t*) pixels + y * width * 4;
		for (int x = 0; x < width; x++) {
			uint8_t &r = *dst++;
			uint8_t &g = *dst++;
			uint8_t &b = *dst++;
			uint8_t &a = *dst++;
			MultiplyAlpha(r, g, b, a);
		}
	}

	Bitmap src(pixels, width, height, 0, img_format);
	// The straight Maniac pixels were captured before premultiplication.
	// Clear only the presentation buffer while decoding this source image.
	std::memset(RasterWritePixels(), 0, this->height() * pitch());
	if (width > max_composite_dimension || height > max_composite_dimension) {
		CopyLargeBitmap(0, 0, src, src.GetRect());
	} else {
		BlitFast(0, 0, src, src.GetRect(), Opacity::Opaque());
	}
	free(pixels);
}

void Bitmap::CopyLargeBitmap(int x, int y, Bitmap const& src, Rect const& src_rect) {
	// GetSubimage exposes our storage to Pixman through a temporary view.
	InvalidateManiacCanonicalPixels();
	Rect source = src_rect;
	Rect dest(x, y, source.width, source.height);
	if (!Rect::AdjustRectangles(source, dest, src.GetRect())
			|| !Rect::AdjustRectangles(dest, source, GetRect())) {
		return;
	}

	// Both views use local coordinates so even the last rows of a long sheet
	// stay within Pixman's signed 16-bit source bounds.
	for (int row = 0; row < source.height; row += max_composite_dimension) {
		for (int col = 0; col < source.width; col += max_composite_dimension) {
			int w = std::min(max_composite_dimension, source.width - col);
			int h = std::min(max_composite_dimension, source.height - row);
			auto src_tile = GetSubimage(src, Rect(source.x + col, source.y + row, w, h));
			auto dst_tile = GetSubimage(*this, Rect(dest.x + col, dest.y + row, w, h));
			pixman_image_composite32(PIXMAN_OP_SRC,
				src_tile.get(), nullptr, dst_tile.get(),
				0, 0, 0, 0, 0, 0, w, h);
		}
	}
}

void* Bitmap::pixels() {
	mutable_pixels_escaped = true;
	return RasterWritePixels();
}

pixman_image_t* Bitmap::RasterWriteImage() {
	InvalidateManiacCanonicalPixels();
	return bitmap.get();
}

void* Bitmap::RasterWritePixels() {
	InvalidateManiacCanonicalPixels();
	return CanonicalWritePixels();
}

void* Bitmap::CanonicalWritePixels() {
	return bitmap ? pixman_image_get_data(bitmap.get()) : nullptr;
}
void const* Bitmap::pixels() const {
	return (void const*) pixman_image_get_data(bitmap.get());
}

int Bitmap::bpp() const {
	return (pixman_image_get_depth(bitmap.get()) + 7) / 8;
}

int Bitmap::width() const {
	return pixman_image_get_width(bitmap.get());
}

int Bitmap::height() const {
	return pixman_image_get_height(bitmap.get());
}

int Bitmap::pitch() const {
	return pixman_image_get_stride(bitmap.get());
}

namespace {
	PixmanImagePtr CreateMask(Opacity const& opacity, Rect const& src_rect, Transform const* pxform = nullptr) {
		if (opacity.IsOpaque()) {
			return nullptr;
		}

		if (!opacity.IsSplit()) {
			pixman_color_t tcolor = {0, 0, 0, static_cast<uint16_t>(opacity.Value() << 8)};
			return PixmanImagePtr{ pixman_image_create_solid_fill(&tcolor) };
		}

		auto mask = PixmanImagePtr{pixman_image_create_bits(PIXMAN_a8, 1, 2, (uint32_t*) NULL, 4)};
		uint32_t* pixels = pixman_image_get_data(mask.get());
		*reinterpret_cast<uint8_t*>(&pixels[0]) = (opacity.top & 0xFF);
		*reinterpret_cast<uint8_t*>(&pixels[1]) = (opacity.bottom & 0xFF);

		Transform xform = Transform::Scale(1.0 / src_rect.width, 1.0 / src_rect.height);
		xform *= Transform::Translation(0, opacity.split);

		if (pxform)
			xform *= *pxform;

		pixman_image_set_transform(mask.get(), &xform.matrix);

		return mask;
	}
} // anonymous namespace

void Bitmap::Blit(int x, int y, Bitmap const& src, Rect const& src_rect, Opacity const& opacity, Bitmap::BlendMode blend_mode) {
	if (opacity.IsTransparent()) {
		return;
	}

	auto mask = CreateMask(opacity, src_rect);

	pixman_image_composite32(src.GetOperator(mask.get(), blend_mode),
							 src.bitmap.get(),
							 mask.get(), RasterWriteImage(),
							 src_rect.x, src_rect.y,
							 0, 0,
							 x, y,
							 src_rect.width, src_rect.height);
}

void Bitmap::BlitFast(int x, int y, Bitmap const & src, Rect const & src_rect, Opacity const & opacity) {
	if (opacity.IsTransparent()) {
		return;
	}

	pixman_image_composite32(PIXMAN_OP_SRC,
		src.bitmap.get(),
		nullptr, RasterWriteImage(),
		src_rect.x, src_rect.y,
		0, 0,
		x, y,
		src_rect.width, src_rect.height);
}

PixmanImagePtr Bitmap::GetSubimage(Bitmap const& src, const Rect& src_rect) {
	// Color depth excludes padding bits (e.g. 24-bit RGB stored in 32 bits).
	uint8_t* pixels = (uint8_t*) src.pixels()
		+ static_cast<size_t>(src_rect.x) * src.format.bytes
		+ static_cast<size_t>(src_rect.y) * src.pitch();
	return PixmanImagePtr{ pixman_image_create_bits(src.pixman_format, src_rect.width, src_rect.height,
									(uint32_t*) pixels, src.pitch()) };
}

void Bitmap::TiledBlit(Rect const& src_rect, Bitmap const& src, Rect const& dst_rect, Opacity const& opacity, Bitmap::BlendMode blend_mode) {
	TiledBlit(0, 0, src_rect, src, dst_rect, opacity, blend_mode);
}

void Bitmap::TiledBlit(int ox, int oy, Rect const& src_rect, Bitmap const& src, Rect const& dst_rect, Opacity const& opacity, Bitmap::BlendMode blend_mode) {
	if (opacity.IsTransparent()) {
		return;
	}

	if (ox >= src_rect.width)	ox %= src_rect.width;
	if (oy >= src_rect.height)	oy %= src_rect.height;
	if (ox < 0) ox += src_rect.width  * ((-ox + src_rect.width  - 1) / src_rect.width);
	if (oy < 0) oy += src_rect.height * ((-oy + src_rect.height - 1) / src_rect.height);

	auto src_bm = GetSubimage(src, src_rect);

	pixman_image_set_repeat(src_bm.get(), PIXMAN_REPEAT_NORMAL);

	auto mask = CreateMask(opacity, src_rect);

	pixman_image_composite32(src.GetOperator(mask.get(), blend_mode),
							 src_bm.get(), mask.get(), RasterWriteImage(),
							 ox, oy,
							 0, 0,
							 dst_rect.x, dst_rect.y,
							 dst_rect.width, dst_rect.height);
}

void Bitmap::StretchBlit(Bitmap const&  src, Rect const& src_rect, Opacity const& opacity, Bitmap::BlendMode blend_mode) {
	StretchBlit(GetRect(), src, src_rect, opacity, blend_mode);
}

void Bitmap::StretchBlit(Rect const& dst_rect, Bitmap const& src, Rect const& src_rect, Opacity const& opacity, Bitmap::BlendMode blend_mode) {
	if (opacity.IsTransparent()) {
		return;
	}

	double zoom_x = (double)src_rect.width  / dst_rect.width;
	double zoom_y = (double)src_rect.height / dst_rect.height;

	Transform xform = Transform::Scale(zoom_x, zoom_y);

	pixman_image_set_transform(src.bitmap.get(), &xform.matrix);

	auto mask = CreateMask(opacity, src_rect, &xform);

	pixman_image_composite32(src.GetOperator(mask.get(), blend_mode),
							 src.bitmap.get(), mask.get(), RasterWriteImage(),
							 src_rect.x / zoom_x, src_rect.y / zoom_y,
							 0, 0,
							 dst_rect.x, dst_rect.y,
							 dst_rect.width, dst_rect.height);

	pixman_image_set_transform(src.bitmap.get(), nullptr);
}

void Bitmap::WaverBlit(int x, int y, double zoom_x, double zoom_y, Bitmap const& src, Rect const& src_rect, int depth, double phase, Opacity const& opacity, Bitmap::BlendMode blend_mode) {
	if (opacity.IsTransparent()) {
		return;
	}

	Transform xform = Transform::Scale(1.0 / zoom_x, 1.0 / zoom_y);

	pixman_image_set_transform(src.bitmap.get(), &xform.matrix);

	auto mask = CreateMask(opacity, src_rect, &xform);

	int height = static_cast<int>(std::floor(src_rect.height * zoom_y));
	int width  = static_cast<int>(std::floor(src_rect.width * zoom_x));
	const auto xoff = src_rect.x * zoom_x;
	const auto yoff = src_rect.y * zoom_y;
	const auto yclip = y < 0 ? -y : 0;
	const auto yend = std::min(height, this->height() - y);
	for (int i = yclip; i < yend; i++) {
		int dy = y + i;
		// RPG_RT starts the effect from the top of the screen even if the image is clipped. The result
		// is that moving images which cross the top of the screen can appear to go too fast or too slow
		// in RPT_RT. The (i - yclip) is RPG_RT compatible behavior. Just (i) would be more correct.
		const double sy = (i - yclip) * (2 * M_PI) / (32.0 * zoom_y);
		const int offset = 2 * zoom_x * depth * std::sin(phase + sy);

		pixman_image_composite32(src.GetOperator(mask.get(), blend_mode),
								 src.bitmap.get(), mask.get(), RasterWriteImage(),
								 xoff, yoff + i,
								 0, i,
								 x + offset, dy,
								 width, 1);
	}

	pixman_image_set_transform(src.bitmap.get(), nullptr);
}

static pixman_color_t PixmanColor(const Color &color) {
	pixman_color_t pcolor;
	pcolor.red = color.red * color.alpha;
	pcolor.green = color.green * color.alpha;
	pcolor.blue = color.blue * color.alpha;
	pcolor.alpha = color.alpha << 8;
	return pcolor;
}

void Bitmap::Fill(const Color &color) {
	pixman_color_t pcolor = PixmanColor(color);

	pixman_box32_t box = { 0, 0, width(), height() };

	pixman_image_fill_boxes(PIXMAN_OP_SRC, RasterWriteImage(), &pcolor, 1, &box);
}

void Bitmap::FillRect(Rect const& dst_rect, const Color &color) {
	pixman_color_t pcolor = PixmanColor(color);

	auto timage = PixmanImagePtr{pixman_image_create_solid_fill(&pcolor)};

	pixman_image_composite32(PIXMAN_OP_OVER,
			timage.get(), nullptr, RasterWriteImage(),
			0, 0,
			0, 0,
			dst_rect.x, dst_rect.y,
			dst_rect.width, dst_rect.height);
}

void Bitmap::Clear() {
	auto* display = RasterWritePixels();
	if (!display) {
		// Happens when height or width of bitmap are 0
		return;
	}

	memset(display, '\0', height() * pitch());
	if (!maniac_pixels.empty()) {
		std::fill(maniac_pixels.begin(), maniac_pixels.end(), Color{});
		++maniac_revision;
	}
}

void Bitmap::ClearRect(Rect const& dst_rect) {
	pixman_color_t pcolor = {};
	pixman_box32_t box = {
		dst_rect.x,
		dst_rect.y,
		dst_rect.x + dst_rect.width,
		dst_rect.y + dst_rect.height
	};

	box.x2 = Utils::Clamp<int32_t>(box.x2, 0, width());
	box.y2 = Utils::Clamp<int32_t>(box.y2, 0, height());

	pixman_image_fill_boxes(PIXMAN_OP_CLEAR, RasterWriteImage(), &pcolor, 1, &box);
	if (!maniac_pixels.empty()) {
		for (int y = std::max(0, box.y1); y < box.y2; ++y)
			for (int x = std::max(0, box.x1); x < box.x2; ++x)
				maniac_pixels[static_cast<size_t>(y) * width() + x] = {};
		++maniac_revision;
	}
}

// Hard light lookup table mapping source color to destination color
// FIXME: Replace this with std::array<std::array<uint8_t,256>,256> when we have C++17
struct HardLightTable {
	uint8_t table[256][256] = {};
};

static constexpr HardLightTable make_hard_light_lookup() {
	HardLightTable hl;
	for (int i = 0; i < 256; ++i) {
		for (int j = 0; j < 256; ++j) {
			int res = 0;
			if (i <= 128)
				res = (2 * i * j) / 255;
			else
				res = 255 - 2 * (255 - i) * (255 - j) / 255;
			hl.table[i][j] = res > 255 ? 255 : res < 0 ? 0 : res;
		}
	}
	return hl;
}

constexpr auto hard_light = make_hard_light_lookup();


// Saturation Tone Inline: Changes a pixel saturation
static inline void saturation_tone(uint32_t &src_pixel, const int saturation, const int rs, const int gs, const int bs, const int as) {
	// Algorithm from OpenPDN (MIT license)
	// Transformation in Y'CbCr color space
	uint8_t r = (src_pixel >> rs) & 0xFF;
	uint8_t g = (src_pixel >> gs) & 0xFF;
	uint8_t b = (src_pixel >> bs) & 0xFF;
	uint8_t a = (src_pixel >> as) & 0xFF;

	// Y' = 0.299 R' + 0.587 G' + 0.114 B'
	uint8_t lum = (7471 * b + 38470 * g + 19595 * r) >> 16;

	// Scale Cb/Cr by scale factor "sat"
	int red = ((lum * 1024 + (r - lum) * saturation) >> 10);
	red = red > 255 ? 255 : red < 0 ? 0 : red;
	int green = ((lum * 1024 + (g - lum) * saturation) >> 10);
	green = green > 255 ? 255 : green < 0 ? 0 : green;
	int blue = ((lum * 1024 + (b - lum) * saturation) >> 10);
	blue = blue > 255 ? 255 : blue < 0 ? 0 : blue;

	src_pixel = ((uint32_t)red << rs) | ((uint32_t)green << gs) | ((uint32_t)blue << bs) | ((uint32_t)a << as);
}

// Color Tone Inline: Changes color of a pixel by hard light table
static inline void color_tone(uint32_t &src_pixel, const Tone& tone, const int rs, const int gs, const int bs, const int as) {
	src_pixel = ((uint32_t)hard_light.table[tone.red][(src_pixel >> rs) & 0xFF] << rs)
		| ((uint32_t)hard_light.table[tone.green][(src_pixel >> gs) & 0xFF] << gs)
		| ((uint32_t)hard_light.table[tone.blue][(src_pixel >> bs) & 0xFF] << bs)
		| ((uint32_t)((src_pixel >> as) & 0xFF) << as);
}

static inline void color_tone_alpha(uint32_t &src_pixel, const Tone& tone, const int rs, const int gs, const int bs, const int as) {
	uint8_t a = (src_pixel >> as) & 0xFF;
	uint8_t r = ((uint32_t)hard_light.table[tone.red][(src_pixel >> rs) & 0xFF]) * a / 255;
	uint8_t g = ((uint32_t)hard_light.table[tone.green][(src_pixel >> gs) & 0xFF]) * a / 255;
	uint8_t b = ((uint32_t)hard_light.table[tone.blue][(src_pixel >> bs) & 0xFF]) * a / 255;
	src_pixel = ((uint32_t)r << rs) | ((uint32_t)g << gs) | ((uint32_t)b << bs) | ((uint32_t)a << as);
}

void Bitmap::ToneBlit(int x, int y, Bitmap const& src, Rect const& src_rect, const Tone &tone, Opacity const& opacity) {
	if (opacity.IsTransparent()) {
		return;
	}

	// Optimisations based on Opacity:
	// Transparent: Nothing to do
	// Opaque: Alpha check can be skipped
	// 1 Bit: Premultiplied Alpha can be skipped
	// 8 Bit: No optimisations possible

	auto src_opacity = src.GetImageOpacity();

	if (src_opacity == ImageOpacity::Transparent) {
		return;
	}

	if (tone == Tone()) {
		if (&src != this) {
			Blit(x, y, src, src_rect, opacity);
		}
		return;
	}

	// Only needed here, other codepaths are sanity checked by pixman
	if (x < 0 || y < 0 || x >= width() || y >= height()) {
		return;
	}

	if (&src != this) {
		pixman_image_composite32(src.GetOperator(),
		src.bitmap.get(), nullptr, RasterWriteImage(),
		src_rect.x, src_rect.y,
		0, 0,
		x, y,
		src_rect.width, src_rect.height);
	}

	if (tone.maniac) {
		const int rows = std::min(src_rect.height, height() - y);
		const int cols = std::min(src_rect.width, width() - x);
		auto* row = static_cast<uint8_t*>(RasterWritePixels()) + y * pitch() + x * format.bytes;
		for (int i = 0; i < rows; ++i, row += pitch()) {
			auto* pixel = row;
			for (int j = 0; j < cols; ++j, pixel += format.bytes) {
				uint32_t packed = 0;
				std::memcpy(&packed, pixel, format.bytes);
				uint8_t red, green, blue, alpha;
				format.uint32_to_rgba(packed, red, green, blue, alpha);
				if (format.alpha_type == PF::NoAlpha) alpha = 255;
				if (!alpha) continue;
				const auto unpremultiply = [alpha](int value) {
					return alpha == 255 ? value : std::min(255, (value * 255 + alpha / 2) / alpha);
				};
				int r = unpremultiply(red), g = unpremultiply(green), b = unpremultiply(blue);
				ApplyManiacSaturation(r, g, b, tone.gray);
				red = ApplyManiacToneChannel(r, tone.red);
				green = ApplyManiacToneChannel(g, tone.green);
				blue = ApplyManiacToneChannel(b, tone.blue);
				MultiplyAlpha(red, green, blue, alpha);
				StorePixel(pixel, format.rgba_to_uint32_t(red, green, blue, alpha), format.bytes);
			}
		}
		return;
	}

	const int as = pixel_format.a.shift;
	const int rs = pixel_format.r.shift;
	const int gs = pixel_format.g.shift;
	const int bs = pixel_format.b.shift;
	int next_row = pitch() / sizeof(uint32_t);
	uint32_t* pixels = (uint32_t*)RasterWritePixels();
	pixels = pixels + (y - 1) * next_row + x;

	const uint16_t limit_height = std::min<uint16_t>(src_rect.height, height());
	const uint16_t limit_width = std::min<uint16_t>(src_rect.width, width());

	const bool apply_sat = tone.gray != 128;
	const bool apply_tone = (tone.red != 128 || tone.green != 128 || tone.blue != 128);

	// If Saturation + Color:
	if (apply_sat && apply_tone) {
		int sat = tone.gray > 128 ? 1024 + (tone.gray - 128) * 16 : tone.gray * 8;

		if (src_opacity == ImageOpacity::Opaque) {
			for (uint16_t i = 0; i < limit_height; ++i) {
				pixels += next_row;
				for (uint16_t j = 0; j < limit_width; ++j) {
					saturation_tone(pixels[j], sat, rs, gs, bs, as);
					color_tone(pixels[j], tone, rs, gs, bs, as);
				}
			}
		} else if (src_opacity == ImageOpacity::Alpha_1Bit) {
			for (uint16_t i = 0; i < limit_height; ++i) {
				pixels += next_row;
				for (uint16_t j = 0; j < limit_width; ++j) {
					uint8_t a = (uint8_t)((pixels[j] >> as) & 0xFF);
					if (a == 0)
						continue;

					saturation_tone(pixels[j], sat, rs, gs, bs, as);
					color_tone(pixels[j], tone, rs, gs, bs, as);
				}
			}
		} else { // 8 Bit Alpha
			for (uint16_t i = 0; i < limit_height; ++i) {
				pixels += next_row;
				for (uint16_t j = 0; j < limit_width; ++j) {
					uint8_t a = (uint8_t)((pixels[j] >> as) & 0xFF);
					if (a == 0) {
						continue;
					}

					saturation_tone(pixels[j], sat, rs, gs, bs, as);
					color_tone_alpha(pixels[j], tone, rs, gs, bs, as);
				}
			}
		}
	}

	// If Only Saturation:
	else if (apply_sat) {
		int sat = tone.gray > 128 ? 1024 + (tone.gray - 128) * 16 : tone.gray * 8;

		if (src_opacity == ImageOpacity::Opaque) {
			for (uint16_t i = 0; i < limit_height; ++i) {
				pixels += next_row;
				for (uint16_t j = 0; j < limit_width; ++j) {
					saturation_tone(pixels[j], sat, rs, gs, bs, as);
				}
			}
		} else { // Any kind of alpha
			for (uint16_t i = 0; i < limit_height; ++i) {
				pixels += next_row;
				for (uint16_t j = 0; j < limit_width; ++j) {
					uint8_t a = (uint8_t)((pixels[j] >> as) & 0xFF);
					if (a == 0)
						continue;

					saturation_tone(pixels[j], sat, rs, gs, bs, as);
				}
			}
		}
	}

	// If Only Color:
	else if (apply_tone) {
		if (src_opacity == ImageOpacity::Opaque) {
			for (uint16_t i = 0; i < limit_height; ++i) {
				pixels += next_row;
				for (uint16_t j = 0; j < limit_width; ++j) {
					color_tone(pixels[j], tone, rs, gs, bs, as);
				}
			}
		} else if (src_opacity == ImageOpacity::Alpha_1Bit) {
			for (uint16_t i = 0; i < limit_height; ++i) {
				pixels += next_row;
				for (uint16_t j = 0; j < limit_width; ++j) {
					uint8_t a = (uint8_t)((pixels[j] >> as) & 0xFF);
					if (a == 0)
						continue;

					color_tone(pixels[j], tone, rs, gs, bs, as);
				}
			}
		} else { // 8 Bit Alpha
			for (uint16_t i = 0; i < limit_height; ++i) {
				pixels += next_row;
				for (uint16_t j = 0; j < limit_width; ++j) {
					uint8_t a = (uint8_t)((pixels[j] >> as) & 0xFF);
					if (a == 0)
						continue;
					else if (a == 255) {
						color_tone(pixels[j], tone, rs, gs, bs, as);
					} else {
						color_tone_alpha(pixels[j], tone, rs, gs, bs, as);
					}
				}
			}
		}
	}
}

void Bitmap::BlendBlit(int x, int y, Bitmap const& src, Rect const& src_rect, const Color& color, Opacity const& opacity) {
	if (opacity.IsTransparent()) {
		return;
	}

	if (color.alpha == 0) {
		if (&src != this)
			Blit(x, y, src, src_rect, opacity);
		return;
	}

	if (&src != this)
		pixman_image_composite32(src.GetOperator(),
								 src.bitmap.get(), nullptr, RasterWriteImage(),
								 src_rect.x, src_rect.y,
								 0, 0,
								 x, y,
								 src_rect.width, src_rect.height);

	pixman_color_t tcolor = PixmanColor(color);
	auto timage = PixmanImagePtr{ pixman_image_create_solid_fill(&tcolor) };

	pixman_image_composite32(PIXMAN_OP_OVER,
							 timage.get(), src.bitmap.get(), RasterWriteImage(),
							 0, 0,
							 src_rect.x, src_rect.y,
							 x, y,
							 src_rect.width, src_rect.height);
}

void Bitmap::FlipBlit(int x, int y, Bitmap const& src, Rect const& src_rect, bool horizontal, bool vertical, Opacity const& opacity, Bitmap::BlendMode blend_mode) {
	if (opacity.IsTransparent()) {
		return;
	}

	bool has_xform = (horizontal || vertical);
	const auto img_w = src.GetWidth();
	const auto img_h = src.GetHeight();

	auto rect = src_rect;
	if (has_xform) {
		Transform xform = Transform::Scale(horizontal ? -1 : 1, vertical ? -1 : 1);
		xform *= Transform::Translation(horizontal ? -img_w : 0, vertical ? -img_h : 0);

		pixman_image_set_transform(src.bitmap.get(), &xform.matrix);
		const auto src_x = horizontal ? img_w - src_rect.x - src_rect.width : src_rect.x;
		const auto src_y = vertical ? img_h - src_rect.y - src_rect.height : src_rect.y;

		rect = Rect{ src_x, src_y, src_rect.width, src_rect.height };
	}

	Blit(x, y, src, rect, opacity, blend_mode);

	if (has_xform) {
		pixman_image_set_transform(src.bitmap.get(), nullptr);
	}
}

void Bitmap::Flip(bool horizontal, bool vertical) {
	if (!horizontal && !vertical) {
		return;
	}
	const auto w = GetWidth();
	const auto h = GetHeight();
	const auto p = pitch();

	auto temp = PixmanImagePtr{ pixman_image_create_bits(pixman_format, w, h, nullptr, p) };

	std::memcpy(pixman_image_get_data(temp.get()),
			pixman_image_get_data(bitmap.get()),
			p * h);

	Transform xform = Transform::Scale(horizontal ? -1 : 1, vertical ? -1 : 1);
	xform *= Transform::Translation(horizontal ? -w : 0, vertical ? -h : 0);

	pixman_image_set_transform(temp.get(), &xform.matrix);

	pixman_image_composite32(PIXMAN_OP_SRC,
							 temp.get(), nullptr, RasterWriteImage(),
							 0, 0, 0, 0, 0, 0, w, h);
}

void Bitmap::MaskedBlit(Rect const& dst_rect, Bitmap const& mask, int mx, int my, Color const& color) {
	pixman_color_t tcolor = {
		static_cast<uint16_t>(color.red << 8),
		static_cast<uint16_t>(color.green << 8),
		static_cast<uint16_t>(color.blue << 8),
		static_cast<uint16_t>(color.alpha << 8)};

	auto source = PixmanImagePtr{ pixman_image_create_solid_fill(&tcolor) };

	pixman_image_composite32(PIXMAN_OP_OVER,
							 source.get(), mask.bitmap.get(), RasterWriteImage(),
							 0, 0,
							 mx, my,
							 dst_rect.x, dst_rect.y,
							 dst_rect.width, dst_rect.height);
}

void Bitmap::MaskedBlit(Rect const& dst_rect, Bitmap const& mask, int mx, int my, Bitmap const& src, int sx, int sy) {
	pixman_image_composite32(PIXMAN_OP_OVER,
							 src.bitmap.get(), mask.bitmap.get(), RasterWriteImage(),
							 sx, sy,
							 mx, my,
							 dst_rect.x, dst_rect.y,
							 dst_rect.width, dst_rect.height);
}

void Bitmap::Blit2x(Rect const& dst_rect, Bitmap const& src, Rect const& src_rect) {
	Transform xform = Transform::Scale(0.5, 0.5);

	pixman_image_set_transform(src.bitmap.get(), &xform.matrix);

	pixman_image_composite32(PIXMAN_OP_SRC,
							 src.bitmap.get(), nullptr, RasterWriteImage(),
							 src_rect.x, src_rect.y,
							 0, 0,
							 dst_rect.x, dst_rect.y,
							 dst_rect.width, dst_rect.height);

	pixman_image_set_transform(src.bitmap.get(), nullptr);
}

void Bitmap::EffectsBlit(int x, int y, int ox, int oy,
						 Bitmap const& src, Rect const& src_rect,
						 Opacity const& opacity,
						 double zoom_x, double zoom_y, double angle,
						 int waver_depth, double waver_phase, Bitmap::BlendMode blend_mode) {
	if (opacity.IsTransparent()) {
		return;
	}

	bool rotate = angle != 0.0;
	bool scale = zoom_x != 1.0 || zoom_y != 1.0;
	bool waver = waver_depth != 0;

	if (waver) {
		WaverBlit(x - ox * zoom_x, y - oy * zoom_y, zoom_x, zoom_y, src, src_rect,
				  waver_depth, waver_phase, opacity, blend_mode);
	}
	else if (rotate) {
		RotateZoomOpacityBlit(x, y, ox, oy, src, src_rect, angle, zoom_x, zoom_y, opacity, blend_mode);
	}
	else if (scale) {
		ZoomOpacityBlit(x, y, ox, oy, src, src_rect, zoom_x, zoom_y, opacity, blend_mode);
	}
	else {
		Blit(x - ox, y - oy, src, src_rect, opacity, blend_mode);
	}
}

void Bitmap::RotateZoomOpacityBlit(int x, int y, int ox, int oy,
		Bitmap const& src, Rect const& src_rect,
		double angle, double zoom_x, double zoom_y, Opacity const& opacity, Bitmap::BlendMode blend_mode)
{
	if (opacity.IsTransparent()) {
		return;
	}

	auto* src_img = src.bitmap.get();

	Transform fwd = Transform::Translation(x, y);
	fwd *= Transform::Rotation(angle);
	if (zoom_x != 1.0 || zoom_y != 1.0) {
		fwd *= Transform::Scale(zoom_x, zoom_y);
	}
	fwd *= Transform::Translation(-ox, -oy);

	Rect dst_rect = TransformRectangle(fwd, Rect{0, 0, src_rect.width, src_rect.height});
	dst_rect.Adjust(GetRect());
	if (dst_rect.IsEmpty())
		return;

	auto inv = fwd.Inverse();

	PixmanImagePtr temp;
	if (src_rect != src.GetRect()) {
		temp = GetSubimage(src, src_rect);
		src_img = temp.get();
	}

	pixman_image_set_transform(src_img, &inv.matrix);

	auto mask = CreateMask(opacity, src_rect, &inv);

	// OP_SRC draws a black rectangle around the rotated image making this operator unusable here
	blend_mode = (blend_mode == BlendMode::Default ? BlendMode::Normal : blend_mode);
	pixman_image_composite32(GetOperator(mask.get(), blend_mode),
							 src_img, mask.get(), RasterWriteImage(),
							 dst_rect.x, dst_rect.y,
							 dst_rect.x, dst_rect.y,
							 dst_rect.x, dst_rect.y,
							 dst_rect.width, dst_rect.height);

	pixman_image_set_transform(src_img, nullptr);
}

void Bitmap::ZoomOpacityBlit(int x, int y, int ox, int oy,
							 Bitmap const& src, Rect const& src_rect,
							 double zoom_x, double zoom_y,
							 Opacity const& opacity, Bitmap::BlendMode blend_mode)
{
	if (opacity.IsTransparent()) {
		return;
	}

	Rect dst_rect(
		x - static_cast<int>(std::floor(ox * zoom_x)),
		y - static_cast<int>(std::floor(oy * zoom_y)),
		static_cast<int>(std::floor(src_rect.width * zoom_x)),
		static_cast<int>(std::floor(src_rect.height * zoom_y)));
	StretchBlit(dst_rect, src, src_rect, opacity, blend_mode);
}

pixman_op_t Bitmap::GetOperator(pixman_image_t* mask, Bitmap::BlendMode blend_mode) const {
	if (blend_mode != BlendMode::Default) {
		switch (blend_mode) {
			case BlendMode::Normal:
				return PIXMAN_OP_OVER;
			case BlendMode::NormalWithoutAlpha:
				return PIXMAN_OP_SRC;
			case BlendMode::XOR:
				return PIXMAN_OP_XOR;
			case BlendMode::Additive:
				return PIXMAN_OP_ADD;
			case BlendMode::Multiply:
				return PIXMAN_OP_MULTIPLY;
			case BlendMode::Overlay:
				return PIXMAN_OP_OVERLAY;
			case BlendMode::Saturate:
				return PIXMAN_OP_SATURATE;
			case BlendMode::Darken:
				return PIXMAN_OP_DARKEN;
			case BlendMode::Lighten:
				return PIXMAN_OP_LIGHTEN;
			case BlendMode::ColorDodge:
				return PIXMAN_OP_COLOR_DODGE;
			case BlendMode::ColorBurn:
				return PIXMAN_OP_COLOR_BURN;
			case BlendMode::Difference:
				return PIXMAN_OP_DIFFERENCE;
			case BlendMode::Exclusion:
				return PIXMAN_OP_EXCLUSION;
			case BlendMode::SoftLight:
				return PIXMAN_OP_SOFT_LIGHT;
			case BlendMode::HardLight:
				return PIXMAN_OP_HARD_LIGHT;
			default:
				return PIXMAN_OP_CLEAR;
		}
	}

	if (!mask && (!GetTransparent() || GetImageOpacity() == ImageOpacity::Opaque)) {
		return PIXMAN_OP_SRC;
	}

	return PIXMAN_OP_OVER;
}

void Bitmap::EdgeMirrorBlit(int x, int y, Bitmap const& src, Rect const& src_rect, bool mirror_x, bool mirror_y, Opacity const& opacity) {
	if (opacity.IsTransparent())
		return;

	auto mask = CreateMask(opacity, src_rect);

	const auto dst_rect = GetRect();

	auto draw = [&](int x, int y) {
		pixman_image_composite32(src.GetOperator(mask.get()),
				src.bitmap.get(),
				mask.get(), RasterWriteImage(),
				src_rect.x, src_rect.y,
				0, 0,
				x, y,
				src_rect.width, src_rect.height);
	};

	draw(x, y);

	const bool clone_x = (mirror_x && x + src_rect.width > dst_rect.width);
	const bool clone_y = (mirror_y && y + src_rect.height > dst_rect.height);

	if (clone_x) {
		draw(x - dst_rect.width, y);
	}

	if (clone_y) {
		draw(x, y - dst_rect.height);
	}

	if (clone_x && clone_y) {
		draw(x - dst_rect.width, y - dst_rect.height);
	}
}

