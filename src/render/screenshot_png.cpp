#include "screenshot_png.h"
#include <png.h>
#include <exception>

namespace {

void WritePngBytes(png_structp png, png_bytep data, png_size_t size) {
    auto& output = *static_cast<std::string*>(png_get_io_ptr(png));
    try {
        output.append(reinterpret_cast<const char*>(data), size);
        return;
    } catch (const std::exception&) {
    }
    png_error(png, "Cannot allocate screenshot buffer");
}

}

bool EncodeSaveScreenshot(const std::vector<std::uint8_t>& rgb, int width, int height,
                          int divisor, std::string& output) {
    output.clear();
    if (divisor <= 0 || width < divisor || height < divisor ||
        static_cast<std::size_t>(width) > rgb.size() / height / 3)
        return false;

    const int scaledWidth = width / divisor;
    const int scaledHeight = height / divisor;
    const auto count = static_cast<std::uint64_t>(divisor) * divisor;
    std::vector<std::uint8_t> row(static_cast<std::size_t>(scaledWidth) * 3);
    png_structp png = png_create_write_struct(PNG_LIBPNG_VER_STRING, nullptr, nullptr, nullptr);
    if (!png) return false;
    png_infop info = png_create_info_struct(png);
    if (!info || setjmp(png_jmpbuf(png))) {
        png_destroy_write_struct(&png, &info);
        output.clear();
        return false;
    }
    png_set_write_fn(png, &output, WritePngBytes, nullptr);
    png_set_IHDR(png, info, scaledWidth, scaledHeight, 8, PNG_COLOR_TYPE_RGB,
                 PNG_INTERLACE_NONE, PNG_COMPRESSION_TYPE_BASE, PNG_FILTER_TYPE_BASE);
    // Retail emits a suggested palette alongside direct RGB pixels.
    png_color palette[256]{};
    png_set_PLTE(png, info, palette, 256);
    png_set_filter(png, PNG_FILTER_TYPE_BASE, PNG_FILTER_NONE);
    png_write_info(png, info);
    for (int y = 0; y < scaledHeight; ++y) {
        for (int x = 0; x < scaledWidth; ++x) {
            std::uint64_t sums[3]{};
            // The PS3 walks forward from the last source row of each block,
            // then writes the block rows in reverse order. Its back buffer
            // stores two horizontal samples per resolved pixel.
            const int blockY = (scaledHeight - 1 - y) * divisor;
            for (int dy = 0; dy < divisor && dy <= blockY; ++dy) {
                const auto sourceY = static_cast<std::size_t>(blockY - dy);
                const auto* block = rgb.data() + (sourceY * width + x * divisor) * 3;
                for (int dx = 0; dx < divisor; ++dx) {
                    const auto* pixel = block + static_cast<std::size_t>(dx / 2) * 3;
                    sums[0] += pixel[0];
                    sums[1] += pixel[1];
                    sums[2] += pixel[2];
                }
            }
            for (int component = 0; component < 3; ++component)
                row[static_cast<std::size_t>(x) * 3 + component] =
                    static_cast<std::uint8_t>(sums[component] / count);
        }
        png_write_row(png, row.data());
    }
    png_write_end(png, info);
    png_destroy_write_struct(&png, &info);
    return true;
}
