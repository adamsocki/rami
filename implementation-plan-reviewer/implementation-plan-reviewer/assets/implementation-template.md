# Implementation Plan: [Feature Name]

**Status:** Ready for Implementation
**Date:** [YYYY-MM-DD]
**Scope:** [Single Phase | Phase N of M]

---

## Goal

[1-3 sentences describing the specific outcome this implementation achieves. Should be concrete and measurable.]

**Success Criteria:**
- [Specific, testable outcome 1]
- [Specific, testable outcome 2]
- [Specific, testable outcome 3]

**Out of Scope:**
- [What this implementation explicitly does NOT include]
- [Features or changes deferred to future phases]

---

## Architecture Changes

### New Components
[List any new files, classes, or systems being introduced]

- **ComponentName** - Purpose and responsibility
  - Location: `path/to/file.h`
  - Key functionality: [brief description]

### Modified Components
[List existing systems that will be changed]

- **ExistingComponent** - What changes and why
  - Location: `path/to/file.cpp`
  - Changes: [specific modifications]

### Integration Points
[How new/modified components interact with existing systems]

- **System A** ↔ **System B**: [Description of interaction]
- **Event/Callback**: [What triggers what]
- **Data Flow**: [How information moves through the system]

### Data Structures
[Any new or modified data structures]

```
struct NewComponent {
    // Field descriptions and purpose
};
```

---

## Step-by-step Implementation

### 1. [Phase/Step Name]
[Detailed description of what this step accomplishes]

**Files affected:**
- `path/to/file1.h` - [What changes]
- `path/to/file2.cpp` - [What changes]

**Implementation details:**
- [Specific code changes or patterns]
- [Important considerations]
- [References to similar existing code if helpful]

**Validation:**
- [How to verify this step works]

[^1]

---

### 2. [Next Phase/Step Name]
[Continue for each major implementation step]

**Files affected:**
- [List files]

**Implementation details:**
- [Details]

**Validation:**
- [How to verify]

---

[Repeat for all implementation steps]

---

## Testing Strategy

### Unit Tests
[What needs unit tests]

- **Test case 1:** [Description and expected behavior]
- **Test case 2:** [Description and expected behavior]
- **Location:** `tests/test_feature.cpp`

### Integration Tests
[How components work together]

- **Scenario 1:** [Setup] → [Action] → [Expected result]
- **Scenario 2:** [Setup] → [Action] → [Expected result]

### Manual Testing
[Step-by-step manual validation]

1. [Specific setup steps]
2. [Actions to perform]
3. [What to observe and verify]

### Edge Cases
[Known edge cases and how to handle them]

- **Case 1:** [Scenario] → [Expected handling]
- **Case 2:** [Scenario] → [Expected handling]

---

## Critique

### Strengths
- [What this plan does well]
- [Why this approach is sound]
- [What risks are mitigated]

### Potential Issues
- [^1] [Issue or concern identified during review]
- [^2] [Another concern with mitigation strategy]
- [^3] [Open questions or uncertainties]

### Recommendations
- [Suggested improvements or considerations]
- [Performance budgets or constraints]
- [Future enhancement opportunities]

---

## Dependencies and Prerequisites

**Required before starting:**
- [System/feature/library that must exist]
- [Knowledge or research needed]

**Blocked by:**
- [Any external dependencies or other work]

**Blocks:**
- [What work depends on this being completed]

---

## Rollback Strategy

[How to undo these changes if needed]

- [Feature flag location if applicable]
- [What to revert]
- [How to verify rollback succeeded]

---

## Future Considerations

[Ideas deferred to future phases or enhancements]

- [Enhancement idea 1]
- [Enhancement idea 2]

**Next Phase:** [If multi-phase, what comes next]

---

## Footnotes

[^1]: [Detailed explanation of issue or concern referenced inline above]
[^2]: [Additional context for inline references]

---

**Plan Review Notes:**
- Reviewed for technical feasibility: ✓
- Scope appropriately sized: ✓
- Integration points verified: ✓
- Testing strategy sufficient: ✓
