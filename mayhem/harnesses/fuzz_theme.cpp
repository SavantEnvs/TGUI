// Theme files: Theme::load -> DefaultThemeLoader (DataIO::parse, global section, inheritance and
// reference resolution) -> Theme::getRenderer -> Deserializer for each property, then applying the
// renderer to a widget. The loader's readFile is redirected to the fuzz input instead of disk.
#include "stub_backend.hpp"
#include <sstream>

static std::string g_input;

struct MemoryThemeLoader : tgui::DefaultThemeLoader
{
    std::unique_ptr<tgui::DataIO::Node> readFile(const tgui::String&) const override
    {
        std::stringstream ss(g_input);
        return tgui::DataIO::parse(ss);
    }
};

extern "C" int LLVMFuzzerInitialize(int*, char***)
{
    fuzzstub::install();
    tgui::Theme::setThemeLoader(std::make_shared<MemoryThemeLoader>());
    return 0;
}

static const char* const kWidgets[] = {"Button", "EditBox", "ListBox", "ChildWindow", "Tabs", "TextArea",
                                       "Scrollbar", "Slider", "ComboBox", "MenuBar", "Label", "CheckBox"};

extern "C" int LLVMFuzzerTestOneInput(const std::uint8_t* data, std::size_t size)
{
    g_input.assign(reinterpret_cast<const char*>(data), size);
    tgui::DefaultThemeLoader::flushCache();
    try
    {
        tgui::Theme theme("fuzz-theme.txt");
        for (const char* name : kWidgets)
        {
            auto renderer = theme.getRendererNoThrow(name);
            if (!renderer)
                continue;
            auto construct = tgui::WidgetFactory::getConstructFunction(name);
            auto w = construct ? construct() : nullptr;
            if (w)
            {
                try { w->setRenderer(renderer); } catch (const tgui::Exception&) {}
            }
        }
    }
    catch (const tgui::Exception&)
    {
    }
    tgui::DefaultThemeLoader::flushCache();
    return 0;
}
