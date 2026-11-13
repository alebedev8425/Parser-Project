# Development tools

This directory holds `antlr-4.13.2-complete.jar`, the ANTLR tool that turns
`grammar/*.g4` into C++ source.

**You normally do not have to do anything here.** The first `cmake -S . -B build`
downloads the jar into this directory automatically.

If that download is blocked (no network, proxy, firewall), fetch it by hand:

    https://www.antlr.org/download/antlr-4.13.2-complete.jar

and place it in this directory. Verify it from the repository root:

    java -jar tools/antlr-4.13.2-complete.jar

The jar is not committed; it is `.gitignore`d and downloaded on each
developer's machine.
