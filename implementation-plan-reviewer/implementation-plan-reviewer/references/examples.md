# Implementation Plan Examples

This document shows examples of good and problematic implementation plans to illustrate quality standards.

## Example 1: Good Implementation Plan

### Goal
Add hot-reload support for game scripts, allowing developers to modify script behavior without restarting the application. This improves iteration speed during development.

### Architecture Changes

**New Components:**
- `ScriptWatcher` - Monitors script files for changes using filesystem notifications
- `ScriptRegistry` - Tracks loaded scripts and their timestamps
- Hot-reload flag in `ScriptComponent` to enable/disable per-entity

**Modified Systems:**
- `ScriptSystem` - Add reload hooks and state preservation logic
- `FileSystem` utilities - Add file monitoring capabilities

**Integration Points:**
- Event system will emit `Script_Reloaded` events
- Editor UI will show hot-reload status indicator
- Script instances preserve state across reloads via serialization

### Step-by-step Implementation

1. **Add file monitoring infrastructure** [^1]
   - Create `ScriptWatcher` class in `src/core/script_watcher.h`
   - Use platform-specific file watching (FSEvents on macOS, inotify on Linux)
   - Poll fallback for unsupported platforms
   - Files: `src/core/script_watcher.h`, `src/core/script_watcher.cpp`

2. **Implement script registry**
   - Add `ScriptRegistry` to track loaded scripts
   - Store: script path, load timestamp, active instances
   - Files: `src/systems/script_system.cpp` (add registry as static member)

3. **Add reload logic to ScriptSystem**
   - On file change notification, check if script is in registry
   - Serialize current state of affected script instances
   - Reload script source
   - Recreate instances with preserved state
   - Emit `Script_Reloaded` event
   - Files: `src/systems/script_system.cpp`, `src/core/component.h` (add hot_reload flag)

4. **Add editor UI indication**
   - Show "🔄" indicator next to scripts with hot-reload enabled
   - Display last reload time in property inspector
   - Files: `src/editor/editor_ui.cpp`

5. **Handle edge cases**
   - Script syntax errors during reload → keep old version, show error
   - State serialization failure → warn and reset to defaults
   - Rapid successive changes → debounce with 500ms delay

### Testing Strategy

**Unit tests:**
- `ScriptWatcher` detects file modifications correctly
- `ScriptRegistry` tracking and lookup
- State serialization/deserialization for script instances

**Integration tests:**
- Modify script file → verify script instances update
- Script with errors → verify old version retained
- Multiple entities with same script → all update correctly

**Manual testing:**
- Load level with PlayerController script
- Modify script behavior (e.g., change movement speed)
- Verify change reflects in-game without restart
- Test with syntax error → verify error handling

### Critique

**Strengths:**
- Well-scoped: focuses on core hot-reload without over-engineering
- Clear integration points identified
- Edge cases explicitly handled
- Platform compatibility considered

**Potential Issues:**
- [^1] File watching implementation varies by platform - may need testing across macOS/Linux/Windows
- State serialization assumes scripts use serializable data - may not work for all script types
- Performance impact of file watching not addressed

**Recommendations:**
- Add performance budget: file watching should use <1% CPU
- Consider feature flag to disable hot-reload in production builds
- Document which script state is preserved vs reset

---

## Example 2: Problematic Implementation Plan (Overly Vague)

### Goal
Improve the rendering system

### Changes
- Update the Vulkan renderer
- Add new features to make rendering better
- Optimize performance
- Fix rendering bugs

### Implementation
1. Research rendering techniques
2. Implement improvements
3. Test changes
4. Deploy to production

### Testing
- Make sure it works
- Check performance is better

### Issues with This Plan

**Problems:**
- **Vague goal**: "Improve" is not specific - what exactly needs improvement?
- **No technical details**: What Vulkan features? Which optimizations?
- **Missing architecture**: No mention of what changes where
- **No measurable outcomes**: "Better" is subjective
- **Implementation steps are useless**: "Implement improvements" provides no guidance
- **Testing is inadequate**: No specific test cases or acceptance criteria
- **Missing scope boundary**: Could expand infinitely

**How to fix:**
- Specify exact problem: "Reduce frame time from 32ms to 16ms for scenes with 1000+ entities"
- Detail technical approach: "Implement instanced rendering for entities sharing materials"
- Break down implementation: Specific file changes and code locations
- Define success metrics: Quantifiable performance targets
- Identify test scenarios: "Scene with 2000 cubes should maintain 60 FPS"

---

## Example 3: Problematic Implementation Plan (Scope Too Large)

### Goal
Implement complete multiplayer networking system with server browser, matchmaking, voice chat, and replay system

### Architecture Changes
- Add networking layer using custom UDP protocol
- Build dedicated server infrastructure
- Implement client-side prediction and server reconciliation
- Add voice chat with spatial audio
- Build replay recording and playback system
- Create server browser with filters and favorites
- Implement matchmaking with skill-based ranking
- Add anti-cheat system

### Implementation
[100+ steps covering all features simultaneously]

### Issues with This Plan

**Problems:**
- **Too many major systems**: Networking, voice, replays, matchmaking, anti-cheat
- **Each component is complex**: Every bullet point is a major project
- **No clear MVP**: Everything implemented at once
- **High risk**: No incremental validation points
- **Overwhelming scope**: Would take months to implement
- **Interdependencies unclear**: Which pieces need what?

**How to fix with phasing:**

**Phase 1: Basic Networking Foundation**
- Goal: Two players can connect and see each other move
- Custom UDP protocol with connection management
- Basic entity state synchronization
- Simple client-side prediction
- Test: Two clients can join and play together locally

**Phase 2: Dedicated Server**
- Goal: Run headless server, multiple clients connect
- Server authority for game state
- Client-server architecture
- Test: 4+ players on dedicated server

**Phase 3: Server Browser**
- Goal: Discover and join available servers
- LAN discovery
- Simple server list UI
- Test: Players can find and join servers

**Phase 4+: Advanced Features** (future)
- Matchmaking
- Voice chat
- Replay system
- Anti-cheat

**Why this is better:**
- Each phase delivers working functionality
- Can stop after any phase if priorities change
- Validates technical approach incrementally
- Each phase is achievable in reasonable timeframe
- Dependencies are explicit
