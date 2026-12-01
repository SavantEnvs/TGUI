// Widget form files: Container::loadWidgetsFromStream (DataIO parser, WidgetFactory, every widget's
// load(), Deserializer, Layout binding strings) then saveWidgetsToStream (Serializer) and a
// re-layout. This is what gui-builder / loadWidgetsFromFile do with a form file.
#include "stub_backend.hpp"
#include <sstream>

extern "C" int LLVMFuzzerInitialize(int*, char***) { fuzzstub::install(); return 0; }

extern "C" int LLVMFuzzerTestOneInput(const std::uint8_t* data, std::size_t size)
{
    std::stringstream in(std::string(reinterpret_cast<const char*>(data), size));
    auto group = tgui::Group::create({400, 300});
    try
    {
        group->loadWidgetsFromStream(in);
        group->setSize({640, 480});
        std::stringstream out;
        group->saveWidgetsToStream(out);
    }
    catch (const tgui::Exception&)
    {
    }
    group->removeAllWidgets();
    // Loading textures by filename fills the global TextureManager / theme caches; reset so each
    // input's result depends only on that input.
    tgui::DefaultThemeLoader::flushCache();
    return 0;
}
