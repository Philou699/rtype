/*
** EPITECH PROJECT, 2025
** R-Type
** File description:
** Client main - R-Type game client with state management
*/

#include "client/AudioManager.hpp"
#include "client/GameplayState.hpp"
#include "client/LobbyState.hpp"
#include "client/LobbyState.hpp"
#include "client/MenuState.hpp"
#include "client/PongLobbyState.hpp"
#include "client/PongGameplayState.hpp"
#include "client/NetworkManager.hpp"
#include "client/OptionsState.hpp"
#include "client/Renderer.hpp"
#include "client/ResourceLoader.hpp"
#include "client/TextureManager.hpp"
#include "client/WindowManager.hpp"
#include "engine/GameConfigLoader.hpp"
#include "engine/GameFactory.hpp"
#include "engine/GameState.hpp"
#include "engine/World.hpp"
#include "engine/components/Gameplay.hpp"
#include "engine/components/Position.hpp"
#include "engine/components/Sprite.hpp"
#include "engine/components/Velocity.hpp"
#include "engine/systems/BulletSystem.hpp"
#include "engine/systems/MovementSystem.hpp"
#include "engine/systems/RenderSystemWrapper.hpp"
#include <SFML/Graphics.hpp>
#include <SFML/Window.hpp>
#include <entt/entt.hpp>
#include <iostream>

// Game constants
const unsigned int TARGET_FPS = 60;

// Forward declarations
struct StateFlags {
  bool shouldOpenOptions = false;
  bool shouldReturnToMenu = false;
  bool shouldGoToLobby = false;
  bool shouldGoToPongLobby = false;
  bool shouldStartGame = false;
  bool shouldStartPongGame = false;
  bool shouldQuitGame = false;
  bool shouldQuitPongGame = false;
  bool toggleFullscreen = false;
  bool gameRunning = true;
};

// Initialization functions
bool initializeGameConfig(engine::GameConfigLoader &configLoader) {
  if (!configLoader.loadFromFile("game_configs/rtype.json")) {
    std::cerr << "Failed to load game configuration" << std::endl;
    return false;
  }
  return true;
}

void initializeResources(const engine::GameConfig &config,
                         client::Renderer *renderer = nullptr) {
  auto &textureManager = client::TextureManager::getInstance();
  // Disable texture smoothing for pixel-perfect rendering (no blur when
  // scaling)
  textureManager.setDefaultTextureSettings(false, false);
  textureManager.createFallbackTexture(32, 32, sf::Color(100, 250, 50));
  textureManager.createFallbackFont();

  if (!client::ResourceLoader::loadResourcesFromConfig(config, renderer)) {
    std::cerr << "Warning: Some resources failed to load" << std::endl;
  }
}

void initializeWorld(engine::World &world, client::Renderer &renderer) {
  // Register game systems in order of priority
  world.registerSystem(std::make_unique<engine::MovementSystem>());
  world.registerSystem(std::make_unique<engine::BulletSystem>());

  // Register render system
  auto renderSystemWrapper =
      std::make_unique<engine::systems::RenderSystemWrapper>(renderer);
  world.setRenderSystem(std::move(renderSystemWrapper));
}

void createGameEntities(engine::World &world,
                        const engine::GameConfig &config) {
  engine::GameFactory factory(world);
  if (!factory.createEntitiesFromConfig(config)) {
    std::cerr << "Warning: Some entities failed to create" << std::endl;
  }
}

void setupInitialState(engine::GameStateManager &stateManager,
                       entt::registry &registry, client::Renderer &renderer,
                       client::WindowManager &windowManager,
                       client::NetworkManager &networkManager,
                       StateFlags &flags) {
  auto menuState = std::make_unique<client::MenuState>(renderer, windowManager,
                                                       networkManager);
  menuState->onOpenOptions = [&flags]() { flags.shouldOpenOptions = true; };
  menuState->onOpenOptions = [&flags]() { flags.shouldOpenOptions = true; };
  menuState->onConnect = [&flags]() { flags.shouldGoToLobby = true; };
  menuState->onConnectPong = [&flags]() { flags.shouldGoToPongLobby = true; };

  stateManager.pushState(std::move(menuState));
  if (stateManager.getCurrentState()) {
    stateManager.getCurrentState()->enter(registry);
  }
}

void setupEventCallbacks(client::WindowManager &windowManager,
                         client::Renderer &renderer,
                         engine::GameStateManager &stateManager,
                         entt::registry &registry, StateFlags &flags) {
  // Window close callback
  windowManager.registerEventCallback(
      sf::Event::Closed,
      [&flags](const sf::Event &) { flags.gameRunning = false; });

  // Window resize callback
  windowManager.registerEventCallback(
      sf::Event::Resized,
      [&renderer, &stateManager, &registry](const sf::Event &) {
        renderer.handleWindowResize();
        auto currentState = stateManager.getCurrentState();
        if (currentState) {
          auto lobbyState = dynamic_cast<client::LobbyState *>(currentState);
          if (lobbyState) {
            // LobbyState doesn't have onWindowResize, skip for now
          } else if (currentState->getType() == engine::GameStateType::MENU) {
            auto menuState = static_cast<client::MenuState *>(currentState);
            menuState->onWindowResize(registry);
          } else if (currentState->getType() ==
                     engine::GameStateType::OPTIONS) {
            auto optionsState =
                static_cast<client::OptionsState *>(currentState);
            optionsState->onWindowResize(registry);
          }
        }
      });
}

void handleInput(client::WindowManager &windowManager, StateFlags &flags) {
  sf::Event event;
  while (windowManager.getWindow().pollEvent(event)) {
    if (event.type == sf::Event::KeyPressed) {
      if (event.key.code == sf::Keyboard::F11) {
        flags.toggleFullscreen = true;
      }
    }
  }
}

void handleFullscreenToggle(client::WindowManager &windowManager,
                            client::Renderer &renderer,
                            engine::GameStateManager &stateManager,
                            entt::registry &registry, StateFlags &flags) {
  if (!flags.toggleFullscreen) {
    return;
  }

  windowManager.toggleFullscreen();
  renderer.handleWindowResize();

  auto currentState = stateManager.getCurrentState();
  if (currentState) {
    auto lobbyState = dynamic_cast<client::LobbyState *>(currentState);
    if (lobbyState) {
      // LobbyState doesn't have onWindowResize, skip for now
    } else if (currentState->getType() == engine::GameStateType::MENU) {
      auto menuState = static_cast<client::MenuState *>(currentState);
      menuState->onWindowResize(registry);
    } else if (currentState->getType() == engine::GameStateType::OPTIONS) {
      auto optionsState = static_cast<client::OptionsState *>(currentState);
      optionsState->onWindowResize(registry);
    }
  }

  flags.toggleFullscreen = false;
}

void transitionToOptions(engine::GameStateManager &stateManager,
                         entt::registry &registry, client::Renderer &renderer,
                         client::WindowManager &windowManager,
                         StateFlags &flags) {
  if (!flags.shouldOpenOptions) {
    return;
  }

  auto optionsState =
      std::make_unique<client::OptionsState>(renderer, windowManager);
  optionsState->onBackToMenu = [&flags]() { flags.shouldReturnToMenu = true; };

  stateManager.getCurrentState()->exit(registry);
  stateManager.changeState(std::move(optionsState));
  stateManager.getCurrentState()->enter(registry);
  flags.shouldOpenOptions = false;
}

void transitionToMenu(engine::GameStateManager &stateManager,
                      entt::registry &registry, client::Renderer &renderer,
                      client::WindowManager &windowManager,
                      client::NetworkManager &networkManager,
                      StateFlags &flags) {
  if (!flags.shouldReturnToMenu) {
    return;
  }

  auto menuState = std::make_unique<client::MenuState>(renderer, windowManager,
                                                       networkManager);
  menuState->onOpenOptions = [&flags]() { flags.shouldOpenOptions = true; };
  menuState->onOpenOptions = [&flags]() { flags.shouldOpenOptions = true; };
  menuState->onConnect = [&flags]() { flags.shouldGoToLobby = true; };
  menuState->onConnectPong = [&flags]() { flags.shouldGoToPongLobby = true; };

  stateManager.getCurrentState()->exit(registry);
  stateManager.changeState(std::move(menuState));
  stateManager.getCurrentState()->enter(registry);
  flags.shouldReturnToMenu = false;
}

void transitionToLobby(engine::GameStateManager &stateManager,
                       entt::registry &registry, client::Renderer &renderer,
                       client::WindowManager &windowManager,
                       client::NetworkManager &networkManager,
                       StateFlags &flags) {
  if (!flags.shouldGoToLobby) {
    return;
  }

  auto lobbyState = std::make_unique<client::LobbyState>(
      renderer, windowManager, networkManager);
  lobbyState->onLaunch = [&flags]() { flags.shouldStartGame = true; };
  lobbyState->onDisconnect = [&flags]() { flags.shouldReturnToMenu = true; };

  stateManager.getCurrentState()->exit(registry);
  stateManager.changeState(std::move(lobbyState));
  stateManager.getCurrentState()->enter(registry);
  flags.shouldGoToLobby = false;
}

void transitionToPongLobby(engine::GameStateManager &stateManager,
                       entt::registry &registry, client::Renderer &renderer,
                       client::WindowManager &windowManager,
                       client::NetworkManager &networkManager,
                       StateFlags &flags) {
  if (!flags.shouldGoToPongLobby) {
    return;
  }

  auto pongLobbyState = std::make_unique<client::PongLobbyState>(
      renderer, windowManager, networkManager);
  pongLobbyState->onLaunch = [&flags]() { flags.shouldStartPongGame = true; };
  pongLobbyState->onBack = [&flags]() { 
      // Disconnect if going back from lobby
       // Actually NetworkManager handles disconnect or we should call it?
       // Let's assume onBack implies leaving the lobby.
       flags.shouldReturnToMenu = true; 
  };

  stateManager.getCurrentState()->exit(registry);
  stateManager.changeState(std::move(pongLobbyState));
  stateManager.getCurrentState()->enter(registry);
  flags.shouldGoToPongLobby = false;
}

void transitionToGameplay(engine::GameStateManager &stateManager,
                          entt::registry &registry, client::Renderer &renderer,
                          client::WindowManager &windowManager,
                          client::NetworkManager &networkManager,
                          engine::World &world,
                          const engine::GameConfig &config, StateFlags &flags) {
  if (!flags.shouldStartGame) {
    return;
  }

  // Clear world before recreating entities (important for restart after game over)
  world.getRegistry().clear();
  std::cout << "[Client] Cleared world before gameplay start" << std::endl;

  // Recreate static game entities (background, etc.)
  createGameEntities(world, config);
  std::cout << "[Client] Recreated static game entities" << std::endl;

  auto gameplayState = std::make_unique<client::GameplayState>(
      renderer, windowManager, networkManager, world);
  gameplayState->onQuit = [&flags]() { flags.shouldQuitGame = true; };
  gameplayState->onPause = [&flags]() { flags.shouldQuitGame = true; };

  stateManager.getCurrentState()->exit(registry);
  stateManager.changeState(std::move(gameplayState));
  stateManager.getCurrentState()->enter(registry);
  stateManager.getCurrentState()->enter(registry);
  flags.shouldStartGame = false;
}

void transitionToPongGameplay(engine::GameStateManager &stateManager,
                          entt::registry &registry, client::Renderer &renderer,
                          client::WindowManager &windowManager,
                          client::NetworkManager &networkManager,
                          engine::World &world,
                          const engine::GameConfig &config, StateFlags &flags) {
  if (!flags.shouldStartPongGame) {
    return;
  }

  // Clear world before recreating entities (Pong might use fewer entities)
  world.getRegistry().clear();
  std::cout << "[Client] Cleared world before Pong gameplay start" << std::endl;

  // We might need to ensure Pong entities are created or World is prepared for Pong.
  // For now, let's assume valid state.
  
  auto pongGameplayState = std::make_unique<client::PongGameplayState>(
      renderer, windowManager, networkManager, world);
  pongGameplayState->onQuit = [&flags]() { flags.shouldQuitPongGame = true; };
  
  stateManager.getCurrentState()->exit(registry);
  stateManager.changeState(std::move(pongGameplayState));
  stateManager.getCurrentState()->enter(registry);
  flags.shouldStartPongGame = false;
}

void transitionFromGameplay(engine::GameStateManager &stateManager,
                            entt::registry &registry,
                            client::Renderer &renderer,
                            client::WindowManager &windowManager,
                            client::NetworkManager &networkManager,
                            engine::World &world, StateFlags &flags) {
  if (!flags.shouldQuitGame) {
    return;
  }

  // Clear all game entities when leaving gameplay
  world.getRegistry().clear();
  std::cout << "[Client] Cleared game world entities" << std::endl;

  // Send not ready to server so game can be reset
  networkManager.sendReady(false);
  std::cout << "[Client] Sent NOT READY to server for game reset" << std::endl;

  auto lobbyState = std::make_unique<client::LobbyState>(
      renderer, windowManager, networkManager);
  lobbyState->onLaunch = [&flags]() { flags.shouldStartGame = true; };
  lobbyState->onDisconnect = [&flags]() { flags.shouldReturnToMenu = true; };

  stateManager.getCurrentState()->exit(registry);
  stateManager.changeState(std::move(lobbyState));
  stateManager.getCurrentState()->enter(registry);
  flags.shouldQuitGame = false;
}

void transitionFromPongGameplay(engine::GameStateManager &stateManager,
                            entt::registry &registry,
                            client::Renderer &renderer,
                            client::WindowManager &windowManager,
                            client::NetworkManager &networkManager,
                            engine::World &world, StateFlags &flags) {
  if (!flags.shouldQuitPongGame) {
    return;
  }

  // Clear all game entities when leaving Pong gameplay
  world.getRegistry().clear();
  std::cout << "[Client] Cleared Pong game world entities" << std::endl;

  // Disconnect from server when quitting Pong
  networkManager.disconnect();
  std::cout << "[Client] Disconnected from Pong server" << std::endl;

  auto menuState = std::make_unique<client::MenuState>(renderer, windowManager,
                                                       networkManager);
  menuState->onOpenOptions = [&flags]() { flags.shouldOpenOptions = true; };
  menuState->onConnect = [&flags]() { flags.shouldGoToLobby = true; };
  menuState->onConnectPong = [&flags]() { flags.shouldGoToPongLobby = true; };

  stateManager.getCurrentState()->exit(registry);
  stateManager.changeState(std::move(menuState));
  stateManager.getCurrentState()->enter(registry);
  flags.shouldQuitPongGame = false;
}

void handleStateTransitions(
    engine::GameStateManager &stateManager, entt::registry &registry,
    client::Renderer &renderer, client::WindowManager &windowManager,
    client::NetworkManager &networkManager, engine::World &world,
    const engine::GameConfig &config, StateFlags &flags) {
  transitionToOptions(stateManager, registry, renderer, windowManager, flags);
  transitionToMenu(stateManager, registry, renderer, windowManager,
                   networkManager, flags);
  transitionToLobby(stateManager, registry, renderer, windowManager,
                    networkManager, flags);
  transitionToPongLobby(stateManager, registry, renderer, windowManager,
                    networkManager, flags);
  transitionToGameplay(stateManager, registry, renderer, windowManager,
                       networkManager, world, config, flags);
  transitionToPongGameplay(stateManager, registry, renderer, windowManager,
                       networkManager, world, config, flags);
  transitionFromGameplay(stateManager, registry, renderer, windowManager,
                         networkManager, world, flags);
  transitionFromPongGameplay(stateManager, registry, renderer, windowManager,
                         networkManager, world, flags);
}

void updateGame(engine::GameStateManager &stateManager,
                entt::registry &registry, engine::World &world,
                client::NetworkManager &networkManager, float deltaTime) {
  // Process network packets
  networkManager.processPackets();

  // Update current state (UI states)
  stateManager.update(registry, deltaTime);

  // Update game world only if we're in gameplay state
  auto currentState = stateManager.getCurrentState();
  bool isInGameplay =
      currentState && currentState->getType() == engine::GameStateType::GAME;

  if (isInGameplay) {
    world.update(deltaTime);
  }
}

void renderUIEntities(client::Renderer &renderer, entt::registry &registry) {
  auto spriteView =
      registry.view<engine::components::Position, engine::components::Sprite>();
  std::vector<std::pair<entt::entity, int>> sortedEntities;

  // Collect entities with their layer for sorting
  for (auto entity : spriteView) {
    const auto &sprite = spriteView.get<engine::components::Sprite>(entity);
    sortedEntities.emplace_back(entity, sprite.layer);
  }

  // Sort by layer (lower values rendered first, i.e., behind)
  std::sort(sortedEntities.begin(), sortedEntities.end(),
            [](const auto &a, const auto &b) { return a.second < b.second; });

  // Render sprites in layer order
  for (const auto &[entity, layer] : sortedEntities) {
    const auto &position = spriteView.get<engine::components::Position>(entity);
    const auto &sprite = spriteView.get<engine::components::Sprite>(entity);
    renderer.renderSprite(position, sprite);
  }
}

void renderStateUI(engine::GameStateManager &stateManager,
                   client::WindowManager &windowManager) {
  auto currentState = stateManager.getCurrentState();
  if (!currentState) {
    return;
  }

  if (currentState->getType() == engine::GameStateType::GAME) {
    // Try PongGameplayState first, then regular GameplayState
    if (auto pongGameplayState = dynamic_cast<client::PongGameplayState *>(currentState)) {
      pongGameplayState->drawButtons(windowManager.getWindow());
      pongGameplayState->drawScore();
    } else if (auto gameplayState = dynamic_cast<client::GameplayState *>(currentState)) {
      gameplayState->drawButtons(windowManager.getWindow());
    }
  } else {
    auto lobbyState = dynamic_cast<client::LobbyState *>(currentState);
    if (lobbyState) {
      lobbyState->drawButtons(windowManager.getWindow());
    } else if (auto pongLobbyState = dynamic_cast<client::PongLobbyState *>(currentState)) {
      pongLobbyState->drawButtons(windowManager.getWindow());
    } else if (currentState->getType() == engine::GameStateType::MENU) {
      auto menuState = static_cast<client::MenuState *>(currentState);
      menuState->drawButtons(windowManager.getWindow());
    } else if (currentState->getType() == engine::GameStateType::OPTIONS) {
      auto optionsState = static_cast<client::OptionsState *>(currentState);
      optionsState->drawButtons(windowManager.getWindow());
    }
  }
}

void renderFrame(client::Renderer &renderer,
                 engine::GameStateManager &stateManager,
                 entt::registry &registry, engine::World &world,
                 client::WindowManager &windowManager, float deltaTime) {
  renderer.beginFrame();

  // Render game entities from World only if in gameplay state
  auto currentState = stateManager.getCurrentState();
  bool isInGameplay =
      currentState && currentState->getType() == engine::GameStateType::GAME;

  if (isInGameplay) {
    world.render(deltaTime);

    // Render power-up effects (particles) after world render
    auto gameplayState = static_cast<client::GameplayState *>(currentState);
    if (gameplayState) {
      gameplayState->renderPowerUpEffects();
    }
  }

  // Render UI entities from states (Menu buttons, etc.)
  renderUIEntities(renderer, registry);

  // Render state-specific UI (buttons, etc.)
  renderStateUI(stateManager, windowManager);

  renderer.endFrame();
}

void cleanup(client::Renderer &renderer) {
  auto &textureManager = client::TextureManager::getInstance();
  auto &audioManager = client::AudioManager::getInstance();

  renderer.shutdown();
  textureManager.clear();
  audioManager.shutdown();
}

int main() {
  try {
    // Initialize game configuration
    engine::GameConfigLoader configLoader;
    if (!initializeGameConfig(configLoader)) {
      return 1;
    }
    const auto &config = configLoader.getConfig();

    // Initialize window
    client::WindowManager windowManager(
        config.window.width, config.window.height, config.window.title,
        sf::Style::Default | sf::Style::Resize);
    if (!windowManager.isOpen()) {
      std::cerr << "Failed to create window" << std::endl;
      return 1;
    }
    windowManager.setFramerateLimit(TARGET_FPS);
    windowManager.setVerticalSyncEnabled(true);

    // Initialize resources
    // Initialize renderer first (needed for resource loading)
    client::Renderer renderer(windowManager);
    if (!renderer.initialize()) {
      std::cerr << "Failed to initialize renderer" << std::endl;
      return 1;
    }
    renderer.setClearColor(0.0f, 0.0f, 0.1f, 1.0f);

    // Initialize resources (textures, fonts) with renderer for animation
    // support
    initializeResources(config, &renderer);

    // Initialize audio
    auto &audioManager = client::AudioManager::getInstance();
    audioManager.initialize();
    audioManager.playBackgroundMusic();

    // Initialize ECS World
    engine::World world;
    initializeWorld(world, renderer);
    createGameEntities(world, config);

    // Initialize managers
    entt::registry registry;
    client::NetworkManager networkManager;
    engine::GameStateManager stateManager;

    // Setup state flags
    StateFlags flags;

    // Setup initial state
    setupInitialState(stateManager, registry, renderer, windowManager,
                      networkManager, flags);

    // Setup event callbacks
    setupEventCallbacks(windowManager, renderer, stateManager, registry, flags);

    // Main game loop
    sf::Clock gameClock;
    while (flags.gameRunning && windowManager.isOpen()) {
      float deltaTime = gameClock.restart().asSeconds();

      // Process window events
      windowManager.processEvents();

      // Handle input
      handleInput(windowManager, flags);
      handleFullscreenToggle(windowManager, renderer, stateManager, registry,
                             flags);

      // Handle state transitions
      handleStateTransitions(stateManager, registry, renderer, windowManager,
                             networkManager, world, config, flags);

      // Update game
      updateGame(stateManager, registry, world, networkManager, deltaTime);

      // Render frame
      renderFrame(renderer, stateManager, registry, world, windowManager,
                  deltaTime);
    }

    // Cleanup
    cleanup(renderer);

    return 0;

  } catch (const std::exception &e) {
    std::cerr << "Error: " << e.what() << std::endl;
    return 1;
  }
}
