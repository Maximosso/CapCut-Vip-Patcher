#include "patcher/Signature.hpp"

#include <algorithm>
#include <sstream>
#include <stdexcept>

namespace patcher {

Signature Signature::parse(const std::string& text) {
    Signature signature;
    std::istringstream stream(text);
    std::string token;
    std::size_t index = 0;
    std::vector<std::uint8_t> current;
    std::size_t currentOffset = 0;

    while (stream >> token) {
        if (token == "??") {
            if (!current.empty()) {
                signature.chunks_.push_back({currentOffset, current});
                current.clear();
            }
            ++index;
            continue;
        }
        if (current.empty()) {
            currentOffset = index;
        }
        if (token.size() != 2) {
            throw std::runtime_error("invalid signature token: " + token);
        }
        unsigned long value = std::stoul(token, nullptr, 16);
        current.push_back(static_cast<std::uint8_t>(value));
        ++index;
    }
    if (!current.empty()) {
        signature.chunks_.push_back({currentOffset, current});
    }
    signature.size_ = index;
    if (signature.chunks_.empty()) {
        throw std::runtime_error("empty signature");
    }
    auto best = std::max_element(signature.chunks_.begin(), signature.chunks_.end(),
                                 [](const Chunk& a, const Chunk& b) { return a.bytes.size() < b.bytes.size(); });
    signature.anchorOffset_ = best->offset;
    signature.anchor_ = best->bytes;
    return signature;
}

std::vector<std::size_t> Signature::findAll(const std::vector<std::uint8_t>& data) const {
    std::vector<std::size_t> hits;
    if (anchor_.empty() || data.size() < size_) {
        return hits;
    }
    auto it = data.begin();
    const auto anchorBegin = anchor_.begin();
    const auto anchorEnd = anchor_.end();
    while (true) {
        it = std::search(it, data.end(), anchorBegin, anchorEnd);
        if (it == data.end()) {
            break;
        }
        const std::size_t anchorPos = static_cast<std::size_t>(it - data.begin());
        if (anchorPos >= anchorOffset_) {
            const std::size_t base = anchorPos - anchorOffset_;
            if (base + size_ <= data.size()) {
                bool ok = true;
                for (const auto& chunk : chunks_) {
                    if (!std::equal(chunk.bytes.begin(), chunk.bytes.end(), data.begin() + base + chunk.offset)) {
                        ok = false;
                        break;
                    }
                }
                if (ok) {
                    hits.push_back(base);
                }
            }
        }
        ++it;
    }
    return hits;
}

}
