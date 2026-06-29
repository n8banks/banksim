#include "AudioContext.h"
#include "AudioBlock.h"

// set to 0 to ensure concrete classes implement these methods

// prepare allocates everything (delay line, buffer, filter state arr)
// process apply DSP to block of samples, 1500/second 0 allocations allowed here
// reset clears all internal state (delay buffs, filter history ) back to 0 called when playback stops or user hits stop

class IAudioProcessor {
    public:
        virtual ~IAudioProcessor() = default;
        virtual void prepare(const AudioContext &ctx) = 0;
        virtual void process(AudioBlock<float>& block) = 0;
        virtual void reset();
        virtual int getLatencySamples() const noexcept { return 0; };
};