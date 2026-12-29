# Development Guide

## Branch strategy

- `main`: stable, tested milestones.
- `develop`: integration branch for completed features.
- `feature/<name>`: focused development branches.

Use pull requests to merge feature branches into `develop`. Promote tested releases from `develop` to `main`.

## Local build

```powershell
cmake -S . -B build
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
```

## Before opening a pull request

1. Build with the configured compiler.
2. Run all CTest tests.
3. Add tests for new rules and edge cases.
4. Keep warnings enabled; do not silence warnings without a reason.
5. Update documentation when architecture or developer workflow changes.

## Correctness before speed

Chess move generation will be validated using perft positions with known node counts. Search strength and speed are meaningful only after the underlying rules are correct.
