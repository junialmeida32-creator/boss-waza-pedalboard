#pragma once

#include "../DSP/PedalID.h"

#include <array>
#include <functional>
#include <juce_gui_basics/juce_gui_basics.h>
#include <vector>

namespace BossBD2Sim::UI
{

class PedalSelectorComponent final : public juce::Component
{
public:
    PedalSelectorComponent()
    {
        setInterceptsMouseClicks(true, true);

        boardBtn.setButtonText("VER A PEDALEIRA INTEIRA");
        boardBtn.setWantsKeyboardFocus(false);
        boardBtn.setMouseCursor(juce::MouseCursor::PointingHandCursor);
        boardBtn.setColour(juce::TextButton::buttonColourId, juce::Colour(0xff23362a));
        boardBtn.setColour(juce::TextButton::textColourOffId, juce::Colour(0xff9dffbd));
        boardBtn.onClick = [this]
        {
            if (onBoardSelected)
                onBoardSelected();
        };
        addAndMakeVisible(boardBtn);

        libraryBtn.setButtonText("+ ADICIONAR OU TROCAR PEDAIS");
        libraryBtn.setWantsKeyboardFocus(false);
        libraryBtn.setMouseCursor(juce::MouseCursor::PointingHandCursor);
        libraryBtn.setColour(juce::TextButton::buttonColourId, juce::Colour(0xff1e3754));
        libraryBtn.setColour(juce::TextButton::textColourOffId, juce::Colour(0xffd2e8ff));
        libraryBtn.onClick = [this]
        {
            if (onOpenLibrary)
                onOpenLibrary();
        };
        addAndMakeVisible(libraryBtn);

        viewport.setViewedComponent(&content, false);
        viewport.setScrollBarsShown(true, false);
        addAndMakeVisible(viewport);

        buildRows();
    }

    void refreshState(const std::array<BossBD2Sim::PedalID, BossBD2Sim::kNumModularSlots>& slots,
                      const std::array<bool, BossBD2Sim::kNumPedalModels>& activeFlags,
                      int currentRouteIdx,
                      bool isChain)
    {
        boardBtn.setColour(juce::TextButton::buttonColourId,
                           isChain ? juce::Colour(0xff285c3d) : juce::Colour(0xff232831));
        boardBtn.setColour(juce::TextButton::textColourOffId,
                           isChain ? juce::Colours::white : juce::Colour(0xffc2ccd8));

        // Only the pedals mounted on the board are listed, in signal order; adding or
        // swapping pedals is the Library's job.
        std::vector<PedalRowComponent*> order;
        for (int s = 0; s < BossBD2Sim::kNumModularSlots; ++s)
            for (auto* row : rows)
                if (row->meta.id == slots[static_cast<std::size_t>(s)] && slots[static_cast<std::size_t>(s)] != BossBD2Sim::PedalID::Empty)
                    order.push_back(row);
        if (order != mountedOrder)
        {
            mountedOrder = std::move(order);
            layoutContent(std::max(220, viewport.getMaximumVisibleWidth()));
        }

        for (auto* row : rows)
        {
            int foundSlot = -1;
            for (int s = 0; s < BossBD2Sim::kNumModularSlots; ++s)
            {
                if (slots[static_cast<std::size_t>(s)] == row->meta.id)
                {
                    foundSlot = s;
                    break;
                }
            }
            const int rIdx   = BossBD2Sim::pedalIdToRouteIndex(row->meta.id);
            const bool isAct = (rIdx >= 0 && rIdx < BossBD2Sim::kNumPedalModels) ? activeFlags[static_cast<std::size_t>(rIdx)] : false;
            const bool sel   = (!isChain && currentRouteIdx == rIdx);
            row->setState(foundSlot, isAct, sel);
        }
    }

    void paint(juce::Graphics& g) override
    {
        const auto b = getLocalBounds().toFloat();
        g.setColour(juce::Colour(0xaa000000));
        g.fillRoundedRectangle(b.translated(0.0f, 4.0f), 10.0f);

        g.setColour(juce::Colour(0xf8171a20));
        g.fillRoundedRectangle(b, 10.0f);
        g.setColour(juce::Colour(0xff3e4858));
        g.drawRoundedRectangle(b, 10.0f, 1.4f);
    }

    void resized() override
    {
        boardBtn.setBounds(10, 10, getWidth() - 20, 28);
        libraryBtn.setBounds(10, getHeight() - 38, getWidth() - 20, 28);
        viewport.setBounds(2, 44, getWidth() - 4, std::max(1, getHeight() - 88));

        const int contentW = std::max(220, viewport.getMaximumVisibleWidth());
        layoutContent(contentW);
    }

    std::function<void()> onBoardSelected;
    std::function<void()> onOpenLibrary;
    std::function<void(BossBD2Sim::PedalID, bool isMounted)> onPedalSelected;
    std::function<const juce::Image&(BossBD2Sim::PedalID)> getPedalImage;
    std::function<void(BossBD2Sim::PedalID, int centerY)> onPedalHoverChanged;

private:
    class PedalRowComponent final : public juce::Component
    {
    public:
        PedalRowComponent(const BossBD2Sim::PedalMetadata& m,
                          std::function<void(BossBD2Sim::PedalID, bool)> clickCb,
                          std::function<void(BossBD2Sim::PedalID, PedalRowComponent*)> hoverCb,
                          std::function<const juce::Image&(BossBD2Sim::PedalID)>& imgLookup)
            : meta(m),
              onClicked(std::move(clickCb)),
              onHovered(std::move(hoverCb)),
              getImg(imgLookup)
        {
            setMouseCursor(juce::MouseCursor::PointingHandCursor);
        }

        void setState(int slotIdx, bool active, bool selected)
        {
            if (mountedSlot != slotIdx || isActive != active || isSelected != selected)
            {
                mountedSlot = slotIdx;
                isActive    = active;
                isSelected  = selected;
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

        void mouseUp(const juce::MouseEvent& e) override
        {
            if (getLocalBounds().contains(e.getPosition()) && onClicked)
                onClicked(meta.id, mountedSlot >= 0);
        }

        void paint(juce::Graphics& g) override
        {
            const auto r = getLocalBounds().toFloat().reduced(1.0f);
            g.setColour(isSelected ? juce::Colour(0xff26354a)
                                   : (hovered ? juce::Colour(0xff272e3a) : juce::Colour(0xff1d222a)));
            g.fillRoundedRectangle(r, 6.0f);
            g.setColour(isSelected ? juce::Colour(0xff5b9aff)
                                   : (hovered ? juce::Colour(0xff526074) : juce::Colour(0xff2d3440)));
            g.drawRoundedRectangle(r, 6.0f, isSelected ? 1.3f : 0.9f);

            // Mini cropped top-faceplate photo
            if (getImg)
            {
                const auto& thumb = getImg(meta.id);
                if (thumb.isValid())
                {
                    const int cropY = juce::roundToInt(static_cast<float>(thumb.getHeight()) * 0.03f);
                    const int cropH = juce::roundToInt(static_cast<float>(thumb.getHeight()) * 0.57f);
                    const auto topFace = thumb.getClippedImage({ 0, cropY, thumb.getWidth(), cropH });
                    g.setColour(juce::Colours::white);
                    g.drawImage(topFace, juce::Rectangle<float>(8.0f, 4.0f, 34.0f, 38.0f),
                                juce::RectanglePlacement::centred | juce::RectanglePlacement::onlyReduceInSize);
                }
            }

            // Active LED dot
            g.setColour(isActive ? juce::Colour(0xff2dff6e) : juce::Colour(0xff444c58));
            g.fillEllipse(46.0f, 10.0f, 6.5f, 6.5f);

            g.setColour(juce::Colour(0xfff2f6fc));
            g.setFont(juce::Font(juce::FontOptions(12.2f).withStyle("Bold")));
            g.drawFittedText(juce::String::fromUTF8(meta.fullName), 56, 5, getWidth() - 122, 18, juce::Justification::centredLeft, 1, 0.78f);

            g.setColour(juce::Colour(0xff929eb0));
            g.setFont(juce::Font(juce::FontOptions(10.0f)));
            g.drawFittedText(juce::String::fromUTF8(meta.subtitle), 46, 24, getWidth() - 56, 15, juce::Justification::centredLeft, 1, 0.75f);

            const bool isMounted = (mountedSlot >= 0);
            const auto pillRect  = juce::Rectangle<float>(r.getRight() - 62.0f, r.getY() + 6.0f, 54.0f, 15.0f);
            g.setColour(isMounted ? juce::Colour(0xff19422b) : juce::Colour(0xff282e38));
            g.fillRoundedRectangle(pillRect, 4.0f);
            g.setColour(isMounted ? juce::Colour(0xff369a60) : juce::Colour(0xff424c5c));
            g.drawRoundedRectangle(pillRect, 4.0f, 0.8f);
            g.setColour(isMounted ? juce::Colour(0xff84ffb5) : juce::Colour(0xff9aa6b8));
            g.setFont(juce::Font(juce::FontOptions(8.6f).withStyle("Bold")));
            g.drawText(isMounted ? ("SLOT " + juce::String(mountedSlot + 1)) : "VER",
                       pillRect.toNearestInt(), juce::Justification::centred, false);
        }

        const BossBD2Sim::PedalMetadata& meta;
        std::function<void(BossBD2Sim::PedalID, bool)> onClicked;
        std::function<void(BossBD2Sim::PedalID, PedalRowComponent*)> onHovered;
        std::function<const juce::Image&(BossBD2Sim::PedalID)>& getImg;

    private:
        int mountedSlot = -1;
        bool isActive   = false;
        bool isSelected = false;
        bool hovered    = false;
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
            g.setFont(juce::Font(juce::FontOptions(9.8f).withStyle("Bold")));
            for (const auto& h : headers)
            {
                g.setColour(juce::Colour(0xff7aa5d6));
                g.drawText(h.title, 10, h.y, getWidth() - 20, 16, juce::Justification::centredLeft, false);
                g.setColour(juce::Colour(0xff2c333f));
                g.drawHorizontalLine(h.y + 16, 10.0f, static_cast<float>(getWidth() - 10));
            }
        }
    };

    void buildRows()
    {
        for (const auto& meta : BossBD2Sim::kPedalCatalog)
        {
            auto* row = ownedRows.add(new PedalRowComponent(
                meta,
                [this](BossBD2Sim::PedalID id, bool isMounted)
                {
                    if (onPedalSelected)
                        onPedalSelected(id, isMounted);
                },
                [this](BossBD2Sim::PedalID id, PedalRowComponent* rowPtr)
                {
                    if (id != BossBD2Sim::PedalID::Empty && rowPtr != nullptr)
                    {
                        hoveredPedal = id;
                        const int cy = getLocalPoint(rowPtr, juce::Point<int>(0, rowPtr->getHeight() / 2)).y;
                        if (onPedalHoverChanged)
                            onPedalHoverChanged(id, cy);
                    }
                    else if (hoveredPedal != BossBD2Sim::PedalID::Empty)
                    {
                        hoveredPedal = BossBD2Sim::PedalID::Empty;
                        if (onPedalHoverChanged)
                            onPedalHoverChanged(BossBD2Sim::PedalID::Empty, 0);
                    }
                },
                getPedalImage));
            rows.push_back(row);
            content.addAndMakeVisible(row);
        }
    }

    void layoutContent(int width)
    {
        content.headers.clear();
        int y = 4;
        content.headers.push_back({ mountedOrder.empty() ? juce::String ("NENHUM PEDAL NA PEDALEIRA")
                                                         : juce::String ("NA PEDALEIRA, NA ORDEM DO SINAL"), y });
        y += 20;
        for (auto* row : rows)
            row->setVisible(false);
        for (auto* row : mountedOrder)
        {
            row->setBounds(8, y, width - 16, 46);
            row->setVisible(true);
            y += 50;
        }
        content.setSize(width, std::max(y + 4, viewport.getHeight()));
    }

    BossBD2Sim::PedalID hoveredPedal = BossBD2Sim::PedalID::Empty;
    juce::TextButton boardBtn;
    juce::TextButton libraryBtn;
    std::vector<PedalRowComponent*> mountedOrder;
    juce::Viewport viewport;
    ContentComponent content;
    juce::OwnedArray<PedalRowComponent> ownedRows;
    std::vector<PedalRowComponent*> rows;
};

} // namespace BossBD2Sim::UI
