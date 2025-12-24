---
name: implementation-plan-reviewer
description: Synthesize multiple design documents into a single reviewed implementation plan. Use when the user provides multiple documents/notes about a code feature and wants them analyzed, critiqued, and synthesized into one implementation-ready plan. Checks technical feasibility, assesses scope and phasing needs, asks clarifying questions, and produces a comprehensive plan with inline issue references.
---

# Implementation Plan Reviewer

## Overview

Transform multiple design documents, notes, or ideas into a single, implementation-ready plan through systematic review and synthesis. This skill analyzes technical feasibility, identifies scope issues, asks clarifying questions, and produces a comprehensive plan ready for execution.

## Workflow

### 1. Intake and Initial Analysis

**Read all provided documents:**
- Thoroughly read all design documents, notes, and materials provided
- Identify the central goal or objective across all documents
- Note any conflicting information or ambiguities

**Initial assessment:**
- What is the core feature or change being proposed?
- What systems or components are involved?
- Is there a clear, unified vision across documents?

### 2. Technical Feasibility Review

**Load the review checklist:**
- Read `references/review-checklist.md` for comprehensive criteria
- Apply all checklist items systematically

**Check for:**
- Architecture compatibility and conflicts
- Missing dependencies or prerequisites
- Integration points with existing systems
- Data/state management implications
- Testing and validation feasibility

**Flag issues inline:**
- Use footnote references `[^1]` in the implementation steps where issues appear
- Document the issue details in the Critique section's footnotes

### 3. Scope and Phasing Assessment

**Evaluate complexity using checklist criteria:**
- Count major systems affected (renderer, entity manager, physics, UI, etc.)
- Assess architectural impact (new patterns, fundamental changes)
- Estimate file changes and coordination needed

**Determine phasing:**
- **High complexity** → Recommend breaking into phases
- **Medium complexity** → Ask if phasing would be beneficial
- **Low complexity** → Single phase implementation

**If phasing recommended:**
- Propose specific phase boundaries with deliverable outcomes
- Identify which features go in which phase
- Ensure Phase 1 is testable and demonstrable on its own

### 4. Ask Clarifying Questions

**Before producing the final document, ask questions to resolve:**
- Ambiguities or contradictions in source documents
- Missing technical details needed for implementation
- Scope decisions (what's in vs out for this version)
- Approach choices when multiple valid options exist
- Phasing preferences if recommended

**Use the AskUserQuestion tool** to gather these clarifications before finalizing.

**Question categories from checklist:**
- Goal and scope clarity
- Technical approach verification
- Phasing and priority decisions

### 5. Synthesize Final Implementation Plan

**Use the template:**
- Copy structure from `assets/implementation-template.md`
- Fill in all sections based on analysis and user answers

**Required sections:**

1. **Goal** - Specific, measurable objective with success criteria
2. **Architecture Changes** - New/modified components, integration points, data structures
3. **Step-by-step Implementation** - Detailed steps with files affected, validation points
4. **Testing Strategy** - Unit tests, integration tests, manual testing, edge cases
5. **Critique** - Separate section with:
   - Strengths of the plan
   - Potential Issues with footnote details
   - Recommendations for improvement

**Quality standards:**
- Reference specific files with paths when possible (e.g., `src/systems/script_system.cpp`)
- Include code structure examples where helpful
- Make steps concrete and actionable, not vague
- Ensure each step has validation criteria
- Add inline footnotes `[^1]` where issues exist, with details in Critique

### 6. Present the Final Plan

**Deliver the complete document:**
- Present the full implementation plan formatted in markdown
- Highlight any remaining open questions or decisions needed
- Indicate if phasing is recommended and why

**Ensure it's implementation-ready:**
- Another developer could execute this plan without asking questions
- All integration points are identified
- Files and locations are specified
- Edge cases are addressed

## Reference Materials

**For detailed review criteria:**
- See `references/review-checklist.md` for comprehensive technical feasibility checks, phasing criteria, and common issues to flag

**For quality standards:**
- See `references/examples.md` for examples of good vs problematic implementation plans

**For document structure:**
- See `assets/implementation-template.md` for the template to use when creating the final plan

## Common Patterns

### When scope is too large
- Identify phase boundaries based on system dependencies
- Ensure Phase 1 delivers core value and is testable
- Defer UI polish, optimizations, and advanced features to later phases

### When documents conflict
- Ask clarifying questions to resolve contradictions
- Identify which approach better fits the architecture
- Document the decision and rationale in the plan

### When technical approach is unclear
- Research the existing codebase for similar patterns
- Propose an approach based on existing conventions
- Ask for confirmation if multiple valid options exist

### When details are missing
- Identify what information is needed for implementation
- Ask specific technical questions before finalizing
- Don't make assumptions—clarify with the user

## Quality Checklist

Before delivering the final plan, verify:

- [ ] Goal is specific and measurable
- [ ] All major systems and integration points identified
- [ ] Implementation steps are concrete (not vague like "implement feature X")
- [ ] Files and code locations are specified where possible
- [ ] Edge cases and error handling addressed
- [ ] Testing strategy includes unit, integration, and manual tests
- [ ] Critique section includes both strengths and potential issues
- [ ] Inline footnote references `[^1]` used for issues
- [ ] Scope is appropriate (or phasing recommended)
- [ ] Plan is implementation-ready without further questions
