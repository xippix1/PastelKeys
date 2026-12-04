#pragma once

namespace pastelkeys {

enum class Layer { Letters, Numbers, Symbols };

// Shared state machine for every sticky modifier. One tap makes the modifier
// apply to the next key; a second tap latches it; a third tap turns it off.
enum class ModifierState { Off, OneShot, Latched };

enum class Modifier { Shift, Ctrl, Alt, Super };

// Pure keyboard modifier/layer state machine. No Qt GUI dependencies, which
// keeps it cheap to unit-test and safe to use from the UI thread.
class KeyboardState {
public:
    Layer layer() const { return layer_; }
    ModifierState shift() const { return shift_; }
    ModifierState ctrl() const { return ctrl_; }
    ModifierState alt() const { return alt_; }
    ModifierState super() const { return super_; }
    bool caps() const { return caps_; }

    ModifierState state(Modifier modifier) const {
        switch (modifier) {
        case Modifier::Shift: return shift_;
        case Modifier::Ctrl:  return ctrl_;
        case Modifier::Alt:   return alt_;
        case Modifier::Super: return super_;
        }
        return ModifierState::Off;
    }

    bool shiftActive() const { return shift_ != ModifierState::Off; }
    bool ctrlActive() const { return ctrl_ != ModifierState::Off; }
    bool altActive() const { return alt_ != ModifierState::Off; }
    bool superActive() const { return super_ != ModifierState::Off; }

    bool anyModifierActive() const {
        return shiftActive() || ctrlActive() || altActive() || superActive();
    }

    // Letters are uppercase when exactly one of Shift/Caps is active.
    bool lettersUpper() const { return shiftActive() != caps_; }

    // Modifier cycle: Off -> OneShot -> Latched -> Off.
    void tapModifier(Modifier modifier) {
        ModifierState& state = stateFor(modifier);
        switch (state) {
        case ModifierState::Off:     state = ModifierState::OneShot; break;
        case ModifierState::OneShot: state = ModifierState::Latched; break;
        case ModifierState::Latched: state = ModifierState::Off; break;
        }
    }

    void tapShift() { tapModifier(Modifier::Shift); }
    void tapCtrl() { tapModifier(Modifier::Ctrl); }
    void tapAlt() { tapModifier(Modifier::Alt); }
    void tapSuper() { tapModifier(Modifier::Super); }

    void tapCaps() { caps_ = !caps_; }

    // Layer cycle: Letters -> Numbers -> Symbols -> Letters. Any sticky
    // modifier is cleared so a layer switch cannot leave Ctrl/Alt/Super latched
    // by accident; Caps is a persistent lock and is preserved.
    void nextLayer() {
        switch (layer_) {
        case Layer::Letters: layer_ = Layer::Numbers; break;
        case Layer::Numbers: layer_ = Layer::Symbols; break;
        case Layer::Symbols: layer_ = Layer::Letters; break;
        }
        resetModifiers();
    }

    // Consume every one-shot modifier after a key press. Latched modifiers stay
    // active until tapped off.
    void consumeOneShot() {
        clearIfOneShot(shift_);
        clearIfOneShot(ctrl_);
        clearIfOneShot(alt_);
        clearIfOneShot(super_);
    }

    // Safety valve used on hide/quit and by the tray "Reset modifiers" action.
    void resetModifiers() {
        shift_ = ModifierState::Off;
        ctrl_ = ModifierState::Off;
        alt_ = ModifierState::Off;
        super_ = ModifierState::Off;
    }

    void setLayer(Layer l) { layer_ = l; }
    void setModifier(Modifier modifier, ModifierState state) {
        stateFor(modifier) = state;
    }
    void setShift(ModifierState s) { shift_ = s; }
    void setCaps(bool on) { caps_ = on; }

private:
    static void clearIfOneShot(ModifierState& state) {
        if (state == ModifierState::OneShot)
            state = ModifierState::Off;
    }

    ModifierState& stateFor(Modifier modifier) {
        switch (modifier) {
        case Modifier::Shift: return shift_;
        case Modifier::Ctrl:  return ctrl_;
        case Modifier::Alt:   return alt_;
        case Modifier::Super: return super_;
        }
        return shift_;
    }

    Layer layer_ = Layer::Letters;
    ModifierState shift_ = ModifierState::Off;
    ModifierState ctrl_ = ModifierState::Off;
    ModifierState alt_ = ModifierState::Off;
    ModifierState super_ = ModifierState::Off;
    bool caps_ = false;
};

} // namespace pastelkeys
