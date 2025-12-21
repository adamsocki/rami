# Procedural World System - Urban Morphology & Terrain

**Created:** 2025-12-20
**Last Updated:** 2025-12-20
**Status:** Planning
**Complexity:** Very High (Multi-phase, long-term)

---

## Implementation Readiness

> **Phase 1 (Terrain System)** is ready for implementation. The design is sufficiently defined to begin coding.
>
> **Phases 2-9** are exploratory designs still undergoing development. These represent current thinking and direction, but should **not** be treated as settled plans. Expect significant evolution as Phase 1 implementation reveals new insights and as design thinking continues.
>
> This document is a living artifact. Update it as understanding deepens.

---

## Vision

A procedural world generation system that simulates how human settlements emerge, evolve, and transform. Development is driven by the interplay of geography, policy, existing structures, and accumulated decisions. The player exercises agency through presence and choices, then observes the rippling effects as urban forms respond.

This is both:
- **An explorable experience** - First-person discovery, building mental maps, witnessing change
- **A research/analysis tool** - Understanding urban morphology, comparing policy outcomes, studying how cities form and transform

### Core Philosophy

The *process* of urban generation is the content, not just the output. Different configurations of terrain, policy, and starting conditions should produce meaningfully different outcomes. The same policy applied to a Texas ghost town vs. a Dallas neighborhood vs. virgin wilderness should unfold differently - each starting condition carries its own constraints and momentum.

### Key References

- Kevin Lynch's "Image of the City" - Paths, edges, districts, nodes, landmarks
- Urban morphology studies - How geography, history, and policy shape settlement
- SimCity/Cities Skylines - Zoning and growth simulation
- Minecraft - Chunk-based world generation, exploration-driven revelation

---

## Design Principles

### 1. Generative Forces Are Cyclical

No single factor is "the foundation." Development emerges from the interplay of multiple forces, each influencing and constraining the others:

```
        ┌──────────────┐
        │   TERRAIN    │ ←── Physical geography, topography, water
        └──────┬───────┘
               ↓
        ┌──────────────┐
        │   EXISTING   │ ←── Built structures, infrastructure, historical layers
        │  STRUCTURES  │
        └──────┬───────┘
               ↓
        ┌──────────────┐
        │   POLICY     │ ←── Zoning, regulations, planning decisions
        └──────┬───────┘
               ↓
        ┌──────────────┐
        │  INFLUENCE   │ ←── Proximity effects, desire lines, economic pressure
        └──────┬───────┘
               ↓
        ┌──────────────┐
        │   DECISION   │ ←── Player choices, simulation choices, historical accidents
        └──────┬───────┘
               │
               └─────────────→ (feeds back into all of the above)
```

Each force can dominate in different scenarios:
- **Wilderness start:** Terrain dominates initially
- **Ghost town redevelopment:** Existing structures constrain options
- **Policy experiment:** Zoning, or its absence, reshapes what's possible
- **Player-driven:** Decisions ripple outward

### 2. Player Agency Through Observation

The player influences development through presence and decisions, but experiences results through observation rather than direct construction. You're a participant in a developing world, not a city planner with god powers.

**The cycle:**
1. Player makes choices (where to go, what to prioritize, policy preferences)
2. Simulation responds over time
3. Player observes results in the world
4. Results inform next choices

This creates a feedback loop where agency feels meaningful but the world has its own momentum.

### 3. Multiple Starting Conditions

The system supports different entry points, each with distinct dynamics:

| Starting Condition | Characteristics |
|-------------------|-----------------|
| **Wilderness** | Terrain + water as primary constraints. Watch first settlement emerge. |
| **Ghost Town** | Existing structures (decayed). Infrastructure skeleton remains. Redevelopment vs. abandonment tension. |
| **Suburban Edge** | Existing low-density development. Infill, densification, or continued sprawl? |
| **Urban Core** | Dense existing fabric. Redevelopment, preservation, gentrification dynamics. |
| **Historical Moment** | Start at specific era (e.g., pre-highway, pre-automobile). Watch transformations unfold. |
| **Post-Disaster** | Damaged structures, disrupted infrastructure. Rebuild patterns. |

**Scenario Definition:**
```c
struct WorldScenario {
    char name[64];
    char description[256];

    // Starting conditions
    enum StartingCondition type;
    char terrain_seed[32];          // For procedural terrain
    char import_path[256];          // For imported layouts (GIS, OSM, custom)

    // Initial state
    int starting_year;
    float initial_population;
    struct UrbanRuleSet* initial_policy;

    // Existing structures (if applicable)
    struct ExistingStructure* structures;
    int structure_count;
    float decay_level;              // 0 = pristine, 1 = ruins

    // Constraints
    float development_budget;       // Economic constraint
    int preservation_zones;         // Historic areas that resist change
};
```

### 4. Multi-Scale Experience

- **Street level** - Human scale, facades, textures, wayfinding
- **Neighborhood** - Block patterns, local density
- **District** - Land use, major infrastructure
- **Region** - Growth patterns, geographic constraints

### 5. Temporal Layers

Development happens over time. The option to scrub through history or compare policy branches exists as an analytical tool, but the primary experience is real-time presence in a changing world. 

---

## Architecture Overview

```
┌─────────────────────────────────────────────────────────────────┐
│                        PLAYER EXPERIENCE                         │
│  First-Person Exploration ←→ Analytical/Map View ←→ Time Scrub  │
└─────────────────────────────────────────────────────────────────┘
                              ↑
┌─────────────────────────────────────────────────────────────────┐
│                      WORLD STATE MANAGER                         │
│         Current snapshot + Historical states + Branches          │
└─────────────────────────────────────────────────────────────────┘
                              ↑
┌───────────────┬───────────────┬───────────────┬─────────────────┐
│    TERRAIN    │   EXISTING    │    POLICY     │   INFLUENCE     │
│    SYSTEM     │  STRUCTURES   │    SYSTEM     │    SYSTEM       │
│  - Heightmaps │  - Imports    │  - Rule sets  │  - Proximity    │
│  - Erosion    │  - Decay      │  - Zoning     │  - Desire lines │
│  - Water      │  - Adaptation │  - Regulations│  - Economics    │
└───────────────┴───────────────┴───────────────┴─────────────────┘
                              ↑
┌─────────────────────────────────────────────────────────────────┐
│                    URBAN GROWTH SIMULATION                       │
│       Integrates all forces → produces development changes       │
└─────────────────────────────────────────────────────────────────┘
                              ↑
┌─────────────────────────────────────────────────────────────────┐
│                    BUILDING GENERATION                           │
│         Procedural geometry + Style sets + LOD pipeline          │
└─────────────────────────────────────────────────────────────────┘
                              ↑
┌─────────────────────────────────────────────────────────────────┐
│                      CHUNK/STREAMING SYSTEM                      │
│            Load/unload based on player position + view           │
└─────────────────────────────────────────────────────────────────┘
```

### Integration with Rami

| Rami Component | World System Usage |
|----------------|-------------------|
| ECS Components | TerrainChunk, Settlement, Building, Road, etc. |
| Vulkan Renderer | Terrain mesh, instanced buildings, LOD switching |
| Level Editor | Scenario setup, rule set editing, analysis overlays |
| Cartridge System | `procedural_world_cartridge` for the experience |
| Camera System | Street-level, drone, map view modes |

---

## Implementation Phases

### Phase 1: Terrain System

**Status:** Not Started
**Goal:** Generate and render explorable terrain with geographic analysis

*Note: Terrain is the first implementation step because it's technically foundational for the renderer, but conceptually it's one force among many.*

#### 1.1 Heightmap Terrain Renderer

**New Files:**
- `src/terrain/terrain_mesh.h` - Terrain mesh generation
- `src/terrain/terrain_mesh.cpp`
- `src/terrain/terrain_renderer.h` - Vulkan terrain rendering
- `src/terrain/terrain_renderer.cpp`

**Components:**
```c
struct TerrainChunkComponent {
    struct ComponentHeader header;
    int chunk_x;
    int chunk_z;
    float* heightmap;           // Raw height data
    int resolution;             // Vertices per side
    float chunk_size;           // World units
    float min_height;
    float max_height;
    uint32_t mesh_index;        // GPU mesh reference
    int needs_rebuild;          // Dirty flag
};
```

**Terrain Mesh Structure:**
```c
struct TerrainMesh {
    VkBuffer vertex_buffer;
    VkBuffer index_buffer;
    VkDeviceMemory vertex_memory;
    VkDeviceMemory index_memory;
    uint32_t index_count;
    int chunk_x, chunk_z;
};

struct TerrainSystem {
    struct TerrainMesh* chunks;
    int chunk_count;
    int chunks_allocated;
    float chunk_size;           // World units per chunk
    int chunk_resolution;       // Vertices per chunk side
    // Generation params
    int seed;
    float base_frequency;
    int octaves;
    float persistence;
    float lacunarity;
};
```

**Vulkan Integration:**
- New terrain vertex format: position, normal, UV, slope, moisture
- Terrain shader with texture splatting based on slope/height
- Separate from entity rendering pipeline (terrain-specific optimizations)

#### 1.2 Noise-Based Generation

**New Files:**
- `src/terrain/noise.h` - Noise generation utilities
- `src/terrain/noise.cpp`

**Noise Functions:**
```c
float SimplexNoise2D(float x, float y, int seed);
float FractalNoise2D(float x, float y, int seed, int octaves,
                     float persistence, float lacunarity);
float RidgedNoise2D(float x, float y, int seed);  // For mountains
float WarpedNoise2D(float x, float y, int seed);  // Domain warping
```

**Height Generation:**
```c
float GenerateHeight(float world_x, float world_z, TerrainParams* params) {
    float base = FractalNoise2D(world_x * params->frequency,
                                 world_z * params->frequency,
                                 params->seed,
                                 params->octaves,
                                 params->persistence,
                                 params->lacunarity);

    // Apply ridged noise for mountain ranges
    float ridged = RidgedNoise2D(world_x * 0.001f, world_z * 0.001f,
                                  params->seed + 1);

    return lerp(base, ridged, params->mountain_blend) * params->amplitude;
}
```

#### 1.3 Geographic Analysis Layer

**New Files:**
- `src/terrain/terrain_analysis.h`
- `src/terrain/terrain_analysis.cpp`

**Analysis Data (per vertex or per cell):**
```c
struct TerrainAnalysis {
    float slope;                // 0-90 degrees
    float aspect;               // Direction slope faces (radians)
    float curvature;            // Concave/convex
    float water_accumulation;   // Flow accumulation
    float distance_to_water;    // Nearest water body
    float flatness_score;       // Local flatness (buildability)
    int biome;                  // Derived from height + moisture
};
```

**Water Flow Algorithm:**
1. For each cell, determine flow direction (steepest descent)
2. Accumulate flow from upstream cells
3. Cells above threshold become rivers/streams
4. Depressions become lakes

**Buildability Scoring:**
```c
float CalculateBuildability(TerrainAnalysis* analysis) {
    float score = 1.0f;
    score *= 1.0f - (analysis->slope / 45.0f);  // Steep = bad
    score *= analysis->flatness_score;
    if (analysis->water_accumulation > FLOOD_THRESHOLD) {
        score *= 0.1f;  // Flood plains less desirable
    }
    return clamp(score, 0.0f, 1.0f);
}
```

#### 1.4 Terrain Import (for existing layouts)

**Support for non-procedural terrain:**
```c
struct TerrainImport {
    enum ImportType {
        Import_Heightmap_Image,     // PNG/TIFF heightmap
        Import_DEM,                 // Digital Elevation Model
        Import_Flat,                // Flat plane (for urban-only scenarios)
    } type;
    char path[256];
    float scale_horizontal;
    float scale_vertical;
    float offset[3];
};
```

This enables:
- Real-world terrain (Dallas area DEM)
- Flat terrain for pure urban experiments
- Custom heightmaps for specific scenarios

#### 1.5 Debug Visualization

Extend existing debug rendering:
- Slope overlay (color gradient)
- Water flow lines
- Buildability heat map
- Contour lines

**Editor Integration:**
- Terrain generation panel with noise parameters
- Real-time preview as parameters change
- Import terrain from file
- Save/load terrain seeds and parameters

#### Phase 1 Deliverables

- [ ] Walk around procedurally generated terrain
- [ ] Import terrain from heightmap/DEM
- [ ] See water pooling in low areas (visual, not physics)
- [ ] Debug overlay showing where building is viable
- [ ] Editor UI for terrain parameters
- [ ] Chunk loading/unloading based on player position

---

### Phase 2: Existing Structures & Import System

**Status:** Not Started
**Goal:** Support starting from existing urban fabric, not just wilderness

#### 2.1 Structure Import

**New Files:**
- `src/urban/structure_import.h`
- `src/urban/structure_import.cpp`

**Import Sources:**
```c
enum ImportSource {
    Import_OSM,             // OpenStreetMap data
    Import_GeoJSON,         // Custom GeoJSON
    Import_Shapefile,       // GIS shapefiles
    Import_Custom,          // Rami's own format
};

struct ImportedStructure {
    float footprint[MAX_FOOTPRINT_VERTS * 2];  // 2D polygon
    int footprint_vert_count;
    float height;
    int floors;
    enum LandUse use;
    int construction_year;      // For age-based analysis
    int condition;              // 0-100, affects decay/redevelopment
    char type_tag[64];          // "house", "commercial", etc.
};
```

#### 2.2 Structure Decay & Adaptation

For ghost town / redevelopment scenarios:

```c
struct StructureState {
    int original_structure_id;
    float decay;                // 0 = pristine, 1 = collapsed
    float occupancy;            // 0 = vacant, 1 = full use
    int adapted;                // Has use changed from original?
    enum LandUse current_use;
    int demolition_scheduled;
    int renovation_scheduled;
};
```

**Decay Over Time:**
- Vacant structures decay faster
- Decay affects buildability of site
- Severely decayed structures may collapse → empty parcel
- Some structures resist decay (historic, well-built)

#### 2.3 Infrastructure Skeleton

Roads and utilities from existing fabric:

```c
struct InfrastructureSkeleton {
    struct RoadSegment* roads;
    int road_count;

    // Utilities (optional, for advanced scenarios)
    struct UtilityLine* water_lines;
    struct UtilityLine* sewer_lines;
    struct UtilityLine* power_lines;

    // Capacity constraints
    float road_capacity[MAX_ROADS];
    float utility_capacity[MAX_UTILITIES];
};
```

Even in ghost town, roads persist longer than buildings. This skeleton constrains redevelopment patterns.

#### Phase 2 Deliverables

- [ ] Import structures from OSM/GeoJSON
- [ ] Render imported structures with appropriate LOD
- [ ] Decay simulation for vacant structures
- [ ] Infrastructure skeleton extraction and persistence
- [ ] Editor UI for import and scenario setup

---

### Phase 3: Settlement Seeds & Networks

**Status:** Not Started
**Goal:** Determine where development wants to happen and connect it

#### 3.1 Settlement Site Selection

**New Files:**
- `src/urban/settlement.h`
- `src/urban/settlement.cpp`

**Site Attractors (for wilderness start):**
```c
enum SiteAttractor {
    Attractor_RiverCrossing,    // Where paths cross rivers
    Attractor_RiverConfluence,  // Where rivers meet
    Attractor_Harbor,           // Sheltered coastline
    Attractor_DefensiveHill,    // Elevated, defensible
    Attractor_Crossroads,       // Path intersections
    Attractor_FertilePlain,     // Flat, good soil
    Attractor_ResourceSite,     // Mines, forests, etc.
    Attractor_ExistingStructure,// Near existing development
};

struct SettlementSeed {
    float position[3];
    enum SiteAttractor primary_attractor;
    float attractiveness_score;
    int founded_tick;           // When this settlement started
    int population;             // Current population
    int growth_tier;            // Village → Town → City
};
```

**For non-wilderness starts:**
Existing structures create implicit settlement seeds. Analysis of imported fabric identifies:
- Density centers (nodes)
- Commercial corridors (paths)
- Edges (highways, rivers, rail)
- Vacant opportunity sites

#### 3.2 Path/Road Network Generation

**New Files:**
- `src/urban/road_network.h`
- `src/urban/road_network.cpp`

**Road Types:**
```c
enum RoadType {
    Road_Trail,         // Foot traffic, follows terrain closely
    Road_Path,          // Light traffic, some grading
    Road_Road,          // Vehicles, more engineered
    Road_Highway,       // Major route, cuts through terrain
};

struct RoadSegment {
    float start[3];
    float end[3];
    enum RoadType type;
    float width;
    int age;            // Ticks since created
    float traffic;      // Usage metric
};
```

**Pathfinding (A* with terrain costs):**
```c
float TerrainTraversalCost(float from_x, float from_z,
                           float to_x, float to_z,
                           TerrainAnalysis* terrain) {
    float distance = Distance2D(from_x, from_z, to_x, to_z);
    float slope_penalty = powf(terrain->slope / 10.0f, 2.0f);
    float water_penalty = (terrain->water_accumulation > RIVER_THRESHOLD)
                          ? BRIDGE_COST : 0.0f;
    return distance * (1.0f + slope_penalty) + water_penalty;
}
```

**Desire Paths:**
- Traffic accumulates on segments
- High-traffic trails upgrade to paths, paths to roads
- Creates organic road hierarchy over time

#### Phase 3 Deliverables

- [ ] Automatic settlement seed placement based on terrain
- [ ] Seed extraction from existing structure analysis
- [ ] Path network connecting settlements
- [ ] Roads that follow terrain realistically
- [ ] Visual distinction between road types
- [ ] Network evolves as settlements grow

---

### Phase 4: Policy System & Rule Sets

**Status:** Not Started
**Goal:** Policies as a generative force equal to terrain

#### 4.1 Policy Framework

```c
struct PolicyLayer {
    // Zoning
    enum ZoningType default_zoning;
    struct ZoneOverlay* zone_overlays;  // Spatial zones
    int zone_count;

    // Regulations
    float max_height;
    float max_density;
    float min_lot_size;
    float setback_requirements[4];      // Front, back, left, right

    // Economic
    float development_subsidy;
    float preservation_incentive;
    float infrastructure_investment;

    // Character
    enum UrbanCharacter preferred_character;  // Dense, suburban, rural
    int historic_preservation_enabled;
    float teardown_resistance;          // How hard to demolish existing
};
```

#### 4.2 Rule Sets as Presets

```c
struct UrbanRuleSet {
    char name[64];
    struct PolicyLayer policy;

    // Growth pattern
    float organic_factor;           // 0 = strict grid, 1 = fully organic
    float density_gradient;         // How sharply density falls off from center

    // Road generation
    float road_curvature;
    float block_regularity;
    float alley_probability;

    // Building style
    int style_set_id;
    float height_variance;
    float setback_variance;
};
```

**Preset Rule Sets:**

| Rule Set | Character |
|----------|-----------|
| Medieval Organic | Winding streets, walls, market squares, mixed use |
| Colonial Grid | Regular blocks, wide main street, civic center |
| Industrial Era | Rail-oriented, worker housing, factories |
| Suburban Sprawl | Cul-de-sacs, separated uses, auto-oriented |
| New Urbanist | Mixed use, walkable, transit-oriented |
| Texas Exurban | Large lots, highways, strip commercial |

#### 4.3 Policy Changes Over Time

Policies can shift, creating eras:

```c
struct PolicyTimeline {
    struct PolicyChange* changes;
    int change_count;
};

struct PolicyChange {
    int tick;                       // When policy takes effect
    char description[256];
    struct PolicyLayer new_policy;
    float transition_speed;         // How fast change manifests
};
```

Example: Pre-war neighborhood → 1950s highway construction → 1990s decline → 2010s gentrification

#### Phase 4 Deliverables

- [ ] Policy data structures
- [ ] Multiple rule set presets
- [ ] Policy affects development decisions
- [ ] Policy timeline system
- [ ] Editor UI for policy configuration

---

### Phase 5: Chunk-Based Urban Generation

**Status:** Not Started
**Goal:** Generate coherent urban fabric as player explores

#### 5.1 Urban Chunk System

Each chunk can be in different states:
```c
enum ChunkUrbanState {
    Urban_Wilderness,       // No development
    Urban_Frontier,         // Scattered structures
    Urban_Village,          // Small cluster
    Urban_Town,             // Organized blocks
    Urban_Urban,            // Dense development
    Urban_Metro,            // High density
};

struct UrbanChunk {
    int chunk_x, chunk_z;
    enum ChunkUrbanState state;
    float development_pressure;  // From nearby settlements
    int parcels_count;
    struct Parcel* parcels;
    int buildings_count;
    struct BuildingPlacement* buildings;
};
```

#### 5.2 Parcel Subdivision

**Land Division:**
```c
struct Parcel {
    float bounds[4];        // min_x, min_z, max_x, max_z
    enum LandUse use;       // Residential, Commercial, Industrial, etc.
    float frontage;         // Road-facing length
    float depth;
    int building_index;     // -1 if empty
    int age;                // Ticks since subdivided
};
```

**Subdivision Rules (vary by rule set):**
- Medieval: Organic plots along roads, irregular shapes
- Grid: Regular rectangular blocks, consistent lot sizes
- Suburban: Cul-de-sacs, larger lots, curvilinear streets

#### 5.3 Coherence Across Chunks

When generating a new chunk:
1. Query neighboring chunks for edge conditions
2. Extend existing roads into new chunk
3. Match density/development level at boundaries
4. Ensure parcels align at chunk edges

```c
void GenerateUrbanChunk(int chunk_x, int chunk_z,
                        UrbanRuleSet* rules,
                        UrbanChunk* neighbors[4]) {
    // Get edge constraints from neighbors
    RoadConnection* west_roads = GetChunkEdgeRoads(neighbors[WEST], EDGE_EAST);
    RoadConnection* south_roads = GetChunkEdgeRoads(neighbors[SOUTH], EDGE_NORTH);

    // Extend roads into this chunk
    ExtendRoadsIntoChunk(chunk, west_roads, EDGE_WEST);
    ExtendRoadsIntoChunk(chunk, south_roads, EDGE_SOUTH);

    // Fill in internal road network based on rules
    GenerateInternalRoads(chunk, rules);

    // Subdivide blocks into parcels
    SubdivideBlocks(chunk, rules);

    // Place buildings on parcels
    PopulateParcels(chunk, rules);
}
```

#### Phase 5 Deliverables

- [ ] Urban generation triggered by exploration
- [ ] Coherent transitions between chunks
- [ ] Different rule sets produce different layouts
- [ ] Development density gradient from center outward

---

### Phase 6: Building Generation & LOD

**Status:** Not Started
**Goal:** Actual 3D structures with massive scale support

#### 6.1 Procedural Building Generation

**Building Archetypes:**
```c
enum BuildingArchetype {
    Building_House_Small,
    Building_House_Medium,
    Building_House_Large,
    Building_Shop,
    Building_Workshop,
    Building_Warehouse,
    Building_Tower,
    Building_Church,
    Building_Civic,
    // Era-specific variants...
};

struct ProceduralBuilding {
    enum BuildingArchetype archetype;
    float footprint[4];     // Bounding box
    int floors;
    float height;
    int style_set;          // Medieval, Colonial, Modern, etc.
    uint32_t seed;          // For deterministic variation
};
```

**Generation Pipeline:**
1. Choose archetype based on parcel size and zoning
2. Generate footprint within parcel bounds
3. Extrude floors with style-appropriate features
4. Add roof based on style
5. Generate facade details (windows, doors, trim)

#### 6.2 Style Sets

```c
struct BuildingStyleSet {
    char name[64];
    // Roof styles
    float gable_probability;
    float hip_probability;
    float flat_probability;
    // Materials
    int wall_material;      // Index into material palette
    int roof_material;
    int trim_material;
    // Proportions
    float floor_height_min;
    float floor_height_max;
    float window_ratio;     // Window area to wall area
    // Details
    int has_shutters;
    int has_balconies;
    int has_chimneys;
};
```

#### 6.3 LOD Pipeline

| LOD Level | Distance | Content |
|-----------|----------|---------|
| LOD0 | < 50m | Full geometry, all details |
| LOD1 | 50-200m | Simplified mesh, baked details |
| LOD2 | 200-500m | Box with facade texture |
| LOD3 | 500m-2km | Colored box, no texture |
| LOD4 | > 2km | Instanced cube, batch rendered |

**Instancing Strategy:**
- Group buildings by archetype + style + LOD
- Single draw call per group
- Instance buffer: position, rotation, scale, variation seed

#### Phase 6 Deliverables

- [ ] Procedural building geometry generation
- [ ] Multiple style sets (at least 2-3)
- [ ] LOD system with smooth transitions
- [ ] Efficient instanced rendering at scale
- [ ] Buildings match parcel shapes

---

### Phase 7: Real-Time Development & Player Influence

**Status:** Not Started
**Goal:** World changes in response to player presence and time

#### 7.1 Time System

```c
struct WorldTime {
    int tick;               // Atomic time unit
    float ticks_per_second; // Simulation speed
    int paused;
    // Calendar (optional)
    int year;
    int month;
    int day;
};

// Time scale options
enum TimeScale {
    Time_Paused,
    Time_Realtime,      // 1 tick = 1 second
    Time_Fast,          // 1 tick = 1 minute
    Time_Faster,        // 1 tick = 1 hour
    Time_Fastest,       // 1 tick = 1 day
};
```

#### 7.2 Development Simulation

Each tick:
1. Calculate growth pressure for each settlement
2. Expand settlement boundaries if pressure > threshold
3. Generate new roads at frontier
4. Subdivide new parcels
5. Queue building construction
6. Age existing structures (upgrade, decay, demolition)

**Player Influence Vectors:**
- **Presence:** Areas near player paths develop faster (or differently)
- **Exploration:** Discovered areas become "known" to simulation
- **Decisions:** Policy choices, route preferences, intervention points
- **Observation points:** Where player spends time viewing from

*(Exact mechanics remain exploratory)*

#### 7.3 Visual Feedback

- Construction animations (scaffolding → building)
- Seasonal changes (vegetation, lighting)
- Wear and aging on structures
- Growth indicators in UI

#### Phase 7 Deliverables

- [ ] Time system with variable speed
- [ ] Visible development over time
- [ ] Player actions influence growth patterns
- [ ] Save/load preserves world state and history

---

### Phase 8: Lynch Elements & Mental Mapping

**Status:** Not Started
**Goal:** First-person discovery mechanics based on "Image of the City"

#### 8.1 Lynch's Five Elements

```c
enum LynchElement {
    Lynch_Path,         // Routes of movement
    Lynch_Edge,         // Linear boundaries (walls, rivers, railways)
    Lynch_District,     // Recognizable areas with common character
    Lynch_Node,         // Strategic focal points (plazas, intersections)
    Lynch_Landmark,     // Distinct reference points (towers, monuments)
};

struct DiscoveredElement {
    enum LynchElement type;
    float position[3];
    float bounds[6];        // For paths, edges, districts
    char name[64];          // Generated or player-assigned
    int discovery_tick;
    float familiarity;      // 0-1, increases with exposure
};
```

#### 8.2 Fog of War / Mental Map

**Exploration State:**
```c
enum ExplorationState {
    Explore_Unknown,        // Never seen
    Explore_Glimpsed,       // Seen from distance
    Explore_Visited,        // Walked through
    Explore_Familiar,       // Repeatedly visited
    Explore_Mastered,       // Fully mapped mentally
};
```

**Mental Map Visualization:**
- Player's internal map is incomplete, distorted
- Compare to aerial "truth" view
- Measure accuracy of mental map
- Paths frequented become stronger in memory

#### 8.3 Wayfinding Challenges

Optional gameplay modes:
- Navigate to destination without map
- Sketch map of area from memory
- Identify landmarks for others
- Find shortest route after exploration

#### Phase 8 Deliverables

- [ ] Element detection and classification
- [ ] Fog of war / progressive revelation
- [ ] Mental map representation
- [ ] Comparison tools (mental vs. actual)

---

### Phase 9: Analytical Mode & Time Scrubbing

**Status:** Not Started
**Goal:** Research tools for studying urban development

#### 9.1 Historical State Management

```c
struct WorldSnapshot {
    int tick;
    // Compressed state - delta from previous?
    struct SettlementState* settlements;
    struct RoadState* roads;
    // Building-level might be too heavy - sample?
};

struct WorldHistory {
    struct WorldSnapshot* snapshots;
    int snapshot_count;
    int snapshot_interval;      // Ticks between snapshots
};
```

#### 9.2 Analysis Overlays

- **Age map:** Color by construction date
- **Density:** Population or building density
- **Land use:** Residential/commercial/industrial
- **Growth vectors:** Direction and speed of expansion
- **Connectivity:** Network analysis (shortest paths, centrality)

#### 9.3 Policy Branching

Create alternate timelines:
1. Save current state as branch point
2. Apply different rule set or policy
3. Run simulation forward
4. Compare outcomes

```c
struct PolicyBranch {
    int branch_point_tick;
    char description[256];
    struct UrbanRuleSet rules;
    struct WorldState* result_state;
};
```

#### Phase 9 Deliverables

- [ ] Snapshot system for world history
- [ ] Time scrubber UI
- [ ] Analysis overlay system
- [ ] Branch and compare feature

---

## Example Scenarios

### Scenario: West Texas Ghost Town

**Starting Condition:**
- Import small town layout (20-30 structures)
- Set decay level to 0.6 (significant deterioration)
- Infrastructure skeleton: main street, rail spur, water tower
- Population: 50 (down from peak 500)

**Policy:**
- Minimal zoning
- Low development pressure
- High preservation sentiment vs. economic reality

**Questions to Explore:**
- What triggers redevelopment vs. continued decline?
- How does one new business affect the whole town?
- What role does the player's presence play?

### Scenario: Dallas Suburban Edge

**Starting Condition:**
- Import actual neighborhood from OSM
- Set to 2010 state
- Full infrastructure, established patterns

**Policy Timeline:**
- 2010: Suburban status quo
- 2015: Light rail extension
- 2020: Density bonus near station

**Questions to Explore:**
- How does transit change development patterns?
- Where does infill happen first?
- What gets torn down vs. preserved?

### Scenario: Wilderness River Valley

**Starting Condition:**
- Procedural terrain with river
- No existing structures
- Population: 0

**Policy:**
- Medieval organic rules initially
- Watch for organic pattern emergence

**Questions to Explore:**
- Where does first settlement form?
- How does river shape development?
- What happens when population hits thresholds?

---

## Open Questions

### Gameplay / Experience

- [ ] What is the player's explicit goal, if any? Pure exploration? Specific objectives?
- [ ] How much should player decisions matter vs. observing autonomous development?
- [ ] Should there be a "win" condition or is it purely sandbox?
- [ ] Multiplayer potential? Shared worlds?

### Technical

- [ ] Chunk coherence strategy - seamless vs. "history already happened"?
- [ ] How much history to store for time scrubbing?
- [ ] Terrain modification by urban development (cut/fill, canals)?
- [ ] Interior spaces - generate or ignore?
- [ ] Real-world data import pipeline (OSM, GIS)?

### Scope

- [ ] Initial target: one rule set working end-to-end, or broad but shallow?
- [ ] Asset approach: fully procedural geometry, or modular pieces?
- [ ] Target hardware: what scale should work on what specs?

---

## Progress Log

### 2025-12-20

- Created initial planning document
- Defined 9-phase implementation roadmap
- Revised "Terrain as Foundation" → "Generative Forces Are Cyclical"
- Added multiple starting conditions (wilderness, ghost town, suburban, etc.)
- Added Phase 2: Existing Structures & Import System
- Added Phase 4: Policy System & Rule Sets
- Documented example scenarios (West Texas ghost town, Dallas suburban edge)
- Identified open questions for future sessions

---

## Notes & Evolution

*Use this section to capture ideas, pivots, and discoveries as implementation progresses.*

### Terrain Ideas

- Consider hydraulic erosion simulation for more realistic terrain
- Thermal erosion for cliff faces and talus slopes
- Vegetation layer tied to moisture/slope analysis

### Urban Ideas

- Market squares as special attractor nodes
- Religious buildings as landmarks with influence radius
- Transportation mode shifts (foot → horse → rail → car) changing urban form
- "Path dependence" - early decisions constrain future options

### Player Experience Ideas

- "Founding moment" - player places first settlement seed (wilderness mode)
- "Arrival moment" - player enters existing place, discovers its logic
- Name generator for streets, districts, landmarks
- Photo mode for capturing city evolution
- Journal/notebook for player annotations

### Data & Research Ideas

- Export metrics for academic analysis
- Compare procedural outcomes to real-world urban data
- Calibrate rule sets against known cities

---

## References

### Academic

- Lynch, Kevin. "The Image of the City" (1960)
- Alexander, Christopher. "A Pattern Language" (1977)
- Hillier, Bill. "Space is the Machine" (1996) - Space syntax
- Batty, Michael. "Cities and Complexity" (2005)
- Kostof, Spiro. "The City Shaped" (1991)

### Technical

- Perlin, Ken. "Improving Noise" (2002)
- Muller, Pascal. "Procedural Modeling of Cities" (2001) - CityEngine foundations
- Parish, Yoav. "Procedural Modeling of Cities" (SIGGRAPH 2001)
- OpenStreetMap data formats and APIs

### Games

- SimCity series - Zone-based growth simulation
- Cities: Skylines - Modern city builder mechanics
- Townscaper - Organic building generation
- Minecraft - Chunk-based world generation