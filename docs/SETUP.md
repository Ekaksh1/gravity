# Development Setup Guide

## Windows Setup (MinGW)

### 1. Install MinGW

1. Download MinGW from [mingw-w64.org](https://www.mingw-w64.org/)
2. Follow installation wizard
3. Add to PATH: `C:\MinGW\bin`

Verify installation:
```powershell
g++ --version
```

### 2. Install Required Libraries

#### GLFW3

1. Download from [glfw.org](https://www.glfw.org/download.html)
2. Extract to `C:\MinGW`
3. Copy DLL files to MinGW bin directory

#### GLEW

1. Download from [glew.sourceforge.net](http://glew.sourceforge.net/)
2. Extract to `C:\MinGW`
3. Library should be at `C:\MinGW\lib\libglew32s.a`

#### GLM

1. Download from [glm.g-truc.net](https://glm.g-truc.net/)
2. Extract headers to `C:\MinGW\include`

### 3. Verify Installation

Run the build script:
```powershell
.\build_gravity.ps1
```

## Environment Variables

The following may need to be set:

```powershell
$env:PATH += ";C:\MinGW\bin"
$env:INCLUDE += ";C:\MinGW\include"
$env:LIB += ";C:\MinGW\lib"
```

## VS Code Configuration

### Required Extensions

- C/C++ (Microsoft)
- C++ Intellisense
- CMake Tools (optional)

### Workspace Settings

See `c_cpp_properties.json` for include paths and compiler configuration.

## Build System

### Current Build Method

Command-line with g++ (see `build_gravity.ps1`)

### Future Build Options

- CMake
- Makefile
- Visual Studio project

## Debugging

### VS Code Debugging

1. Set breakpoints in source files
2. Press F5 or use Run menu
3. Uses GDB debugger with MinGW

Configuration in `launch.json`:
- Program: `${workspaceFolder}/gravity_sim.exe`
- MIMode: `gdb`
- Debugger: `C:/MinGW/bin/gdb.exe`

## Troubleshooting

### Issue: DLL not found at runtime

**Solution:**
- Ensure GLFW3.dll is in the same directory as executable
- Or add MinGW bin to PATH

### Issue: Linker errors

**Solution:**
- Verify library paths in build command
- Check `-L` and `-l` flags
- Ensure static linking flags (`-DGLEW_STATIC`)

### Issue: Compilation errors

**Solution:**
- Update MinGW: `mingw-get upgrade`
- Verify C++17 support: `g++ -std=c++17 --version`
- Check include paths

## Performance Tips

1. **Build with optimizations:**
   ```powershell
   g++ -O3 -ffast-math gravity_sim.cpp ...
   ```

2. **Enable parallel builds:**
   ```powershell
   g++ -j$(nproc) gravity_sim.cpp ...
   ```

3. **Profile code:**
   - Use `-pg` flag during compilation
   - Generate profiling data: `gprof gravity_sim.exe`

## Next Steps

1. Modify source files in `src/` directory
2. Test with `run_gravity.ps1`
3. Commit changes to Git
4. Push to remote repository
