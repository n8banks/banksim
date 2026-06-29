// these are not functions because wavetable needs to call with T
// they are called functors, and allow us to call a 'function' without needing to add extra arguments
// no base class bc inheritence adds a vtable pointer to each instance w no benefit
// WaveShaper<T> gives compile time polymorphism w/ 0 runtime overhead


struct HardClip {
    float threshold = 1.0f;
    float operator()(float x) const noexcept;
    // std::clamp(x, -threshold, threshold)
};

struct SoftClip {
    float drive = 1.0f;
    float operator()(float x) const noexcept;
    // std::tanh(drive *x)
};

struct AsymmetricClip {};
struct FoldBack{};

