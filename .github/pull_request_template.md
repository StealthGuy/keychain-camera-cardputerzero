## What and why

<!-- One or two sentences. Link the issue: "Closes #12". -->

## How it was tested

<!-- The new or changed tests, and anything you checked by hand (simulator, device). -->

## Checklist

- [ ] A test was written first and failed before the change
- [ ] `cmake --workflow --preset linux-x86-64-test` and `linux-x86-64-test-rel` pass
- [ ] `.venv/bin/pre-commit run --all-files` passes
- [ ] The documentation matches the change (`.venv/bin/mkdocs build --strict` passes)
