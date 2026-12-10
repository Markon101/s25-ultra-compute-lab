# Publication audits

## v0.1.0

The publication tree comes from a new Git history with original examples, written summaries, source links and sanitized measurements from this lab. Research artifacts stayed in their existing workspaces. Original lab code and documentation use the MIT License. Public citations point to separately licensed code, model cards and SDK documentation.

The pre-push review inspected every reachable commit, tree path, identity and unique blob in the publication history. Checks covered text-only source and result files, credential patterns, private identity and path patterns, unexpected URLs and network identifiers, result metadata and source attribution. The generated benchmark report was compared with raw records. Git integrity, Markdown links, issue forms and physical handset example tests were checked.

The release contains no model weights, SDK files, binaries, personal recordings, GPS-linked traces, shell history or agent session dumps. Device model, firmware, platform identifiers, named thermal channels, UTC run times and public GitHub account metadata are intentional research identifiers. Sensor samples use a bounded allowlist of cgroup labels and omit raw paths and UIDs. External source licensing continues to govern the source material itself. Credential-pattern scanning can miss unknown formats, so review provenance and field-level contents before adding artifacts.

For a suspected sensitive disclosure, contact the maintainer privately with the affected path or commit. Keep the suspected value out of public issues. See the [contribution workflow](../CONTRIBUTING.md).


## v0.2.0

The second-cycle review checked unpublished Git history, changed text blobs, commit identities and source links. GitHub secret scanning and push protection were confirmed enabled. The original Android APKs, GGUFs, media files, private tool logs and prompts remain outside the publication tree. The release includes a public APK digest, sanitized source IDs and scoped numeric metadata. The [qualification inventory](../results/qualification-v0.2.json) records untimed checks. The [archive observations](../results/recovered-v0.2.json) preserve uncertainty about checkpoint selection, core placement and timing. Hosted CI has read-only repository permissions and runs on code events. It exercises correctness fixtures and leaves device benchmark acquisition to a separate run.
