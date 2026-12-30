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
        addAndMakeVisible(stage);

        buildCards();
        selectPedal(BossBD2Sim::kPedalCatalog[0].id);
    }

    void refreshSlotStatus(const std::array<BossBD2Sim::PedalID, BossBD2Sim::kNumModularSlots>& slots,
                           int targetSlotIndex)
    {
        targetSlot = targetSlotIndex;
        currentSlots = slots;
        stage.refresh();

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

    // Shows this pedal big on the stage and marks its card.
    void selectPedal(BossBD2Sim::PedalID id)
    {
        if (BossBD2Sim::getPedalMetadata(id) == nullptr)
            return;
        selected = id;
        for (auto* card : cards)
            card->setSelected(card->meta.id == id);
        stage.refresh();
        if (auto* card = findCard(id))
        {
            const int top = viewport.getViewPositionY();
            if (card->getY() < top || card->getBottom() > top + viewport.getViewHeight())
                viewport.setViewPosition(0, std::max(0, card->getY() - 40));
        }
    }

    BossBD2Sim::PedalID getSelectedPedal() const noexcept { return selected; }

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
                                     : juce::String::fromUTF8 ("Clique num pedal para ver de perto e colocar na pedaleira");
        g.drawFittedText(sub, 56, 28, getWidth() - 100, 14, juce::Justification::centredLeft, 1, 0.8f);

        g.setColour(juce::Colour(0xff9ea7b4));
        g.setFont(juce::Font(juce::FontOptions(10.0f).withStyle("Bold")));
        g.drawText(juce::String(static_cast<int>(cards.size())) + juce::String::fromUTF8(" PEDAIS NA COLEÇÃO"),
                   getWidth() - 260, 18, 210, 16, juce::Justification::centredRight, false);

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
        const int listW = std::min(kListW, getWidth() / 2);
        viewport.setBounds(5, kHeaderH, listW - 5, std::max(1, getHeight() - kHeaderH));
        stage.setBounds(listW, kHeaderH, getWidth() - listW, std::max(1, getHeight() - kHeaderH));

        const int contentW = std::max(200, viewport.getMaximumVisibleWidth());
        layoutContent(contentW);
    }

    std::function<void(BossBD2Sim::PedalID)> onPedalClicked;
    std::function<void()> onCloseRequested;
    std::function<const juce::Image&(BossBD2Sim::PedalID)> getPedalImage;
    std::function<void(BossBD2Sim::PedalID, int)> onPedalHoverChanged;
    std::function<void(BossBD2Sim::PedalID, int)> onPlaceInSlot;  // pedal, slot index
    std::function<void(BossBD2Sim::PedalID)> onOpenSolo;
    std::function<void(int)> onRemoveFromSlot;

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
            setMouseCursor(juce::MouseCursor::PointingHandCursor);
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
            repaint();
        }

        void mouseExit(const juce::MouseEvent&) override
        {
            hovered = false;
            repaint();
        }

        void setSelected(bool sel)
        {
            if (selected != sel)
            {
                selected = sel;
                repaint();
            }
        }

        void mouseUp(const juce::MouseEvent& e) override
        {
            if (getLocalBounds().contains(e.getPosition()) && onClicked)
                onClicked(meta.id);
        }

        void mouseDoubleClick(const juce::MouseEvent&) override
        {
            if (onDoubleClicked)
                onDoubleClicked(meta.id);
        }

        std::function<void(BossBD2Sim::PedalID)> onDoubleClicked;

        void paint(juce::Graphics& g) override
        {
            const auto r      = getLocalBounds().toFloat().reduced(2.0f);
            const auto accent = juce::Colour(meta.accentArgb);
            const bool isMounted = (mountedSlot >= 0);

            // Cut-out in the foam, shaped to the pedal: dark pocket with an inner shadow.
            const auto pocket = r.withTrimmedBottom(30.0f);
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
                if (hovered || selected)
                {
                    g.setGradientFill(juce::ColourGradient(accent.withAlpha(selected ? 0.40f : 0.30f), pocket.getCentreX(), pocket.getCentreY(),
                                                           accent.withAlpha(0.0f), pocket.getX(), pocket.getY(), true));
                    g.fillRect(pocket);
                }
            }
            const bool lit = hovered || selected;
            g.setColour(selected ? juce::Colour(0xff6fb8ff) : hovered ? accent.withAlpha(0.9f) : juce::Colour(0x40ffffff));
            g.drawRoundedRectangle(pocket.translated(0.0f, 0.5f), 7.0f, selected ? 2.4f : lit ? 1.6f : 0.8f);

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
                g.setColour(juce::Colours::white.withAlpha(isMounted ? 0.8f : 1.0f));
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
            g.setFont(juce::Font(juce::FontOptions(13.5f).withStyle("Bold")));
            g.drawText(meta.shortName, label.withTrimmedLeft(9.0f).withHeight(14.0f).toNearestInt(),
                       juce::Justification::centredLeft, false);
            g.setColour(juce::Colour(0xffc0c8d3));
            g.setFont(juce::Font(juce::FontOptions(11.0f)));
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
        bool selected    = false;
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
                [this](BossBD2Sim::PedalID id) { selectPedal(id); },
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
            card->onDoubleClicked = [this](BossBD2Sim::PedalID id)
            {
                selectPedal(id);
                if (onPedalClicked)
                    onPedalClicked(id);
            };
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
        constexpr int kGap = 6, kCols = 3;
        const int colW   = (width - 12 - kGap * (kCols - 1)) / kCols;
        const int kCardH = juce::jlimit(120, 170, juce::roundToInt(static_cast<float>(colW) * 1.18f) + 30);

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
                if (++col == kCols)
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

    PedalCardComponent* findCard(BossBD2Sim::PedalID id) const
    {
        for (auto* c : cards)
            if (c->meta.id == id)
                return c;
        return nullptr;
    }

    int slotOf(BossBD2Sim::PedalID id) const
    {
        for (int i = 0; i < BossBD2Sim::kNumModularSlots; ++i)
            if (currentSlots[static_cast<std::size_t>(i)] == id)
                return i;
        return -1;
    }

    // The right-hand side: the chosen pedal big and lit, what it does, and where it goes.
    class StageComponent final : public juce::Component, public juce::SettableTooltipClient
    {
    public:
        explicit StageComponent(LibraryDrawerComponent& o) : owner(o)
        {
            for (auto* b : { &placeBtn, &soloBtn, &removeBtn })
            {
                b->setWantsKeyboardFocus(false);
                b->setMouseCursor(juce::MouseCursor::PointingHandCursor);
                addAndMakeVisible(*b);
            }
            placeBtn.setColour(juce::TextButton::buttonColourId, juce::Colour(0xff2666a8));
            placeBtn.setColour(juce::TextButton::textColourOffId, juce::Colours::white);
            soloBtn.setColour(juce::TextButton::buttonColourId, juce::Colour(0xff26303c));
            soloBtn.setColour(juce::TextButton::textColourOffId, juce::Colour(0xffe2e9f2));
            removeBtn.setColour(juce::TextButton::buttonColourId, juce::Colour(0xff3a2226));
            removeBtn.setColour(juce::TextButton::textColourOffId, juce::Colour(0xffffc9cf));
            placeBtn.onClick = [this]
            {
                if (owner.onPedalClicked)
                    owner.onPedalClicked(owner.selected);
            };
            soloBtn.onClick = [this]
            {
                if (owner.onOpenSolo)
                    owner.onOpenSolo(owner.selected);
            };
            removeBtn.onClick = [this]
            {
                const int s = owner.slotOf(owner.selected);
                if (s >= 0 && owner.onRemoveFromSlot)
                    owner.onRemoveFromSlot(s);
            };
            placeBtn.setTooltip(juce::String::fromUTF8("COLOCAR NA PEDALEIRA\nPõe este pedal no primeiro lugar vago (ou no slot escolhido). Duplo clique no pedal faz o mesmo."));
            soloBtn.setTooltip(juce::String::fromUTF8("ABRIR SOZINHO\nAbre este pedal em tela cheia, com todos os controles."));
            removeBtn.setTooltip(juce::String::fromUTF8("TIRAR DA PEDALEIRA\nLibera o slot onde este pedal está."));
        }

        void refresh()
        {
            const auto* meta = BossBD2Sim::getPedalMetadata(owner.selected);
            const int mounted = owner.slotOf(owner.selected);
            if (meta != nullptr)
            {
                if (owner.targetSlot >= 0)
                    placeBtn.setButtonText(juce::String::fromUTF8("COLOCAR NO SLOT ") + juce::String(owner.targetSlot + 1));
                else if (mounted >= 0)
                    placeBtn.setButtonText(juce::String::fromUTF8("JÁ ESTÁ NO SLOT ") + juce::String(mounted + 1));
                else
                    placeBtn.setButtonText("COLOCAR NA PEDALEIRA");
                placeBtn.setEnabled(owner.targetSlot >= 0 || mounted < 0);
            }
            soloBtn.setVisible(mounted >= 0);
            removeBtn.setVisible(mounted >= 0);
            bigCache = {};
            resized();
            repaint();
        }

        void resized() override
        {
            const auto info = infoArea();
            int y = info.getBottom() - 30;
            for (auto* b : { &removeBtn, &soloBtn })
            {
                if (b->isVisible())
                {
                    b->setBounds(info.getX(), y, info.getWidth(), 28);
                    y -= 34;
                }
            }
            placeBtn.setBounds(info.getX(), y - 6, info.getWidth(), 34);
        }

        juce::Rectangle<int> pedalArea() const
        {
            return { 18, 18, juce::roundToInt(static_cast<float>(getWidth()) * 0.50f) - 18, getHeight() - kChipsH - 34 };
        }

        juce::Rectangle<int> infoArea() const
        {
            const auto p = pedalArea();
            return { p.getRight() + 16, 22, getWidth() - p.getRight() - 34, getHeight() - kChipsH - 40 };
        }

        juce::Rectangle<int> chipRect(int i) const
        {
            const int top = getHeight() - kChipsH + 18;
            const int w   = (getWidth() - 36 - 7 * 6) / 8;
            return { 18 + i * (w + 6), top, w, kChipsH - 30 };
        }

        void paint(juce::Graphics& g) override
        {
            const auto b = getLocalBounds().toFloat();
            // Dark showroom wall with a spotlight on the pedal.
            g.setGradientFill(juce::ColourGradient(juce::Colour(0xff1b1e23), 0.0f, 0.0f,
                                                   juce::Colour(0xff0c0d10), 0.0f, b.getBottom(), false));
            g.fillRect(b);
            const auto pa = pedalArea().toFloat();
            g.setGradientFill(juce::ColourGradient(juce::Colour(0x3cfff3dc), pa.getCentreX(), pa.getY() + pa.getHeight() * 0.35f,
                                                   juce::Colour(0x00fff3dc), pa.getCentreX() + pa.getWidth() * 0.75f, pa.getBottom(), true));
            g.fillRect(b.withBottom(b.getBottom() - kChipsH));
            g.setGradientFill(juce::ColourGradient(juce::Colour(0x66000000), 0.0f, 0.0f,
                                                   juce::Colour(0x00000000), 14.0f, 0.0f, false));
            g.fillRect(0.0f, 0.0f, 14.0f, b.getHeight());

            const auto* meta = BossBD2Sim::getPedalMetadata(owner.selected);
            if (meta == nullptr)
                return;

            // The pedal, big, with a floor shadow.
            if (const auto& img = bigImage(g, pa); img.isValid())
            {
                const float k   = std::min(pa.getWidth() / static_cast<float>(img.getWidth()), pa.getHeight() / static_cast<float>(img.getHeight()));
                const auto dest = juce::Rectangle<float>(static_cast<float>(img.getWidth()) * k, static_cast<float>(img.getHeight()) * k)
                                      .withCentre(pa.getCentre());
                g.setGradientFill(juce::ColourGradient(juce::Colour(0x99000000), dest.getCentreX(), dest.getBottom(),
                                                       juce::Colour(0x00000000), dest.getRight() + 10.0f, dest.getBottom(), true));
                g.fillEllipse(dest.getX() - 10.0f, dest.getBottom() - 12.0f, dest.getWidth() + 20.0f, 26.0f);
                g.setImageResamplingQuality(juce::Graphics::highResamplingQuality);
                g.drawImage(img, dest, juce::RectanglePlacement::centred);
            }

            // What it is and what it does.
            const auto info = infoArea().toFloat();
            const auto accent = juce::Colour(meta->accentArgb);
            float y = info.getY();
            const juce::String cat = juce::String::fromUTF8(BossBD2Sim::categoryDisplayName(meta->category)).toUpperCase();
            g.setFont(juce::Font(juce::FontOptions(11.0f).withStyle("Bold")));
            const float tagW = static_cast<float>(juce::GlyphArrangement::getStringWidthInt(g.getCurrentFont(), cat)) + 18.0f;
            g.setColour(accent.withAlpha(0.22f));
            g.fillRoundedRectangle(info.getX(), y, tagW, 20.0f, 10.0f);
            g.setColour(accent.brighter(0.4f));
            g.drawText(cat, juce::Rectangle<float>(info.getX(), y, tagW, 20.0f), juce::Justification::centred, false);
            y += 30.0f;

            g.setColour(juce::Colours::white);
            g.setFont(juce::Font(juce::FontOptions(34.0f).withStyle("Bold")));
            g.drawText(meta->shortName, juce::Rectangle<float>(info.getX(), y, info.getWidth(), 38.0f), juce::Justification::centredLeft, false);
            y += 40.0f;
            const juce::String full = juce::String::fromUTF8(meta->fullName).fromFirstOccurrenceOf(" ", false, false);
            g.setColour(juce::Colour(0xffe8edf3));
            g.setFont(juce::Font(juce::FontOptions(19.0f).withStyle("Bold")));
            g.drawFittedText(full, juce::Rectangle<float>(info.getX(), y, info.getWidth(), 48.0f).toNearestInt(), juce::Justification::topLeft, 2, 0.9f);
            y += (juce::GlyphArrangement::getStringWidth(g.getCurrentFont(), full) > info.getWidth() ? 50.0f : 28.0f);

            g.setColour(juce::Colour(0xff9fb0c4));
            g.setFont(juce::Font(juce::FontOptions(13.0f).withStyle("Bold")));
            g.drawFittedText(juce::String::fromUTF8(meta->subtitle), juce::Rectangle<float>(info.getX(), y, info.getWidth(), 34.0f).toNearestInt(),
                             juce::Justification::topLeft, 2, 0.9f);
            y += 40.0f;

            juce::AttributedString desc;
            desc.append(juce::String::fromUTF8(meta->chainRole), juce::Font(juce::FontOptions(14.0f)), juce::Colour(0xffd3dbe5));
            desc.setLineSpacing(3.0f);
            juce::TextLayout tl;
            tl.createLayout(desc, info.getWidth());
            const float descBottom = static_cast<float>(placeBtn.getY()) - 12.0f;
            tl.draw(g, juce::Rectangle<float>(info.getX(), y, info.getWidth(), std::max(0.0f, descBottom - y)));

            // Where it sits on the board.
            const int mounted = owner.slotOf(owner.selected);
            if (mounted >= 0)
            {
                g.setColour(juce::Colour(0xff3ddc7a));
                g.fillEllipse(info.getX(), descBottom - 4.0f, 8.0f, 8.0f);
                g.setColour(juce::Colour(0xffa6f5c4));
                g.setFont(juce::Font(juce::FontOptions(12.0f).withStyle("Bold")));
                g.drawText(juce::String::fromUTF8("NA PEDALEIRA, SLOT ") + juce::String(mounted + 1),
                           juce::Rectangle<float>(info.getX() + 14.0f, descBottom - 10.0f, info.getWidth(), 20.0f),
                           juce::Justification::centredLeft, false);
            }

            // Slot chips: click one to put the pedal there.
            g.setColour(juce::Colour(0xff9ea7b4));
            g.setFont(juce::Font(juce::FontOptions(10.5f).withStyle("Bold")));
            g.drawText(juce::String::fromUTF8("OU ESCOLHA O LUGAR NA PEDALEIRA (ORDEM DO SINAL):"),
                       18, getHeight() - kChipsH, getWidth() - 36, 16, juce::Justification::centredLeft, false);
            for (int i = 0; i < BossBD2Sim::kNumModularSlots; ++i)
            {
                const auto r     = chipRect(i).toFloat();
                const auto occ   = owner.currentSlots[static_cast<std::size_t>(i)];
                const bool mine  = (occ == owner.selected);
                const bool aim   = (owner.targetSlot == i);
                const bool hover = (hoverChip == i);
                g.setColour(mine ? juce::Colour(0xff17402a) : aim ? juce::Colour(0xff1e3d66) : hover ? juce::Colour(0xff2a313b) : juce::Colour(0xff1a1e24));
                g.fillRoundedRectangle(r, 6.0f);
                g.setColour(mine ? juce::Colour(0xff3ddc7a) : aim || hover ? juce::Colour(0xff6fb8ff) : juce::Colour(0x30ffffff));
                g.drawRoundedRectangle(r.reduced(0.5f), 6.0f, (mine || aim || hover) ? 1.6f : 1.0f);
                g.setColour(juce::Colour(0xff8f9aa8));
                g.setFont(juce::Font(juce::FontOptions(10.0f).withStyle("Bold")));
                g.drawText(juce::String(i + 1), r.withHeight(16.0f).translated(0.0f, 3.0f), juce::Justification::centred, false);
                const auto* om = BossBD2Sim::getPedalMetadata(occ);
                g.setColour(om != nullptr ? juce::Colour(0xffeef2f7) : juce::Colour(0xff5d6672));
                g.setFont(juce::Font(juce::FontOptions(12.5f).withStyle("Bold")));
                g.drawFittedText(om != nullptr ? juce::String(om->shortName) : juce::String("vago"),
                                 r.withTrimmedTop(17.0f).reduced(3.0f, 0.0f).toNearestInt(), juce::Justification::centred, 1, 0.7f);
            }
        }

        int chipAt(juce::Point<int> p) const
        {
            for (int i = 0; i < BossBD2Sim::kNumModularSlots; ++i)
                if (chipRect(i).contains(p))
                    return i;
            return -1;
        }

        void mouseMove(const juce::MouseEvent& e) override
        {
            const int c = chipAt(e.getPosition());
            if (c != hoverChip)
            {
                hoverChip = c;
                setMouseCursor(c >= 0 ? juce::MouseCursor::PointingHandCursor : juce::MouseCursor::NormalCursor);
                const auto occ = c >= 0 ? owner.currentSlots[static_cast<std::size_t>(c)] : BossBD2Sim::PedalID::Empty;
                const auto* om = BossBD2Sim::getPedalMetadata(occ);
                setTooltip(c < 0 ? juce::String()
                                 : juce::String::fromUTF8("SLOT ") + juce::String(c + 1) + "\n"
                                       + (om != nullptr ? juce::String::fromUTF8("Troca o ") + om->shortName + juce::String::fromUTF8(" por este pedal.")
                                                        : juce::String::fromUTF8("Põe este pedal aqui.")));
                repaint();
            }
        }

        void mouseExit(const juce::MouseEvent&) override
        {
            hoverChip = -1;
            repaint();
        }

        void mouseUp(const juce::MouseEvent& e) override
        {
            const int c = chipAt(e.getPosition());
            if (c >= 0 && owner.onPlaceInSlot)
                owner.onPlaceInSlot(owner.selected, c);
        }

    private:
        const juce::Image& bigImage(juce::Graphics& g, juce::Rectangle<float> box)
        {
            if (!owner.getPedalImage)
                return bigCache;
            const float pxScale = std::max(1.0f, g.getInternalContext().getPhysicalPixelScaleFactor());
            const auto& full = owner.getPedalImage(owner.selected);
            if (!full.isValid())
                return bigCache;
            const int top    = juce::roundToInt(static_cast<float>(full.getHeight()) * (60.0f / 764.0f));
            const int bottom = juce::roundToInt(static_cast<float>(full.getHeight()) * (748.0f / 764.0f));
            const float aspect = static_cast<float>(full.getWidth()) / static_cast<float>(bottom - top);
            const float hFit   = std::min(box.getHeight(), box.getWidth() / aspect);
            const int targetH  = juce::roundToInt(hFit * pxScale);
            if (bigCache.isValid() && bigCache.getHeight() == targetH)
                return bigCache;
            auto img = full.getClippedImage({ 0, top, full.getWidth(), bottom - top }).createCopy();
            while (img.getHeight() > targetH * 2)
                img = img.rescaled(std::max(1, img.getWidth() / 2), std::max(1, img.getHeight() / 2), juce::Graphics::highResamplingQuality);
            bigCache = img.getHeight() == targetH ? img
                                                  : img.rescaled(std::max(1, juce::roundToInt(static_cast<float>(targetH) * aspect)), std::max(1, targetH),
                                                                 juce::Graphics::highResamplingQuality);
            return bigCache;
        }

        LibraryDrawerComponent& owner;
        juce::TextButton placeBtn, soloBtn { "ABRIR SOZINHO" }, removeBtn { "TIRAR DA PEDALEIRA" };
        juce::Image bigCache;
        int hoverChip = -1;
        static constexpr int kChipsH = 78;
    };

    BossBD2Sim::PedalID hoveredPedal = BossBD2Sim::PedalID::Empty;
    BossBD2Sim::PedalID selected     = BossBD2Sim::PedalID::Empty;
    std::array<BossBD2Sim::PedalID, BossBD2Sim::kNumModularSlots> currentSlots {};
    StageComponent stage { *this };
    juce::TextButton closeBtn;
    juce::Viewport viewport;
    ContentComponent content;
    juce::OwnedArray<PedalCardComponent> ownedCards;
    std::vector<PedalCardComponent*> cards;
    int targetSlot = -1;
    static constexpr int kHeaderH = 52;
    static constexpr int kListW   = 430;
};

} // namespace BossBD2Sim::UI
