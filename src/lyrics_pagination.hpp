#pragma once

#include <algorithm>
#include <cstddef>
#include <cwctype>
#include <string>
#include <string_view>
#include <vector>

namespace kg {

inline std::vector<std::wstring> SplitLyricPages(std::wstring_view text,
                                                 std::size_t preferredCharacters = 96) {
    preferredCharacters = std::max<std::size_t>(24, preferredCharacters);
    std::vector<std::wstring> words;
    std::wstring word;
    for (const wchar_t character : text) {
        if (std::iswspace(character)) {
            if (!word.empty()) {
                words.push_back(std::move(word));
                word.clear();
            }
        } else {
            word.push_back(character);
        }
    }
    if (!word.empty()) words.push_back(std::move(word));

    std::vector<std::wstring> pages;
    std::wstring page;
    auto flushPage = [&] {
        if (!page.empty()) {
            pages.push_back(std::move(page));
            page.clear();
        }
    };
    for (const auto& currentWord : words) {
        if (currentWord.size() > preferredCharacters) {
            flushPage();
            for (std::size_t offset = 0; offset < currentWord.size(); offset += preferredCharacters)
                pages.push_back(currentWord.substr(offset, preferredCharacters));
            continue;
        }
        const std::size_t required = page.empty() ? currentWord.size()
                                                  : page.size() + 1 + currentWord.size();
        if (required > preferredCharacters) flushPage();
        if (!page.empty()) page.push_back(L' ');
        page += currentWord;
    }
    flushPage();
    if (pages.empty()) pages.emplace_back();
    return pages;
}

inline std::size_t LyricPageAt(const std::vector<std::wstring>& pages, double start,
                               double end, double seconds) noexcept {
    if (pages.size() <= 1 || end <= start) return 0;
    const double progress = std::clamp((seconds - start) / (end - start), 0.0, 1.0);
    std::size_t totalWeight = 0;
    for (const auto& page : pages) totalWeight += std::max<std::size_t>(1, page.size());
    const double position = progress * static_cast<double>(totalWeight);
    std::size_t cumulative = 0;
    for (std::size_t index = 0; index < pages.size(); ++index) {
        cumulative += std::max<std::size_t>(1, pages[index].size());
        if (position < static_cast<double>(cumulative) || index + 1 == pages.size()) return index;
    }
    return pages.size() - 1;
}

inline double LyricPageBoundary(const std::vector<std::wstring>& pages, std::size_t boundary,
                                double start, double end) noexcept {
    if (pages.empty() || boundary == 0) return start;
    if (boundary >= pages.size()) return end;
    std::size_t totalWeight = 0;
    std::size_t precedingWeight = 0;
    for (std::size_t index = 0; index < pages.size(); ++index) {
        const std::size_t weight = std::max<std::size_t>(1, pages[index].size());
        totalWeight += weight;
        if (index < boundary) precedingWeight += weight;
    }
    if (totalWeight == 0) return start;
    return start + (end - start) * static_cast<double>(precedingWeight) /
                       static_cast<double>(totalWeight);
}

} // namespace kg
