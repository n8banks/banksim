template<typename SampleType>
class AudioBlock {
    public:
        AudioBlock(SampleType **channelData, int numChannels, int numSamples);
        SampleType *getChannelPointer(int channel) noexcept;
        int getNumChannels() const noexcept;
        int getNumSamples() const noexcept;
        void clear() noexcept;
    private:
        SampleType **data_;
        int numChannels_, numSamples_;
};