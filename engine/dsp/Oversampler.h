#include <vector>
#include "IAudioProcessor.h"
#include "AudioContext.h"
#include "AudioBlock.h"
class Oversampler : public IAudioProcessor {
public:
    Oversampler(IAudioProcessor& inner, int factor = 2);
    void prepare(const AudioContext& ctx) override;
    void process(AudioBlock<float>& block) override;
    void reset() override;
    int  getLatencySamples() const noexcept override;
private:
    IAudioProcessor& inner_;
    int factor_;
    std::vector<float> upsampledBuffer_;
    std::vector<float> upsampleState_;
    std::vector<float> downsampleState_;
    static constexpr std::array<float, 12> kHalfBandCoeffs = {};
    void upsample  (const float* in,  float* out, int n) noexcept;
    void downsample(const float* in,  float* out, int n) noexcept;
};