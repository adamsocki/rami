# Endless Runner Game Architecture

## Overview
This document outlines the architecture for an endless runner game featuring a player on a track with obstacles moving toward them. The game will utilize instanced rendering for thousands of floor tiles and obstacles, implement collision detection, and include advanced gameplay mechanics like increasing speed and double jump.

## Game Design

### Core Mechanics
1. **Player Movement**: Player moves along a track with lane-changing capabilities
2. **Obstacle System**: Procedurally generated obstacles that move toward the player
3. **Collision Detection**: Event-based collision system using existing physics
4. **Progression**: Speed increases every 10 seconds for increasing difficulty
5. **Advanced Mechanics**: Double jump ability for the player
6. **Visual Effects**: Dynamic visualizations that respond to gameplay
7. **Scoring**: High score tracking with restart mechanics

### Game Flow
1. Player starts at beginning of track
2. Floor tiles and obstacles are procedurally generated ahead of player
3. Obstacles move toward player at increasing speed
4. Player can move between lanes to avoid obstacles
5. Player can perform double jump to avoid certain obstacles
6. Collision with obstacle resets game to start
7. Score increases based on distance traveled
8. Speed increases every 10 seconds
9. Player can restart after collision

## Technical Architecture

### Cartridge Structure
The game will be implemented as a new cartridge following the existing cartridge system pattern:

```
src/cartridges/
├── endless_runner_cartridge.h
└── endless_runner_cartridge.cpp
```

### Core Components

#### 1. Player System
- **Entity**: Player character with Transform, Render, and Collider components
- **Movement**: Track-based movement with lane changing (left/right)
- **Physics**: Gravity-based jumping with double jump capability
- **Controls**: WASD or arrow keys for movement, Space for jump

#### 2. Track System
- **Floor Tiles**: Instanced rendering of floor segments
- **Procedural Generation**: Infinite track generation ahead of player
- **Lane System**: Multiple lanes for player movement
- **Visual Effects**: Dynamic track visualizations

#### 3. Obstacle System
- **Obstacle Types**: Different obstacle geometries and behaviors
- **Spawning**: Procedural obstacle generation based on difficulty
- **Movement**: Obstacles move toward player at game speed
- **Collision**: Collider components for physics interactions

#### 4. Rendering System
- **Instanced Rendering**: Efficient rendering of thousands of objects
- **Batching**: Group similar objects for optimal draw calls
- **Materials**: Different materials for player, floor, and obstacles
- **Visual Effects**: Particle systems and dynamic lighting

#### 5. Game State System
- **Score Tracking**: Distance-based scoring system
- **Speed Progression**: Increasing difficulty over time
- **High Score**: Persistent high score tracking
- **Game States**: Playing, Game Over, Restart

#### 6. Collision System
- **Physics Integration**: Use existing physics system for collision detection
- **Event Handling**: Event_Collision events for game logic
- **Trigger Zones**: Special collision areas for game events

### Data Structures

#### Player Data
```c
struct PlayerData {
    float position[3];          // Current position
    float velocity[3];          // Current velocity
    int current_lane;           // Current lane (0, 1, 2)
    int target_lane;            // Target lane for smooth movement
    int grounded;               // Is player on ground
    int can_double_jump;        // Can player double jump
    float jump_cooldown;        // Cooldown timer for jumps
};
```

#### Track Data
```c
struct TrackSegment {
    float position_z;           // Z position of segment
    int type;                   // Segment type (straight, curve, etc.)
    int obstacle_lane;          // Lane with obstacle (-1 for none)
    int obstacle_type;          // Type of obstacle
};
```

#### Game State
```c
struct GameState {
    float speed;                // Current game speed
    float distance;             // Distance traveled
    float time_elapsed;         // Time since start
    int score;                  // Current score
    int high_score;             // Best score
    int game_over;              // Is game over
    float restart_cooldown;     // Cooldown before restart
};
```

### Instanced Rendering Implementation

#### Instance Data Structure
```c
struct InstanceData {
    mat4 model_matrix;          // Model transformation matrix
    vec4 color;                 // Tint color
    int material_id;            // Material index
    int type;                   // Object type (floor, obstacle, etc.)
};
```

#### Rendering Pipeline
1. **Instance Buffer**: Dynamic buffer for all instances
2. **Batching**: Group instances by material for efficient rendering
3. **Culling**: Frustum culling for off-screen objects
4. **Updates**: Update only changed instances each frame

### Collision Detection Integration

#### Collider Setup
- **Player**: Capsule collider for accurate collision
- **Obstacles**: Box or sphere colliders based on type
- **Floor**: Trigger colliders for ground detection

#### Event Handling
- **Event_Collision**: Handle player-obstacle collisions
- **Event_TriggerEnter**: Handle player-floor interactions
- **Custom Events**: Game-specific events for scoring, etc.

### Performance Considerations

#### Optimization Strategies
1. **Object Pooling**: Reuse obstacle and floor tile objects
2. **Level of Detail**: Simplified meshes for distant objects
3. **Frustum Culling**: Don't render off-screen objects
4. **Batching**: Group similar objects for fewer draw calls
5. **Memory Management**: Efficient allocation and deallocation

#### Instancing Benefits
- **Reduced Draw Calls**: Thousands of objects in single draw call
- **Memory Efficiency**: Shared geometry and materials
- **GPU Optimization**: Leverage GPU for transform calculations

## System Integration

### Event System Usage
The existing event system will handle:
- Collision events between player and obstacles
- Trigger events for ground detection
- Custom events for game state changes
- Script callbacks for advanced behaviors

### Physics System Integration
- Use existing collision detection functions
- Leverage broad-phase optimization
- Integrate with trigger system for ground detection

### Script System Compatibility
- Support for script components on game entities
- Custom event handling through script callbacks
- Parameter-driven behavior customization

## Implementation Roadmap

### Phase 1: Core Framework
1. Create endless runner cartridge
2. Implement basic player movement
3. Set up track generation system
4. Add instanced rendering for floor tiles

### Phase 2: Gameplay Mechanics
1. Implement obstacle generation and movement
2. Add collision detection system
3. Create speed progression mechanics
4. Implement double jump ability

### Phase 3: Visual Enhancements
1. Add visual effects and particle systems
2. Implement dynamic lighting
3. Create interesting visualizations
4. Add UI elements for score and controls

### Phase 4: Polish and Optimization
1. Optimize performance for thousands of instances
2. Add high score tracking
3. Implement restart mechanics
4. Polish controls and gameplay feel

## File Structure
```
src/cartridges/
├── endless_runner_cartridge.h
├── endless_runner_cartridge.cpp
└── endless_runner/
    ├── player_system.h
    ├── player_system.cpp
    ├── track_system.h
    ├── track_system.cpp
    ├── obstacle_system.h
    ├── obstacle_system.cpp
    ├── rendering_system.h
    ├── rendering_system.cpp
    ├── game_state.h
    ├── game_state.cpp
    └── utils.h
```

## Dependencies
- Existing cartridge system
- Physics and collision detection systems
- Event system for game logic
- Instanced rendering pipeline
- Script system for extensibility

This architecture provides a solid foundation for implementing the endless runner game while leveraging the existing engine systems and following established patterns.