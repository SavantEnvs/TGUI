// String deserializers used by form/theme loading: Deserializer::deserialize for every
// ObjectConverter type (Bool, Font, Color, String escapes, Number, Outline, Texture, TextStyle,
// RendererData), plus the Layout / Layout2d expression parser bound to sibling widgets.
#include "stub_backend.hpp"

extern "C" int LLVMFuzzerInitialize(int*, char***) { fuzzstub::install(); return 0; }

extern "C" int LLVMFuzzerTestOneInput(const std::uint8_t* data, std::size_t size)
{
    if (size < 1)
        return -1;
    const std::uint8_t selector = data[0];
    const tgui::String str = fuzzstub::toString(data + 1, size - 1);

    if (selector < 0x80)
    {
        // ObjectConverter::Type: 1..9 (None is not deserializable)
        const auto type = static_cast<tgui::ObjectConverter::Type>(1 + (selector % 9));
        try
        {
            tgui::ObjectConverter obj = tgui::Deserializer::deserialize(type, str);
            (void)obj.getType();
        }
        catch (const tgui::Exception&)
        {
        }
    }
    else
    {
        // Layout strings resolve names of siblings in the parent ("b.right", "&.width", ...).
        auto parent = tgui::Group::create({400, 300});
        auto a = tgui::Button::create("a");
        auto b = tgui::Button::create("b");
        parent->add(a, "a");
        parent->add(b, "b");
        try
        {
            if (selector & 1)
                b->setPosition(tgui::Layout2d(str));
            else
                b->setSize(tgui::Layout2d(str));
            a->setWidth(tgui::Layout(str));
            parent->setSize({800, 600});
            (void)b->getPosition();
            (void)a->getSize();
        }
        catch (const tgui::Exception&)
        {
        }
        parent->removeAllWidgets();
    }
    return 0;
}
