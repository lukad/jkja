// compare-images: compares pictures by their colour difference in CIELAB
// (docs/decisions/0028-screenshot-harness.md).
//
//   compare-images [--max-delta-e <x>] [--max-share <percent>] <a> <b>
//   compare-images --self-test <work directory>
//
// <a> and <b> are two TGA files, or two directories, in which case every .tga file of
// either is compared with the file of the same name in the other. Each pixel is
// converted from sRGB to CIELAB, and ΔE is the distance of the two colours there (CIE
// 1976). For each pair the largest ΔE, the mean ΔE and the share of pixels with a ΔE
// above 2.3, about one just-noticeable difference, are printed. A pair fails when its
// largest ΔE exceeds --max-delta-e or its share exceeds --max-share; both are 0 unless
// given, which demands identical colours. Pictures of different sizes, and a file that
// is missing from one side, fail.
//
// Read are uncompressed true-colour TGA files of 24 or 32 bits, as the engine's
// screenshot_tga writes them; alpha is ignored.
//
// --self-test writes pictures of its own into the work directory and checks that they
// compare as they must.
//
// Exit status: 0 if every pair is within the limits, 1 if one is not, 2 on a usage or
// input error.

#include <algorithm>
#include <array>
#include <cctype>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <optional>
#include <set>
#include <string>
#include <string_view>
#include <vector>

namespace {

namespace fs = std::filesystem;

// The ΔE above which two colours are counted as visibly different.
constexpr double noticeableDeltaE = 2.3;

struct Image {
	int width = 0;
	int height = 0;
	// Red, green and blue of each pixel, the top row first.
	std::vector<std::uint8_t> rgb;
};

struct Difference {
	double largest = 0.0;
	double mean = 0.0;
	double sharePercent = 0.0;
};

struct Limits {
	double largest = 0.0;
	double sharePercent = 0.0;
};

std::optional<Image> ReadTga(const fs::path &path, std::string &error) {
	std::ifstream file(path, std::ios::binary);
	if (!file) {
		error = "cannot be read";
		return std::nullopt;
	}
	const std::vector<std::uint8_t> data{std::istreambuf_iterator<char>(file),
	                                     std::istreambuf_iterator<char>()};
	if (data.size() < 18) {
		error = "is too short for a TGA file";
		return std::nullopt;
	}

	const int idLength = data[0];
	const int colourMapType = data[1];
	const int imageType = data[2];
	const int width = data[12] | (data[13] << 8);
	const int height = data[14] | (data[15] << 8);
	const int bits = data[16];
	const int descriptor = data[17];
	if (colourMapType != 0 || imageType != 2 || (bits != 24 && bits != 32)) {
		error = "is not an uncompressed true-colour TGA file of 24 or 32 bits";
		return std::nullopt;
	}

	const std::size_t bytesPerPixel = static_cast<std::size_t>(bits / 8);
	const std::size_t pixels = static_cast<std::size_t>(width) * static_cast<std::size_t>(height);
	const std::size_t start = 18 + static_cast<std::size_t>(idLength);
	if (data.size() < start + pixels * bytesPerPixel) {
		error = "ends before its last pixel";
		return std::nullopt;
	}

	Image image;
	image.width = width;
	image.height = height;
	image.rgb.resize(pixels * 3);
	const bool topFirst = (descriptor & 0x20) != 0;
	const bool rightFirst = (descriptor & 0x10) != 0;
	for (int y = 0; y < height; ++y) {
		const int row = topFirst ? y : height - 1 - y;
		for (int x = 0; x < width; ++x) {
			const int column = rightFirst ? width - 1 - x : x;
			const std::size_t from =
			    start + (static_cast<std::size_t>(y) * static_cast<std::size_t>(width) +
				         static_cast<std::size_t>(x)) *
			                bytesPerPixel;
			const std::size_t to =
			    (static_cast<std::size_t>(row) * static_cast<std::size_t>(width) +
				 static_cast<std::size_t>(column)) *
			    3;
			image.rgb[to] = data[from + 2];
			image.rgb[to + 1] = data[from + 1];
			image.rgb[to + 2] = data[from];
		}
	}
	return image;
}

// Writes a 24-bit TGA file, bottom row first, as the engine does.
bool WriteTga(const fs::path &path, const Image &image) {
	std::array<std::uint8_t, 18> header{};
	header[2] = 2;
	header[12] = static_cast<std::uint8_t>(image.width & 255);
	header[13] = static_cast<std::uint8_t>(image.width >> 8);
	header[14] = static_cast<std::uint8_t>(image.height & 255);
	header[15] = static_cast<std::uint8_t>(image.height >> 8);
	header[16] = 24;

	std::vector<std::uint8_t> data(header.begin(), header.end());
	for (int y = image.height - 1; y >= 0; --y) {
		for (int x = 0; x < image.width; ++x) {
			const std::size_t at =
			    (static_cast<std::size_t>(y) * static_cast<std::size_t>(image.width) +
				 static_cast<std::size_t>(x)) *
			    3;
			data.push_back(image.rgb[at + 2]);
			data.push_back(image.rgb[at + 1]);
			data.push_back(image.rgb[at]);
		}
	}

	std::ofstream file(path, std::ios::binary);
	file.write(reinterpret_cast<const char *>(data.data()),
	           static_cast<std::streamsize>(data.size()));
	return static_cast<bool>(file);
}

struct Lab {
	double l;
	double a;
	double b;
};

// The CIELAB colour of an sRGB colour, for the D65 white point.
Lab ToLab(std::uint8_t red, std::uint8_t green, std::uint8_t blue) {
	const auto linear = [](std::uint8_t value) {
		const double c = value / 255.0;
		return c <= 0.04045 ? c / 12.92 : std::pow((c + 0.055) / 1.055, 2.4);
	};
	const double r = linear(red);
	const double g = linear(green);
	const double b = linear(blue);

	const double x = (0.4124564 * r + 0.3575761 * g + 0.1804375 * b) / 0.95047;
	const double y = 0.2126729 * r + 0.7151522 * g + 0.0721750 * b;
	const double z = (0.0193339 * r + 0.1191920 * g + 0.9503041 * b) / 1.08883;

	const auto f = [](double t) {
		constexpr double delta = 6.0 / 29.0;
		return t > delta * delta * delta ? std::cbrt(t) : t / (3.0 * delta * delta) + 4.0 / 29.0;
	};
	const double fx = f(x);
	const double fy = f(y);
	const double fz = f(z);
	return {116.0 * fy - 16.0, 500.0 * (fx - fy), 200.0 * (fy - fz)};
}

Difference Compare(const Image &a, const Image &b) {
	Difference difference;
	const std::size_t pixels = a.rgb.size() / 3;
	if (pixels == 0) {
		return difference;
	}
	double sum = 0.0;
	std::size_t noticeable = 0;
	for (std::size_t i = 0; i < pixels; ++i) {
		const std::uint8_t *p = &a.rgb[i * 3];
		const std::uint8_t *q = &b.rgb[i * 3];
		if (p[0] == q[0] && p[1] == q[1] && p[2] == q[2]) {
			continue;
		}
		const Lab u = ToLab(p[0], p[1], p[2]);
		const Lab v = ToLab(q[0], q[1], q[2]);
		const double deltaE = std::sqrt((u.l - v.l) * (u.l - v.l) + (u.a - v.a) * (u.a - v.a) +
		                                (u.b - v.b) * (u.b - v.b));
		difference.largest = std::max(difference.largest, deltaE);
		sum += deltaE;
		if (deltaE > noticeableDeltaE) {
			++noticeable;
		}
	}
	difference.mean = sum / static_cast<double>(pixels);
	difference.sharePercent = 100.0 * static_cast<double>(noticeable) / static_cast<double>(pixels);
	return difference;
}

enum class Outcome { within, beyond, error };

Outcome ComparePair(const fs::path &a, const fs::path &b, const Limits &limits, std::ostream &out) {
	std::string error;
	const std::optional<Image> first = ReadTga(a, error);
	if (!first) {
		out << a.string() << ": " << error << "\n";
		return Outcome::error;
	}
	const std::optional<Image> second = ReadTga(b, error);
	if (!second) {
		out << b.string() << ": " << error << "\n";
		return Outcome::error;
	}
	if (first->width != second->width || first->height != second->height) {
		out << a.string() << ": " << first->width << " by " << first->height << ", " << b.string()
		    << ": " << second->width << " by " << second->height << ": sizes differ\n";
		return Outcome::beyond;
	}

	const Difference difference = Compare(*first, *second);
	const bool within =
	    difference.largest <= limits.largest && difference.sharePercent <= limits.sharePercent;
	out << a.filename().string() << ": largest ΔE " << difference.largest << ", mean "
	    << difference.mean << ", " << difference.sharePercent << "% above " << noticeableDeltaE
	    << (within ? "" : "  -- beyond the limits") << "\n";
	return within ? Outcome::within : Outcome::beyond;
}

std::set<std::string> TgaFiles(const fs::path &directory) {
	std::set<std::string> names;
	for (const fs::directory_entry &entry : fs::directory_iterator(directory)) {
		std::string extension = entry.path().extension().string();
		std::transform(extension.begin(), extension.end(), extension.begin(),
		               [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
		if (entry.is_regular_file() && extension == ".tga") {
			names.insert(entry.path().filename().string());
		}
	}
	return names;
}

int Run(const fs::path &a, const fs::path &b, const Limits &limits, std::ostream &out) {
	Outcome worst = Outcome::within;
	const auto note = [&worst](Outcome outcome) {
		if (outcome == Outcome::error || (outcome == Outcome::beyond && worst == Outcome::within)) {
			worst = outcome;
		}
	};

	std::error_code ignored;
	if (fs::is_directory(a, ignored) && fs::is_directory(b, ignored)) {
		const std::set<std::string> first = TgaFiles(a);
		const std::set<std::string> second = TgaFiles(b);
		std::set<std::string> all = first;
		all.insert(second.begin(), second.end());
		if (all.empty()) {
			out << "no .tga files in " << a.string() << " or " << b.string() << "\n";
			return 2;
		}
		for (const std::string &name : all) {
			if (!first.contains(name) || !second.contains(name)) {
				out << name << ": missing from " << (first.contains(name) ? b : a).string() << "\n";
				note(Outcome::beyond);
				continue;
			}
			note(ComparePair(a / name, b / name, limits, out));
		}
	} else {
		note(ComparePair(a, b, limits, out));
	}

	switch (worst) {
	case Outcome::within:
		return 0;
	case Outcome::beyond:
		return 1;
	case Outcome::error:
		break;
	}
	return 2;
}

Image Gradient(int width, int height) {
	Image image;
	image.width = width;
	image.height = height;
	image.rgb.resize(static_cast<std::size_t>(width) * static_cast<std::size_t>(height) * 3);
	for (int y = 0; y < height; ++y) {
		for (int x = 0; x < width; ++x) {
			const std::size_t at = (static_cast<std::size_t>(y) * static_cast<std::size_t>(width) +
			                        static_cast<std::size_t>(x)) *
			                       3;
			image.rgb[at] = static_cast<std::uint8_t>(x * 255 / std::max(width - 1, 1));
			image.rgb[at + 1] = static_cast<std::uint8_t>(y * 255 / std::max(height - 1, 1));
			image.rgb[at + 2] = 128;
		}
	}
	return image;
}

int SelfTest(const fs::path &directory) {
	std::error_code error;
	fs::remove_all(directory, error);
	fs::create_directories(directory / "a");
	fs::create_directories(directory / "b");

	const Image original = Gradient(64, 48);

	// White against black is about ΔE 100.
	Image changed = original;
	changed.rgb[0] = changed.rgb[1] = changed.rgb[2] = 255;
	Image black = original;
	black.rgb[0] = black.rgb[1] = black.rgb[2] = 0;

	if (!WriteTga(directory / "a" / "same.tga", original) ||
	    !WriteTga(directory / "b" / "same.tga", original) ||
	    !WriteTga(directory / "a" / "pixel.tga", black) ||
	    !WriteTga(directory / "b" / "pixel.tga", changed) ||
	    !WriteTga(directory / "small.tga", Gradient(32, 48))) {
		std::cerr << "self-test: cannot write the pictures in " << directory.string() << "\n";
		return 2;
	}

	int failures = 0;
	const auto expect = [&failures](bool condition, std::string_view what) {
		if (!condition) {
			std::cerr << "self-test failed: " << what << "\n";
			++failures;
		}
	};

	std::string message;
	const std::optional<Image> read = ReadTga(directory / "a" / "same.tga", message);
	expect(read && read->width == 64 && read->height == 48 && read->rgb == original.rgb,
	       "a picture reads back as written");

	const Difference none = Compare(original, original);
	expect(none.largest == 0.0 && none.mean == 0.0 && none.sharePercent == 0.0,
	       "a picture does not differ from itself");

	const Difference one = Compare(black, changed);
	expect(std::abs(one.largest - 100.0) < 1e-3, "white against black is about ΔE 100");
	expect(std::abs(one.sharePercent - 100.0 / (64.0 * 48.0)) < 1e-9,
	       "one pixel in 3072 is that share");

	std::ostream quiet(nullptr);
	expect(Run(directory / "a" / "same.tga", directory / "b" / "same.tga", {}, quiet) == 0,
	       "equal files pass with limits of zero");
	expect(Run(directory / "a" / "pixel.tga", directory / "b" / "pixel.tga", {}, quiet) == 1,
	       "one changed pixel fails with limits of zero");
	expect(Run(directory / "a" / "pixel.tga", directory / "b" / "pixel.tga", {100.1, 0.1}, quiet) ==
	           0,
	       "one changed pixel passes within its limits");
	expect(Run(directory / "a" / "same.tga", directory / "small.tga", {100.0, 100.0}, quiet) == 1,
	       "different sizes fail whatever the limits");
	expect(Run(directory / "a", directory / "b", {100.1, 0.1}, quiet) == 0,
	       "directories pass when every pair does");
	fs::remove(directory / "b" / "same.tga");
	expect(Run(directory / "a", directory / "b", {100.0, 100.0}, quiet) == 1,
	       "a file missing from one directory fails");
	expect(Run(directory / "a" / "same.tga", directory / "missing.tga", {}, quiet) == 2,
	       "a file that cannot be read is an error");

	if (failures == 0) {
		std::cout << "self-test passed\n";
		return 0;
	}
	return 1;
}

int Usage() {
	std::cerr << "usage: compare-images [--max-delta-e <x>] [--max-share <percent>] <a> <b>\n"
	             "       compare-images --self-test <work directory>\n";
	return 2;
}

std::optional<double> Number(const char *text) {
	char *end = nullptr;
	const double value = std::strtod(text, &end);
	if (end == text || *end != '\0' || !(value >= 0.0)) {
		return std::nullopt;
	}
	return value;
}

} // namespace

int main(int argc, char **argv) {
	if (argc == 3 && std::string_view(argv[1]) == "--self-test") {
		return SelfTest(argv[2]);
	}

	Limits limits;
	std::vector<fs::path> paths;
	for (int i = 1; i < argc; ++i) {
		const std::string_view argument(argv[i]);
		if ((argument == "--max-delta-e" || argument == "--max-share") && i + 1 < argc) {
			const std::optional<double> value = Number(argv[++i]);
			if (!value) {
				return Usage();
			}
			(argument == "--max-delta-e" ? limits.largest : limits.sharePercent) = *value;
		} else if (argument.starts_with("--")) {
			return Usage();
		} else {
			paths.emplace_back(argv[i]);
		}
	}
	if (paths.size() != 2) {
		return Usage();
	}
	return Run(paths[0], paths[1], limits, std::cout);
}
