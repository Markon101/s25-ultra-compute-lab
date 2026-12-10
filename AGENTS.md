# Agent instructions

- Start with [the research library](README.md), [methods](docs/methodology.md) and [provenance](docs/provenance.md).
- Check the current branch, workspace changes and any existing workload before collecting data. Keep original records in their owning projects and use unique scratch paths.
- Record actual tool/model identity, placement, scheduler state, clocks where visible, and output controls. Use [the experiment template](templates/experiment.md) or [the discovery template](templates/discovery.md).
- Treat inaccessible telemetry as unavailable. Keep estimates explicitly scoped. Never backfill missing benchmark parameters from guesses.
- Preserve failures and prior contradictory results. Use the [negative-result template](templates/negative-result.md) and reproducible controls.
- Keep local model service ownership explicit. Check memory pressure and thermal headroom. Use bounded examples and checkpoints for longer workloads.
- Before submitting, run `make check`, inspect the full change, and trace each number to its record. `make test` also exercises timed microbench entry points, so use it when performance collection is in scope. Do not include private transcripts, credentials, host information, SDK libraries or model binaries.
- Persistent automation, outbound announcements and additional research cycles need an explicit owner request.
