#pragma once

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace patcher {

class Signature {
public:
    Signature() = default;

    static Signature parse(const std::string& text);

    bool empty() const { return size_ == 0; }
    std::size_t size() const { return size_; }

    std::vector<std::size_t> findAll(const std::vector<std::uint8_t>& data) const;

private:
    struct Chunk {
        std::size_t offset = 0;
        std::vector<std::uint8_t> bytes;
    };

    std::vector<Chunk> chunks_;
    std::size_t size_ = 0;
    std::size_t anchorOffset_ = 0;
    std::vector<std::uint8_t> anchor_;
};

}
