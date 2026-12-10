# Development agents and local language models

See [workstation measurements](workstation.md) for concurrent work controls and passive process observation.

## Phone as a workstation

Termux can be the interactive control plane for native builds, lightweight checks, Git and cloud-backed agents. This launch was edited, built, measured and published from Termux. Codex, Hermes and Antigravity were present on PATH. Older local sessions and install state make Gemini another historical workflow, though the `gemini` executable was absent from this run's PATH. The desktop Gemini CLI requirements and Hermes's Termux instructions come from their maintainers and may evolve. Presence checks establish which executables were installed. Per-client task success and concurrency costs require their own tests. [Codex Termux package](https://github.com/termux/termux-packages/blob/master/packages/codex/build.sh) · [Gemini CLI installation](https://github.com/google-gemini/gemini-cli/blob/main/docs/get-started/installation.mdx) · [Hermes on Termux](https://hermesagent.com/docs/getting-started/termux)

A historical remote-notebook compatibility port recovered several classes of Android problems. Unix-domain or runtime path assumptions, native Python dependencies, package upgrades overwriting local changes and environment differences between notebook and SSH execution all needed their own checks. Device-side setup and a successful diagnostic carry much less evidence than an authenticated run that executes a known notebook and returns output. Keep the remote runtime session, SSH environment and build target explicit when reproducing an issue.

Concurrent agents, compilers, language servers and model servers compete for child slots, RAM, I/O and CPU. The phone's relatively small foreground envelope can change mid-task. Use a bounded build job count, checkpoint long runs, keep local/private logs in the owning project, and let separate clients use the same already approved service where practical. Measure command latency, page pressure, child cgroups and task outcome together. Disk quotas should include tool caches, model variants, build trees and partial downloads.

## Local LLM evaluation

The public Snapdragon llama.cpp backend provides CPU, Adreno OpenCL and Hexagon paths. Start with a known compatible model hash and tokenizer, a small device allocation and explicit routing. Record the actual backend names, offloaded layers, quantization, KV type, batch sizes and context. Max layer count is a graph-placement indicator. The host may still own large embeddings, template/tokenization and output selection. [Snapdragon llama.cpp](https://github.com/ggml-org/llama.cpp/blob/master/docs/backend/snapdragon/README.md)

Dialogue Chamber exercises request orchestration, a shared server launch lock, token budgeting, local provider routing and remote providers. The historical Gemma 4 E4B + MTP pilot used HTP0, one slot and Q8 KV. Logs and notes recorded 43/43 target and 5/5 assistant layers offloaded and accepted draft tokens. A short 4k pilot completed. A separate request for 16,284 allocated 16,384, used short actual prompts and hit the available-memory stop after three turns. That record establishes placement and a failure boundary in that configuration. Collect no-MTP and matched-prompt controls before estimating speculative speedup. [Dialogue Chamber's experimental Gemma mode](https://github.com/Markon101/dialogue-chamber#experimental-gemma-4-e4b-with-mtp-on-htp0)

For long context, grade independently generated probes at multiple depths and include distractors and a short-context baseline. Keep actual prompt token counts and output reserves alongside the configured context. Run a separate load test with increasing slots or idle clients, one dimension at a time. Record process high-water RSS, available memory and pass rates. A pipeline that returns text can still fail to preserve task-relevant context or supported tool actions.

Suggested test sequence for comparing placement:

1. CPU fixed-prompt baseline with deterministic greedy decoding and a run manifest.
2. Explicit OpenCL or HTP run with backend placement, correctness scoring and both prefill and generation metrics.
3. Alternating arms under sampled placement. Bound local requests and preserve failures and truncation reasons.
4. One controlled contention arm, such as a small compile in parallel, with a baseline of the same experiment alone. Recheck backend placement and app state.
