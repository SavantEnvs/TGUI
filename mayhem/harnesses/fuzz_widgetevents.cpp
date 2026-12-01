// Widget behavior under a stream of user operations: a fixed set of interactive widgets
// (Tabs, EditBox, TextArea, ListBox, ListView, TreeView, MenuBar, ComboBox, ChildWindow, Slider)
// receives fuzzed mouse/keyboard/text/scroll events through the container's own event processing,
// plus Tabs add/insert/remove/select/changeText with fuzzed (also out-of-range) indices.
#include "stub_backend.hpp"
#include <fuzzer/FuzzedDataProvider.h>

extern "C" int LLVMFuzzerInitialize(int*, char***) { fuzzstub::install(); return 0; }

extern "C" int LLVMFuzzerTestOneInput(const std::uint8_t* data, std::size_t size)
{
    FuzzedDataProvider fdp(data, size);
    fuzzstub::StubGui gui;
    auto root = tgui::Group::create({800, 600});
    gui.add(root);

    auto tabs = tgui::Tabs::create();
    tabs->setPosition(0, 0);
    tabs->add("One"); tabs->add("Two"); tabs->add("Three");
    root->add(tabs, "Tabs");

    auto edit = tgui::EditBox::create();
    edit->setPosition(0, 40); edit->setSize(200, 24); edit->setText("hello");
    root->add(edit);

    auto area = tgui::TextArea::create();
    area->setPosition(0, 80); area->setSize(200, 100); area->setText("line1\nline2 words here\nline3");
    root->add(area);

    auto list = tgui::ListBox::create();
    list->setPosition(220, 0); list->setSize(150, 100);
    list->addItem("a"); list->addItem("b"); list->addItem("c");
    root->add(list);

    auto view = tgui::ListView::create();
    view->setPosition(220, 120); view->setSize(200, 100);
    view->addColumn("c1"); view->addColumn("c2");
    view->addItem({"x", "y"}); view->addItem({"z", "w"});
    root->add(view);

    auto tree = tgui::TreeView::create();
    tree->setPosition(440, 0); tree->setSize(150, 150);
    tree->addItem({"r", "c1"}); tree->addItem({"r", "c2", "d"});
    root->add(tree);

    auto menu = tgui::MenuBar::create();
    menu->setPosition(0, 200); menu->setSize(300, 22);
    menu->addMenu("File"); menu->addMenuItem("Open"); menu->addMenuItem({"File", "Recent", "a.txt"});
    root->add(menu);

    auto combo = tgui::ComboBox::create();
    combo->setPosition(0, 240); combo->setSize(120, 22);
    combo->addItem("one"); combo->addItem("two");
    root->add(combo);

    auto slider = tgui::Slider::create();
    slider->setPosition(0, 280); slider->setSize(200, 16);
    root->add(slider);

    auto win = tgui::ChildWindow::create("win");
    win->setPosition(440, 300); win->setSize(200, 150);
    root->add(win);

    try
    {
        while (fdp.remaining_bytes() > 0)
        {
            const tgui::Vector2f pos{static_cast<float>(fdp.ConsumeIntegralInRange<int>(-20, 820)),
                                     static_cast<float>(fdp.ConsumeIntegralInRange<int>(-20, 620))};
            switch (fdp.ConsumeIntegralInRange<int>(0, 14))
            {
            case 0: root->processMousePressEvent(tgui::Event::MouseButton::Left, pos); break;
            case 1: root->processMouseReleaseEvent(tgui::Event::MouseButton::Left, pos); break;
            case 2: root->processMouseMoveEvent(pos); break;
            case 3: root->processMousePressEvent(tgui::Event::MouseButton::Right, pos); break;
            case 4: root->processScrollEvent(fdp.ConsumeFloatingPointInRange<float>(-10, 10), pos, fdp.ConsumeBool()); break;
            case 5:
            {
                tgui::Event::KeyEvent ev;
                ev.code = static_cast<tgui::Event::KeyboardKey>(fdp.ConsumeIntegralInRange<int>(-1, 100));
                ev.alt = fdp.ConsumeBool(); ev.control = fdp.ConsumeBool();
                ev.shift = fdp.ConsumeBool(); ev.system = fdp.ConsumeBool();
                root->processKeyPressEvent(ev);
                break;
            }
            case 6: root->processTextEnteredEvent(fdp.ConsumeIntegralInRange<char32_t>(0, 0x10FFFF)); break;
            case 7: tabs->add(tgui::String(fdp.ConsumeRandomLengthString(16)), fdp.ConsumeBool()); break;
            case 8: tabs->insert(fdp.ConsumeIntegral<std::size_t>(), tgui::String(fdp.ConsumeRandomLengthString(16)), fdp.ConsumeBool()); break;
            case 9: tabs->remove(fdp.ConsumeIntegral<std::size_t>()); break;
            case 10: tabs->select(fdp.ConsumeIntegral<std::size_t>()); break;
            case 11: tabs->changeText(fdp.ConsumeIntegral<std::size_t>(), tgui::String(fdp.ConsumeRandomLengthString(16))); break;
            case 12: tabs->remove(tgui::String(fdp.ConsumeRandomLengthString(8))); break;
            case 13:
            {
                auto w = root->getWidgets();
                if (!w.empty())
                    w[fdp.ConsumeIntegralInRange<std::size_t>(0, w.size() - 1)]->setSize(
                        static_cast<float>(fdp.ConsumeIntegralInRange<int>(0, 500)), static_cast<float>(fdp.ConsumeIntegralInRange<int>(0, 500)));
                break;
            }
            case 14: root->updateTime(tgui::Duration(std::chrono::milliseconds(fdp.ConsumeIntegralInRange<int>(0, 1000)))); break;
            }
        }
    }
    catch (const tgui::Exception&)
    {
    }
    root->removeAllWidgets();
    gui.removeAllWidgets();
    return 0;
}
