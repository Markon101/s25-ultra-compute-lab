# Underdog Bark 3.0 ASR in transcribe.cpp and Android voice input

The Bark experiments in this lab concern **Conway Research's Underdog Bark 3.0 family**, a 0.6B Parakeet TDT automatic speech recognition model. The first release's Bark paragraph described Suno's unrelated speech-generation system. Conway publishes Standard, Plus and Pro checkpoints, and a public community conversion shows the Pro checkpoint entering transcribe.cpp through its Parakeet schema. [Underdog Bark 3.0 Pro](https://huggingface.co/ConwayResearch/Underdog-Bark-3.0-Pro) · [Pro GGUF conversion](https://huggingface.co/joshthomasdev/underdog-bark-3.0-pro-gguf) · [Suno Bark model card](https://github.com/suno-ai/bark/blob/main/model-card.md)

## Evidence recovered on the handset

- **Local GGUF inspected without loading weights.** `underdog-bark-3.0-Q8_0.gguf` was 739,508,480 bytes, with GGUF format 3, 697 tensors, architecture `parakeet`, base name `parakeet-tdt`, version `v3` and size label `0.6B`. Its SHA-256 matched the published **Standard-labelled Q8_0 conversion** and differed from the separately published Pro Q8_0 conversion. The recovered CLI rows used this Standard-labelled file. The recalled Pro experiment has no matched Pro digest and timing receipt in the recovered logs. [Standard GGUF](https://huggingface.co/joshthomasdev/underdog-bark-3.0-gguf)
- **Android package evidence.** The installed offline voice-input application `dev.notune.transcribe` had an ARM64 native library and bundled `parakeet-tdt-0.6b-v3-Q4_K_M.gguf` in its model asset split. The project supports an offline keyboard/voice service and importing additional transcribe.cpp GGUFs. This package observation proves which default asset shipped with the inspected APK split. The active imported model and the keyboard's timed performance were unavailable. [Android app source](https://github.com/notune/android_transcribe_app)
- **Original CLI evidence.** The recovered private execution output selected the Bark-named Q8_0 file, recognized `parakeet`, and used the CPU backend. The following numeric fields and durations are transcribed into the [sanitized machine-readable observations](../results/recovered-v0.2.json). Private audio, transcripts, APKs and model bytes stayed outside Git.

| Media duration | CLI processing total | Derived audio / processing | Printed real-time factor reciprocal |
|---:|---:|---:|---:|
| 11.000 s | 1.8534 s | 5.94× | 6× |
| 10.560 s | 2.9040 s | 3.64× | 4× |
| 13.468 s | 1.0903 s | 12.35× | 12× |
| 13.468 s | 1.0207 s | 13.19× | 13× |
| 733.59 s | 55.3775 s | 13.25× | 13× |

The CLI prints model load separately and reports a processing total. Audio preprocessing outside that timer, worker residence, thermal state and exact binary identity for every historical arm were unavailable. The approximate **16× on six CPU cores** figure is a historical report whose exact checkpoint remains unverified. Recovered CLI rows support the CPU path and approximately **13.25×** on the long run, without establishing the six-core placement or the faster report. CPU thread count, effective affinity and residence on six distinct cores are separate reproducibility fields. [transcribe.cpp timer source at the inspected revision](https://github.com/handy-computer/transcribe.cpp/blob/5700f127/examples/cli/asr.cpp) · [Provenance](provenance.md)

## Replicating the keyboard and CLI scopes

Pin the SHA-256 of the chosen checkpoint and record the source revision, quantization, app build, backend and native worker count. Verify the actively selected imported model inside the keyboard. For the CLI, time model initialization, decode/resample, mel, encoder, decoder and external process wall. Compute transcript quality on a permission-cleared and scored fixture. For live keyboard latency use a matched utterance and collect callbacks from capture start, first PCM, end of speech, first text and final insertion. A long-file throughput run does not determine live microphone or input-method latency. [Android audio method](android-audio-and-io.md)
