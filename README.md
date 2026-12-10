# S25 Ultra Compute Lab

Independent research into the **Samsung Galaxy S25 Ultra and Snapdragon 8 Elite** as a general-purpose computing and AI development platform. The lab follows real workloads from Android and Termux through Oryon CPU, Adreno GPU and Hexagon HTP execution, with raw measurements, backend placement checks and documented failures.

## Quick start

Run this in Termux, in app-private storage. The CPU examples use Clang and Python's standard library.

```sh
pkg install git clang make python
git clone https://github.com/Markon101/s25-ultra-compute-lab
cd s25-ultra-compute-lab
make test
mkdir -p runs
python tools/lab.py --output runs/host.json detect
python tools/lab.py --output runs/copy.json bench copy --kib 32768 --iterations 96
python tools/report.py runs/copy.json
```

For ARM64 Android Vulkan and OpenCL loader checks, use the [graphics and native examples](docs/experiments.md). To reproduce the published measurements, use the same firmware, working sets, CPU masks and observed placement where possible.

## What the first handset showed

| Area | Evidence on U.S. SM-S938U |
|---|---|
| Oryon CPU | Six CPUs in the 3.5328 GHz policy and two in the 4.4736 GHz policy. The lab shell had a smaller allowed mask during the runs. |
| Adreno GPU | The Android system Vulkan loader enumerated **Adreno 830, Vulkan 1.3.284**. Default Termux Vulkan enumeration selected llvmpipe. The vendor OpenCL path ran a 1,024-element GPU kernel with exact CPU parity. |
| Hexagon HTP | Earlier MOSS and Qwen3-TTS runs demonstrated selective acceleration through ggml/FastRPC. The QAIRT/QNN example checks SDK file presence. QNN execution remains unverified. |
| Android | Android 17 / SDK 37, firmware S938USQSEDZL3, Linux 6.6.127. These findings describe the tested handset and software state. |

[Hardware and telemetry](docs/hardware.md) · [Accelerators](docs/accelerators.md) · [Raw device and GPU inventory](results/sm-s938u-opencl-smoke.json)

### Physical benchmarks

Each median below comes from three background trials. Ambient temperature and charger state were unrecorded. CPU affinity was requested for each case and sampled where the trial lasted long enough.

| Workload | One worker | Two workers |
|---|---:|---:|
| libc memcpy payload | 13.14 GB/s, 32 MiB per array | 20.57 GB/s, 16 MiB per array per worker |
| Dependent pointer chase, 32 KiB | 2.77 ns/load | — |
| Dependent pointer chase, 32 MiB | 155.03 ns/load | — |
| Fixed-total-work scalar loop | 291.75 Miter/s | 518.67 Miter/s |

The copy arms differ in work and layout. The rates describe these CPU loops, with cache, thermal and scheduler effects. [All trials, ranges and raw JSON](results/SUMMARY.md) · [CSV](results/summary.csv) · [Methodology](docs/experiments.md)

## Research library

| Topic | Start here |
|---|---|
| CPU topology, clocks, memory, thermals and battery | [Hardware](docs/hardware.md) |
| Native development, Bionic, toolchains, process policy and remote work | [Android and Termux](docs/termux.md) |
| GPU compute, QNN/QAIRT, FastRPC, HTP and mixed backends | [Accelerators](docs/accelerators.md) |
| On-phone QEMU toolchain, Hexagon v79 builds and speech optimizations | [Build and runtime handoff](docs/hexagon/build-on-phone.md) · [MOSS](docs/hexagon/moss.md) · [Qwen3-TTS](docs/hexagon/qwen3-tts.md) |
| MOSS, live AAudio, diarization, Qwen3-TTS, Mimi, vocoders and Bark | [Speech and neural audio](docs/speech.md) |
| Stable Diffusion, SDXL and FLUX.2 klein | [Diffusion](docs/diffusion.md) |
| llama.cpp, local/cloud agents and development workflows | [Agents and local LLMs](docs/agents-and-llms.md) |
| OpenCL on Adreno, TITAN and audio pipelines | [Termux and Adreno](docs/opencl/termux-adreno.md) · [TITAN Image](docs/opencl/titan-image.md) · [Audio case studies](docs/opencl/audio.md) |
| Rendering, FFmpeg and on-device training | [Graphics and training](docs/graphics-and-training.md) |
| Networking, remote links and randomness experiments | [Networking and entropy](docs/networking-and-entropy.md) |
| Failed and unresolved experiments | [Negative results](docs/negative-results.md) |
| Evidence standards, archive coverage and future work | [Methods](docs/methodology.md) · [Provenance](docs/provenance.md) · [Publication audit](docs/publication.md) · [Roadmap](docs/roadmap.md) · [FAQ and glossary](docs/reference.md) |

## Contribute a finding

Run a targeted control, preserve the raw evidence, and submit the technical lesson with its scope. The [contribution guide](CONTRIBUTING.md) covers evidence and private-source handling. Start from an [experiment report](templates/experiment.md), [discovery submission](templates/discovery.md), or [negative result](templates/negative-result.md). Native benchmark records have a [JSON Schema](schemas/benchmark-v1.schema.json).

## Related public work

[MOSS Transcribe](https://github.com/Markon101/moss-transcribe.cpp) · [Qwen3-TTS](https://github.com/Markon101/qwen3-tts.cpp) · [FERAL](https://github.com/Markon101/feral) · [BangerLab](https://github.com/Markon101/BangerLab) · [Dialogue Chamber](https://github.com/Markon101/dialogue-chamber) · [RoachAudioMasterer](https://github.com/Markon101/RoachAudioMasterer) · [TITAN Image](https://github.com/Markon101/titan_image_ecosystem)

Original code, documentation and report files in this repository are under the [MIT License](LICENSE). Linked projects, models and SDKs carry their own terms.
