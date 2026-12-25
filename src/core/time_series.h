// SPDX-FileCopyrightText: 2026 Sergey Smirnov
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <algorithm>
#include <cstdint>
#include <utility>
#include <vector>

namespace groundseen {

// Samples of one kind, always sorted by their timestampUs field.
template <typename Sample>
class TimeSeries
{
public:
    void append(Sample sample)
    {
        // Samples normally arrive in order. The clock of the recording computer
        // may still jump back, and searching needs sorted data.
        m_samples.insert(firstAfter(sample.timestampUs), std::move(sample));
    }

    // The last sample at or before the given moment, or nullptr.
    [[nodiscard]] const Sample *latestAt(std::int64_t timestampUs) const
    {
        const auto next = firstAfter(timestampUs);
        return next == m_samples.begin() ? nullptr : &*std::prev(next);
    }

    // The newest sample, to complete data that arrives in parts. The time must not be changed.
    [[nodiscard]] Sample *newest() { return m_samples.empty() ? nullptr : &m_samples.back(); }

    [[nodiscard]] const std::vector<Sample> &samples() const { return m_samples; }

private:
    auto firstAfter(std::int64_t timestampUs) const
    {
        return std::upper_bound(
            m_samples.begin(), m_samples.end(), timestampUs,
            [](std::int64_t value, const Sample &sample) { return value < sample.timestampUs; });
    }

    std::vector<Sample> m_samples;
};

} // namespace groundseen
