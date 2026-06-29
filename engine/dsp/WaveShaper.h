template<typename TransferFn>
class WaveShaper: public IAudioProcessor {
    public:
        explicit WaveShaper(TransferFn fn = {}, float inputGain = 1.0f);
        void prepare(const AudioContext &ctx) override;
        void process(AudioBlock<float> &block) override;
        void reset() override;
        void setInputGain(float gain) noexcept;
        TransferFn &getTransferFunction() noexcept;
    private:
        TransferFn transferFn_;
        SmoothedValue<float> inputGain_;
};