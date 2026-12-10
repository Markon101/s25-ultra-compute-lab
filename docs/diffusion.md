# QNN diffusion, SDXL and FLUX.2 klein

The archive contains diffusion-related references and separate renderer/training work. This initial repository has no reproducible S25 Ultra QNN execution record for SDXL or FLUX.2 klein. Qualcomm publishes optimized Stable Diffusion examples that can serve as a smaller control. Use the model card's actual device, graph and backend when comparing Qualcomm profiling with a local Termux run. [Qualcomm AI Hub Models](https://github.com/qualcomm/ai-hub-models) · [Qualcomm Stable Diffusion v1.5](https://huggingface.co/qualcomm/Stable-Diffusion-v1.5)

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
