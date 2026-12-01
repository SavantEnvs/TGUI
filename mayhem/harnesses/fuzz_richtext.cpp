// Text layout from untrusted strings: RichTextLabel markup parser (<b>, <i>, <color=..>, <size=..>,
// <img=..> ...), Label word wrap, TextArea line splitting/selection, all via tgui::String UTF-8
// decoding. First two bytes pick the wrapping width.
#include "stub_backend.hpp"

extern "C" int LLVMFuzzerInitialize(int*, char***) { fuzzstub::install(); return 0; }

extern "C" int LLVMFuzzerTestOneInput(const std::uint8_t* data, std::size_t size)
{
    if (size < 2)
        return -1;
    const float width = 10.0f + static_cast<float>((data[0] << 8 | data[1]) % 800);
    const tgui::String text = fuzzstub::toString(data + 2, size - 2);
    try
    {
        auto rich = tgui::RichTextLabel::create();
        rich->setSize(width, 300);
        rich->setText(text);
        (void)rich->getText();

        auto label = tgui::Label::create();
        label->setMaximumTextWidth(width);
        label->setText(text);
        (void)label->getSize();

        auto area = tgui::TextArea::create();
        area->setSize(width, 200);
        area->setText(text);
        area->setSelectedText(1, text.length() / 2);
        (void)area->getSelectedText();
        area->addText(text);
        (void)area->getLinesCount();
    }
    catch (const tgui::Exception&)
    {
    }
    tgui::DefaultThemeLoader::flushCache();
    return 0;
}
