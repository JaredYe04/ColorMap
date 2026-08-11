#include "Music/MidiNoteSet.h"

namespace ColorMap
{

void MidiNoteSet::clear() noexcept
{
    active.fill (false);
    velocities.fill (0.0f);
    activeCount = 0;
    publishAtomicSnapshot();
}

void MidiNoteSet::noteOn (int midiNote, float velocity) noexcept
{
    if (midiNote < 0 || midiNote > 127)
        return;

    if (! active[static_cast<size_t> (midiNote)])
    {
        active[static_cast<size_t> (midiNote)] = true;
        ++activeCount;
    }

    velocities[static_cast<size_t> (midiNote)] = velocity;
    publishAtomicSnapshot();
}

void MidiNoteSet::noteOff (int midiNote) noexcept
{
    if (midiNote < 0 || midiNote > 127)
        return;

    if (active[static_cast<size_t> (midiNote)])
    {
        active[static_cast<size_t> (midiNote)] = false;
        velocities[static_cast<size_t> (midiNote)] = 0.0f;
        --activeCount;
    }

    publishAtomicSnapshot();
}

bool MidiNoteSet::isActive (int midiNote) const noexcept
{
    if (midiNote < 0 || midiNote > 127)
        return false;
    return active[static_cast<size_t> (midiNote)];
}

int MidiNoteSet::countActive() const noexcept
{
    return activeCount;
}

void MidiNoteSet::snapshotBits (std::array<std::uint64_t, 2>& out) const noexcept
{
    out[0] = 0;
    out[1] = 0;
    for (int n = 0; n < 128; ++n)
    {
        if (active[static_cast<size_t> (n)])
        {
            const int word = n >> 6;
            const int bit  = n & 63;
            out[static_cast<size_t> (word)] |= (std::uint64_t { 1 } << bit);
        }
    }
}

void MidiNoteSet::publishAtomicSnapshot() noexcept
{
    std::array<std::uint64_t, 2> bits {};
    snapshotBits (bits);
    snap0.store (bits[0], std::memory_order_relaxed);
    snap1.store (bits[1], std::memory_order_relaxed);
}

std::array<std::uint64_t, 2> MidiNoteSet::loadAtomicSnapshot() const noexcept
{
    return {
        snap0.load (std::memory_order_relaxed),
        snap1.load (std::memory_order_relaxed)
    };
}

} // namespace ColorMap
