// Offline, explicitly selected colour textures only. Not an AI texture model.
// Build with runtime/png.cpp; output retains the content-key filename.
#include "../../runtime/png.h"
#include <algorithm>
#include <cmath>
#include <fstream>
#include <iostream>
#include <iterator>

int main(int argc, char** argv)
{
    if (argc != 3)
    {
        std::cerr << "Usage: enhance-texture <selected-colour-key.png> <new-output-directory>\n"
                     "Never select normal/specular maps, HUD, fonts or masks. Original is not overwritten.\n";
        return 1;
    }
    const std::filesystem::path input = argv[1], directory = argv[2];
    const auto key = input.stem().string();
    if (key.size() != 16 || key.find_first_not_of("0123456789abcdefABCDEF") != std::string::npos)
    { std::cerr << "Input must have a sixteen-hex-digit content-key name\n"; return 1; }
    std::ifstream file(input, std::ios::binary);
    if (!file) return 1;
    std::vector<uint8_t> encoded{std::istreambuf_iterator<char>(file), {}};
    std::vector<uint8_t> pixels;
    uint32_t width = 0, height = 0;
    const char* error = "";
    if (!png::Read(encoded, pixels, width, height, error)) { std::cerr << error << '\n'; return 1; }
    // A selected small colour texture only. Limit RGBA output to 4 MiB before
    // generated mips. Large textures need a curated replacement, not inflation.
    if (width < 16 || height < 16 || width > 512 || height > 512)
    { std::cerr << "Select colour textures between 16 and 512 pixels per side\n"; return 1; }
    const uint32_t outWidth = width * 2, outHeight = height * 2;
    std::vector<uint8_t> output(size_t(outWidth) * outHeight * 4);
    const auto sample = [&](int x, int y, unsigned channel) {
        x = std::clamp(x, 0, int(width) - 1); y = std::clamp(y, 0, int(height) - 1);
        return float(pixels[(size_t(y) * width + x) * 4 + channel]);
    };
    for (uint32_t y = 0; y < outHeight; ++y)
        for (uint32_t x = 0; x < outWidth; ++x)
        {
            const float sx = (x + 0.5f) * 0.5f - 0.5f, sy = (y + 0.5f) * 0.5f - 0.5f;
            const int ix = int(std::floor(sx)), iy = int(std::floor(sy));
            const float fx = sx - ix, fy = sy - iy;
            for (unsigned c = 0; c < 4; ++c)
            {
                const float a = sample(ix, iy, c), b = sample(ix + 1, iy, c);
                const float d = sample(ix, iy + 1, c), e = sample(ix + 1, iy + 1, c);
                float value = (a + (b - a) * fx) * (1 - fy) + (d + (e - d) * fx) * fy;
                if (c < 3)
                {
                    const int nx = int(std::floor(sx + 0.5f)), ny = int(std::floor(sy + 0.5f));
                    const float center = sample(nx, ny, c);
                    const float blur = (sample(nx - 1, ny, c) + sample(nx + 1, ny, c) +
                                        sample(nx, ny - 1, c) + sample(nx, ny + 1, c)) * 0.25f;
                    // Bounded detail recovery only; no invented high-res detail.
                    value += std::clamp((center - blur) * 0.15f, -8.0f, 8.0f);
                }
                output[(size_t(y) * outWidth + x) * 4 + c] = uint8_t(std::clamp(std::round(value), 0.0f, 255.0f));
            }
        }
    std::error_code ec;
    std::filesystem::create_directories(directory, ec);
    const auto destination = directory / input.filename();
    if (ec || std::filesystem::exists(destination))
    { std::cerr << "Output exists or directory unavailable; nothing overwritten\n"; return 1; }
    if (!png::Write(destination, output.data(), outWidth, outHeight)) return 1;
    std::cout << destination << ": " << outWidth << 'x' << outHeight << "; validate visually before installing\n";
}
