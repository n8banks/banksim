#pragma once
#include "IAudioProcessor.h"
#include "AudioBlock.h"
#include "SmoothedValue.h"
#include "DelayLine.h"

class Delay: public IAudioProcessor {
    public:
        void setDelayMs(float ms)       { targetDelayMs_ = ms; }
        void setFeedback(float fb)      { feedback_.setTargetValue(fb); }
        void setMix(float wet)          { mix_.setTargetValue(wet); }
        void prepare(const AudioContext& ctx) override {}
        void process(AudioBlock<float>& block) override {}
        void reset() override {}




        private:
    DelayLine delayLineL_;
    DelayLine delayLineR_;
    SmoothedValue<float> feedback_;
    SmoothedValue<float> mix_;
    SmoothedValue<float> currentDelayMs_;
    float targetDelayMs_ = 250.0f;
    double sampleRate_   = 44100.0;
};