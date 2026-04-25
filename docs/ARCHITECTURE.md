# Architecture Overview

## System Architecture

```
┌─────────────────────────────────────────────────────┐
│            Gravity Simulation Engine                │
├─────────────────────────────────────────────────────┤
│                                                       │
│  ┌──────────────┐    ┌──────────────┐               │
│  │   Physics    │    │   Rendering  │               │
│  │   Engine     │───▶│   Engine     │               │
│  └──────────────┘    └──────────────┘               │
│        │                    │                        │
│        │ Particle Data      │ GL Commands            │
│        ▼                    ▼                        │
│   ┌─────────────┐    ┌──────────────┐               │
│   │ N-Body      │    │  OpenGL 3.3  │               │
│   │ Gravity     │    │  Shaders     │               │
│   │ Calc        │    │  & Buffers   │               │
│   └─────────────┘    └──────────────┘               │
│                                                       │
│  ┌──────────────────────────────────────────┐        │
│  │         Input & Camera System            │        │
│  │  (GLFW Window, Keyboard, Mouse Events)   │        │
│  └──────────────────────────────────────────┘        │
│                                                       │
└─────────────────────────────────────────────────────┘
```

## Module Breakdown

### 1. Physics Module

**Responsibilities:**
- N-body gravity calculations
- Force computations between particles
- Velocity and position updates
- Collision detection (future)

**Key Functions:**
- `calculateForces()` - Compute gravitational forces
- `updateParticles()` - Update velocities and positions
- `addParticle()` - Create new particle

**Data Structures:**
- Particle array with position, velocity, mass
- Force accumulator vectors

### 2. Rendering Module

**Responsibilities:**
- OpenGL context management
- Shader compilation and linking
- Vertex buffer management (VAO/VBO)
- Projection and view matrices

**Key Components:**
- Vertex Shader - Transform vertices to screen space
- Fragment Shader - Color pixels with lighting effects
- Shader Program - Linked vertex + fragment shaders

**Data Structures:**
- VAO (Vertex Array Object)
- VBO (Vertex Buffer Object)
- EBO (Element Buffer Object) - optional

### 3. Input/Camera Module

**Responsibilities:**
- Window creation and management (GLFW)
- Keyboard input handling
- Mouse input processing
- Camera movement and rotation

**Input Map:**
- WASD - Camera translation
- Mouse - Camera rotation
- ESC - Exit
- SPACE - Pause/Resume

### 4. Shader System

**Vertex Shader:**
```glsl
- Input: vertex position, normal
- Uniform: model/view/projection matrices
- Output: screen position, lighting intensity
```

**Fragment Shader:**
```glsl
- Input: lighting intensity, object color
- Uniform: object color, rendering mode flags
- Output: final pixel color
```

## Data Flow

```
1. Input Collection
   └─▶ Update camera position/rotation
   └─▶ Check pause state

2. Physics Update
   └─▶ Calculate forces between particles
   └─▶ Update velocities (F = ma)
   └─▶ Update positions (v = v + a*dt)

3. Rendering
   └─▶ Clear screen
   └─▶ Update model/view/projection matrices
   └─▶ Render grid
   └─▶ Render particles with lighting
   └─▶ Swap buffers (double buffering)

4. Loop
   └─▶ Continue until window close or ESC pressed
```

## Key Data Structures

### Particle

```cpp
struct Particle {
    glm::vec3 position;      // Current position
    glm::vec3 velocity;      // Current velocity
    glm::vec3 force;         // Accumulated force
    float mass;              // Particle mass
    glm::vec4 color;         // RGBA color
    float radius;            // Display radius
};
```

### Rendering State

```cpp
struct RenderState {
    GLuint VAO;              // Vertex Array Object
    GLuint VBO;              // Vertex Buffer Object
    GLuint shaderProgram;    // Compiled shader program
    glm::mat4 projection;    // Projection matrix
    glm::mat4 view;          // View matrix
    glm::mat4 model;         // Model matrix
};
```

### Camera

```cpp
struct Camera {
    glm::vec3 position;      // Camera position
    glm::vec3 front;         // Looking direction
    glm::vec3 up;            // Up vector
    float yaw;               // Horizontal rotation
    float pitch;             // Vertical rotation
    float speed;             // Movement speed
    float sensitivity;       // Mouse sensitivity
};
```

## Coordinate System

- **Origin:** Center of view
- **X-axis:** Right
- **Y-axis:** Up
- **Z-axis:** Out of screen (towards camera)
- **Right-handed system**

## Performance Considerations

### Optimization Techniques

1. **Physics:**
   - Spatial partitioning (future)
   - Quadtree/Octree for N-body approximation
   - GPU acceleration (CUDA/OpenCL future)

2. **Rendering:**
   - Frustum culling
   - Level of detail (LOD)
   - Instanced rendering
   - Display lists or vertex streaming

3. **General:**
   - Frame rate limiting
   - Multithreading
   - Memory pooling

### Bottlenecks

Current limiting factors:
- O(N²) N-body calculations
- CPU-GPU transfer overhead
- Single-threaded architecture

## Rendering Pipeline

```
1. Application Stage
   ├─ Update particles (CPU)
   └─ Prepare vertex data

2. Vertex Processing
   ├─ Vertex Shader execution
   └─ Vertex transformations

3. Rasterization
   ├─ Triangle setup
   └─ Fragment generation

4. Fragment Processing
   ├─ Fragment Shader execution
   ├─ Lighting calculations
   └─ Color determination

5. Output Merging
   ├─ Depth testing
   ├─ Blending
   └─ Framebuffer update
```

## Future Architecture Changes

### Proposed Improvements

1. **Modular Design:**
   - Separate physics engine
   - Renderer abstraction layer
   - Plugin system for effects

2. **Advanced Physics:**
   - Barnes-Hut algorithm
   - GPU compute shaders
   - Relativistic gravity

3. **Rendering:**
   - Deferred rendering
   - Post-processing effects
   - Advanced particle systems

4. **Tools:**
   - Scene editor
   - Parameter tweaker
   - Performance profiler
   - Visual debugger

## External Libraries

### GLFW (GL Framework)
- Window creation and management
- Input event handling
- OpenGL context creation

### GLEW (OpenGL Extension Wrangler)
- Dynamic extension loading
- Cross-platform compatibility

### GLM (OpenGL Mathematics)
- Vector and matrix operations
- Quaternion support
- Common graphics transformations

### Windows API
- Native window integration
- DirectInput (potentially)

## Threading Model (Current)

- Single-threaded execution
- Physics and rendering on main thread
- Input processed on main thread loop

## Memory Management (Current)

- Stack allocation for matrices and vectors
- Dynamic allocation for particle arrays
- Manual memory management (C++ new/delete)

### Future: Memory Improvements
- RAII principles
- Smart pointers
- Memory pools for particles
