#pragma once

#include <array>
#include <atomic>
#include <cstdint>

namespace ColorMap
{

/**
 * Audio-thread-owned set of active MIDI notes (0-127).
 * MIDI Note On/Off updates happen only on the audio thread.
 * GUI may observe via atomic snapshot bitfields (read-only).
 */
class MidiNoteSet
{
public:
    MidiNoteSet() = default;

    void clear() noexcept;
    void noteOn (int midiNote, float velocity = 1.0f) noexcept;
    void noteOff (int midiNote) noexcept;

    bool isActive (int midiNote) const noexcept;
    int  countActive() const noexcept;

    /** Bit i of word[n] corresponds to MIDI note n*64+i (two 64-bit words cover 128 notes). */
    void snapshotBits (std::array<std::uint64_t, 2>& out) const noexcept;

    /** Publish a packed snapshot for GUI / visualization observers. */
    void publishAtomicSnapshot() noexcept;
    std::array<std::uint64_t, 2> loadAtomicSnapshot() const noexcept;

private:
    std::array<bool, 128> active {};
    std::array<float, 128> velocities {};
    int activeCount = 0;

    std::atomic<std::uint64_t> snap0 { 0 };
    std::atomic<std::uint64_t> snap1 { 0 };
};

} // namespace ColorMap
