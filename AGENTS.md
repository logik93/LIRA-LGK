For every LYRA-LGK release, ship both VST3 and CLAP for Windows x64 and ARM64, Linux x64 and ARM64, and macOS Universal (Intel and Apple Silicon). Include English installation instructions and release notes. Do not publish a partial set. Run scripts/release.sh VERSION PACKAGE_DIRECTORY NOTES_FILE after building and testing all five ZIPs. Verify the public release and downloads.

Keep GitHub Actions clean. Check run history, artifacts and caches after publishing. Remove obsolete completed runs and their unused artifacts and caches. Preserve active jobs and manual build configuration.
