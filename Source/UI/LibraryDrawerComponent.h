#pragma once

#include "../DSP/PedalID.h"

#include <array>
#include <functional>
#include <juce_gui_basics/juce_gui_basics.h>
#include <vector>

namespace BossBD2Sim::UI
{

class LibraryDrawerComponent final : public juce::Component
{
public:
    LibraryDrawerComponent()
    {
        setInterceptsMouseClicks(true, true);

        closeBtn.setButtonText("X");
        closeBtn.setColour(juce::TextButton::buttonColourId, juce::Colour(0xff282e38));
        closeBtn.setColour(juce::TextButton::textColourOffId, juce::Colour(0xffd0d8e4));
        closeBtn.setWantsKeyboardFocus(false);
        closeBtn.setMouseCursor(juce::MouseCursor::PointingHandCursor);
        closeBtn.onClick = [this]
        {
            if (onCloseRequested)
                onCloseRequested();
        };
        addAndMakeVisible(closeBtn);

        viewport.setViewedComponent(&content, false);
        viewport.setScrollBarsShown(true, false);
        addAndMakeVisible(viewport);

        buildCards();
    }

    void refreshSlotStatus(const std::array<BossBD2Sim::PedalID, BossBD2Sim::kNumModularSlots>& slots,
                           int targetSlotIndex)
    {
        targetSlot = targetSlotIndex;

        for (auto* card : cards)
        {
            int foundSlot = -1;
            for (int s = 0; s < BossBD2Sim::kNumModularSlots; ++s)
            {
                if (slots[static_cast<std::size_t>(s)] == card->meta.id)
                {
                    foundSlot = s;
                    break;
                }
            }
            card->setMountedSlot(foundSlot);
        }

        repaint(0, 0, getWidth(), 54);
    }

    void paint(juce::Graphics& g) override
    {
        const auto bounds = getLocalBounds().toFloat();

        // Soft left edge drop shadow inside drawer component isn't needed if parent paints scrim,
        // so draw crisp dark brushed panel with metallic left hairline.
        g.setColour(juce::Colour(0xf7171a20));
        g.fillRect(bounds);

        g.setColour(juce::Colour(0xff232831));
        g.fillRect(0, 0, getWidth(), 52);

        g.setColour(juce::Colour(0xff3b4452));
        g.drawVerticalLine(0, 0.0f, static_cast<float>(getHeight()));
        g.drawHorizontalLine(52, 0.0f, static_cast<float>(getWidth()));

        g.setColour(juce::Colour(0xffeaf0f8));
        g.setFont(juce::Font(juce::FontOptions(12.5f).withStyle("Bold")));
        g.drawText("BIBLIOTECA DE PEDAIS", 14, 8, getWidth() - 52, 18, juce::Justification::centredLeft, false);

        g.setColour(targetSlot >= 0 ? juce::Colour(0xff7ec4ff) : juce::Colour(0xff8e98a6));
        g.setFont(juce::Font(juce::FontOptions(10.5f).withStyle("Bold")));
        const juce::String sub = (targetSlot >= 0)
                                     ? ("Escolha o pedal para o slot " + juce::String(targetSlot + 1) + " (ou arraste)")
                                     : juce::String::fromUTF8 ("Passe o mouse para detalhes • clique ou arraste para montar");
        g.drawFittedText(sub, 14, 27, getWidth() - 52, 16, juce::Justification::centredLeft, 1, 0.75f);
    }

    void resized() override
    {
        closeBtn.setBounds(getWidth() - 34, 12, 24, 24);
        viewport.setBounds(1, 53, getWidth() - 2, std::max(1, getHeight() - 54));

        const int contentW = std::max(200, viewport.getMaximumVisibleWidth());
        layoutContent(contentW);
    }

    std::function<void(BossBD2Sim::PedalID)> onPedalClicked;
    std::function<void()> onCloseRequested;
    std::function<const juce::Image&(BossBD2Sim::PedalID)> getPedalImage;
    std::function<void(BossBD2Sim::PedalID, int)> onPedalHoverChanged;

private:
    class PedalCardComponent final : public juce::Component
    {
    public:
        PedalCardComponent(const BossBD2Sim::PedalMetadata& m,
                           std::function<void(BossBD2Sim::PedalID)> clickCb,
                           std::function<void(BossBD2Sim::PedalID, PedalCardComponent*)> hoverCb,
                           std::function<const juce::Image&(BossBD2Sim::PedalID)>& imgLookup)
            : meta(m),
              onClicked(std::move(clickCb)),
              onHovered(std::move(hoverCb)),
              getImg(imgLookup)
        {
            setMouseCursor(juce::MouseCursor::DraggingHandCursor);
        }

        void setMountedSlot(int slotIdx)
        {
            if (mountedSlot != slotIdx)
            {
                mountedSlot = slotIdx;
                repaint();
            }
        }

        void mouseEnter(const juce::MouseEvent&) override
        {
            hovered = true;
            if (onHovered)
                onHovered(meta.id, this);
            repaint();
        }

        void mouseExit(const juce::MouseEvent&) override
        {
            hovered = false;
            if (onHovered)
                onHovered(BossBD2Sim::PedalID::Empty, this);
            repaint();
        }

        void mouseDown(const juce::MouseEvent&) override
        {
            dragStarted = false;
        }

        void mouseDrag(const juce::MouseEvent& e) override
        {
            if (!dragStarted && e.getDistanceFromDragStart() > 5)
            {
                if (auto* dnd = juce::DragAndDropContainer::findParentDragContainerFor(this))
                {
                    dragStarted = true;
                    const juce::String desc = "lib:" + juce::String(static_cast<int>(meta.id));
                    dnd->startDragging(desc, this);
                }
            }
        }

        void mouseUp(const juce::MouseEvent& e) override
        {
            if (!dragStarted && getLocalBounds().contains(e.getPosition()))
            {
                if (onClicked)
                    onClicked(meta.id);
            }
            dragStarted = false;
        }

        void paint(juce::Graphics& g) override
        {
            const auto r = getLocalBounds().toFloat().reduced(1.0f);
            g.setColour(hovered ? juce::Colour(0xff272e3a) : juce::Colour(0xff1e232b));
            g.fillRoundedRectangle(r, 6.0f);

            g.setColour(hovered ? juce::Colour(0xff526074) : juce::Colour(0xff303744));
            g.drawRoundedRectangle(r, 6.0f, 1.0f);

            // Characteristic pedal color stripe on left edge + mini pedal thumbnail
            const juce::Colour accent(meta.accentArgb);
            g.setColour(accent);
            g.fillRoundedRectangle(r.getX() + 2.0f, r.getY() + 4.0f, 4.0f, r.getHeight() - 8.0f, 2.0f);

            int textX = 14;
            const auto thumbBox = juce::Rectangle<float>(12.0f, 5.0f, kThumbW, r.getHeight() - 8.0f);
            if (const auto& thumb = getThumbnail(g, thumbBox); thumb.isValid())
            {
                // Whole pedal, pre-shrunk in steps so it stays sharp instead of jagged.
                g.setColour(juce::Colours::white);
                g.setImageResamplingQuality(juce::Graphics::highResamplingQuality);
                g.drawImage(thumb, thumbBox, juce::RectanglePlacement::centred);
                textX = juce::roundToInt(thumbBox.getRight()) + 10;
            }

            // Short name
            g.setColour(juce::Colour(0xfff0f4fa));
            g.setFont(juce::Font(juce::FontOptions(12.5f).withStyle("Bold")));
            g.setFont(juce::Font(juce::FontOptions(14.0f).withStyle("Bold")));
            g.drawText(meta.shortName,
                       juce::Rectangle<int>(textX, 10, 118, 18),
                       juce::Justification::centredLeft, false);

            // Status pill ("IN SLOT #" or "ADD")
            const bool isMounted = (mountedSlot >= 0);
            const auto pillRect  = juce::Rectangle<float>(r.getRight() - 68.0f, r.getY() + 11.0f, 60.0f, 16.0f);
            g.setColour(isMounted ? juce::Colour(0xff19422b) : juce::Colour(0xff2a313c));
            g.fillRoundedRectangle(pillRect, 4.0f);
            g.setColour(isMounted ? juce::Colour(0xff369a60) : juce::Colour(0xff444e5e));
            g.drawRoundedRectangle(pillRect, 4.0f, 0.8f);

            g.setColour(isMounted ? juce::Colour(0xff84ffb5) : juce::Colour(0xffaab4c2));
            g.setFont(juce::Font(juce::FontOptions(9.0f).withStyle("Bold")));
            g.drawText(isMounted ? ("SLOT " + juce::String(mountedSlot + 1)) : "ADICIONAR",
                       pillRect.toNearestInt(),
                       juce::Justification::centred, false);

            // Subtitle description
            g.setColour(juce::Colour(0xff9aa4b4));
            g.setFont(juce::Font(juce::FontOptions(11.0f)));
            g.drawFittedText(juce::String::fromUTF8(meta.subtitle),
                             juce::Rectangle<int>(textX, 32, getWidth() - textX - 10, 32),
                             juce::Justification::topLeft, 2, 0.85f);
        }

        static constexpr float kThumbW = 50.0f;

        // Pedal picture sized for the current screen scale, built once by halving the big
        // artwork step by step (one big downscale aliases badly).
        const juce::Image& getThumbnail(juce::Graphics& g, juce::Rectangle<float> box)
        {
            if (!getImg)
                return thumbCache;
            const float pxScale = std::max(1.0f, g.getInternalContext().getPhysicalPixelScaleFactor());
            const int targetH   = juce::roundToInt(box.getHeight() * pxScale);
            if (thumbCache.isValid() && thumbCache.getHeight() == targetH)
                return thumbCache;

            const auto& full = getImg(meta.id);
            if (!full.isValid())
                return thumbCache;

            // The artwork has empty margins above and below the pedal body.
            const int top    = juce::roundToInt(static_cast<float>(full.getHeight()) * (60.0f / 764.0f));
            const int bottom = juce::roundToInt(static_cast<float>(full.getHeight()) * (748.0f / 764.0f));
            auto img = full.getClippedImage({ 0, top, full.getWidth(), bottom - top }).createCopy();
            const int targetW = juce::roundToInt(static_cast<float>(img.getWidth()) * static_cast<float>(targetH) / static_cast<float>(img.getHeight()));
            while (img.getHeight() > targetH * 2)
                img = img.rescaled(std::max(1, img.getWidth() / 2), std::max(1, img.getHeight() / 2), juce::Graphics::highResamplingQuality);
            thumbCache = img.rescaled(std::max(1, targetW), std::max(1, targetH), juce::Graphics::highResamplingQuality);
            return thumbCache;
        }

        juce::Image thumbCache;

        const BossBD2Sim::PedalMetadata& meta;
        std::function<void(BossBD2Sim::PedalID)> onClicked;
        std::function<void(BossBD2Sim::PedalID, PedalCardComponent*)> onHovered;
        std::function<const juce::Image&(BossBD2Sim::PedalID)>& getImg;

    private:
        int mountedSlot  = -1;
        bool hovered     = false;
        bool dragStarted = false;
    };

    class ContentComponent final : public juce::Component
    {
    public:
        struct HeaderLabel
        {
            juce::String title;
            int y = 0;
        };

        std::vector<HeaderLabel> headers;

        void paint(juce::Graphics& g) override
        {
            g.setFont(juce::Font(juce::FontOptions(10.0f).withStyle("Bold")));
            for (const auto& h : headers)
            {
                g.setColour(juce::Colour(0xff7aa5d6));
                g.drawText(h.title, 12, h.y, getWidth() - 24, 18, juce::Justification::centredLeft, false);
                g.setColour(juce::Colour(0xff2c333f));
                g.drawHorizontalLine(h.y + 18, 12.0f, static_cast<float>(getWidth() - 12));
            }
        }
    };

    void buildCards()
    {
        for (const auto& meta : BossBD2Sim::kPedalCatalog)
        {
            auto* card = ownedCards.add(new PedalCardComponent(
                meta,
                [this](BossBD2Sim::PedalID id)
                {
                    if (onPedalClicked)
                        onPedalClicked(id);
                },
                [this](BossBD2Sim::PedalID id, PedalCardComponent* cardPtr)
                {
                    if (id != BossBD2Sim::PedalID::Empty && cardPtr != nullptr)
                    {
                        hoveredPedal = id;
                        const int centerY = getLocalPoint(cardPtr, juce::Point<int>(0, cardPtr->getHeight() / 2)).y;
                        if (onPedalHoverChanged)
                            onPedalHoverChanged(id, centerY);
                    }
                    else if (hoveredPedal != BossBD2Sim::PedalID::Empty)
                    {
                        hoveredPedal = BossBD2Sim::PedalID::Empty;
                        if (onPedalHoverChanged)
                            onPedalHoverChanged(BossBD2Sim::PedalID::Empty, 0);
                    }
                },
                getPedalImage));
            cards.push_back(card);
            content.addAndMakeVisible(card);
        }
    }

    void layoutContent(int width)
    {
        static constexpr const char* kCategories[8] = {
            "UTILITY & PITCH",
            "ACOUSTIC",
            "BASS",
            "DYNAMICS",
            "DRIVE",
            "MODULATION",
            "DELAY & REVERB",
            "AMP & CAB"
        };

        content.headers.clear();
        int y = 8;

        for (const char* cat : kCategories)
        {
            bool headerAdded = false;
            for (auto* card : cards)
            {
                if (juce::String(card->meta.category) == cat)
                {
                    if (!headerAdded)
                    {
                        content.headers.push_back({ juce::String::fromUTF8 (BossBD2Sim::categoryDisplayName (cat)), y });
                        y += 22;
                        headerAdded = true;
                    }
                    card->setBounds(10, y, width - 20, 88);
                    y += 94;
                }
            }
            y += 6;
        }

        content.setSize(width, std::max(y, viewport.getHeight()));
    }

    BossBD2Sim::PedalID hoveredPedal = BossBD2Sim::PedalID::Empty;
    juce::TextButton closeBtn;
    juce::Viewport viewport;
    ContentComponent content;
    juce::OwnedArray<PedalCardComponent> ownedCards;
    std::vector<PedalCardComponent*> cards;
    int targetSlot = -1;
};

} // namespace BossBD2Sim::UI
