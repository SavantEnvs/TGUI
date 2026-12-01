// Minimal headless TGUI backend for fuzzing (no window, no GPU, no FreeType).
// TGUI widgets need a Backend for text/font/texture objects; this one provides deterministic
// fixed-metric glyphs and textures that only keep their size. All parsing/layout/widget logic
// that the harnesses reach is TGUI's own code.
#pragma once
#include <TGUI/TGUI.hpp>
#include <TGUI/Backend/Window/Backend.hpp>
#include <TGUI/Backend/Renderer/BackendRenderer.hpp>
#include <TGUI/Backend/Renderer/BackendTexture.hpp>
#include <TGUI/Backend/Font/BackendFont.hpp>
#include <TGUI/Backend/Font/BackendFontFactory.hpp>
#include <TGUI/Loading/ImageLoader.hpp>
#include <TGUI/SvgImage.hpp>
#include <TGUI/Backend/Window/BackendGui.hpp>
#include <cstdlib>

namespace fuzzstub
{
    struct StubFont : tgui::BackendFont
    {
        bool loadFromMemory(std::unique_ptr<std::uint8_t[]>, std::size_t) override { return true; }
        bool hasGlyph(char32_t) const override { return true; }
        tgui::FontGlyph getGlyph(char32_t cp, unsigned int cs, bool bold, float) override
        {
            tgui::FontGlyph g;
            g.advance = (cp == U' ') ? cs * 0.3f : cs * (bold ? 0.6f : 0.5f);
            g.bounds = {0, -static_cast<float>(cs) * 0.8f, cs * 0.5f, cs * 0.8f};
            g.textureRect = {0, 0, cs / 2, cs};
            return g;
        }
        float getKerning(char32_t, char32_t, unsigned int, bool) override { return 0; }
        float getLineSpacing(unsigned int cs) override { return cs * 1.2f; }
        float getFontHeight(unsigned int cs) override { return cs * 1.0f; }
        float getAscent(unsigned int cs) override { return cs * 0.8f; }
        float getDescent(unsigned int cs) override { return cs * 0.2f; }
        float getUnderlinePosition(unsigned int cs) override { return cs * 0.1f; }
        float getUnderlineThickness(unsigned int) override { return 1; }
        std::shared_ptr<tgui::BackendTexture> getTexture(unsigned int, unsigned int& version) override { version = 0; return nullptr; }
        tgui::Vector2u getTextureSize(unsigned int) override { return {1, 1}; }
    };

    struct StubFontFactory : tgui::BackendFontFactory
    {
        std::shared_ptr<tgui::BackendFont> createFont() override { return std::make_shared<StubFont>(); }
    };

    struct StubRenderer : tgui::BackendRenderer
    {
        std::shared_ptr<tgui::BackendTexture> createTexture() override { return std::make_shared<tgui::BackendTexture>(); }
        unsigned int getMaximumTextureSize() override { return 4096; }
    };

    struct StubBackend : tgui::Backend
    {
        void setMouseCursorStyle(tgui::Cursor::Type, const std::uint8_t*, tgui::Vector2u, tgui::Vector2u) override {}
        void resetMouseCursorStyle(tgui::Cursor::Type) override {}
        void setMouseCursor(tgui::BackendGui*, tgui::Cursor::Type) override {}
        tgui::Font createDefaultFont() override { return tgui::Font(std::make_shared<StubFont>(), "stub"); }
    };

    // A GUI with no window: widgets query their parent gui for keyboard modifiers, focus, text input.
    struct StubGui : tgui::BackendGui
    {
        void mainLoop(tgui::Color) override {}
    };

    // TGUI requires the backend to outlive every font/theme; its own contract is setBackend(nullptr)
    // before main returns (that also drops the global font, theme and timers). The backend lives in a
    // static that is destroyed before TGUI's other statics, so do it from an atexit hook.
    inline void uninstall()
    {
        tgui::DefaultThemeLoader::flushCache();
        tgui::setBackend(nullptr);
    }

    // Installs the stub backend once per process (called from LLVMFuzzerInitialize).
    inline void install()
    {
        auto b = std::make_shared<StubBackend>();
        b->setRenderer(std::make_shared<StubRenderer>());
        b->setFontBackend(std::make_shared<StubFontFactory>());
        tgui::setBackend(b);
        std::atexit(uninstall);
    }

    inline tgui::String toString(const std::uint8_t* data, std::size_t size)
    {
        return tgui::String(std::string(reinterpret_cast<const char*>(data), size));
    }
}
