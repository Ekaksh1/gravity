# Contributing Guidelines

## Getting Started

1. Clone the repository
2. Follow the setup guide in `SETUP.md`
3. Build the project using `build_gravity.ps1`
4. Create a new branch for your feature

## Development Workflow

### Branch Naming

- `feature/description` - New features
- `fix/description` - Bug fixes
- `docs/description` - Documentation updates
- `refactor/description` - Code refactoring

### Commit Messages

Follow conventional commits format:

```
type(scope): subject

body

footer
```

**Types:**
- `feat` - New feature
- `fix` - Bug fix
- `docs` - Documentation
- `style` - Code style/formatting
- `refactor` - Code refactoring
- `perf` - Performance improvements
- `test` - Tests

**Example:**
```
feat(physics): implement Barnes-Hut algorithm

- Add quadtree spatial partitioning
- Reduce N-body complexity from O(N²) to O(N log N)
- Add unit tests for quadtree operations

Closes #42
```

## Code Style

### C++ Standards

- **Standard:** C++17 or later
- **Naming:** Snake_case for variables/functions, PascalCase for classes
- **Formatting:** 4-space indentation
- **Braces:** Allman style for functions, same-line for control flow

### Example Code Style

```cpp
// Classes use PascalCase
class GravitySimulation {
private:
    std::vector<Particle> particles;
    float time_step;
    
public:
    // Public methods
    void updatePhysics(float dt);
    void addParticle(const Particle& p);
    
private:
    // Private helper methods
    glm::vec3 calculateForce(const Particle& a, const Particle& b);
};

// Functions and variables use snake_case
void apply_forces(Particle& particle, const std::vector<Particle>& others) {
    glm::vec3 total_force = glm::vec3(0.0f);
    
    for (const auto& other : others) {
        if (&particle != &other) {
            total_force += calculateForce(particle, other);
        }
    }
    
    particle.force = total_force;
}
```

## Testing

### Running Tests

```powershell
# Build with test support (future)
.\build_gravity.ps1 -Test
```

### Writing Tests

- Create test files in `tests/` directory
- Use appropriate testing framework
- Aim for >80% code coverage

## Performance Testing

1. Use profiling tools: `gprof`, `valgrind`
2. Measure frame rate and physics update time
3. Monitor memory usage
4. Test with varying particle counts

## Documentation

### Adding New Features

1. Update relevant `.md` files in `docs/`
2. Add code comments for complex logic
3. Include example usage in documentation
4. Update `ARCHITECTURE.md` if changing system design

### Code Comments

Use clear, concise comments:

```cpp
// Bad
i++;  // increment i

// Good
particle_count++;  // Move to next particle after processing

// Bad
// Calculate force
f = G * m1 * m2 / r2;

// Good
// Calculate gravitational force using Newton's law of universal gravitation
// F = G * m1 * m2 / r²
// where G is gravitational constant (6.67430e-11 m³/(kg·s²))
float force_magnitude = G * m1 * m2 / (distance * distance);
```

## Pull Request Process

1. **Before submitting:**
   - Run `build_gravity.ps1` and verify compilation
   - Test functionality manually
   - Update documentation if needed
   - Check code style compliance

2. **PR Description:**
   - Clear title describing the change
   - Detailed description of modifications
   - Related issues (#123)
   - Screenshots for UI changes (if applicable)

3. **PR Template:**
   ```markdown
   ## Description
   Brief description of changes
   
   ## Type of Change
   - [ ] Bug fix
   - [ ] New feature
   - [ ] Breaking change
   - [ ] Documentation update
   
   ## Testing
   How to test these changes:
   1. Step 1
   2. Step 2
   
   ## Checklist
   - [ ] Code compiles without warnings
   - [ ] Manual testing completed
   - [ ] Documentation updated
   - [ ] No performance regression
   ```

## Reporting Issues

### Bug Reports

Include:
- Clear description of the issue
- Steps to reproduce
- Expected vs. actual behavior
- System information (OS, compiler version)
- Screenshots/logs if applicable

### Example Issue:
```markdown
## Description
Window doesn't render after 30 seconds

## Steps to Reproduce
1. Start application
2. Wait 30 seconds
3. Observe black screen

## Environment
- OS: Windows 11
- MinGW: 9.2.0
- GLFW: 3.3.4
```

## Feature Requests

- Clear description of desired functionality
- Reasoning and use cases
- Potential implementation approaches (optional)
- Examples or mockups (if applicable)

## Code Review Checklist

Reviewers should verify:

- [ ] Code follows style guide
- [ ] No obvious bugs or logic errors
- [ ] Performance impact is acceptable
- [ ] Tests are included/updated
- [ ] Documentation is updated
- [ ] Commit messages are clear
- [ ] No commented-out code

## Merge Criteria

- [x] All CI checks passing
- [x] Code review approved
- [x] Tests passing locally
- [x] No merge conflicts
- [x] Documentation updated

## Development Tools

### Recommended Extensions (VS Code)

- C/C++ IntelliSense
- GitLens
- Debugger for C++
- CMake Tools
- Code Spell Checker

### Useful Commands

```powershell
# Build and run
.\build_gravity.ps1; .\run_gravity.ps1

# Check git status
git status

# View commit history
git log --oneline --graph --all

# Create feature branch
git checkout -b feature/my-feature

# Commit changes
git add .
git commit -m "feat: description"

# Push to remote
git push origin feature/my-feature
```

## Questions or Need Help?

- Check existing issues/discussions
- Review documentation in `docs/`
- Ask in pull request comments
- Create a discussion thread

## Recognition

Contributors will be recognized in:
- Project README
- Release notes
- Contributors file

Thank you for contributing!
