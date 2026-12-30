#include "kernel/new_year/demo.hpp"
#include "kernel/new_year/scene.hpp"
#include "kernel/random.hpp"
#include "gfx/console.hpp"
#include "arch/x86_64/pit.hpp"
#include "drivers/keyboard.hpp"

namespace kernel::new_year {

  namespace {

    constexpr uint64_t FRAME_DELAY_MS = 33;  // ~30 FPS

    size_t sGridWidth = 320;
    size_t sGridHeight = 200;

    SnowCell sSnow[MAX_GRID_HEIGHT][MAX_GRID_WIDTH]{};
    Particle sParticles[MAX_PARTICLES]{};

    void spawnRocket() noexcept {
      for (size_t i = 0; i < MAX_PARTICLES; ++i) {
        if (sParticles[i].isAlive()) {
          continue;
        }

        constexpr uint32_t FIREWORK_COLORS[6] = {
          0x00FF3B5C, 0x00FFE047, 0x0038E8FF, 0x007CFF6B, 0x00D966FF, 0x00FF8C42,
        };
        const int32_t margin = static_cast<int32_t>(sGridWidth / 6);

        sParticles[i] = Particle{
          .x = kernel::randomRange(margin, static_cast<int32_t>(sGridWidth) - margin) << 8,
          .y = static_cast<int32_t>(sGridHeight - 16) << 8,
          .vx = kernel::randomRange(-110, 110),
          .vy = -kernel::randomRange(680, 960),
          .baseColor = FIREWORK_COLORS[kernel::nextRandom() % 6],
          .life = static_cast<uint8_t>(kernel::randomRange(34, 48)),
          .isRocket = true,
        };

        return;
      }
    }

    void launchFireworkVolley() noexcept {
      const int32_t volleyCount = kernel::randomRange(3, 5);
      for (int32_t i = 0; i < volleyCount; ++i) {
        spawnRocket();
      }
    }

    bool pollUserInput() noexcept {
      drivers::KeyEvent event{};
      while (drivers::Keyboard::pollEvent(event)) {
        if (!event.pressed) {
          continue;
        }
        if (event.code == drivers::KeyCode::Escape || event.code == drivers::KeyCode::Q) {
          return true;
        }
        if (event.code == drivers::KeyCode::Space) {
          launchFireworkVolley();
        }
      }
      return false;
    }

    void resetSimulationState() noexcept {
      for (size_t row = 0; row < sGridHeight; ++row) {
        for (size_t column = 0; column < sGridWidth; ++column) {
          sSnow[row][column] = SnowCell::Empty;
        }
      }

      for (size_t i = 0; i < MAX_PARTICLES; ++i) {
        sParticles[i].life = 0;
      }

      // Seed initial snowflakes in the upper half of the scene
      for (size_t i = 0; i < sGridWidth * 2; ++i) {
        const int32_t sx = kernel::randomRange(1, static_cast<int32_t>(sGridWidth) - 2);
        const int32_t sy = kernel::randomRange(0, static_cast<int32_t>(sGridHeight) / 2);
        if (!isStaticSolid(sx, sy)) {
          sSnow[sy][sx] = SnowCell::Falling;
        }
      }
    }

    void explodeRocket(int32_t fixedX, int32_t fixedY, uint32_t color) noexcept {
      constexpr int16_t COS_24[24] = {
        256,  247,  222,  181,  128,  66,  0, -66, -128, -181, -222, -247,
        -256, -247, -222, -181, -128, -66, 0, 66,  128,  181,  222,  247,
      };
      constexpr int16_t SIN_24[24] = {
        0, 66,  128,  181,  222,  247,  256,  247,  222,  181,  128,  66,
        0, -66, -128, -181, -222, -247, -256, -247, -222, -181, -128, -66,
      };

      size_t spawned = 0;
      for (size_t i = 0; i < MAX_PARTICLES && spawned < 48; ++i) {
        if (sParticles[i].isAlive()) {
          continue;
        }

        const size_t angleIndex = spawned % 24;
        const int32_t speed = (spawned < 24) ? 340 : 195;

        sParticles[i] = Particle{
          .x = fixedX,
          .y = fixedY,
          .vx = ((COS_24[angleIndex] * speed) >> 8) + kernel::randomRange(-38, 38),
          .vy = ((SIN_24[angleIndex] * speed) >> 8) + kernel::randomRange(-38, 38),
          .baseColor = color,
          .life = static_cast<uint8_t>(kernel::randomRange(24, 36)),
          .isRocket = false,
        };

        ++spawned;
      }
    }

    void updateFireworks() noexcept {
      for (size_t i = 0; i < MAX_PARTICLES; ++i) {
        Particle& particle = sParticles[i];
        if (!particle.isAlive()) {
          continue;
        }

        particle.advance();

        if (particle.isRocket) {
          if (!particle.isAlive() || particle.vy >= -50) {
            const int32_t ex = particle.x;
            const int32_t ey = particle.y;
            const uint32_t color = particle.baseColor;
            particle.life = 0;
            explodeRocket(ex, ey, color);
          }
          continue;
        }

        const int32_t gx = particle.gridX();
        const int32_t gy = particle.gridY();
        if (gx < 0 || gx >= static_cast<int32_t>(sGridWidth) || gy < 0 || gy >= static_cast<int32_t>(sGridHeight)) {
          continue;
        }

        if (sSnow[gy][gx] == SnowCell::Settled && ((kernel::nextRandom() % 2u) == 0)) {
          sSnow[gy][gx] = SnowCell::Empty;
        }
      }
    }

    bool isCellBlocked(int32_t x, int32_t y) noexcept {
      if (x < 0 || x >= static_cast<int32_t>(sGridWidth) || y < 0 || y >= static_cast<int32_t>(sGridHeight)) {
        return true;
      }
      return isStaticSolid(x, y) || sSnow[y][x] != SnowCell::Empty;
    }

    int32_t currentWind(uint32_t tick) noexcept {
      const uint32_t windPhase = (tick / 18) % 8;
      if (windPhase == 1 || windPhase == 2) {
        return 1;
      }
      if (windPhase == 5 || windPhase == 6) {
        return -1;
      }
      return 0;
    }

    void spawnSnowflakes() noexcept {
      const size_t flakesPerTick = (sGridWidth / 80 > 4) ? (sGridWidth / 80) : 4;
      for (size_t i = 0; i < flakesPerTick; ++i) {
        const size_t sx = static_cast<size_t>(kernel::randomRange(1, static_cast<int32_t>(sGridWidth) - 2));
        if (!isCellBlocked(static_cast<int32_t>(sx), 0)) {
          sSnow[0][sx] = SnowCell::Falling;
        }
      }
    }

    void advanceSnowflake(int32_t x, int32_t y, int32_t wind) noexcept {
      const SnowCell state = sSnow[y][x];
      if (state == SnowCell::Empty) {
        return;
      }

      int32_t targetX = x;
      if (state == SnowCell::Falling && wind != 0 && ((kernel::nextRandom() % 4u) == 0)) {
        const int32_t driftedX = x + wind;
        if (driftedX >= 1 && driftedX < static_cast<int32_t>(sGridWidth) - 1 && !isCellBlocked(driftedX, y)) {
          targetX = driftedX;
        }
      }

      if (!isCellBlocked(targetX, y + 1)) {
        sSnow[y][x] = SnowCell::Empty;
        sSnow[y + 1][targetX] = SnowCell::Falling;
        return;
      }

      const bool tryLeft = (kernel::nextRandom() % 2u) == 0;
      const int32_t dir1 = tryLeft ? (x - 1) : (x + 1);
      const int32_t dir2 = tryLeft ? (x + 1) : (x - 1);

      if (!isCellBlocked(dir1, y + 1)) {
        sSnow[y][x] = SnowCell::Empty;
        sSnow[y + 1][dir1] = SnowCell::Settled;
        return;
      }

      if (!isCellBlocked(dir2, y + 1)) {
        sSnow[y][x] = SnowCell::Empty;
        sSnow[y + 1][dir2] = SnowCell::Settled;
        return;
      }

      sSnow[y][x] = SnowCell::Settled;

      if (y < static_cast<int32_t>(sGridHeight) - 24 || isCellBlocked(dir1, y) || !isCellBlocked(dir1, y + 1)) {
        return;
      }

      if ((kernel::nextRandom() % 3u) == 0) {
        sSnow[y][x] = SnowCell::Empty;
        sSnow[y][dir1] = SnowCell::Settled;
      }
    }

    void trimSnowdrifts() noexcept {
      const size_t groundTop = sGridHeight - 14;
      for (size_t x = 1; x + 1 < sGridWidth; ++x) {
        // Combine two step counters with coprime intervals (12 and 29 px) mod 7.
        // Because gcd(12, 29) = 1, the pattern only repeats every 2436 px (12 * 29 * 7),
        // giving natural, non-repeating plateaus 5..11 px above the ground.
        const size_t wave = ((x / 12) + (x / 29)) % 7;
        const size_t capY = (groundTop > 5 + wave) ? (groundTop - 5 - wave) : 1;
        if (sSnow[capY][x] == SnowCell::Settled) {
          sSnow[capY][x] = SnowCell::Empty;
        }
      }
    }

    void updateSnow(uint32_t tick) noexcept {
      spawnSnowflakes();

      const int32_t wind = currentWind(tick);
      for (int32_t y = static_cast<int32_t>(sGridHeight) - 2; y >= 0; --y) {
        const bool leftToRight = ((static_cast<uint32_t>(y) + tick) % 2u) == 0;
        for (int32_t step = 1; step < static_cast<int32_t>(sGridWidth) - 1; ++step) {
          const int32_t x = leftToRight ? step : (static_cast<int32_t>(sGridWidth) - 1 - step);
          advanceSnowflake(x, y, wind);
        }
      }

      trimSnowdrifts();
    }

  }  // namespace

  void runDemo() noexcept {
    if (!gfx::Console::isReady()) {
      return;
    }

    const size_t screenWidth = gfx::Console::width();
    const size_t screenHeight = gfx::Console::height();

    if (screenWidth < MIN_SCENE_WIDTH || screenHeight < MIN_SCENE_HEIGHT) {
      gfx::Console::setColors(0x00FFD700, gfx::Console::COLOR_SLATE);
      gfx::Console::write("\n  * Happy New Year from GooseOS! *\n");
      gfx::Console::setColors(gfx::Console::COLOR_WHITE, gfx::Console::COLOR_SLATE);
      gfx::Console::write("  Wishing you zero triple faults, clean page tables, and 120 FPS in Quake III!\n\n");
      return;
    }

    sGridWidth = screenWidth / PIXEL_SCALE;
    sGridHeight = screenHeight / PIXEL_SCALE;
    if (sGridWidth > MAX_GRID_WIDTH) {
      sGridWidth = MAX_GRID_WIDTH;
    }
    if (sGridHeight > MAX_GRID_HEIGHT) {
      sGridHeight = MAX_GRID_HEIGHT;
    }

    gfx::Console::setCursorVisible(false);
    gfx::Console::fillRectangle(0, 0, screenWidth, screenHeight, skyColor());
    const uint32_t seed = static_cast<uint32_t>(arch::ProgrammableIntervalTimer::uptimeMilliseconds()) ^ 0x20271231u;
    kernel::seedRandom(seed);
    buildStaticScene(sGridWidth, sGridHeight);
    resetSimulationState();

    uint32_t tick = 0;
    uint64_t nextFireworkMs = arch::ProgrammableIntervalTimer::uptimeMilliseconds() + 400;

    while (true) {
      const uint64_t frameStartMs = arch::ProgrammableIntervalTimer::uptimeMilliseconds();

      if (pollUserInput()) {
        break;
      }

      if (frameStartMs >= nextFireworkMs) {
        launchFireworkVolley();
        nextFireworkMs = frameStartMs + static_cast<uint64_t>(kernel::randomRange(800, 1500));
      }

      updateSnow(tick);
      updateFireworks();
      renderFrame(sGridWidth, sGridHeight, tick, sSnow, sParticles, MAX_PARTICLES);

      gfx::Console::setColors(0x00FFD700, skyColor());
      gfx::Console::setCursor(2, 1);
      gfx::Console::write("Happy New Year from GooseOS!  [Space: Firework | Esc/Q: Exit]");

      ++tick;
      const uint64_t frameElapsedMs = arch::ProgrammableIntervalTimer::uptimeMilliseconds() - frameStartMs;
      if (frameElapsedMs < FRAME_DELAY_MS) {
        arch::ProgrammableIntervalTimer::sleepMilliseconds(FRAME_DELAY_MS - frameElapsedMs);
      }
    }

    gfx::Console::setColors(gfx::Console::COLOR_WHITE, gfx::Console::COLOR_SLATE);
    gfx::Console::clear();
    gfx::Console::setCursorVisible(true);
  }

}  // namespace kernel::new_year
