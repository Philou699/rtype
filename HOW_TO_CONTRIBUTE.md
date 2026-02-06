# Contributing to R-Type

Thank you for your interest in contributing to the R-Type project! This document provides guidelines and instructions for contributing to the project.

## 📋 Table of Contents

- [Code of Conduct](#code-of-conduct)
- [Getting Started](#getting-started)
- [Development Setup](#development-setup)
- [Project Structure](#project-structure)
- [Coding Standards](#coding-standards)
- [Development Workflow](#development-workflow)
- [Testing](#testing)
- [Submitting Changes](#submitting-changes)
- [Code Review Process](#code-review-process)
- [Documentation](#documentation)
- [Resources](#resources)

## 🤝 Code of Conduct

- Be respectful and inclusive
- Welcome newcomers and help them learn
- Focus on constructive feedback
- Respect different viewpoints and experiences

## 🚀 Getting Started

### Prerequisites

Before contributing, ensure you have:

- **C++20 compatible compiler** (GCC 11+, Clang 14+, or MSVC 2022+)
- **CMake** 3.20 or later
- **Conan** 2.x (dependency manager)
- **Git** for version control
- **Python** 3.8+ (required for Conan)

### Quick Setup

**Linux/macOS:**
```bash
git clone <repository-url>
cd G-CPP-500-LYN-5-2-rtype-1
./setup.sh
```

**Windows:**
```cmd
git clone <repository-url>
cd G-CPP-500-LYN-5-2-rtype-1
setup.bat
```

For detailed setup instructions, see:
- [BUILD.md](docs/BUILD.md) - Linux/macOS build guide
- [BUILD_WINDOWS.md](docs/BUILD_WINDOWS.md) - Windows build guide

## 🛠️ Development Setup

### 1. Fork and Clone

1. Fork the repository on GitHub
2. Clone your fork:
   ```bash
   git clone https://github.com/YOUR_USERNAME/G-CPP-500-LYN-5-2-rtype-1.git
   cd G-CPP-500-LYN-5-2-rtype-1
   ```

### 2. Add Upstream Remote

```bash
git remote add upstream https://github.com/ORIGINAL_OWNER/G-CPP-500-LYN-5-2-rtype-1.git
```

### 3. Create a Development Branch

```bash
git checkout -b feature/your-feature-name
# or
git checkout -b fix/your-bug-fix
```

### 4. Build the Project

Follow the build instructions in [BUILD.md](docs/BUILD.md) or [BUILD_WINDOWS.md](docs/BUILD_WINDOWS.md).

### 5. Verify the Build

```bash
# Build
cmake --build build --config Release

# Run tests (if available)
cd build && ctest

# Run the application
./build/bin/server  # Terminal 1
./build/bin/client  # Terminal 2
```

## 📁 Project Structure

```
RType/
├── CMakeLists.txt          # Main CMake configuration
├── conanfile.txt           # Conan dependencies
├── setup.sh / setup.bat    # Setup scripts
├── engine/                 # Shared game engine (ECS)
│   ├── CMakeLists.txt
│   ├── include/engine/     # Engine headers
│   │   ├── components/     # ECS components
│   │   ├── systems/        # ECS systems
│   │   └── ...
│   └── src/                # Engine implementation
├── client/                 # Client application (SFML)
│   ├── CMakeLists.txt
│   ├── include/            # Client headers
│   └── src/                # Client implementation
├── server/                 # Server application (ASIO)
│   ├── CMakeLists.txt
│   ├── include/            # Server headers
│   └── src/                # Server implementation
├── tests/                  # Test suite
│   ├── CMakeLists.txt
│   └── ...
├── game_configs/           # JSON game configurations
│   └── rtype.json
└── docs/                   # Documentation
    ├── BUILD.md
    ├── ecs_architecture.md
    └── ...
```

## 📝 Coding Standards

### C++ Style Guide

We follow modern C++20 best practices:

#### Naming Conventions

- **Classes**: `PascalCase` (e.g., `MovementSystem`, `GameWorld`)
- **Functions/Methods**: `camelCase` (e.g., `update()`, `createEntity()`)
- **Variables**: `camelCase` or `snake_case` for private members with `_` prefix (e.g., `_registry`, `deltaTime`)
- **Constants**: `UPPER_SNAKE_CASE` (e.g., `MAX_ENTITIES`, `DEFAULT_SPEED`)
- **Namespaces**: `lowercase` (e.g., `engine::components`)

#### Code Formatting

- Use **4 spaces** for indentation (no tabs)
- Maximum line length: **100 characters**
- Use `const` and `constexpr` wherever possible
- Prefer `auto` when the type is obvious
- Use `nullptr` instead of `NULL` or `0`

#### Example

```cpp
namespace engine::systems {

    class MovementSystem : public ISystem {
    public:
        MovementSystem() = default;
        ~MovementSystem() override = default;

        void update(entt::registry& registry, float deltaTime) override {
            auto view = registry.view<Position, Velocity>();
            for (auto entity : view) {
                auto& pos = view.get<Position>(entity);
                auto& vel = view.get<Velocity>(entity);
                pos.x += vel.vx * deltaTime;
                pos.y += vel.vy * deltaTime;
            }
        }

    private:
        float _screenWidth = 1920.0f;
        float _screenHeight = 1080.0f;
    };

} // namespace engine::systems
```

#### File Headers

All source files should include the EPITECH header:

```cpp
/*
** EPITECH PROJECT, 2025
** R-Type
** File description:
** Brief description of the file
*/
```

#### Component Guidelines

- Components should be **POD (Plain Old Data)** structures
- No logic in components, only data
- Use default constructors when possible
- Document public members with comments

#### System Guidelines

- Systems should inherit from `ISystem`
- Implement `update(entt::registry& registry, float deltaTime)` method
- Use EnTT views for efficient iteration
- Keep systems focused on a single responsibility

### Documentation

- **Header comments**: Describe what the class/function does
- **Parameter documentation**: Use `@param` for parameters
- **Return documentation**: Use `@return` for return values
- **Complex logic**: Add inline comments explaining the "why"

Example:
```cpp
/**
 * @brief Updates entity positions based on their velocity
 * 
 * This system processes all entities with both Position and Velocity
 * components and updates their positions according to their velocities
 * and the elapsed time.
 * 
 * @param registry The ECS registry containing entities
 * @param deltaTime Time elapsed since last frame (in seconds)
 */
void update(entt::registry& registry, float deltaTime) override;
```

## 🔄 Development Workflow

### 1. Create a Feature Branch

```bash
git checkout -b feature/your-feature-name
```

Branch naming conventions:
- `feature/` - New features
- `fix/` - Bug fixes
- `refactor/` - Code refactoring
- `docs/` - Documentation updates
- `test/` - Test additions/updates

### 2. Make Your Changes

- Write clean, readable code
- Follow the coding standards
- Add comments for complex logic
- Update documentation if needed

### 3. Commit Your Changes

```bash
git add .
git commit -m "feat: Add new collision detection system"
```

Commit message format (Conventional Commits):
- `feat:` - New feature
- `fix:` - Bug fix
- `refactor:` - Code refactoring
- `docs:` - Documentation changes
- `test:` - Test additions/changes
- `style:` - Code style changes (formatting)
- `chore:` - Build process, dependencies, etc.

Example commit messages:
```
feat: Add BulletSystem for projectile lifetime management
fix: Correct collision detection AABB calculation
docs: Update ECS architecture documentation
refactor: Simplify MovementSystem update logic
```

### 4. Keep Your Branch Updated

```bash
git fetch upstream
git rebase upstream/main
```

### 5. Test Your Changes

```bash
# Build
cmake --build build --config Release

# Run tests
cd build && ctest

# Test manually
./build/bin/server
./build/bin/client
```

## 🧪 Testing

### Running Tests

```bash
cd build
ctest --output-on-failure
```

### Writing Tests

- Place tests in the `tests/` directory
- Use a testing framework (e.g., Catch2, Google Test)
- Test both success and failure cases
- Keep tests focused and independent

Example test structure:
```cpp
#include <catch2/catch_test_macros.hpp>
#include "engine/World.hpp"
#include "engine/components/Position.hpp"

TEST_CASE("MovementSystem updates positions correctly", "[systems]") {
    engine::World world;
    // ... test code
}
```

## 📤 Submitting Changes

### 1. Push to Your Fork

```bash
git push origin feature/your-feature-name
```

### 2. Create a Pull Request

1. Go to the original repository on GitHub
2. Click "New Pull Request"
3. Select your fork and branch
4. Fill out the PR template:

**PR Title Format:**
```
[Type] Brief description
```

**PR Description Template:**
```markdown
## Description
Brief description of changes

## Type of Change
- [ ] Bug fix
- [ ] New feature
- [ ] Breaking change
- [ ] Documentation update

## Testing
- [ ] Tests pass locally
- [ ] Manual testing completed
- [ ] No new warnings

## Checklist
- [ ] Code follows style guidelines
- [ ] Self-review completed
- [ ] Comments added for complex code
- [ ] Documentation updated
- [ ] No new warnings generated
```

### 3. Address Review Feedback

- Respond to comments
- Make requested changes
- Update your branch with new commits
- Mark conversations as resolved when done

## 👀 Code Review Process

### For Contributors

- Be open to feedback
- Respond to all comments
- Make requested changes promptly
- Ask questions if something is unclear

### For Reviewers

- Be constructive and respectful
- Explain the "why" behind suggestions
- Approve when satisfied
- Request changes when needed

### Review Checklist

- [ ] Code follows style guidelines
- [ ] Logic is correct and efficient
- [ ] Tests are included (if applicable)
- [ ] Documentation is updated
- [ ] No memory leaks or undefined behavior
- [ ] Error handling is appropriate
- [ ] Code is maintainable

## 📚 Documentation

### When to Update Documentation

- Adding new components or systems
- Changing architecture
- Adding new features
- Fixing bugs that affect behavior

### Documentation Files

- **Architecture**: `docs/ecs_architecture.md`
- **Diagrams**: `docs/ecs_diagram.md`
- **Build Guides**: `docs/BUILD.md`, `docs/BUILD_WINDOWS.md`
- **Technical Stack**: `docs/technical_stack.md`
- **Game Configuration**: `docs/modular_game_system.md`

### Documentation Standards

- Use clear, concise language
- Include code examples
- Keep diagrams up to date
- Update related documentation when making changes

## 🎯 Areas for Contribution

### High Priority

- **Bug Fixes**: Fix reported issues
- **Performance**: Optimize systems and components
- **Testing**: Add unit tests and integration tests
- **Documentation**: Improve existing docs

### Features

- New game systems (AI, Physics, etc.)
- Network improvements
- UI enhancements
- Audio system improvements (especially Windows support)

### Code Quality

- Refactoring for better maintainability
- Code cleanup
- Performance profiling and optimization
- Memory leak detection and fixes

## 🐛 Reporting Bugs

When reporting bugs, please include:

1. **Description**: Clear description of the bug
2. **Steps to Reproduce**: Detailed steps
3. **Expected Behavior**: What should happen
4. **Actual Behavior**: What actually happens
5. **Environment**: OS, compiler, versions
6. **Logs**: Relevant error messages or logs
7. **Screenshots**: If applicable

## 💡 Suggesting Features

When suggesting features:

1. **Clear Description**: What the feature should do
2. **Use Case**: Why it's needed
3. **Implementation Ideas**: How it could be implemented (optional)
4. **Alternatives**: Other solutions considered

## 📖 Resources

### Documentation

- [ECS Architecture](docs/ecs_architecture.md)
- [Technical Stack](docs/technical_stack.md)
- [Build Guide](docs/BUILD.md)
- [Registry Explained](docs/registry_explained.md)

### External Resources

- [EnTT Documentation](https://github.com/skypjack/entt)
- [SFML Documentation](https://www.sfml-dev.org/documentation/)
- [ASIO Documentation](https://think-async.com/Asio/)
- [CMake Documentation](https://cmake.org/documentation/)
- [Conan Documentation](https://docs.conan.io/)

## ❓ Getting Help

- **Documentation**: Check the `docs/` directory
- **Issues**: Search existing issues on GitHub
- **Discussions**: Use GitHub Discussions for questions
- **Code Comments**: Read inline code documentation

## 🙏 Thank You!

Thank you for contributing to R-Type! Your contributions help make this project better for everyone.

---

**Note**: This is an academic project (EPITECH). Please respect the academic integrity guidelines and ensure all contributions are your own work or properly attributed.

