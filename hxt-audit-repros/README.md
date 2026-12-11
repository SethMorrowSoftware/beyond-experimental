# HXT audit repro corpus (transfer only)

Malformed test inputs for the private HyperXTalk security audit, placed here
only to move them to the Linux sandbox. NOT part of the product. Do not open a
PR from this branch. Delete after testing.

- damaged-stacks/, damaged-images/ : crafted files that crash an unfixed engine on open.
- scripts/ : short .livecodescript repros (urlDecode, nativize, show-in-finder).
- tls/ : tls_host_check.py + tls-host-check.livecodescript (local TLS wrong-host test).
- loader.livecodescript, run.py : open each file headlessly with lockMessages on and a 2 GiB cap.

HyperCard cases are deliberately omitted (out of scope for the current note).
