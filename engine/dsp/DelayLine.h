#pragma once
#include <vector>
#include <cstddef>
#include <cassert>

class DelayLine {
    public:
        void allocate(int maxDelaySamples)
        {
            maxDelay_ = maxDelaySamples;
            buffer_ = std::make_unique<float[]>(maxDelay_);
            clear();
        }

        void clear() noexcept {
            std::memset(buffer_.get(), 0, sizeof(float) * maxDelay_);
            writeIndex_ = 0;
        }
 
        void write (float val, int delaySampleNum) noexcept
        {
            buffer_[writeIndex_] = val;
            if(writeIndex_++ >= maxDelay_)
                writeIndex_ = 0;
        }

        float read(int delaySamples) const noexcept
        {
            assert(delaySamples > 0 && delaySamples < maxDelay_);
            int readIndex = writeIndex_ - delaySamples;
            if (readIndex < 0)
            {
                readIndex += maxDelay_;
            }
            return buffer_[readIndex];
        }

        float readFractional(float delaySamples) const noexcept
        {
            int d = static_cast<int>(delaySamples);
            float frac = delaySamples - static_cast<float>(d);
            return read(d) + frac * (read(d+1) - read(d));
        }
        
        int maxDelaySamples() const noexcept {return maxDelay_;}

    private:
        std::unique_ptr<float[]> buffer_;
        int writeIndex_ = 0;
        int maxDelay_ = 0;
};