// Image decoding: ImageLoader::loadFromMemory (bundled stb_image: PNG/JPEG/BMP/GIF/TGA/PSD/...)
// and Texture::loadFromMemory, plus SVG parsing/rasterizing (bundled nanosvg) via tgui::SvgImage
// when the input starts with '<'.
#include "stub_backend.hpp"
#include <cstdio>
#include <cstdlib>
#include <unistd.h>

extern "C" int LLVMFuzzerInitialize(int*, char***) { fuzzstub::install(); return 0; }

extern "C" int LLVMFuzzerTestOneInput(const std::uint8_t* data, std::size_t size)
{
    if (size == 0)
        return -1;
    if (data[0] == '<')
    {
        // SvgImage only takes a filename; stage the input in a private scratch file.
        const char* tmp = getenv("TMPDIR");
        std::string path = std::string(tmp && *tmp ? tmp : "/tmp") + "/tgui-fuzz-XXXXXX";
        int fd = mkstemp(&path[0]);
        if (fd < 0)
            return 0;
        if (write(fd, data, size) != static_cast<ssize_t>(size)) { close(fd); unlink(path.c_str()); return 0; }
        close(fd);
        {
            tgui::SvgImage svg(path);
            if (svg.isSet())
            {
                tgui::BackendTexture texture;
                svg.rasterize(texture, {64, 64});
            }
        }
        unlink(path.c_str());
        return 0;
    }

    tgui::Vector2u imageSize;
    auto pixels = tgui::ImageLoader::loadFromMemory(data, size, imageSize);
    (void)pixels;
    try
    {
        tgui::Texture texture;
        texture.loadFromMemory(data, size);
        (void)texture.getImageSize();
    }
    catch (const tgui::Exception&)
    {
    }
    return 0;
}
