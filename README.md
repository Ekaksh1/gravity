# Gravity Simulation

A real-time 3D gravity simulation visualizer built with C++, OpenGL, and GLFW.

## Overview

This project simulates gravitational physics in a 3D environment with interactive visualization. It features:

- Real-time 3D rendering using OpenGL
- N-body gravity simulation
- Interactive camera controls
- Grid visualization
- Glow effects for celestial bodies
- Physics-based particle interactions

## Project Structure

```
gravity/
├── src/                    # Source files
│   ├── gravity_sim.cpp    # Main gravity simulation
│   ├── gravity_sim_3Dgrid.cpp # 3D grid variant
│   └── 3D_test.cpp        # Test/experimental code
├── include/               # Header files (future)
├── build/                 # Build output directory
├── docs/                  # Documentation
├── scripts/               # Build and run scripts
└── README.md             # This file
```

## Requirements

### Dependencies

- **C++17** or later
- **OpenGL 3.3+**
- **GLFW 3** - Window and input management
- **GLEW** - OpenGL Extension Wrangler
- **GLM** - Mathematics library for graphics

### Build Requirements

- **MinGW** (Windows) or GCC/Clang (Linux/Mac)
- **CMake** (optional, for future builds)

### Tested On

- Windows 10/11 with MinGW
- Visual Studio Code

## Building

### Quick Build (Windows)

```powershell
# Using the build script
.\build_gravity.ps1

# Or manually with g++
g++ -fdiagnostics-color=always -g -std=c++17 -DGLEW_STATIC `
    gravity_sim.cpp -o gravity_sim.exe `
    -LC:/MinGW/lib -lglew32s -lglfw3dll -lopengl32 -lgdi32 -luser32 -lkernel32 -lshell32 `
    -I C:/MinGW/include
```

### Build Output

The compiled executable will be generated as `gravity_sim.exe` in the root directory.

## Running

### Windows

```powershell
# Using the run script
.\run_gravity.ps1

# Or directly
.\gravity_sim.exe
```

## Controls

### Camera Navigation

- **WASD** - Move camera forward/backward, left/right
- **Mouse Movement** - Look around (when focused)
- **Scroll** - Zoom in/out

### Simulation

- **SPACE** - Pause/Resume simulation
- **ESC** - Exit application

## Features

### Rendering

- Modern OpenGL 3.3+ with shaders
- Vertex and fragment shader support
- Lighting and glow effects
- Grid visualization for spatial reference

### Physics

- N-body gravitational interactions
- Real-time physics calculations
- Optimized particle updates

### Interaction

- Smooth camera controls
- Multiple render modes
- Configurable simulation parameters

## File Descriptions

### Main Files

- **gravity_sim.cpp** - Primary simulation with interactive visualization
- **gravity_sim_3Dgrid.cpp** - Variant with enhanced 3D grid support
- **3D_test.cpp** - Experimental/test code for development

### Configuration

- **c_cpp_properties.json** - VS Code C++ settings
- **launch.json** - Debug configuration
- **settings.json** - Editor settings
- **tasks.json** - Build task definitions

### Scripts

- **build_gravity.ps1** - Automated build script
- **run_gravity.ps1** - Run the application
- **activate_gravity.ps1** - Environment setup

## Development

### Code Organization

The project uses a modular approach with:

- Shader definitions embedded in source files
- Physics calculations in main simulation loops
- Rendering pipeline separated from physics

### Future Improvements

- [ ] Separate shader files (.glsl)
- [ ] Modular physics engine
- [ ] Configuration file support
- [ ] Data export/import functionality
- [ ] Performance profiling
- [ ] Unit tests

## Troubleshooting

### Build Issues

**Issue:** "couldn't find ref main"
- Ensure Git repository is properly initialized
- Check remote configuration: `git remote -v`

**Issue:** Missing dependencies
- Verify MinGW installation
- Check include paths in build commands
- Ensure GLFW and GLEW libraries are installed

### Runtime Issues

**Issue:** Window doesn't appear
- Check OpenGL support on your graphics card
- Verify GLFW initialization

**Issue:** Physics simulation is slow
- Reduce particle count
- Check CPU usage
- Consider optimization flags in build

## License

[Specify your license here]

## Author

Ekaksh1

## Contact

[Your contact information]

## References

- [GLFW Documentation](https://www.glfw.org/)
- [OpenGL Documentation](https://www.opengl.org/)
- [GLM Documentation](https://glm.g-truc.net/)
- [GLEW Documentation](http://glew.sourceforge.net/)
