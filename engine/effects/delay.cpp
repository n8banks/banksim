#pragma once
#include "IAudioProcessor.h"
#include "AudioBlock.h"
#include "SmoothedValue.h"
#include "DelayLine.h"

class Delay: public IAudioProcessor {
    public:
        void setDelayMs(float ms)       { 
            targetDelayMs_ = ms; 
            currentDelayMs_.setTargetValue(ms);
        }
        void setFeedback(float fb)      { feedback_.setTargetValue(fb); }
        void setMix(float wet)          { mix_.setTargetValue(wet); }

        void prepare(const AudioContext &ctx) override {
            reset();
            sampleRate_ = ctx.sampleRate;
            int maxSamples = static_cast<int>(2.0 * sampleRate_);
            delayLineL_.allocate(maxSamples);
            delayLineR_.allocate(maxSamples);

            feedback_.reset(sampleRate_, 0.2);
            mix_.reset(sampleRate_, 0.2);
            currentDelayMs_.reset(sampleRate_, 0.05);
        }

        void process(AudioBlock<float> &block)
        {
            for (int i = 0; i < block.getNumSamples(); i++)
            {
                float delaySamples = (currentDelayMs_.getNextValue() / 1000.0f
                                    *static_cast<float>(sampleRate_));
                float fb = feedback_.getNextValue();
                float wet = mix_.getNextValue();
                float dry = 1.0 - wet;

                float inL = block.getSample(0, i);
                float delayedL = delayLineL_.read(static_cast<int>(delaySamples));
                delayLineL_.write(inL + delayedL * fb);
                block.setSample(0, i, inL * dry + delayedL * wet );

                float inR = block.getSample(1, i);
                float delayedR = delayLineR_.read(static_cast<int>(delaySamples));
                delayLineR_.write(inL + delayedR * fb);
                block.setSample(1, i, inR * dry + delayedR * wet );   
            }

        }
        
        void reset() override {
            delayLineL_.clear();
            delayLineR_.clear();
        }

        private:
            DelayLine delayLineL_;
            DelayLine delayLineR_;
            SmoothedValue<float> feedback_;
            SmoothedValue<float> mix_;
            SmoothedValue<float> currentDelayMs_;
            float targetDelayMs_ = 250.0f;
            double sampleRate_   = 44100.0;
};