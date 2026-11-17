#pragma once
#include <algorithm>
#include <cmath>
#include <vector>

// Shuffle profiles. A "pair" is two grid steps (two 16ths or two 8ths).
// The ratio is where the second step of the pair lands: 0.50 = straight,
// 0.667 = triplet, 0.75 = dotted. Clock ticks inside the pair are stretched /
// squeezed so the receiving machine's own sequencer swings.
// Stepped tables are approximations of classic machine feels — edit freely.
namespace swing
{
struct Profile
{
    const char* name;
    double pairLen;            // quarter notes per pair: 0.5 = 16th swing, 1.0 = 8th swing
    double maxRatio;           // continuous profiles: ratio at 100 %
    double step;               // continuous profiles: snap size (0 = smooth)
    std::vector<double> table; // stepped profiles: knob walks through these values
};

inline const std::vector<Profile>& profiles()
{
    static const std::vector<Profile> list {
        { "Linear 16",     0.5, 0.75,       0.0,  {} },
        { "MP 1% 16",      0.5, 0.75,       0.01, {} },
        { "12-Bit 6-Step", 0.5, 0.0,        0.0,  { 0.50, 0.54, 0.58, 0.63, 0.67, 0.71 } },
        { "TR 7-Step",     0.5, 0.0,        0.0,  { 0.50, 0.54, 0.58, 0.62, 0.66, 0.70, 0.75 } },
        { "Linear 8",      1.0, 0.75,       0.0,  {} },
        { "8th 6-Step",    1.0, 0.0,        0.0,  { 0.50, 0.54, 0.58, 0.63, 0.67, 0.71 } },
        { "To Triplet",    0.5, 2.0 / 3.0,  0.0,  {} },
    };
    return list;
}

inline const Profile& get (int index)
{
    const auto& l = profiles();
    return l[(size_t) std::clamp (index, 0, (int) l.size() - 1)];
}

inline double ratioFor (int profileIndex, double amount01)
{
    const auto& p = get (profileIndex);
    amount01 = std::clamp (amount01, 0.0, 1.0);

    if (! p.table.empty())
        return p.table[(size_t) std::lround (amount01 * double (p.table.size() - 1))];

    double r = 0.5 + amount01 * (p.maxRatio - 0.5);
    if (p.step > 0.0)
        r = std::round (r / p.step) * p.step;
    return r;
}

// Straight position (quarters) -> swung position (quarters). Monotonic for 0 < ratio < 1.
inline double warp (double ppq, double ratio, double pairLen)
{
    const double x    = ppq / pairLen;
    const double pair = std::floor (x);
    const double ph   = x - pair;
    const double w    = ph < 0.5 ? ph * 2.0 * ratio
                                 : ratio + (ph - 0.5) * 2.0 * (1.0 - ratio);
    return (pair + w) * pairLen;
}

inline bool onBoundary (double ppq, double pairLen)
{
    const double x = ppq / pairLen;
    return std::abs (x - std::round (x)) < 1.0e-6;
}
} // namespace swing
