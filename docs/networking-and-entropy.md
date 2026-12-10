# Networking and entropy experiments

## Networking

Qualcomm lists an X80 modem and FastConnect 7900 supporting Wi‑Fi 7 in the platform specification. The advertised peak link rates describe radio capabilities. File transfers, terminal interactivity, internet throughput and local TCP are different measurements. [Qualcomm platform specifications](https://www.qualcomm.com/smartphones/products/8-series/snapdragon-8-elite-mobile-platform)

Historical network scripts collected time, radio/speed values and GPS-linked routes. Those original traces combine sensitive location information with uncontrolled network paths. A portable replication can discard coordinates at collection and target a controlled wired LAN peer. Pin access point/band, channel width, negotiated link rate if visible, server interface, firmware and app/screen state. Run alternating upload and download with `iperf3` and collect retransmits, jitter for UDP and round-trip time separately. Repeat under fixed radio conditions before moving to a second network. Use randomized local run identifiers in the public report. This release contains no verified network speed figure. [iperf3 upstream](https://github.com/esnet/iperf) · [SSH and Mosh](termux.md)

## Entropy and cryptography

Recovered work includes Rust entropy simulation, public PRNG experiments and shell-based stream verification. This corpus has no sound estimate of physical entropy from any S25 sensor and no validated new cryptographic primitive. Timing jitter, interrupts and process scheduling can produce platform-dependent patterns. For a future experiment, keep source and whitening stages explicit, collect raw distributions using nonpersonal synthetic input, compare against deterministic controls and the OS random interface, and report autocorrelation and sensitivity to concurrent load. Passing statistical tests cannot establish unpredictability. Use the OS cryptographic random generator for credentials and keys. [Related public PRNG project](https://github.com/Markon101/PRNG) · [Linux getrandom manual](https://man7.org/linux/man-pages/man2/getrandom.2.html)
