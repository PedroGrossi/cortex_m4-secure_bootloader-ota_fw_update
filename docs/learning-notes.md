# Learning Notes

One section per phase: concepts learned, pitfalls hit, open questions.

---

## Phase 0 — Setup

### Concepts
- What belongs in version control for a CubeIDE project: sources and project definition
  (`.ioc`, `.project`, `.cproject`), never build output or workspace state (`.metadata/`).

### Pitfalls
- **CubeMX USER CODE blocks:** code written outside `/* USER CODE BEGIN x */ ... END x */`
  is deleted when code is regenerated from the `.ioc`. The initial blink code was placed
  between `USER CODE END WHILE` and `USER CODE BEGIN 3`, which is outside a block.

### Open questions
- _(add here)_
