# Contributing research

Submit one finding per issue or pull request. Select the [experiment](templates/experiment.md), [discovery](templates/discovery.md), or [negative-result](templates/negative-result.md) template. Include the conditions and enough source evidence to evaluate the claim independently. For observations without a full measurement record, state the evidence class and propose a control.

## Transfer a discovery from another project

1. Finish the experiment and keep the original inputs and results in the originating project. Record code and checkpoint hashes and the run boundaries there.
2. Identify the portable result. Record affected device/SDK versions, workload, outcome, negative controls and what would change the conclusion.
3. Check source rights, attribution and privacy. Keep credentials, machine identifiers, raw conversation material, private repository coordinates, personal audio and SDK/model binaries in their authorized locations. Use an evidence ID for private sources.
4. Add or update a topical lab page, add a provenance entry, and attach small sanitized data when appropriate. Use the [v2 comparison contract](docs/comparison.md) for matched cross-platform results. Original native wrapper output retains the [v1 schema](schemas/benchmark-v1.schema.json).
5. Run `make check`, regenerate changed summaries, and inspect the full diff. Use `make test` for the native microbenchmark entry-point checks when timing is in scope. Link back from the originating project when both locations can safely reference each other.
6. Preserve contradictory evidence and state which condition resolves the disagreement. Use the [reconciliation method](docs/methodology.md) before changing a performance claim.

Reviewers should verify the most important number against the raw data, inspect the weakest control, and review redistributed material. License contributions under the repository's [MIT terms](LICENSE) unless a separately approved attribution accompanies them. For accidental sensitive disclosure, use GitHub's private vulnerability reporting if offered or contact the maintainer through a private channel.
