# Design documents

The design documents live as Claude Docs, listed in the pinned **FYP Document
Index**. The repository holds code; the docs hold the reasons for it. IDs used in
code comments and commit messages come from these documents.

| ID prefix | Meaning | Document |
|---|---|---|
| StR-, F-, P-, I-, U-, E-, S-, C- | Requirements | Requirements Specification |
| R, V, O, X | Design decisions | Design Decision Register |
| HF1 to HF9 | Hub functions (HIPO) | Hub Design Definition |
| H-T | Level 0 component bring-up tests | Verification and Test Plan |
| U-T, I-T, S-T, V-T | Unit, integration, system, validation tests | Verification and Test Plan |

Process: V-model, tailored from ISO/IEC/IEEE 15288 and 29148; see the
Development and Verification Framework.

## Repository conventions

- **Commits** start with the ID they serve: `H-T03: scan each spoke channel`,
  `F-22: apply tile age to press time`. History then doubles as traceability evidence.
- **Branches:** `main` always builds. Larger changes go on a short branch
  (`tile-bringup`, `mixer-fixed-delay`) and merge when they build and pass their test.
- **Tags** mark milestones used in the thesis: `v0.1-bringup`, `v0.2-hub-audio`,
  `v0.3-tiles`, `v1.0-study`.
- **Test evidence** goes in `test-results/`, one folder per test ID.
