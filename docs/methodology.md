# Research methods

## Evidence classes

| Class | Use it for |
|---|---|
| Verified measurement | A directly collected result with run context and an inspectable artifact or execution record. Verification applies within the reported scope. |
| Historical observation | A recovered result or behavior from an earlier experiment. Cite the best surviving source and state which dimensions were uncontrolled. |
| Manufacturer specification | An OEM or SoC vendor capability or peak with source and variant. |
| Derived calculation | A reproducible conversion or estimate from known inputs, such as RGB24 frame bytes. Include the formula and assumptions. |
| Estimate | A value inferred from a proxy, model or incomplete measurement. Give its assumptions and likely biases. |
| Hypothesis | A falsifiable explanation or prediction. Include a discriminating experiment. |
| Unverified | A lead, missing record, or claim awaiting its first suitable test. |

## Qualify a measurement

Record hardware model, region if relevant, SoC, firmware/API level, toolchain, source commit, build flags, workload/seed/dimensions, model and data revisions, placement, affinity, setup and timed boundaries, environmental conditions and task callbacks. Record cooling/charging/display and relevant concurrent tasks for sustained experiments. Record compiler and benchmark boundaries separately from outer wall time. Capture units and the raw time series. Use null, omitted samples or an explicit reason for fields that were inaccessible, as defined by the relevant schema. Treat thermal sensor labels, request clocks, battery counters and accelerator profiling according to their measurement scopes.

For causal comparisons, hold inputs and parameters fixed. Alternate order or bracket baseline/candidate/baseline and store all arms, warmup and failures. Compare output quality before speed. Use exact hashes for intended equivalence, numeric tolerances for justified approximation, and task-specific measures such as word/speaker agreement or blind, level-matched listening. Report medians and variation with repetition counts. Keep cold load, warm compute, end-to-end latency, instrumentation cost and multi-minute behavior individually visible.

## Reconcile conflicting results

1. Align units and work definitions. Check decimal versus binary bytes, real-time factor versus its reciprocal, inner versus outer wall time, output length and reported work.
2. Check model/fixture hashes, code and firmware, backend actually selected, exact graph partitions, concurrency and sample inclusion.
3. Align effective CPU masks, foreground state, warmup, temperature and clocks. A planned mask or an app's state at launch may be stale during a trial.
4. Recompute the reported statistic from raw samples. Re-run a small matched A/B/A control if uncertainty is decision-relevant.
5. Preserve both records and document which scope explains the disagreement or why it remains open. Link the superseding finding from the earlier report.

See the [cross-repository workflow](../CONTRIBUTING.md), [provenance convention](provenance.md) and [native result schema](../schemas/benchmark-v1.schema.json).
