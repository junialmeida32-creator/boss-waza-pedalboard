#pragma once

#include "../DSP/PedalID.h"

#include <functional>
#include <juce_gui_basics/juce_gui_basics.h>

namespace BossBD2Sim::UI
{

/**
 * @brief Dashed empty-slot card shown when a modular slot holds PedalID::Empty.
 */
class EmptySlotCard final : public juce::Component
{
public:
    explicit EmptySlotCard(int slotIdx) : slotIndex(slotIdx)
    {
        setMouseCursor(juce::MouseCursor::PointingHandCursor);
        setWantsKeyboardFocus(false);
    }

    void setDragHighlighted(bool highlight)
    {
        if (dragHighlight != highlight)
        {
            dragHighlight = highlight;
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

    void mouseUp(const juce::MouseEvent& e) override
    {
        if (getLocalBounds().contains(e.getPosition()) && onClicked)
            onClicked(slotIndex);
    }

    void paint(juce::Graphics& g) override
    {
        const auto bounds = getLocalBounds().toFloat().reduced(4.0f, 4.0f);

        // Semi-transparent backing so the patch cable passing underneath remains visibly traced
        g.setColour(dragHighlight ? juce::Colour(0x442a68c8)
                                  : (hovered ? juce::Colour(0x55222933) : juce::Colour(0x3a14181e)));
        g.fillRoundedRectangle(bounds, 10.0f);

        // Dashed perimeter border
        juce::Path borderPath;
        borderPath.addRoundedRectangle(bounds, 10.0f);
        static constexpr float kDashLengths[2] = { 6.0f, 5.0f };
        juce::Path dashed;
        juce::PathStrokeType(dragHighlight ? 2.2f : 1.4f).createDashedStroke(dashed, borderPath, kDashLengths, 2);

        g.setColour(dragHighlight ? juce::Colour(0xff66b3ff)
                                  : (hovered ? juce::Colour(0xff6b7c94) : juce::Colour(0xff424c5c)));
        g.fillPath(dashed);

        // Slot number pill at top
        g.setColour(juce::Colour(0xff7f8a9c));
        g.setFont(juce::Font(juce::FontOptions(9.5f).withStyle("Bold")));
        g.drawText("SLOT " + juce::String(slotIndex + 1),
                   juce::Rectangle<int>(0, 12, getWidth(), 14),
                   juce::Justification::centred, false);

        // Center "+ Add Pedal" pill
        const auto pill = bounds.withSizeKeepingCentre(112.0f, 30.0f);
        g.setColour(hovered || dragHighlight ? juce::Colour(0xff263448) : juce::Colour(0xff1c2129));
        g.fillRoundedRectangle(pill, 6.0f);
        g.setColour(hovered || dragHighlight ? juce::Colour(0xff68adff) : juce::Colour(0xff434d5e));
        g.drawRoundedRectangle(pill, 6.0f, 1.0f);

        g.setColour(hovered || dragHighlight ? juce::Colour(0xffe6f2ff) : juce::Colour(0xffb5c0cf));
        g.setFont(juce::Font(juce::FontOptions(11.0f).withStyle("Bold")));
        g.drawText("+ Adicionar pedal", pill.toNearestInt(), juce::Justification::centred, false);
    }

    std::function<void(int)> onClicked;

private:
    int slotIndex     = 0;
    bool hovered      = false;
    bool dragHighlight = false;
};

/**
 * @brief Floating vector mini-bar shown on hover at the top of an occupied modular slot:
 *        [Solo]  [Move/Swap drag handle]  [Remove (x)]
 */
class SlotHoverBar final : public juce::Component
{
public:
    explicit SlotHoverBar(int slotIdx) : slotIndex(slotIdx)
    {
        addAndMakeVisible(soloBtn);
        addAndMakeVisible(moveBtn);
        addAndMakeVisible(removeBtn);

        soloBtn.setTooltip(juce::String::fromUTF8("ABRIR SOZINHO\nAbre este pedal sozinho, em tela cheia."));
        moveBtn.setTooltip(juce::String::fromUTF8("MOVER\nArraste para trocar de slot (ou clique para mover)."));
        removeBtn.setTooltip(juce::String::fromUTF8("TIRAR\nTirar da pedaleira."));

        soloBtn.onClick = [this]
        {
            if (onSolo)
                onSolo(slotIndex);
        };
        moveBtn.onClick = [this]
        {
            if (onMoveClicked)
                onMoveClicked(slotIndex);
        };
        moveBtn.onDragStarted = [this]
        {
            if (auto* dnd = juce::DragAndDropContainer::findParentDragContainerFor(this))
                dnd->startDragging("slot:" + juce::String(slotIndex), this);
        };
        removeBtn.onClick = [this]
        {
            if (onRemove)
                onRemove(slotIndex);
        };
    }

    void paint(juce::Graphics& g) override
    {
        const auto r = getLocalBounds().toFloat();
        g.setColour(juce::Colour(0xeb14181f));
        g.fillRoundedRectangle(r, 6.0f);
        g.setColour(juce::Colour(0xff4c596e));
        g.drawRoundedRectangle(r.reduced(0.5f), 6.0f, 1.0f);
    }

    void resized() override
    {
        const int btnW = 28;
        const int btnH = getHeight() - 4;
        soloBtn.setBounds(3, 2, btnW, btnH);
        moveBtn.setBounds(33, 2, btnW, btnH);
        removeBtn.setBounds(63, 2, btnW, btnH);
    }

    std::function<void(int)> onSolo;
    std::function<void(int)> onMoveClicked;
    std::function<void(int)> onRemove;

private:
    enum class IconKind { Solo, Move, Remove };

    class IconActionButton final : public juce::Component
    {
    public:
        explicit IconActionButton(IconKind k, juce::Colour accentCol)
            : kind(k), accent(accentCol)
        {
            setMouseCursor(k == IconKind::Move ? juce::MouseCursor::DraggingHandCursor
                                               : juce::MouseCursor::PointingHandCursor);
        }

        void setTooltip(const juce::String&) {} // tooltip optional

        void mouseEnter(const juce::MouseEvent&) override { hovered = true; repaint(); }
        void mouseExit(const juce::MouseEvent&) override  { hovered = false; repaint(); }
        void mouseDown(const juce::MouseEvent&) override  { dragFired = false; pressed = true; repaint(); }

        void mouseDrag(const juce::MouseEvent& e) override
        {
            if (kind == IconKind::Move && !dragFired && e.getDistanceFromDragStart() > 4)
            {
                dragFired = true;
                pressed   = false;
                if (onDragStarted)
                    onDragStarted();
            }
        }

        void mouseUp(const juce::MouseEvent& e) override
        {
            const bool inside = getLocalBounds().contains(e.getPosition());
            pressed = false;
            repaint();
            if (!dragFired && inside && onClick)
                onClick();
            dragFired = false;
        }

        void paint(juce::Graphics& g) override
        {
            const auto b = getLocalBounds().toFloat().reduced(1.0f);
            if (hovered || pressed)
            {
                g.setColour(pressed ? juce::Colour(0xff343f50) : juce::Colour(0xff252c38));
                g.fillRoundedRectangle(b, 4.0f);
            }

            const float cx = b.getCentreX();
            const float cy = b.getCentreY();
            g.setColour(hovered ? accent : juce::Colour(0xffc9d3e2));

            juce::Path p;
            if (kind == IconKind::Solo)
            {
                // Vector expand / solo frame icon
                p.addRoundedRectangle(cx - 5.0f, cy - 4.0f, 10.0f, 8.0f, 1.5f);
                g.strokePath(p, juce::PathStrokeType(1.3f));
                g.fillEllipse(cx - 1.5f, cy - 1.5f, 3.0f, 3.0f);
            }
            else if (kind == IconKind::Move)
            {
                // Vector 4-way swap / move arrows
                p.startNewSubPath(cx - 5.5f, cy);
                p.lineTo(cx + 5.5f, cy);
                p.startNewSubPath(cx - 3.5f, cy - 2.2f);
                p.lineTo(cx - 5.5f, cy);
                p.lineTo(cx - 3.5f, cy + 2.2f);
                p.startNewSubPath(cx + 3.5f, cy - 2.2f);
                p.lineTo(cx + 5.5f, cy);
                p.lineTo(cx + 3.5f, cy + 2.2f);
                g.strokePath(p, juce::PathStrokeType(1.4f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
            }
            else // Remove (X)
            {
                p.startNewSubPath(cx - 3.8f, cy - 3.8f);
                p.lineTo(cx + 3.8f, cy + 3.8f);
                p.startNewSubPath(cx + 3.8f, cy - 3.8f);
                p.lineTo(cx - 3.8f, cy + 3.8f);
                g.strokePath(p, juce::PathStrokeType(1.6f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
            }
        }

        std::function<void()> onClick;
        std::function<void()> onDragStarted;

    private:
        IconKind kind;
        juce::Colour accent;
        bool hovered   = false;
        bool pressed   = false;
        bool dragFired = false;
    };

    int slotIndex = 0;
    IconActionButton soloBtn   { IconKind::Solo,   juce::Colour(0xff7ec4ff) };
    IconActionButton moveBtn   { IconKind::Move,   juce::Colour(0xff9ee6b8) };
    IconActionButton removeBtn { IconKind::Remove, juce::Colour(0xffff8a8a) };
};

} // namespace BossBD2Sim::UI
