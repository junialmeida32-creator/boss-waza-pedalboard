#pragma once

#include "../DSP/PedalID.h"
#include "CaseTextures.h"
#include "JLogo.h"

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
        closeBtn.setColour(juce::TextButton::buttonColourId, juce::Colour(0xff1a1c20));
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
        viewport.setScrollBarThickness(6);
        viewport.getVerticalScrollBar().setColour(juce::ScrollBar::thumbColourId, juce::Colour(0x66c8d0dc));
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

        repaint(0, 0, getWidth(), kHeaderH);
    }

    void paint(juce::Graphics& g) override
    {
        const auto bounds = getLocalBounds().toFloat();

        // Lid of a spare-pedal case: foam bed below a brushed dark-metal header rail.
        const auto foamTex = juce::ImageCache::getFromMemory(CaseTextures::kFoamJpg, CaseTextures::kFoamJpgSize);
        g.setColour(juce::Colour(0xff15171b));
        g.fillRect(bounds);
        if (foamTex.isValid())
        {
            g.setTiledImageFill(foamTex, 0, 0, 0.9f);
            g.fillRect(bounds.withTrimmedTop(kHeaderH));
        }

        // Header rail
        const auto rail = bounds.withHeight(kHeaderH);
        g.setGradientFill(juce::ColourGradient(juce::Colour(0xff3a3e45), 0.0f, rail.getY(),
                                               juce::Colour(0xff1d2025), 0.0f, rail.getBottom(), false));
        g.fillRect(rail);
        g.setColour(juce::Colour(0x22ffffff));
        for (int y = 2; y < kHeaderH - 2; y += 3)
            g.drawHorizontalLine(y, 0.0f, bounds.getWidth());
        g.setColour(juce::Colour(0x55ffffff));
        g.drawHorizontalLine(0, 0.0f, bounds.getWidth());
        g.setColour(juce::Colour(0xff0b0c0e));
        g.drawHorizontalLine(kHeaderH - 1, 0.0f, bounds.getWidth());

        // Rivets
        for (float x : { 8.0f, bounds.getWidth() - 8.0f })
        {
            g.setGradientFill(juce::ColourGradient(juce::Colour(0xffd9dde3), x - 2.0f, 6.0f,
                                                   juce::Colour(0xff5c626b), x + 2.0f, 11.0f, true));
            g.fillEllipse(x - 3.0f, 6.0f, 6.0f, 6.0f);
            g.fillEllipse(x - 3.0f, kHeaderH - 12.0f, 6.0f, 6.0f);
        }

        JLogo::drawEmblem(g, { 18.0f, 11.0f, 30.0f, 30.0f }, juce::Colour(0xffe9edf3), false, 1.6f);

        g.setColour(juce::Colour(0xfff1f4f8));
        g.setFont(juce::Font(juce::FontOptions(15.0f).withStyle("Bold")));
        g.drawText("PEDAIS", 56, 9, getWidth() - 100, 18, juce::Justification::centredLeft, false);

        g.setColour(targetSlot >= 0 ? juce::Colour(0xff8fd0ff) : juce::Colour(0xff9ea7b4));
        g.setFont(juce::Font(juce::FontOptions(10.0f).withStyle("Bold")));
        const juce::String sub = (targetSlot >= 0)
                                     ? juce::String::fromUTF8 ("Escolha o pedal para o slot ") + juce::String(targetSlot + 1)
                                     : juce::String::fromUTF8 ("Arraste para a pedaleira ou clique");
        g.drawFittedText(sub, 56, 28, getWidth() - 100, 14, juce::Justification::centredLeft, 1, 0.8f);

        // Left edge: the lip of the case
        g.setGradientFill(juce::ColourGradient(juce::Colour(0xff4a4f57), 0.0f, 0.0f,
                                               juce::Colour(0xff15171a), 5.0f, 0.0f, false));
        g.fillRect(0.0f, 0.0f, 5.0f, bounds.getHeight());
    }

    void paintOverChildren(juce::Graphics& g) override
    {
        // Soft shadow under the header rail so the foam reads as sunk below it.
        g.setGradientFill(juce::ColourGradient(juce::Colour(0x99000000), 0.0f, static_cast<float>(kHeaderH),
                                               juce::Colour(0x00000000), 0.0f, static_cast<float>(kHeaderH + 10), false));
        g.fillRect(5, kHeaderH, getWidth() - 5, 10);
    }

    void resized() override
    {
        closeBtn.setBounds(getWidth() - 36, 14, 24, 24);
        viewport.setBounds(5, kHeaderH, getWidth() - 5, std::max(1, getHeight() - kHeaderH));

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
            if (juce::DragAndDropContainer::findParentDragContainerFor(this) != nullptr
                && juce::DragAndDropContainer::findParentDragContainerFor(this)->isDragAndDropActive())
                return;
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
                    // The detail balloon goes away while dragging and stays away until the drop.
                    hovered = false;
                    if (onHovered)
                        onHovered(BossBD2Sim::PedalID::Empty, this);
                    repaint();

                    const juce::String desc = "lib:" + juce::String(static_cast<int>(meta.id));
                    dnd->startDragging(desc, this, makeDragImage(), false);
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
            const auto r      = getLocalBounds().toFloat().reduced(2.0f);
            const auto accent = juce::Colour(meta.accentArgb);
            const bool isMounted = (mountedSlot >= 0);

            // Cut-out in the foam, shaped to the pedal: dark pocket with an inner shadow.
            const auto pocket = r.withTrimmedBottom(32.0f);
            juce::Path pocketPath;
            pocketPath.addRoundedRectangle(pocket, 7.0f);
            g.setColour(juce::Colour(0xff0a0b0d));
            g.fillPath(pocketPath);
            {
                juce::Graphics::ScopedSaveState ss(g);
                g.reduceClipRegion(pocketPath);
                g.setGradientFill(juce::ColourGradient(juce::Colour(0xcc000000), 0.0f, pocket.getY(),
                                                       juce::Colour(0x00000000), 0.0f, pocket.getY() + 14.0f, false));
                g.fillRect(pocket);
                if (hovered)
                {
                    g.setGradientFill(juce::ColourGradient(accent.withAlpha(0.30f), pocket.getCentreX(), pocket.getCentreY(),
                                                           accent.withAlpha(0.0f), pocket.getX(), pocket.getY(), true));
                    g.fillRect(pocket);
                }
            }
            g.setColour(hovered ? accent.withAlpha(0.9f) : juce::Colour(0x40ffffff));
            g.drawRoundedRectangle(pocket.translated(0.0f, 0.5f), 7.0f, hovered ? 1.6f : 0.8f);

            // The pedal itself, resting in its pocket with a small shadow.
            const auto thumbBox = pocket.reduced(8.0f, 7.0f);
            if (const auto& thumb = getThumbnail(g, thumbBox); thumb.isValid())
            {
                const auto placed = juce::RectanglePlacement(juce::RectanglePlacement::centred)
                                        .appliedTo(thumb.getBounds().toFloat()
                                                       * (thumbBox.getHeight() / static_cast<float>(thumb.getHeight())),
                                                   thumbBox);
                g.setColour(juce::Colour(0x80000000));
                g.fillRoundedRectangle(placed.translated(2.0f, 3.0f), 4.0f);
                g.setColour(juce::Colours::white.withAlpha(isMounted ? 0.55f : 1.0f));
                g.setImageResamplingQuality(juce::Graphics::highResamplingQuality);
                g.drawImage(thumb, placed, juce::RectanglePlacement::centred);
            }

            // Mounted: green LED tag with the slot number.
            if (isMounted)
            {
                const auto tag = juce::Rectangle<float>(pocket.getRight() - 50.0f, pocket.getY() + 6.0f, 44.0f, 15.0f);
                g.setColour(juce::Colour(0xe00f1a13));
                g.fillRoundedRectangle(tag, 7.5f);
                g.setColour(juce::Colour(0xff3ddc7a));
                g.fillEllipse(tag.getX() + 5.0f, tag.getCentreY() - 2.5f, 5.0f, 5.0f);
                g.setColour(juce::Colour(0xffa6f5c4));
                g.setFont(juce::Font(juce::FontOptions(8.5f).withStyle("Bold")));
                g.drawText("SLOT " + juce::String(mountedSlot + 1), tag.withTrimmedLeft(12.0f).toNearestInt(),
                           juce::Justification::centred, false);
            }

            // Code and name, as if written on a strip of tape under the pocket.
            const auto label = r.withTop(pocket.getBottom() + 3.0f);
            g.setColour(accent.withAlpha(0.95f));
            g.fillRoundedRectangle(label.getX() + 2.0f, label.getY() + 4.0f, 3.0f, 22.0f, 1.5f);
            g.setColour(juce::Colour(0xfff2f5f9));
            g.setFont(juce::Font(juce::FontOptions(12.5f).withStyle("Bold")));
            g.drawText(meta.shortName, label.withTrimmedLeft(9.0f).withHeight(14.0f).toNearestInt(),
                       juce::Justification::centredLeft, false);
            g.setColour(juce::Colour(0xffa3adba));
            g.setFont(juce::Font(juce::FontOptions(10.0f)));
            const juce::String full = juce::String::fromUTF8(meta.fullName);
            g.drawFittedText(full.fromFirstOccurrenceOf(" ", false, false),
                             label.withTrimmedLeft(9.0f).withTrimmedTop(14.0f).withHeight(14.0f).toNearestInt(),
                             juce::Justification::centredLeft, 1, 0.8f);
        }

        juce::ScaledImage makeDragImage()
        {
            // The board draws the pedal under the mouse itself; JUCE only gets an empty image.
            return juce::ScaledImage(juce::Image(juce::Image::ARGB, 1, 1, true));
        }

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
                // Stencilled label on a strip of dark tape.
                const auto tw = juce::GlyphArrangement::getStringWidthInt(g.getCurrentFont(), h.title.toUpperCase()) + 18;
                g.setColour(juce::Colour(0xd81b1d21));
                g.fillRoundedRectangle(8.0f, static_cast<float>(h.y + 2), static_cast<float>(tw), 16.0f, 3.0f);
                g.setColour(juce::Colour(0xffd9dee6));
                g.drawText(h.title.toUpperCase(), 17, h.y + 2, tw - 9, 16, juce::Justification::centredLeft, false);
                g.setColour(juce::Colour(0x30ffffff));
                g.drawHorizontalLine(h.y + 10, static_cast<float>(14 + tw), static_cast<float>(getWidth() - 10));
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
        int y = 10;
        constexpr int kGap = 6, kCardH = 150;
        const int colW = (width - 12 - kGap) / 2;

        for (const char* cat : kCategories)
        {
            int col = 0;
            bool headerAdded = false;
            for (auto* card : cards)
            {
                if (juce::String(card->meta.category) != cat)
                    continue;
                if (!headerAdded)
                {
                    content.headers.push_back({ juce::String::fromUTF8 (BossBD2Sim::categoryDisplayName (cat)), y });
                    y += 24;
                    headerAdded = true;
                }
                card->setBounds(6 + col * (colW + kGap), y, colW, kCardH);
                if (++col == 2)
                {
                    col = 0;
                    y += kCardH + 4;
                }
            }
            if (col != 0)
                y += kCardH + 4;
            y += 8;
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
    static constexpr int kHeaderH = 52;
};

} // namespace BossBD2Sim::UI
