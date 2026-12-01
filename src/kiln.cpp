#include "skopin/kiln.hpp"

namespace skopin {

Kiln::Kiln() = default;

Cone Kiln::cone() const {
    return cone_;
}

Door Kiln::door() const {
    return door_;
}

int Kiln::stokes() const {
    return stokes_;
}

std::vector<Ware> Kiln::stack() const {
    std::vector<Ware> result;
    for (const LoadedWare& item : stack_) {
        result.push_back(item.ware);
    }
    return result;
}

void Kiln::open() {
    if (door_ == Door::Open || cone_ == Cone::Glaze) {
        throw KilnError("Cannot open door");
    }
    door_ = Door::Open;
}

void Kiln::close() {
    if (door_ == Door::Closed) {
        throw KilnError("Door is already closed");
    }
    door_ = Door::Closed;
}

void Kiln::fire() {
    if (door_ != Door::Closed || cone_ == Cone::Glaze) {
        throw KilnError("Cannot raise heat");
    }
    for (const LoadedWare& item : stack_) {
        if (item.ware.thickness_mm > kCrackThicknessMm) {
            throw KilnError("Ware is too thick");
        }
        if (cone_ == Cone::Bisque && item.ware.program == Program::Bisque) {
            throw KilnError("Bisque cannot reach glaze heat");
        }
    }

    if (cone_ == Cone::Cold) {
        cone_ = Cone::Bisque;
    } else {
        cone_ = Cone::Glaze;
        for (LoadedWare& item : stack_) {
            item.glazed = true;
        }
    }
    ++stokes_;
}

void Kiln::cool() {
    if (door_ != Door::Closed || cone_ == Cone::Cold) {
        throw KilnError("Cannot lower heat");
    }
    if (cone_ == Cone::Bisque) {
        for (const LoadedWare& item : stack_) {
            if (item.ware.program == Program::Glaze && !item.glazed) {
                throw KilnError("Glaze has not been fired yet");
            }
        }
    }

    if (cone_ == Cone::Glaze) {
        cone_ = Cone::Bisque;
    } else {
        cone_ = Cone::Cold;
    }
    ++stokes_;
}

void Kiln::load(const Ware& ware) {
    if (door_ != Door::Open) {
        throw KilnError("Door is closed");
    }
    if (cone_ == Cone::Glaze ||
        (cone_ == Cone::Bisque && ware.program != Program::Glaze)) {
        throw KilnError("Cannot load at this heat");
    }
    if (validateWare(ware)) {
        throw KilnError("Invalid ware");
    }
    if (ware.kind == WareKind::Sagger && !stack_.empty()) {
        throw KilnError("Sagger needs an empty kiln");
    }
    for (const LoadedWare& item : stack_) {
        if (item.ware.mark == ware.mark) {
            throw KilnError("Duplicate mark");
        }
        if (item.ware.kind == WareKind::Sagger) {
            throw KilnError("Kiln contains a sagger");
        }
    }
    if (!fitsInKiln(stack(), ware)) {
        throw KilnError("Not enough height");
    }
    stack_.push_back({ware, false});
}

void Kiln::unload(const std::string& mark) {
    if (door_ != Door::Open || stack_.empty()) {
        throw KilnError("Cannot unload ware");
    }
    const Ware& top = stack_.back().ware;
    if (top.mark != mark) {
        throw KilnError("Only the top ware can be unloaded");
    }
    if (top.program == Program::Glaze && cone_ != Cone::Cold) {
        throw KilnError("Glaze must cool first");
    }
    stack_.pop_back();
}

}  // namespace skopin
