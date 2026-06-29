template<typename T>
class SmoothedValue {
    public:
        void reset(double sampleRate, double rampLengthSeconds);
        void setTargetValue(T newTarget) noexcept;
        T    getNextValue() noexcept;
        bool isSmoothing() const noexcept;
    private:
        T current_, target_, step_;
        int countdown_, stepsToTarget_;
};