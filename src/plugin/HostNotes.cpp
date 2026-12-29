// SPDX-License-Identifier: AGPL-3.0-or-later
#include "plugin/HostNotes.hpp"

#include <algorithm>

namespace superjx::plugin
{

namespace
{

constexpr int noteOff = 0x80;
constexpr int controller = 0xB0;
constexpr int programChange = 0xC0;
constexpr int systemStart = 0xF0;
constexpr int dataEntry = 6;
constexpr int fineDataEntry = 38;
constexpr int firstNumber = 96; ///< Data increment, the first of the controllers that carry NRPN and RPN values.
constexpr int lastNumber = 101; ///< RPN number, the last one.

/// Tells whether a message plays the JX-10, and neither changes its sound nor its Patch (RQ-DAW-018).
bool isPlayed(const juce::uint8* bytes, int size) noexcept
{
    constexpr int kindMask = 0xF0;
    const int status = bytes[0];
    if (status < noteOff || status >= systemStart || (status & kindMask) == programChange)
        return false;
    if ((status & kindMask) != controller || size < 2)
        return true;
    const int number = bytes[1];
    return number != dataEntry && number != fineDataEntry && (number < firstNumber || number > lastNumber);
}

} // namespace

// RQ-DAW-014, RQ-DAW-018, RQ-DAW-020, DEC-DAW-013
void HostNotes::add(const juce::MidiBuffer& block) noexcept
{
    hasCalled = true;
    for (const auto message : block)
    {
        Entry entry;
        const auto size = static_cast<std::size_t>(message.numBytes);
        if (size == 0 || size > entry.bytes.size() || !isPlayed(message.data, message.numBytes))
            continue;
        const auto place = places.write(1);
        if (place.blockSize1 + place.blockSize2 == 0)
        {
            hasLost = true;
            continue;
        }
        std::copy_n(message.data, size, entry.bytes.begin());
        entry.size = static_cast<std::uint8_t>(size);
        entries[static_cast<std::size_t>(place.blockSize1 > 0 ? place.startIndex1 : place.startIndex2)] = entry;
    }
}

// DEC-DAW-013
bool HostNotes::isCalled() const noexcept
{
    return hasCalled;
}

// RQ-DAW-018 to RQ-DAW-020, DEC-DAW-013
editor::HostPlayed HostNotes::take()
{
    editor::HostPlayed played;
    played.isIncomplete = hasLost.exchange(false);
    while (places.getNumReady() > 0)
    {
        int first = 0;
        int count = 0;
        int second = 0;
        int secondCount = 0;
        places.prepareToRead(1, first, count, second, secondCount);
        const auto& entry = entries[static_cast<std::size_t>(count > 0 ? first : second)];
        played.messages.emplace_back(entry.bytes.begin(), entry.bytes.begin() + entry.size);
        places.finishedRead(1);
    }
    return played;
}

// RQ-DAW-018: by the reader, so that the writer can go on meanwhile
void HostNotes::forget() noexcept
{
    places.finishedRead(places.getNumReady());
    hasLost = false;
}

} // namespace superjx::plugin
