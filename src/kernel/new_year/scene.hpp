#pragma once

#include <stddef.h>
#include <stdint.h>

namespace kernel::new_year {

  constexpr size_t PIXEL_SCALE = 4;
  constexpr size_t MIN_SCENE_WIDTH = 1280;
  constexpr size_t MIN_SCENE_HEIGHT = 800;
  constexpr size_t MAX_GRID_WIDTH = 640;   // Up to 2560px width
  constexpr size_t MAX_GRID_HEIGHT = 360;  // Up to 1440px height
  constexpr size_t MAX_PARTICLES = 1024;

  // Fixed-point 8.8 firework particle shared between physics and renderer
  struct Particle {
    int32_t x = 0;
    int32_t y = 0;
    int32_t vx = 0;
    int32_t vy = 0;
    uint32_t baseColor = 0x00FFFFFF;
    uint8_t life = 0;
    bool isRocket = false;

    bool isAlive() const noexcept {
      return life > 0;
    }

    int32_t gridX() const noexcept {
      return x >> 8;
    }

    int32_t gridY() const noexcept {
      return y >> 8;
    }

    uint32_t currentColor() const noexcept;
    void advance() noexcept;
  };

  enum class SnowCell : uint8_t {
    Empty = 0,
    Falling = 1,
    Settled = 2,
  };

  void buildStaticScene(size_t gridWidth, size_t gridHeight) noexcept;
  bool isStaticSolid(int32_t x, int32_t y) noexcept;
  uint32_t skyColor() noexcept;
  void renderFrame(size_t gridWidth,
                   size_t gridHeight,
                   uint32_t animationTick,
                   const SnowCell snow[MAX_GRID_HEIGHT][MAX_GRID_WIDTH],
                   const Particle* particles,
                   size_t particleCount) noexcept;

}  // namespace kernel::new_year
