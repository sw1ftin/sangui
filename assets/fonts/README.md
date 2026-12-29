# Geist static faces

Unmodified upstream Geist 1.10.0 Regular and Bold TTFs from
[the official GitHub release](https://github.com/vercel/geist-font/releases/tag/v1.10.0),
archive `geist-font-v1.10.0.zip` SHA256
`d1d0044f445342e257e83689207d38c0ebb027906b37f353d31ffb773af13232`.
The original SIL Open Font License is `Geist-OFL.txt` and is also in the
shipped third-party notices. The faces are embedded in executables as immutable
bytes, so no font installation, network request, or updater archive layout
change is required. `python3 scripts/embed-fonts.py --check` verifies provenance
and generated C byte literals against the original faces.
