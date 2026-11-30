// make-icon: makes each platform's icon from the project's SVG
// (docs/decisions/0026-project-icon.md).
//
//   make-icon <icon.svg> <output directory>
//
// The SVG is drawn on a 1024-pixel square. Written into the output directory:
//
//   jasp.ico           16, 24, 32, 48, 64 and 256 pixels, each stored as PNG (Windows)
//   jasp.icns          16, 32, 64, 128, 256, 512 and 1024 pixels, as PNG (macOS)
//   png/<n>.png        16, 22, 24, 32, 48, 64, 128, 256 and 512 pixels (Linux icon theme)
//   jasp_icon.cpp      the 256-pixel image as RGBA bytes, for the window
//
// Exit status: 0 on success, 1 if the SVG cannot be read or a file cannot be written,
// 2 on a usage error.

#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <map>
#include <sstream>
#include <string>
#include <vector>

// The libraries' implementations are in icon_libraries.cpp.
#include "../external/nanosvg/nanosvg.h"
#include "../external/nanosvg/nanosvgrast.h"
#include "../external/stb/stb_image_write.h"

namespace {

using bytes = std::vector<unsigned char>;

constexpr int canvas = 1024;
constexpr int window_icon_size = 256;

struct rasteriser {
	NSVGimage *image = nullptr;
	NSVGrasterizer *rast = nullptr;
	~rasteriser() {
		if (rast)
			nsvgDeleteRasterizer(rast);
		if (image)
			nsvgDelete(image);
	}
};

// RGBA, not premultiplied, rows from the top.
bytes rasterise(rasteriser &r, int size) {
	bytes pixels(static_cast<std::size_t>(size) * static_cast<std::size_t>(size) * 4);
	const float scale = static_cast<float>(size) / static_cast<float>(canvas);
	nsvgRasterize(r.rast, r.image, 0.0f, 0.0f, scale, pixels.data(), size, size, size * 4);
	return pixels;
}

void append_to(void *context, void *data, int size) {
	bytes &out = *static_cast<bytes *>(context);
	const auto *begin = static_cast<const unsigned char *>(data);
	out.insert(out.end(), begin, begin + size);
}

bytes encode_png(const bytes &pixels, int size) {
	bytes png;
	stbi_write_png_to_func(append_to, &png, size, size, 4, pixels.data(), size * 4);
	return png;
}

void put_le16(bytes &out, unsigned value) {
	out.push_back(static_cast<unsigned char>(value & 0xff));
	out.push_back(static_cast<unsigned char>((value >> 8) & 0xff));
}

void put_le32(bytes &out, std::uint32_t value) {
	for (int shift = 0; shift < 32; shift += 8)
		out.push_back(static_cast<unsigned char>((value >> shift) & 0xff));
}

void put_be32(bytes &out, std::uint32_t value) {
	for (int shift = 24; shift >= 0; shift -= 8)
		out.push_back(static_cast<unsigned char>((value >> shift) & 0xff));
}

// An icon directory whose images are PNG files, which Windows reads since Vista.
bytes make_ico(const std::map<int, bytes> &pngs) {
	bytes out;
	put_le16(out, 0); // reserved
	put_le16(out, 1); // type: icon
	put_le16(out, static_cast<unsigned>(pngs.size()));
	std::uint32_t offset = 6 + 16 * static_cast<std::uint32_t>(pngs.size());
	for (const auto &[size, png] : pngs) {
		out.push_back(static_cast<unsigned char>(size >= 256 ? 0 : size)); // 0 means 256
		out.push_back(static_cast<unsigned char>(size >= 256 ? 0 : size));
		out.push_back(0); // colours in the palette: none
		out.push_back(0); // reserved
		put_le16(out, 1);  // colour planes
		put_le16(out, 32); // bits per pixel
		put_le32(out, static_cast<std::uint32_t>(png.size()));
		put_le32(out, offset);
		offset += static_cast<std::uint32_t>(png.size());
	}
	for (const auto &[size, png] : pngs)
		out.insert(out.end(), png.begin(), png.end());
	return out;
}

// An Apple icon file whose images are PNG files, which macOS reads since 10.7.
bytes make_icns(const std::map<int, bytes> &pngs) {
	static const std::map<int, const char *> types = {
	    {16, "icp4"},  {32, "icp5"},  {64, "icp6"},   {128, "ic07"},
	    {256, "ic08"}, {512, "ic09"}, {1024, "ic10"},
	};
	bytes body;
	for (const auto &[size, type] : types) {
		const bytes &png = pngs.at(size);
		body.insert(body.end(), type, type + 4);
		put_be32(body, static_cast<std::uint32_t>(png.size() + 8));
		body.insert(body.end(), png.begin(), png.end());
	}
	bytes out = {'i', 'c', 'n', 's'};
	put_be32(out, static_cast<std::uint32_t>(body.size() + 8));
	out.insert(out.end(), body.begin(), body.end());
	return out;
}

std::string make_window_icon_source(const bytes &pixels) {
	std::ostringstream out;
	out << "// Made by tools/make-icon from packaging/jasp.svg; not to be edited.\n\n"
	    << "extern const int sysIconSize = " << window_icon_size << ";\n"
	    << "extern const unsigned char sysIconPixels[] = {";
	for (std::size_t i = 0; i < pixels.size(); ++i) {
		out << (i % 16 == 0 ? "\n\t" : " ") << static_cast<unsigned>(pixels[i]) << ',';
	}
	out << "\n};\n";
	return out.str();
}

bool write_file(const std::filesystem::path &path, const void *data, std::size_t size) {
	std::ofstream file(path, std::ios::binary | std::ios::trunc);
	file.write(static_cast<const char *>(data), static_cast<std::streamsize>(size));
	if (!file) {
		std::cerr << "make-icon: cannot write " << path.string() << '\n';
		return false;
	}
	return true;
}

bool write_file(const std::filesystem::path &path, const bytes &data) {
	return write_file(path, data.data(), data.size());
}

} // namespace

int main(int argc, char **argv) {
	if (argc != 3) {
		std::cerr << "usage: make-icon <icon.svg> <output directory>\n";
		return 2;
	}
	const std::filesystem::path svg = argv[1];
	const std::filesystem::path out = argv[2];

	std::ifstream file(svg, std::ios::binary);
	std::string text((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
	if (!file && !file.eof()) {
		std::cerr << "make-icon: cannot read " << svg.string() << '\n';
		return 1;
	}

	rasteriser r;
	r.image = nsvgParse(text.data(), "px", 96.0f);
	if (!r.image || r.image->width != static_cast<float>(canvas) ||
	    r.image->height != static_cast<float>(canvas)) {
		std::cerr << "make-icon: " << svg.string() << " is not an SVG of " << canvas << " by "
		          << canvas << " pixels\n";
		return 1;
	}
	r.rast = nsvgCreateRasterizer();

	std::error_code error;
	std::filesystem::create_directories(out / "png", error);
	if (error) {
		std::cerr << "make-icon: cannot create " << (out / "png").string() << '\n';
		return 1;
	}

	std::map<int, bytes> pixels;
	std::map<int, bytes> pngs;
	for (const int size : {16, 22, 24, 32, 48, 64, 128, 256, 512, 1024}) {
		pixels[size] = rasterise(r, size);
		pngs[size] = encode_png(pixels[size], size);
		if (pngs[size].empty()) {
			std::cerr << "make-icon: cannot encode the image of " << size << " pixels\n";
			return 1;
		}
	}

	std::map<int, bytes> ico_images;
	for (const int size : {16, 24, 32, 48, 64, 256})
		ico_images[size] = pngs[size];

	bool written = write_file(out / "jasp.ico", make_ico(ico_images)) &&
	               write_file(out / "jasp.icns", make_icns(pngs));
	for (const int size : {16, 22, 24, 32, 48, 64, 128, 256, 512}) {
		written = written && write_file(out / "png" / (std::to_string(size) + ".png"), pngs[size]);
	}
	const std::string source = make_window_icon_source(pixels[window_icon_size]);
	written = written && write_file(out / "jasp_icon.cpp", source.data(), source.size());
	return written ? 0 : 1;
}
