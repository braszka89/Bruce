// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once
#include <cstdlib>
#include <sstream>
#include <string>
#include <vector>

namespace rf_capture {

// Same edge rules as RF Skaner (tdisplay-s3-cc1101-rf):
// segments shorter than 40 us are merged into the previous one,
// a gap longer than 20 ms is stored as 20 ms of carrier-off,
// and a leading idle gap is dropped so the saved wave starts on carrier.
constexpr int kGlitchUs = 40;
constexpr int kMaxSegmentUs = 20000;

inline std::vector<int> normalizeLikeRfScan(const std::vector<int> &durations) {
    std::vector<int> out;
    out.reserve(durations.size());
    for (int duration : durations) {
        if (!duration) continue;
        int magnitude = duration < 0 ? -duration : duration;
        int sign = duration < 0 ? -1 : 1;
        if (magnitude > kMaxSegmentUs) {
            magnitude = kMaxSegmentUs;
            sign = -1;
        }
        if (!out.empty() && magnitude < kGlitchUs) {
            int merged = (out.back() < 0 ? -out.back() : out.back()) + magnitude;
            if (merged > kMaxSegmentUs - 1) merged = kMaxSegmentUs - 1;
            out.back() = out.back() < 0 ? -merged : merged;
            continue;
        }
        if (!out.empty() && ((out.back() < 0) == (sign < 0))) {
            int merged = (out.back() < 0 ? -out.back() : out.back()) + magnitude;
            if (merged > kMaxSegmentUs) merged = kMaxSegmentUs;
            out.back() = sign < 0 ? -merged : merged;
            continue;
        }
        out.push_back(sign * magnitude);
    }
    size_t first = 0;
    while (first < out.size() && out[first] < 0) ++first;
    if (first) out.erase(out.begin(), out.begin() + static_cast<std::ptrdiff_t>(first));
    return out;
}

inline std::vector<int> parseSignedDurations(const std::string &text) {
    std::vector<int> out;
    std::istringstream in(text);
    std::string token;
    while (in >> token) {
        if (token == "RAW_Data:" || token == "Data_RAW:") continue;
        char *end = nullptr;
        long value = std::strtol(token.c_str(), &end, 10);
        if (end == token.c_str() || *end != '\0' || value == 0) continue;
        out.push_back(static_cast<int>(value));
    }
    return out;
}

// Serialize the capture itself, without repeat detection or timing quantization.
// Flipper RAW files allow at most 512 signed durations on each RAW_Data line.
inline std::string rawLines(const std::vector<int> &durations) {
    std::ostringstream out;
    size_t count = 0;
    for (int duration : durations) {
        if (!duration) continue;
        if (count % 512 == 0) {
            if (count) out << '\n';
            out << "RAW_Data:";
        }
        out << ' ' << duration;
        ++count;
    }
    if (count) out << '\n';
    return out.str();
}

inline std::string rawLinesLikeRfScan(const std::vector<int> &durations) {
    return rawLines(normalizeLikeRfScan(durations));
}

} // namespace rf_capture
