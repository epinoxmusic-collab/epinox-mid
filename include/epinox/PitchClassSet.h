// EPINOX MIDI - Music Theory Engine: conjunto de classes de altura (0..11) em bitmask.
#pragma once

#include <cstdint>
#include <initializer_list>
#include <vector>

namespace epinox::theory {

class PitchClassSet {
public:
    constexpr PitchClassSet() = default;
    constexpr explicit PitchClassSet(std::uint16_t mask) : bits_(mask & 0x0FFF) {}
    PitchClassSet(std::initializer_list<int> pcs) {
        for (int pc : pcs) bits_ |= static_cast<std::uint16_t>(1u << wrap(pc));
    }

    static constexpr int wrap(int pc) { return ((pc % 12) + 12) % 12; }

    constexpr bool contains(int pc) const { return (bits_ >> wrap(pc)) & 1u; }
    constexpr int count() const {
        int n = 0;
        for (int i = 0; i < 12; ++i) n += (bits_ >> i) & 1u;
        return n;
    }
    constexpr std::uint16_t mask() const { return bits_; }

    PitchClassSet transposed(int semitones) const {
        PitchClassSet r;
        for (int i = 0; i < 12; ++i)
            if (contains(i)) r.bits_ |= static_cast<std::uint16_t>(1u << wrap(i + semitones));
        return r;
    }

    PitchClassSet inverted(int axis = 0) const {  // i -> axis - i (mod 12)
        PitchClassSet r;
        for (int i = 0; i < 12; ++i)
            if (contains(i)) r.bits_ |= static_cast<std::uint16_t>(1u << wrap(axis - i));
        return r;
    }

    std::vector<int> toVector() const {
        std::vector<int> v;
        for (int i = 0; i < 12; ++i)
            if (contains(i)) v.push_back(i);
        return v;
    }

    friend constexpr bool operator==(PitchClassSet a, PitchClassSet b) { return a.bits_ == b.bits_; }
    friend constexpr bool operator!=(PitchClassSet a, PitchClassSet b) { return a.bits_ != b.bits_; }

private:
    std::uint16_t bits_ = 0;
};

}  // namespace epinox::theory
