# CortexRack — Technical Architecture & Business Blueprint

> **Core Objective:** Map the complete lifecycle of a boutique digital guitar pedal — from white-box circuit modeling in SPICE, through bare-metal ARM Cortex optimization, across the boutique builder collaboration pipeline, and into a dual-revenue marketplace ecosystem.

---

## Document Map

| Phase | Title | Deliverable |
|---|---|---|
| **1A** | Algorithm Design & Prototyping | SPICE-validated C++ model, harmonic ratios within 1dB |
| **1B** | Embedded Optimization — The Squeeze | FPU-optimized callback under 1.28M cycles/block |
| **1C** | Cortex Hardware Deployment | Standalone pedal: I2S + DMA + real-time DSP chain |
| **2A** | Boutique Builder Ingestion | NDA signed, hardware received, baseline recordings made |
| **2B** | Modeling & A/B Verification | ABX panel pass + automated harmonic gate + builder sign-off |
| **2C** | IP Agreement & Revenue Share | Digital clone live, royalty structure active |
| **3A** | Dual Marketplace Architecture | VST/AU store + hardware ecosystem, two revenue streams |
| **3B** | Platform Infrastructure | Auth, secure delivery, OTA firmware, unified profile API |

---

# PHASE 1 — The Technical Pipeline

## Phase 1A — Algorithm Design & Prototyping

The white-box modeling pipeline begins with a physical schematic and ends with a validated C++ difference equation. Each stage gates the next — no proceeding until output matches reference within tolerance.

---

### Stage 1 — Schematic Decomposition

Decompose the circuit into a directed signal graph, classifying each element:

| Class | Examples | Modeling Tool | SDK Primitive |
|---|---|---|---|
| Linear passive | R, C, L networks, passive tone stacks | State-Space MNA | BiquadFilter chain |
| Linear active | Ideal op-amp gain stages | State-Space / ABCD matrix | Gain + BiquadFilter |
| Memoryless nonlinear | Silicon/Ge diodes, BJT saturation | SPICE I/O curve + LUT or polynomial | `WaveShaper<T>` |
| Memory nonlinear | JFET compression, BBD stages | State-Space + time-varying coefficients | WaveShaper + DelayLine + SmoothedValue |
| Time-based | Spring reverb, BBD chorus | WDF or comb/all-pass cascade | DelayLine composition |

---

### Stage 2 — SPICE Simulation Protocol

Three simulation runs are mandatory for every circuit:

**Run 1 — `.AC` sweep 20Hz–20kHz**
Extracts the linear frequency response. Identifies all poles and zeros. The -3dB frequencies and Q values become biquad target parameters. Save raw data as CSV — this is the validation reference for your C++ output.

**Run 2 — `.TRAN` at 3 drive levels**
Feed a 1kHz sine at 50%, 100%, and 150% of rated input. Plot the output waveform. For a diode clipper, asymmetric knee shapes on each half-cycle define the transfer function target. Overlay all three drive levels to characterize how the knee hardens under increasing input.

**Run 3 — `.FOUR` harmonic analysis**
At clipping threshold, run a Fourier decomposition. Record the relative levels of harmonics H2 through H7. This is the gold standard for tonal accuracy — your C++ model must reproduce these ratios within 1dB, or the pedal will sound wrong even with a correct frequency response.

> **Validation Gate:** Save all three SPICE outputs as reference files before proceeding to mathematical modeling. Every subsequent DSP iteration validates against these files — not subjective listening, not the original hardware.

---

### Stage 3 — Mathematical Modeling

Apply Modified Nodal Analysis (MNA) to the linear subgraph. State variables are capacitor voltages and inductor currents — the energy-storing elements that give the circuit its memory of past inputs.

**Continuous-time State-Space form:**
```
x'(t) = A x(t) + B u(t)    |    x = [V_C1, V_C2, I_L...]
y(t)  = C x(t) + D u(t)    |    u = input voltage, y = output node voltage
```

**Bilinear Transform (Tustin) discretization** — `s = 2fs(z-1)/(z+1)`:
```
A_d = (I - A*T/2)^-1 * (I + A*T/2)
B_d = (I - A*T/2)^-1 * B*T              (T = 1/sampleRate, computed once at prepare())
```

Nonlinear elements (diodes) are decoupled from the linear State-Space and handled separately via their I-V characteristic evaluated per sample.

**Nonlinear approach comparison for Cortex-M7:**

| Approach | Accuracy | Cycles/Sample | Use Case |
|---|---|---|---|
| Lookup table, 1024 entries + linear interp | SPICE within 0.5% | 2–4 | Production on Cortex-M7 |
| 3rd-order polynomial fit from SPICE data | SPICE within 2–5% | 4–6 | Fast prototype, low-drive circuits |
| Newton-Raphson (3 iter) on Shockley equation | SPICE within 0.1% | 30–50 | Precision model, SHARC target |
| Full WDF with R-type adaptor | Exact (numerical precision) | 80–200 | Academic reference, SHARC only |

---

### Stage 4 — C++ Implementation & Automated Validation

**Engine rules (non-negotiable):**
- All DSP code lives in `engine/` — zero platform headers allowed
- `process()` is `noexcept`, zero-allocation, always inlinable
- State variables are `float` (not `double`) to stay in the FPU single-precision pipeline
- Parameters update via `SmoothedValue` — eliminates UI/audio-thread data races
- Every effect ships with a `Theory.md` containing the full transfer function derivation

**Four-level test gate — every effect must pass all four:**
1. **Unit:** numerical output matches expected difference equation
2. **WAV:** `clean_guitar.wav` processed, output FFT validated against SPICE reference
3. **Desktop JUCE:** real-time guitar input, parameter sweep, listening test
4. **Daisy Seed:** same engine binary, `AudioCallback`, validated on hardware

**CI validation script (`tools/validate_model.cpp`):**
```cpp
// 1. Generate 1kHz sine at 3 amplitudes
// 2. Run through C++ model
// 3. Compute FFT, extract H2..H7
// 4. Compare against spice_reference.csv
// PASS: all harmonics within 1dB
```
Runs as a CI step on every commit. A model regression caused by an optimization is caught automatically — not at an A/B listening session.

---

## Phase 1B — Embedded Optimization — The Squeeze

The Squeeze is the discipline of making a mathematically correct C++ model run deterministically within the cycle budget of the STM32H750 Cortex-M7 at 480MHz.

**Budget per 128-sample block at 48kHz: 1,280,000 cycles.**

Apply techniques in order. Profile before and after each step.

---

### Memory Architecture — Placement Determines Speed

| Memory Region | Size | Latency | Place Here |
|---|---|---|---|
| **ITCM** (Instruction TCM) | 64KB | 0 wait states, 1 cycle | Audio callback + all DSP inner loops. Use `__attribute__((section(".itcm_text")))` |
| **DTCM** (Data TCM) | 128KB | 0 wait states, 1 cycle | DMA audio I/O buffers. Biquad state arrays. SmoothedValue current values. |
| **AXI SRAM** | 512KB | 3–4 cycles | Diode LUT (1024 floats = 4KB). Filter coefficient arrays. Stack, heap. |
| **External SDRAM** | 64MB | 6–8 cycles (FMC bus) | Delay line buffers (2s stereo = 768KB). Reverb buffers. NAM model weights. IRs. |
| **QSPI Flash** | 8MB | 20–30 cycles (cached) | Firmware binary. NAM `.namb` files. Cab IRs. Preset data. Never access directly from callback. |

---

### FPU Enablement — Three Required Steps

**Step 1 — Startup code:**
```cpp
// Enable CP10 + CP11 (FPU coprocessors)
SCB->CPACR |= (0xF << 20);
__DSB(); __ISB();

// Flush denormals to zero (eliminates denormal penalty):
__set_FPSCR(__get_FPSCR() | (1 << 24));  // FZ bit
```

The flush-to-zero bit is critical. Without it, values near `0.0f` invoke a software handler costing hundreds of cycles. FZ mode flushes them to exactly `0.0f` — inaudible for audio, eliminates the cost entirely.

**Step 2 — CMake compiler flags:**
```cmake
-mcpu=cortex-m7
-mfpu=fpv5-d16       # VFPv5, 16 double-precision registers
-mfloat-abi=hard     # Pass floats in FPU registers, not general-purpose registers
-mthumb              # Thumb-2 ISA
-O2                  # Enable auto-vectorization
-ffast-math          # Enable FMA instruction fusion
```

**Step 3 — Use `float`, never `double`:**
```cpp
// WRONG: double in the chain — entire expression uses slow DP path
double coeff = 2.0 * M_PI * fc / fs;
float y = coeff * x;  // Promotes to double — ~20 cycles per multiply

// CORRECT: all float — compiler fuses into VFMA instructions
float coeff = 2.0f * 3.14159265f * fc / fs;
float y = coeff * x;  // 1-2 cycles with FMA fusion
```

With `-ffast-math` and pure float, a 5-coefficient biquad inner loop becomes 5 VFMA instructions = **5 cycles per sample**.

---

### I2S / SAI Peripheral Configuration

The SAI peripheral handles I2S — the serial bus between the STM32H750 and the audio codec. libDaisy configures this once. Your engine never sees it.

```cpp
hw.SetAudioSampleRate(SaiHandle::Config::SampleRate::SAI_48KHZ);
hw.SetAudioBlockSize(128);   // 128 frames = 2.67ms per callback
// SAI clocks: MCLK=12.288MHz, BCLK=3.072MHz, LRCLK=48kHz
// Word format: 32-bit frame, 24-bit data, MSB-justified, I2S Philips
```

Replacing the Daisy Seed with a custom board (PCM5102 DAC, PCM1802 ADC) changes **only** `apps/daisy/AudioInit.cpp` — zero engine modification.

---

### DMA Double-Buffer (Ping-Pong) Architecture

```
Two 128-frame stereo buffers in DTCM:

DMA running in circular mode: A → B → A → B → ...

t=0ms:    DMA filling Buffer A              CPU idle
t=2.67ms: Half-transfer IRQ fires
           DMA begins filling Buffer B      CPU processes Buffer A
t=5.33ms: Full-transfer IRQ fires
           DMA begins filling Buffer A      CPU processes Buffer B
```

```cpp
DSY_DMA_BUFFER float rxA[256], rxB[256], txA[256], txB[256];

void DMA1_Stream0_IRQHandler() {
    bool half = (DMA1->LISR & DMA_LISR_HTIF0);
    float* rx = half ? rxA : rxB;
    float* tx = half ? txA : txB;
    cortex::AudioBlock block(rx, tx, 128, 2);
    engine.process(block);  // Must complete in < 2.67ms
}
```

**Total round-trip latency:** ADC (~0.5ms) + DMA fill (2.67ms) + DAC (~0.5ms) = **~3.7ms** — below the 5ms perceptual threshold for live playing.

---

### Cycle Budget — Profile Before Deploying

```cpp
// DWT cycle counter — zero overhead, single-cycle resolution
DWT->CYCCNT = 0;
uint32_t t0 = DWT->CYCCNT;
effect.process(block);
uint32_t elapsed = DWT->CYCCNT - t0;
// Log elapsed to UART or SWO trace
```

**Typical full chain budget (128-sample block at 48kHz):**
- Total budget: **1,280,000 cycles**
- Noise gate: ~8,000
- Amp sim (State-Space + LUT): ~40,000
- Cab IR convolution (512-tap): ~180,000
- Stereo delay: ~15,000
- Plate reverb (8 comb + 4 AP): ~60,000
- **Remaining headroom: ~977,000 cycles (76%)**

---

## Phase 1C — Cortex Hardware Deployment

Phase 1C covers the transition from a validated JUCE desktop app (Level 3 testing) to a standalone physical pedal. The architecture separation enforced in Phase 1A means this requires writing only the platform layer (`apps/daisy/`) — not touching any DSP engine code.

---

### Hardware Stack — Prototype vs Production

| Component | Prototype | Production | Migration Effort |
|---|---|---|---|
| Compute (UI) | Raspberry Pi 5 (8GB) | Raspberry Pi CM5 on custom carrier | Software identical — new carrier PCB |
| DSP coprocessor | Daisy Seed (through-hole) | Daisy Patch SM (SMD on carrier) | Firmware identical — different PCB footprint |
| Audio I/O | AKM AK4556 (onboard Daisy) | PCM1802 ADC + PCM5102 DAC | New I2S init in `AudioInit.cpp` only |
| Pi–Daisy link | USB-CDC serial (~10ms) | SPI direct GPIO (< 1ms) | Protocol swap in `apps/raspberrypi/` only |
| Display | Pi 7" official (800×480) | 7" IPS 1024×600 (Waveshare) | JUCE window resize + touch calibration |
| Enclosure | 3D-printed PLA/PETG | Aluminum extrusion + CNC panel | No software impact |

---

### Daisy Firmware Boot Sequence

| Step | Action | Detail | Time |
|---|---|---|---|
| 1 | FPU + cache enable | `SCB->CPACR`, I-cache, D-cache, FPSCR FZ bit | < 1ms |
| 2 | Clock tree init | PLL1 → 480MHz CPU. PLL2 → 12.288MHz SAI MCLK | < 1ms |
| 3 | SDRAM init | Configure FMC, run SDRAM init sequence, test first 4 bytes | ~5ms |
| 4 | QSPI Flash map | Memory-map flash so NAM models and IRs are directly addressable | < 1ms |
| 5 | `engine.prepare(ctx)` | Allocate delay buffers in SDRAM, init biquad state, load default preset | ~10ms |
| 6 | DMA + SAI start | Configure DMA circular buffer, enable SAI TX/RX — audio callback begins | < 1ms |
| 7 | Main loop | Poll USB-CDC for Pi parameter messages. Handle footswitch GPIO. Write LEDs. | Ongoing |

---

### OTA Firmware Update Architecture

```
▶ Pi downloads signed firmware bundle from CortexRack CDN
  • Bundle: Daisy .bin + Ed25519 signature + version manifest
▶ Pi verifies signature against embedded public key
  • Invalid signature → abort, log, report to telemetry
▶ Pi sets Daisy to DFU mode via GPIO (BOOT1 pin + reset pulse)
  • dfu-util flashes new .bin over USB
▶ Pi releases reset — Daisy boots new firmware
  • Daisy sends version string — Pi confirms success
  • No response within 10s → Pi reflashes previous .bin (rollback)
```

**Rollback guarantee:** The Pi always retains the previous validated firmware image. A failed update triggers automatic rollback on next boot. The unit is never bricked.

**Model updates** (NAM captures, cab IRs) are data packages, not firmware — they write to QSPI flash via a flash manager in the Daisy main loop, separate from the audio callback. No audio interruption during model installation.

---

# PHASE 2 — Business Logistics & Decision Trees

## Phase 2A — Boutique Builder Ingestion

The boutique collaboration pipeline is the business moat. Boutique builders have irreplaceable analog circuits — hand-matched germanium transistors, point-to-point wiring, component tolerances tuned by ear over decades. CortexRack provides the computational modeling infrastructure they lack.

---

### Decision Tree — Partner Qualification

```
▶ Initial inquiry received

  ▶ Q1: Is the pedal hand-built or manufactured at < 500 units/year?
      ↳ YES → Continue to Q2
      ↳ NO  → Decline. Mass-market circuits are already commercially modeled.

  ▶ Q2: Does the builder hold original IP on the circuit (not a clone)?
      ↳ YES → Continue to Q3
      ↳ NO  → Legal risk. Decline unless builder holds a license to the original IP.

  ▶ Q3: Will the builder sign the Collaboration NDA and Revenue Share Agreement?
      ↳ YES → Proceed to physical intake
      ↳ NO  → Do not accept hardware. Walk away.

  ▶ Q4 (internal): Does this circuit introduce novel DSP challenges beyond current engine?
      ↳ HIGH complexity → Scope engineering effort. Add to waitlist if > 3 units in pipeline.
      ↳ LOW complexity  → Standard pipeline. Commit to 6-week delivery.
```

---

### Physical Hardware Intake Protocol

| Step | Action | Documentation | Return Condition |
|---|---|---|---|
| 1. Receipt | Builder ships with insurance at replacement cost. CortexRack provides prepaid label. | Tracking number, declared value | Unit received, condition photographed |
| 2. Inspection | Visual and functional inspection. Power on, verify audio passes. Photograph all sides. | Condition report, date-stamped photos | Returned in same or better condition |
| 3. Baseline recordings | 20 min of test signals: sine sweeps, pink noise, guitar DI at 5 drive levels, impulse response. | WAV files archived to project folder | Reference recordings retained indefinitely |
| 4. Component documentation | Non-destructive AC impedance measurements. No disassembly without builder consent. | Component value spreadsheet | No physical modification to hardware |
| 5. Project open | Hardware enters modeling phase. Builder notified of start date and 6-week projected completion. | Project tracker entry | Hardware held in anti-static storage |

---

## Phase 2B — Modeling & A/B Verification

Verification is the hardest part of the pipeline. A model that passes automated harmonic analysis can still fail a blind listening test because human perception is sensitive to attack transient shape, compression knee character, and dynamic behavior that FFT analysis cannot capture. **Three gates must all pass — in sequence.**

---

### Gate 1 — Automated Harmonic Validation

**Pass criteria (all 5 required):**
- Frequency response: within 0.5dB of hardware 20Hz–20kHz
- Phase response: within 5 degrees at all test frequencies
- THD+N at 1kHz: within 2% of hardware measurement
- H2/H3 ratio at clipping threshold: within 1dB
- Noise floor: within 3dB (hardware has analog noise floor; model will be lower — this is expected)

**Test signal set (48kHz/24-bit WAV):**
- 1kHz sine at 50%, 100%, 150% input
- Log sine sweep 20Hz–20kHz
- Pink noise at -12dBFS RMS
- Guitar DI — clean, moderate, heavy pick attack
- Single-sample impulse at 0dBFS

> Hardware recordings are ground truth. Model outputs are cross-correlation aligned before frequency-domain comparison — time offset must be compensated or all phase metrics are meaningless.

Any single metric failure triggers a model revision cycle. Re-examine the SPICE simulation at the failing frequency range. Revise the mathematical model. Rerun all 5 metrics before proceeding.

---

### Gate 2 — Blind ABX Listening Panel

Three listeners with > 5 years of guitar production experience. ABX protocol: listener hears A (hardware) and B (model) as labeled references, then X is randomly assigned as A or B without listener knowledge. Listener must identify which X matches.

- 10 trials per listener, randomized assignment each trial
- Correct identification rate **< 75% → model PASSES** (perceptually transparent)
- Correct identification rate **> 75% → model FAILS** — revision required

**Statistical basis:** At 10 trials, random guessing gives 50% correct. 75% is ~1.5 standard deviations above chance — rules out lucky guessing without requiring excessive trials.

**Test material (in order of importance):**
1. Guitar in a full drum/bass mix ← **most important, most commonly failed**
2. Lead phrase, light drive, note bending
3. Power chord with palm mute, moderate drive
4. Single note, various pick attack intensities

> Frequency differences obvious in isolation may be inaudible in a mix, while mid-range character differences that seem subtle in isolation become dominant in a production context.

---

### Gate 3 — Builder Sign-Off

The original builder conducts their own A/B comparison using their preferred material and signal chain. Their subjective approval is required before the model enters production — their name is attached to the product.

```
▶ Builder rejection with specific feedback
    ↳ Revise model. Return to Gate 1.

▶ Builder acceptance with minor notes
    ↳ Log notes. Schedule minor revision post-launch.

▶ Builder full acceptance
    ↳ Proceed to Phase 2C — IP agreement and release.
```

---

## Phase 2C — IP Agreement & Revenue Share

The agreement is signed before hardware is accepted (Phase 2A) but revenue terms activate at builder sign-off.

---

### Revenue Share Structure

| Stream | Price | Builder Cut | CortexRack | Notes |
|---|---|---|---|---|
| VST/AU plugin (DAW) | $29–49 | 25% of gross | 75% | One-time purchase. Quarterly wire to builder. Minimum payout: $200. |
| Hardware model (device load) | $19–39 | 25% of gross | 75% | 1 device activation. Transferable via license portal. |
| Bundle (VST + hardware) | $39–59 | 25% of gross | 75% | Highest conversion rate. Recommended default offer. |
| Exclusive hardware-only | $29–49 | 30% of gross | 70% | Higher builder cut for waiving the VST version. |

---

### IP Ownership

**Builder retains:**
- Full ownership of the physical circuit design
- Right to sell the physical hardware without restriction
- Right to terminate the agreement with 90 days notice
- Right to approve all marketing using their brand or circuit name
- Right to annual sales audit

**CortexRack retains:**
- Ownership of all DSP code and mathematical models
- Right to use the builder's name in digital model marketing only
- Right to distribute and sell the digital model on the platform

**Neither party can:**
- Builder: separately distribute DSP code or commission a third-party reproduction
- CortexRack: sub-license the circuit design or create derivative physical hardware

> **Key legal principle:** The circuit design and the DSP model are treated as separate copyrightable works — analogous to how music law treats a musical composition and a sound recording as distinct assets with separate ownership.

---

### Release Decision Tree

```
▶ All three verification gates passed?
    ↳ NO  → Return to Phase 2B. Do not proceed.
    ↳ YES → Builder has signed the final revenue share addendum?
                ↳ NO  → Hold release. Legal review required.
                ↳ YES → Assign product SKU. Create platform listing draft.

▶ Builder approved all marketing copy and audio demos?
    ↳ NO  → Revise copy. Resubmit within 5 business days.
    ↳ YES → Confirm return shipping of physical hardware.

▶ Physical unit confirmed received by builder?
    ↳ NO  → Hold release. Unit must be returned before digital product goes live.
    ↳ YES → Activate listing. Begin marketing campaign.
```

---

# PHASE 3 — Platform Ecosystem & Go-To-Market

## Phase 3A — Dual Marketplace Architecture

The platform operates two revenue channels sharing one model library and one user account system. The DAW channel serves producers wanting the most authentic plugin for their mix. The hardware channel serves guitarists wanting that sound on their pedalboard. **One model. Two delivery mechanisms. Two price points. No cannibalization.**

---

### Revenue Stream 1 — VST/AU Plugin Marketplace

**Product format:**
- VST3 + AU + AAX (Pro Tools), macOS and Windows 64-bit
- CLAP format on roadmap for modern host compatibility
- License tied to user account — 2 machine activations included
- Download via platform portal only (no third-party stores — preserves customer relationship, eliminates middleman cut)

**Pricing strategy:**
- Individual model: $29–49 (impulse purchase threshold)
- Builder collection (all models from one maker): $79–99
- Annual subscription (all models, unlimited): $14.99/month
- Free tier: 1 model on 7-day trial, then 60-second preview limit — acquisition funnel

**Key differentiators:**
- Every model ships with SPICE reference files and `Theory.md` — engineers can verify the modeling methodology
- Every product page has a switchable A/B demo: hardware recording vs digital model

**Plugin architecture:** The VST3 wrapper is a thin JUCE shell around the CortexDSP engine. The engine binary is **identical** to what runs on the Daisy Seed. If a customer hears a difference between the VST and the hardware unit, it is an engineering failure, not a feature gap.

**Model distribution format:** Encrypted `.cortex` bundle. Contains: discretized State-Space coefficients, LUT binary, NAM model (`.namb`), IR binary. Decryption key is derived from `HMAC(accountSecret, deviceSerial)` — the bundle is useless without both the account and the specific device.

---

### Revenue Stream 2 — Hardware Ecosystem

**Value proposition:** The CortexRack unit is purchased once, then populated with models from the marketplace — exactly like an app store for a phone. The hardware is the platform lock-in: models purchased for CortexRack cannot run on a competitor's hardware.

**Hardware SKUs (Year 1–2):**
- **CortexRack Core:** 3 footswitches, 7" screen, 2 active model slots. **$349 MSRP.**
- **CortexRack Pro:** 5 footswitches, 7" screen, 8 model slots, stereo I/O, expression input. **$549 MSRP.**
- **CortexRack Module (expansion):** 4-switch stomp or fader module. USB-C expansion bus. **$79–99 MSRP.**

**Model loading workflow:**
```
User purchases model on platform (browser or desktop app)
  → Model appears in library immediately
  → Connect CortexRack via USB or WiFi
  → Drag model to device slot in desktop app
  → App pushes encrypted .cortex bundle to device
  → Daisy decrypts and validates bundle
  → Model available instantly — no reboot required
```

**Unit economics:**

| Item | Core | Pro |
|---|---|---|
| BOM (PCB + components) | ~$95 | ~$140 |
| Assembly + test | ~$35 | ~$50 |
| Enclosure + panel | ~$40 | ~$65 |
| Shipping + packaging | ~$15 | ~$20 |
| **Gross margin** | **~$164 (47%)** | **~$274 (50%)** |

A Pro buyer who purchases 10 models at $30 each generates $300 in model revenue on top of the $274 hardware margin — **$574 lifetime value from a single unit sale.**

---

## Phase 3B — Platform Infrastructure

The backend has four responsibilities: authenticate users, deliver content securely, push updates to hardware, and present a unified interface across all touchpoints. Each responsibility has a defined boundary and can scale or be replaced independently.

---

### Authentication & Account Architecture

**Identity layer:**
- OAuth 2.0 + PKCE for all web and desktop authentication
- JWTs with 15-minute expiry + 30-day sliding refresh tokens
- Hardware devices authenticate via Ed25519 device certificate generated at factory, registered to user account at pairing
- Account holds: profile, purchase history, license ledger, registered devices, model library, preset cloud sync

**Device pairing flow:**
```
▶ User connects CortexRack via USB or WiFi
  ↳ Desktop app reads device serial + public key
▶ App sends {serial, pubkey, accountToken} to pairing endpoint
  ↳ Backend registers device, issues device certificate
▶ All subsequent device API calls signed with device certificate
  ↳ Unit sold: user unpairs in portal, device deregistered, new owner pairs fresh
```

**License ledger design:** Every purchase creates an immutable entry: `{userID, modelSKU, purchaseTimestamp, licenseType, activationCount}`. License checks are server-side at download time, not runtime. **Once installed, models run offline indefinitely** — no phone-home DRM during a live performance.

> This is non-negotiable for professional adoption. CortexRack works on stage with no internet. License validation occurs only at model install time.

---

### Secure Content Delivery

| Layer | Technology | Purpose |
|---|---|---|
| **Storage** | Cloudflare R2 (egress-free, S3-compatible) | Private bucket. Models organized as `{sku}/{version}/{platform}`. |
| **Delivery** | Signed presigned URLs, 15-min expiry, IP-bound | Generated server-side after license check. Client downloads direct from CDN. |
| **Encryption** | AES-256-GCM. Key = `HMAC(accountSecret, deviceSerial)` | Bundle is useless without both account secret and specific device serial. Decryption on-device. |
| **Integrity** | SHA-256 hash in manifest, verified before decryption | Detects corruption or tampering. Re-download triggered on failure. |
| **Versioning** | Semantic versioning on all model files | Old firmware continues loading old model versions indefinitely. No forced upgrades. |

---

### OTA Update Infrastructure

**Firmware update pipeline:**
- CI/CD builds and signs firmware for every tagged release on `main`
- Ed25519 signature via private key stored in a hardware security module (HSM)
- Devices poll update endpoint every 6 hours (configurable)
- Pi downloads, verifies signature, flashes Daisy via `dfu-util`, confirms version string
- Previous firmware always retained — automatic rollback on any failure

**Model update pipeline:**
- Model refinements shipped as patch versions (`1.0.0` → `1.0.1`)
- Users notified in app — not forced. Optional update.
- Model updates do not require a firmware update
- Users can pin to a specific version in account settings

---

### Backend Services Stack

| Service | Technology | Rationale |
|---|---|---|
| **API** | Rust (Axum framework) | No GC pauses, memory safety, performance under load |
| **Database** | PostgreSQL | ACID guarantees for license ledger and financial data |
| **Cache** | Redis | Session cache, rate limiting, presigned URL deduplication |
| **Storage** | Cloudflare R2 | Zero egress fees, global CDN, S3-compatible API |
| **Auth** | Ory Hydra (self-hosted OAuth) | No vendor lock-in on identity infrastructure |
| **Email** | Resend API | Transactional receipts and update notifications |
| **Monitoring** | Grafana + Prometheus | API latency, download success rate, device health telemetry |

---

### Unified User Profile API

Every touchpoint — web portal, desktop app, hardware touchscreen — consumes the **same endpoint**. One profile, one library, one purchase history. When a model is purchased on a laptop, it appears on the pedalboard automatically — no sync button, no cable required.

```json
// GET /api/v1/me  (same response consumed by web, desktop app, and hardware screen)
{
  "user": { "id": "usr_abc123", "email": "...", "plan": "pro" },
  "library": [
    {
      "sku": "ts808-v1",
      "name": "TS-808 Overdrive",
      "version": "1.2.0",
      "formats": ["vst3", "hardware"],
      "installed_on": ["device_xyz"]
    }
  ],
  "devices": [
    {
      "serial": "CR-00142",
      "model": "CortexRack Pro",
      "firmware": "2.4.1",
      "loaded_models": ["ts808-v1"]
    }
  ],
  "presets": [{ "name": "Live Rig A", "synced": true }]
}
```

---

# 24-Month Execution Milestones

| Milestone | Month | Completion Criterion | Phase |
|---|---|---|---|
| CortexDSP SDK foundation | 1–2 | DelayLine, BiquadFilter, WaveShaper unit tests pass. Four-level test pipeline operational. | 1A |
| First SPICE-validated model | 2–3 | TS-808: harmonic ratios within 1dB of SPICE. CI validation passing on every commit. | 1A |
| Daisy audio passthrough | 3 | Guitar in, processed audio out. DMA ping-pong confirmed with oscilloscope. | 1B |
| Full chain on Daisy | 4–5 | Gate+AmpSim+CabIR+Delay+Reverb. Cycle count < 400k/1.28M. Latency < 5ms. | 1C |
| Pi–Daisy integration | 5–6 | Parameter changes from touchscreen reflected on Daisy in < 50ms. Preset save/load working. | 1C |
| First boutique partner | 6–8 | NDA signed. Hardware received. Model in Gate 1 automated validation. | 2A/B |
| First model released | 8–10 | Builder sign-off achieved. Product live. First 10 sales processed. | 2C/3A |
| VST3 plugin available | 9–11 | Installable on macOS + Windows. License check functional. Offline operation confirmed. | 3A |
| Platform portal v1 | 10–12 | Web store, purchase, download, device pairing — functional without engineering intervention. | 3B |
| Hardware prototype | 12–14 | Assembled PCB in enclosure. All Phase 1C functions operational. Builder demo unit shipped. | 1C/3A |
| 5 models in catalog | 14–16 | All complexity tiers covered. At least 2 boutique builders represented. | 2A–C |
| Production run (50 units) | 18–20 | PCB order placed. CM4 + Daisy Patch SM carrier board design finalized. | 3A/B |
| OTA pipeline live | 20–22 | Signed firmware delivered to device, installed, and confirmed without user intervention. | 3B |
| Platform v2 — subscriptions | 22–24 | Monthly subscription tier active. MRR > $5,000. Operational without founder involvement. | 3A/B |

---

*Every milestone has a hard technical deliverable as its completion criterion — not a percentage, not a subjective assessment.*
