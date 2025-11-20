#include "PlayerStream.hpp"
#include <stdexcept>

VectorPlayerStream::VectorPlayerStream(const std::vector<Player>& players)
    : data_(players), index_(0)
{
}

Player VectorPlayerStream::nextPlayer()
{
    if (index_ >= data_.size()) {
        throw std::runtime_error("No more players in the stream");
    }
    return data_[index_++];
}

size_t VectorPlayerStream::remaining() const
{
    return data_.size() - index_;
}
