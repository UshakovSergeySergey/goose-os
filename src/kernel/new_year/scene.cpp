#include "kernel/new_year/scene.hpp"
#include "kernel/random.hpp"
#include "gfx/console.hpp"

namespace kernel::new_year {

  namespace {

    enum class ColorIndex : uint8_t {
      Sky = 0,
      Ground,
      GroundTop,
      GroundShade,
      TrunkDark,
      Trunk,
      TrunkLight,
      TreeDark,
      Tree,
      TreeLight,
      Wire,
      StarCore,
      StarGold,
      GarlandRed,
      GarlandGold,
      GarlandCyan,
      GarlandPurple,
      MoonEdge,
      MoonCore,
      SnowShade,
      SnowMid,
      SnowBright,
      Charcoal,
      Carrot,
      CarrotTip,
      ScarfRed,
      ScarfDark,
      HatRim,
      HatBody,
      GiftCyan,
      GiftCyanDark,
      GiftGreen,
      GiftGreenDark,
      GiftPurpleDark,
      GooseWing,
      Orange,
      OrangeDark,
      StarDim,
      StarMid,
      Invalid = 0xFF,
    };

    constexpr uint32_t PALETTE[] = {
      0x00070D1F, 0x00DCE8F5, 0x00F4F9FF, 0x00C5D8EC, 0x003D2514, 0x005C3A21, 0x0073492B, 0x00104720,
      0x001B6E32, 0x00299647, 0x000B2E16, 0x00FFF59D, 0x00FFD700, 0x00ff3B5C, 0x00FFE047, 0x0038E8FF,
      0x00D966FF, 0x00FFE57F, 0x00FFF5BE, 0x00BDD4ED, 0x00EAF4FF, 0x00FFFFFF, 0x001A2234, 0x00FF7B00,
      0x00FFA73B, 0x00FF3B5C, 0x00C91E3A, 0x0024304A, 0x002E3D5C, 0x0038E8FF, 0x001FB6D4, 0x007CFF6B,
      0x004CC93E, 0x00A438CC, 0x00E3EEF9, 0x00FF8C1A, 0x00E66A00, 0x003a4B7C, 0x007F95D1,
    };

    constexpr uint32_t toRgb(ColorIndex index) noexcept {
      return PALETTE[static_cast<size_t>(index)];
    }

    struct Star {
      uint16_t x = 0;
      uint16_t y = 0;
      uint8_t phase = 0;

      ColorIndex currentColor(uint32_t animationTick) const noexcept {
        constexpr ColorIndex SHADES[4] = {
          ColorIndex::StarDim,
          ColorIndex::StarMid,
          ColorIndex::SnowBright,
          ColorIndex::StarMid,
        };
        const uint32_t step = animationTick / 12;
        return SHADES[(phase + step) % 4u];
      }
    };

    struct GarlandBulb {
      uint16_t x = 0;
      uint16_t y = 0;
      uint8_t colorOffset = 0;

      ColorIndex currentColor(uint32_t animationTick) const noexcept {
        const uint8_t shift = static_cast<uint8_t>((animationTick / 10) % 4u);
        const uint8_t index = (colorOffset + shift) % 4u;
        return static_cast<ColorIndex>(static_cast<uint8_t>(ColorIndex::GarlandRed) + index);
      }
    };

    struct TreeTier {
      int32_t top;
      int32_t bottom;
      int32_t topHalfWidth;
      int32_t bottomHalfWidth;
    };

    struct GarlandArc {
      int32_t yStart;
      int32_t yEnd;
      int32_t xLeftOff;
      int32_t xRightOff;
      uint8_t colorOffset;
    };

    struct SnowBall {
      int32_t centerY;
      int32_t radius;
    };

    struct GiftBox {
      int32_t x;
      int32_t y;
      int32_t width;
      int32_t height;
      ColorIndex boxColor;
      ColorIndex shadeColor;
      ColorIndex ribbonColor;
    };

    constexpr size_t MAX_STARS = 80;
    constexpr size_t MAX_BULBS = 96;

    size_t sGridWidth = 320;
    size_t sGridHeight = 200;

    ColorIndex sScene[MAX_GRID_HEIGHT][MAX_GRID_WIDTH]{};
    bool sSolid[MAX_GRID_HEIGHT][MAX_GRID_WIDTH]{};
    ColorIndex sPreviousFrame[MAX_GRID_HEIGHT][MAX_GRID_WIDTH]{};
    ColorIndex sFrameBuffer[MAX_GRID_HEIGHT][MAX_GRID_WIDTH]{};

    Star sStars[MAX_STARS]{};
    size_t sStarCount = 0;

    GarlandBulb sBulbs[MAX_BULBS]{};
    size_t sBulbCount = 0;

    void setStaticPixel(int32_t x, int32_t y, ColorIndex color, bool isSolid = true) noexcept {
      if (x < 0 || x >= static_cast<int32_t>(sGridWidth) || y < 0 || y >= static_cast<int32_t>(sGridHeight)) {
        return;
      }

      sScene[y][x] = color;
      sSolid[y][x] = isSolid;
    }

    void fillBox(int32_t x, int32_t y, int32_t width, int32_t height, ColorIndex color, bool isSolid = true) noexcept {
      for (int32_t dy = 0; dy < height; ++dy) {
        for (int32_t dx = 0; dx < width; ++dx) {
          setStaticPixel(x + dx, y + dy, color, isSolid);
        }
      }
    }

    void fillDisc(int32_t x, int32_t y, int32_t radius, ColorIndex color, bool isSolid = true) noexcept {
      for (int32_t dy = -radius; dy <= radius; ++dy) {
        for (int32_t dx = -radius; dx <= radius; ++dx) {
          if (dx * dx + dy * dy <= radius * radius) {
            setStaticPixel(x + dx, y + dy, color, isSolid);
          }
        }
      }
    }

    void drawMoonAndStars(int32_t groundTop) noexcept {
      const int32_t moonCX = static_cast<int32_t>(sGridWidth) - 44;
      constexpr int32_t moonCY = 34;

      for (int32_t dy = -14; dy <= 14; ++dy) {
        for (int32_t dx = -14; dx <= 14; ++dx) {
          // Subtract a shifted shadow circle from the main disc to form a crescent moon
          const int32_t distMain = dx * dx + dy * dy;
          const int32_t distCut = (dx + 6) * (dx + 6) + (dy + 3) * (dy + 3);
          if (distMain <= 169 && distCut > 132) {
            const ColorIndex color = (distMain > 120) ? ColorIndex::MoonEdge : ColorIndex::MoonCore;
            setStaticPixel(moonCX + dx, moonCY + dy, color, false);
          }
        }
      }

      for (size_t i = 0; i < MAX_STARS && sStarCount < MAX_STARS; ++i) {
        const int32_t sx = kernel::randomRange(6, static_cast<int32_t>(sGridWidth) - 7);
        const int32_t sy = kernel::randomRange(14, groundTop - 42);
        const int32_t dx = sx - moonCX;
        const int32_t dy = sy - moonCY;
        if (!sSolid[sy][sx] && dx * dx + dy * dy > 360) {
          sStars[sStarCount++] = Star{
            .x = static_cast<uint16_t>(sx),
            .y = static_cast<uint16_t>(sy),
            .phase = static_cast<uint8_t>(kernel::nextRandom() % 4u),
          };
        }
      }
    }

    void drawSnowGround(int32_t groundTop) noexcept {
      for (int32_t y = groundTop; y < static_cast<int32_t>(sGridHeight); ++y) {
        for (int32_t x = 0; x < static_cast<int32_t>(sGridWidth); ++x) {
          ColorIndex color = ColorIndex::Ground;
          if (y == groundTop) {
            color = ColorIndex::GroundTop;
          } else if (y > groundTop + 4 && ((x + y) % 7 == 0)) {
            color = ColorIndex::GroundShade;
          }
          setStaticPixel(x, y, color, true);
        }
      }
    }

    void drawTreeTrunk(int32_t centerX, int32_t trunkTop) noexcept {
      fillBox(centerX - 7, trunkTop, 5, 13, ColorIndex::TrunkDark, true);
      fillBox(centerX - 2, trunkTop, 5, 13, ColorIndex::Trunk, true);
      fillBox(centerX + 3, trunkTop, 5, 13, ColorIndex::TrunkLight, true);
    }

    void drawTreeFoliage(int32_t centerX, int32_t yShift) noexcept {
      constexpr TreeTier TIERS[4] = {
        { 46, 76, 1, 19 },
        { 67, 104, 8, 31 },
        { 92, 138, 14, 44 },
        { 122, 174, 21, 56 },
      };
      constexpr int8_t TUFT_WAVE[8] = { 0, 1, 2, 1, 0, -1, -2, -1 };

      for (int32_t tierIndex = 0; tierIndex < 4; ++tierIndex) {
        const TreeTier& tier = TIERS[tierIndex];
        const int32_t tierTop = tier.top + yShift;
        const int32_t tierBottom = tier.bottom + yShift;
        const int32_t span = (tierBottom - tierTop > 0) ? (tierBottom - tierTop) : 1;

        for (int32_t y = tierTop; y <= tierBottom; ++y) {
          const int32_t prog = y - tierTop;
          const int32_t baseHalfWidth = tier.topHalfWidth + ((tier.bottomHalfWidth - tier.topHalfWidth) * prog) / span;
          const int32_t tuft = TUFT_WAVE[(y + tierIndex * 3) & 7];
          const int32_t halfWidth = (baseHalfWidth + tuft > 1) ? (baseHalfWidth + tuft) : 1;

          for (int32_t x = centerX - halfWidth; x <= centerX + halfWidth; ++x) {
            const int32_t distFromBottom = tierBottom - y;
            int32_t mod = ((x - centerX) * 3 + tierIndex * 2) % 7;
            if (mod < 0) {
              mod += 7;
            }
            const int32_t tooth = (mod >= 3) ? (mod - 3) : (3 - mod);
            if (distFromBottom < tooth) {
              continue;
            }

            const int32_t relativeX = x - centerX;
            ColorIndex color = ColorIndex::Tree;
            if (relativeX < -halfWidth / 2 || distFromBottom <= tooth + 1) {
              color = ColorIndex::TreeDark;
            } else if (relativeX > halfWidth / 3 && ((x + y) % 3 != 0)) {
              color = ColorIndex::TreeLight;
            }
            setStaticPixel(x, y, color, true);
          }
        }
      }
    }

    void drawTreeGarlands(int32_t centerX, int32_t trunkTop, int32_t yShift) noexcept {
      constexpr GarlandArc garlandArcs[4] = {
        { 64, 72, -14, 15, 0 },
        { 88, 99, -24, 25, 1 },
        { 116, 130, -35, 37, 2 },
        { 146, 164, -46, 48, 3 },
      };

      uint8_t bulbCounter = 0;
      for (const auto& garland : garlandArcs) {
        const int32_t x0 = centerX + garland.xLeftOff;
        const int32_t x1 = centerX + garland.xRightOff;
        const int32_t width = (x1 - x0 > 0) ? (x1 - x0) : 1;
        const int32_t halfWidth = width / 2;
        const int32_t denom = (halfWidth * halfWidth > 0) ? (halfWidth * halfWidth) : 1;

        for (int32_t step = 0; step <= width; ++step) {
          const int32_t gx = x0 + step;
          const int32_t dx = step - halfWidth;
          const int32_t sag = ((denom - dx * dx) * (garland.yEnd - garland.yStart)) / denom;
          const int32_t gy = garland.yStart + yShift + ((sag > 0) ? sag : 0);

          if (gx < 0 || gx >= static_cast<int32_t>(sGridWidth) || gy < 0 || gy >= static_cast<int32_t>(sGridHeight)) {
            continue;
          }

          if (sSolid[gy][gx]) {
            setStaticPixel(gx, gy, ColorIndex::Wire, true);
          }

          if (step % 7 == 3 && gy + 2 < trunkTop && gx + 1 < static_cast<int32_t>(sGridWidth)) {
            if (sSolid[gy + 1][gx] && sSolid[gy + 2][gx + 1] && sBulbCount < MAX_BULBS) {
              sBulbs[sBulbCount++] = GarlandBulb{
                .x = static_cast<uint16_t>(gx),
                .y = static_cast<uint16_t>(gy + 1),
                .colorOffset = static_cast<uint8_t>((bulbCounter + garland.colorOffset) % 4u),
              };
              ++bulbCounter;
            }
          }
        }
      }
    }

    void drawTreeStar(int32_t centerX, int32_t starCenterY) noexcept {
      for (int32_t dy = -5; dy <= 5; ++dy) {
        for (int32_t dx = -5; dx <= 5; ++dx) {
          const int32_t absDx = (dx < 0) ? -dx : dx;
          const int32_t absDy = (dy < 0) ? -dy : dy;
          const int32_t d2 = dx * dx + dy * dy;
          if (dx == 0 || dy == 0 || (absDx == absDy && absDx <= 3) || d2 <= 6) {
            setStaticPixel(
                centerX + dx, starCenterY + dy, (d2 <= 2) ? ColorIndex::StarCore : ColorIndex::StarGold, true);
          }
        }
      }
    }

    void drawChristmasTree(int32_t centerX, int32_t groundTop, int32_t yShift) noexcept {
      constexpr int32_t TRUNK_HEIGHT = 13;
      constexpr int32_t TOP_TIER_Y = 46;
      const int32_t trunkTop = groundTop - TRUNK_HEIGHT;
      const int32_t starCenterY = TOP_TIER_Y + yShift - 4;

      drawTreeTrunk(centerX, trunkTop);
      drawTreeFoliage(centerX, yShift);
      drawTreeGarlands(centerX, trunkTop, yShift);
      drawTreeStar(centerX, starCenterY);
    }

    void drawSnowman(int32_t centerX, int32_t groundTop) noexcept {
      const int32_t snowmanX = centerX - 96;

      const SnowBall balls[3] = {
        { groundTop - 9, 10 },
        { groundTop - 23, 7 },
        { groundTop - 34, 5 },
      };

      for (const auto& ball : balls) {
        for (int32_t dy = -ball.radius; dy <= ball.radius; ++dy) {
          for (int32_t dx = -ball.radius; dx <= ball.radius; ++dx) {
            if (dx * dx + dy * dy > ball.radius * ball.radius) {
              continue;
            }

            ColorIndex color = ColorIndex::SnowMid;
            if (dx < -ball.radius / 3 || dy > ball.radius / 2) {
              color = ColorIndex::SnowShade;
            } else if (dx > ball.radius / 3 && dy < 0) {
              color = ColorIndex::SnowBright;
            }
            setStaticPixel(snowmanX + dx, ball.centerY + dy, color, true);
          }
        }
      }

      // Twig arms & red mittens
      for (int32_t i = 1; i <= 8; ++i) {
        setStaticPixel(snowmanX - 6 - i, groundTop - 24 - i / 2, ColorIndex::Trunk, true);
        setStaticPixel(snowmanX + 6 + i, groundTop - 24 - i / 2, ColorIndex::Trunk, true);
      }
      fillBox(snowmanX - 16, groundTop - 29, 3, 3, ColorIndex::ScarfRed, true);
      fillBox(snowmanX + 14, groundTop - 29, 3, 3, ColorIndex::ScarfRed, true);

      // Coal buttons, eyes, carrot nose, scarf & hat
      const int32_t buttonY[4] = { groundTop - 24, groundTop - 20, groundTop - 11, groundTop - 7 };
      for (int32_t y : buttonY) {
        setStaticPixel(snowmanX, y, ColorIndex::Charcoal, true);
      }
      setStaticPixel(snowmanX - 2, groundTop - 35, ColorIndex::Charcoal, true);
      setStaticPixel(snowmanX + 2, groundTop - 35, ColorIndex::Charcoal, true);

      fillBox(snowmanX + 1, groundTop - 33, 3, 1, ColorIndex::Carrot, true);
      fillBox(snowmanX + 4, groundTop - 33, 2, 1, ColorIndex::CarrotTip, true);

      fillBox(snowmanX - 5, groundTop - 29, 11, 1, ColorIndex::ScarfRed, true);
      fillBox(snowmanX - 5, groundTop - 28, 11, 1, ColorIndex::ScarfDark, true);
      fillBox(snowmanX + 4, groundTop - 28, 1, 7, ColorIndex::ScarfRed, true);
      fillBox(snowmanX + 5, groundTop - 28, 1, 7, ColorIndex::ScarfDark, true);

      fillBox(snowmanX - 6, groundTop - 39, 13, 1, ColorIndex::HatRim, true);
      fillBox(snowmanX - 4, groundTop - 45, 9, 6, ColorIndex::HatBody, true);
      fillBox(snowmanX - 4, groundTop - 40, 9, 1, ColorIndex::ScarfRed, true);
    }

    void drawGifts(int32_t centerX, int32_t groundTop) noexcept {
      const GiftBox gifts[4] = {
        // clang-format off
        { centerX + 46, groundTop - 11, 14, 11, ColorIndex::GarlandRed, ColorIndex::ScarfDark, ColorIndex::GarlandGold },
        { centerX + 62, groundTop - 9, 12, 9, ColorIndex::GiftCyan, ColorIndex::GiftCyanDark, ColorIndex::SnowBright },
        { centerX + 76, groundTop - 7, 10, 7, ColorIndex::GiftGreen, ColorIndex::GiftGreenDark, ColorIndex::GarlandRed },
        { centerX + 53, groundTop - 19, 11, 8, ColorIndex::GarlandPurple, ColorIndex::GiftPurpleDark, ColorIndex::GarlandGold },
        // clang-format on
      };

      for (const auto& gift : gifts) {
        const int32_t midX = gift.width / 2;
        const int32_t midY = gift.height / 2;

        for (int32_t dy = 0; dy < gift.height; ++dy) {
          for (int32_t dx = 0; dx < gift.width; ++dx) {
            ColorIndex color = gift.boxColor;
            if (dx == midX || dy == midY) {
              color = gift.ribbonColor;
            } else if (dx >= gift.width - 3 || dy >= gift.height - 2) {
              color = gift.shadeColor;
            }
            setStaticPixel(gift.x + dx, gift.y + dy, color, true);
          }
        }

        setStaticPixel(gift.x + midX - 2, gift.y - 1, gift.ribbonColor, true);
        setStaticPixel(gift.x + midX - 1, gift.y - 2, gift.ribbonColor, true);
        setStaticPixel(gift.x + midX + 1, gift.y - 2, gift.ribbonColor, true);
        setStaticPixel(gift.x + midX + 2, gift.y - 1, gift.ribbonColor, true);
      }
    }

    void drawGooseMascot(int32_t centerX, int32_t groundTop) noexcept {
      const int32_t gooseX = centerX - 58;
      const int32_t gooseY = groundTop - 1;

      // Orange webbed feet & legs
      const int32_t legX[2] = { gooseX - 2, gooseX + 3 };
      for (int32_t x : legX) {
        fillBox(x, gooseY - 4, 1, 4, ColorIndex::Orange, true);
        fillBox(x - 1, gooseY, 5, 1, ColorIndex::OrangeDark, true);
      }

      // Plump white body with shadow and folded wing
      const int32_t bodyCY = gooseY - 9;
      for (int32_t dy = -5; dy <= 5; ++dy) {
        for (int32_t dx = -8; dx <= 8; ++dx) {
          if ((dx * dx) * 25 + (dy * dy) * 64 > 1600) {
            continue;
          }

          ColorIndex color = ColorIndex::SnowBright;
          if (dy >= 3 || dx <= -5) {
            color = ColorIndex::SnowShade;
          } else if (dx >= -2 && dx <= 3 && dy >= -1 && dy <= 2) {
            color = ColorIndex::GooseWing;
          }
          setStaticPixel(gooseX + dx, bodyCY + dy, color, true);
        }
      }

      // Tail feathers
      setStaticPixel(gooseX - 9, gooseY - 11, ColorIndex::SnowMid, true);
      setStaticPixel(gooseX - 10, gooseY - 12, ColorIndex::SnowMid, true);
      setStaticPixel(gooseX - 8, gooseY - 12, ColorIndex::SnowMid, true);
      setStaticPixel(gooseX - 9, gooseY - 10, ColorIndex::SnowMid, true);

      // Curved neck & head
      fillBox(gooseX + 3, gooseY - 22, 1, 11, ColorIndex::SnowShade, true);
      fillBox(gooseX + 4, gooseY - 22, 3, 11, ColorIndex::SnowBright, true);

      const int32_t headCX = gooseX + 5;
      const int32_t headCY = gooseY - 23;
      fillDisc(headCX, headCY, 3, ColorIndex::SnowBright, true);

      // Eye & orange beak
      setStaticPixel(headCX + 1, headCY - 1, ColorIndex::Charcoal, true);
      fillBox(headCX + 3, headCY, 5, 1, ColorIndex::Orange, true);
      fillBox(headCX + 3, headCY + 1, 4, 1, ColorIndex::OrangeDark, true);

      // Cozy red scarf with trailing end
      fillBox(gooseX + 2, gooseY - 16, 6, 1, ColorIndex::ScarfRed, true);
      fillBox(gooseX + 2, gooseY - 15, 6, 1, ColorIndex::ScarfDark, true);
      for (int32_t index = 0; index < 4; ++index) {
        const ColorIndex stripe = (index % 2 == 0) ? ColorIndex::ScarfRed : ColorIndex::GarlandGold;
        setStaticPixel(gooseX + 1 - index, gooseY - 14 + index, stripe, true);
        setStaticPixel(gooseX + 1 - index, gooseY - 13 + index, ColorIndex::ScarfDark, true);
      }

      // Tiny Santa hat with white trim and pom-pom
      fillBox(headCX - 3, headCY - 3, 7, 1, ColorIndex::SnowBright, true);
      fillBox(headCX - 2, headCY - 4, 5, 1, ColorIndex::ScarfRed, true);
      fillBox(headCX - 2, headCY - 5, 4, 1, ColorIndex::ScarfRed, true);
      fillBox(headCX - 3, headCY - 6, 4, 1, ColorIndex::ScarfRed, true);
      fillBox(headCX - 5, headCY - 7, 2, 2, ColorIndex::SnowBright, true);
    }

    void composeDynamicLayer(size_t gridWidth,
                             size_t gridHeight,
                             uint32_t animationTick,
                             const SnowCell snow[MAX_GRID_HEIGHT][MAX_GRID_WIDTH]) noexcept {
      for (size_t row = 0; row < gridHeight; ++row) {
        for (size_t column = 0; column < gridWidth; ++column) {
          sFrameBuffer[row][column] = sScene[row][column];
        }
      }

      // Twinkling stars
      for (size_t i = 0; i < sStarCount; ++i) {
        const Star& star = sStars[i];
        sFrameBuffer[star.y][star.x] = star.currentColor(animationTick);
      }

      // 2x2 Garland bulbs
      for (size_t i = 0; i < sBulbCount; ++i) {
        const GarlandBulb& bulb = sBulbs[i];
        const ColorIndex color = bulb.currentColor(animationTick);
        sFrameBuffer[bulb.y + 0][bulb.x + 0] = color;
        sFrameBuffer[bulb.y + 0][bulb.x + 1] = color;
        sFrameBuffer[bulb.y + 1][bulb.x + 0] = color;
        sFrameBuffer[bulb.y + 1][bulb.x + 1] = color;
      }

      // Snowflakes & snowdrifts
      for (size_t row = 0; row < gridHeight; ++row) {
        for (size_t column = 0; column < gridWidth; ++column) {
          if (snow[row][column] == SnowCell::Falling) {
            sFrameBuffer[row][column] = ColorIndex::SnowBright;
          } else if (snow[row][column] == SnowCell::Settled) {
            sFrameBuffer[row][column] = ColorIndex::SnowMid;
          }
        }
      }
    }

    void flushDirtyCells(size_t gridWidth, size_t gridHeight) noexcept {
      for (size_t row = 0; row < gridHeight; ++row) {
        for (size_t column = 0; column < gridWidth; ++column) {
          const ColorIndex cell = sFrameBuffer[row][column];
          if (sPreviousFrame[row][column] == cell) {
            continue;
          }

          sPreviousFrame[row][column] = cell;
          gfx::Console::fillRectangle(column * PIXEL_SCALE, row * PIXEL_SCALE, PIXEL_SCALE, PIXEL_SCALE, toRgb(cell));
        }
      }
    }

    void drawFireworkParticles(size_t gridWidth,
                               size_t gridHeight,
                               const Particle* particles,
                               size_t particleCount) noexcept {
      for (size_t i = 0; i < particleCount; ++i) {
        const Particle& particle = particles[i];
        if (!particle.isAlive()) {
          continue;
        }

        const int32_t gx = particle.gridX();
        const int32_t gy = particle.gridY();
        if (gx < 0 || gx >= static_cast<int32_t>(gridWidth) || gy < 0 || gy >= static_cast<int32_t>(gridHeight)) {
          continue;
        }

        gfx::Console::fillRectangle(static_cast<size_t>(gx) * PIXEL_SCALE,
                                    static_cast<size_t>(gy) * PIXEL_SCALE,
                                    PIXEL_SCALE,
                                    PIXEL_SCALE,
                                    particle.currentColor());
        sPreviousFrame[gy][gx] = ColorIndex::Invalid;
      }
    }

    uint32_t scaleColor(uint32_t color, uint8_t brightness) noexcept {
      const uint32_t r = (((color >> 16) & 0xFFu) * brightness) >> 8;
      const uint32_t g = (((color >> 8) & 0xFFu) * brightness) >> 8;
      const uint32_t b = ((color & 0xFFu) * brightness) >> 8;
      return (r << 16) | (g << 8) | b;
    }

  }  // namespace

  uint32_t Particle::currentColor() const noexcept {
    if (isRocket) {
      return 0x00FFF3B0;
    }
    if (life > 22) {
      return 0x00FFFFFF;
    }
    const uint8_t fade = static_cast<uint8_t>((life * 255) / 22);
    return scaleColor(baseColor, fade);
  }

  void Particle::advance() noexcept {
    x += vx;
    y += vy;
    --life;

    if (isRocket) {
      vy += 8;
      return;
    }

    vx = (vx * 246) >> 8;
    vy = ((vy * 246) >> 8) + 14;
  }

  void buildStaticScene(size_t gridWidth, size_t gridHeight) noexcept {
    sGridWidth = gridWidth;
    sGridHeight = gridHeight;
    sStarCount = 0;
    sBulbCount = 0;

    for (size_t row = 0; row < sGridHeight; ++row) {
      for (size_t column = 0; column < sGridWidth; ++column) {
        sScene[row][column] = ColorIndex::Sky;
        sSolid[row][column] = false;
        sPreviousFrame[row][column] = ColorIndex::Invalid;
      }
    }

    constexpr int32_t GROUND_HEIGHT = 14;
    const int32_t groundTop = static_cast<int32_t>(sGridHeight) - GROUND_HEIGHT;
    const int32_t yShift = groundTop - 186;
    const int32_t centerX = static_cast<int32_t>(sGridWidth) / 2;

    drawSnowGround(groundTop);
    drawChristmasTree(centerX, groundTop, yShift);
    drawSnowman(centerX, groundTop);
    drawGifts(centerX, groundTop);
    drawGooseMascot(centerX, groundTop);
    drawMoonAndStars(groundTop);
  }

  bool isStaticSolid(int32_t x, int32_t y) noexcept {
    if (x < 0 || x >= static_cast<int32_t>(sGridWidth) || y < 0 || y >= static_cast<int32_t>(sGridHeight)) {
      return true;
    }

    return sSolid[y][x];
  }

  uint32_t skyColor() noexcept {
    return toRgb(ColorIndex::Sky);
  }

  void renderFrame(size_t gridWidth,
                   size_t gridHeight,
                   uint32_t animationTick,
                   const SnowCell snow[MAX_GRID_HEIGHT][MAX_GRID_WIDTH],
                   const Particle* particles,
                   size_t particleCount) noexcept {
    composeDynamicLayer(gridWidth, gridHeight, animationTick, snow);
    flushDirtyCells(gridWidth, gridHeight);
    drawFireworkParticles(gridWidth, gridHeight, particles, particleCount);
  }

}  // namespace kernel::new_year
