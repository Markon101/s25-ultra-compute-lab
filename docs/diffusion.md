# QNN diffusion, SDXL and FLUX.2 klein

The second excavation recovered the **Nightmare Mobile Android APK and saved exports**. Those artifacts materially strengthen the local execution record and leave the reported duration and runtime graph placement unresolved.

| Evidence | Recovered fact | Limit |
|---|---|---|
| Nightmare Mobile v1.6.281 APK | The 29,444,838-byte local APK's SHA-256 exactly matched the public release asset. Archive entries include an ARM64 QNN bridge, the native Stable Diffusion engine, and a Hexagon v79 ggml DSP skeleton. | Bundled libraries establish available paths for that release. They do not associate a saved image with an executed graph, exact runtime version, or performance result. |
| FLUX.2 klein exports | The reviewed DCIM PNGs included **34** tagged klein 4B and **10** tagged klein 9B. The export labels say HTP and include 4–8 steps across the recovered dimensions. PNG chunks carried no text timing fields in this subset. | Export labels are historical artifact evidence. The 9B set includes a derivative-labelled variant. Exact weight quantization, runtime partition, elapsed seconds and cold/warm state were unavailable. |
| SDXL exports | Two SDXL-labelled 1024×1024 JPEGs were found. The inspected JPEG metadata provided no usable timing. | These do not corroborate the reported 1024×768 timed run. |
| Reported timings | **SDXL 1024×768 in 30–46 s** and **FLUX.2 klein 9B Q4 in about 120 s** are retained as historical operator reports. | Reviewed APKs, exports and accessible sessions did not yield a paired run log with these durations, settings and graph placement. App-private sandbox data was inaccessible from this Termux session. |

Nightmare's published build guide distinguishes its QNN/MNN Stable Diffusion engine from its Hexagon DiT engine for FLUX.2. Treat the older APK's QNN bridge and v79 skeleton as distinct evidence. The presence of QNN alone does not establish that the FLUX transformer used QNN. Other apps and app versions can partition text encode, denoise and VAE decode differently. Qualcomm's Stable Diffusion examples remain a practical small QNN control. [Nightmare release v1.6.281](https://github.com/AbrahamPaulJ/nightmare-mobile/releases/tag/v1.6.281) · [Nightmare engine architecture](https://github.com/AbrahamPaulJ/nightmare-mobile/blob/main/docs/BUILDING.md) · [Qualcomm AI Hub Models](https://github.com/qualcomm/ai-hub-models) · [Sanitized artifact inventory](../results/recovered-v0.2.json)


| Model | Why test it | What to pin |
|---|---|---|
| Stable Diffusion v1.5 | Obtain a known QNN compile/load/execute baseline | Backend, per-component precision, latent shape, scheduler, guidance, seed and final image |
| SDXL Base or Turbo | Evaluate stage memory and repeated denoiser costs. Treat Turbo and Base as separate models. | Text encoders, U-Net, VAE, conditioning, guidance, steps, resolution and quality comparator |
| FLUX.2 klein 4B | Smallest named klein release in this study, with a transformer denoising stage worth isolating | Exact distilled/base variant, text encoder, transformer shapes, precision, resolution, steps, references and generation mode |
| FLUX.2 klein 9B | Candidate later memory/quality control | Same checklist plus a fresh license and headroom review |

[SDXL Base model card](https://huggingface.co/stabilityai/stable-diffusion-xl-base-1.0) · [FLUX.2 klein 4B](https://huggingface.co/black-forest-labs/FLUX.2-klein-4B) · [FLUX.2 klein 9B](https://huggingface.co/black-forest-labs/FLUX.2-klein-9B)

Suggested execution gate for contributors:

1. Pin SDK, converter, graph/runtime target and CPU reference. Use a deterministic licensed input and a minimal same-device QAIRT graph test.
2. Isolate text encoder, denoiser and VAE. Save their latency distributions and memory peaks independently. Evaluate one denoising step at the intended latent shape before building the full loop.
3. Decode matched latent outputs on a reference VAE to diagnose precision or export errors. Record absolute error, output statistics and representative images with publication rights.
4. Record graph partition or rejection by operator and shape. Test mixed execution if a device stage has missing ops or costly intermediate copies. Count iterations, transfers and resident model bytes.
5. Compare cold load, warm image time and sustained throughput. An end-to-end sample should include tokenization, scheduler, decode and output write in a separately scoped timer.

An original input seed, shapes and hashes usually suffice for reproduction. SDK libraries, exported contexts and weights require their own redistribution review. The linked model cards identify SDXL Base under OpenRAIL++, klein 4B under Apache-2.0, and klein 9B under the FLUX non-commercial license as reviewed for this release. Check the precise revision and each separately distributed component before sharing.
