#pragma once

#include "inject/IInputBackend.h"

namespace pastelkeys {

// Used when no injection backend is available. Never crashes; reports why.
class NullBackend : public IInputBackend {
public:
    explicit NullBackend(QString reason) : reason_(std::move(reason)) {}

    bool start() override { return false; }
    bool isAvailable() const override { return false; }
    QString unavailableReason() const override { return reason_; }
    bool isReady() const override { return false; }
    bool tapChar(QChar) override { return false; }
    bool tapCombo(const Modifiers&, int) override { return false; }
    void releaseAll() override {}

private:
    QString reason_;
};

} // namespace pastelkeys
