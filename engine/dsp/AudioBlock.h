template<typename SampleType>
class AudioBlock {
    public:
        AudioBlock(SampleType **channelData, int numChannels, int numSamples);
        SampleType *getChannelPointer(int channel) noexcept;
        int getNumChannels() const noexcept;
        int getNumSamples() const noexcept;
        float getSample(int channel, int index)
        {
            return data[channel][index];
        }
        void setSample(int channel, int index, float value)
        {
            data[channel][index] = value;
        }
        void clear() noexcept;
    private:
        SampleType **data_;
        int numChannels_, numSamples_;
};