#include "ScanlineRasterizer.h"
#include "ItemRenderer.h"
#include "RasterFont.h"
#include "UITheme.h"
#include <cmath>
#include <algorithm>

namespace Graphics {

namespace {

void renderHazards(Framebuffer& fb, const Camera& cam, const Physics::Terrain& terrain, float gameTime) {
    const auto& hazards = terrain.hazards();
    if (hazards.empty()) return;

    const int W = fb.width();
    const int H = fb.height();
    const float zoom = cam.zoom();

    for (const auto& h : hazards) {
        float gy = terrain.getHeight(h.x);
        Physics::Vec2 base = cam.worldToScreen({h.x, gy});
        if (base.x < -80.0f || base.x > W + 80.0f) continue;

        bool warning = false;
        bool active = false;
        float intensity = 0.0f;
        h.evalState(gameTime, warning, active, intensity);

        const int sx = static_cast<int>(base.x);
        const int sy = static_cast<int>(base.y);

        if (h.type == Physics::HazardType::VOLCANO_ERUPTION) {
            const int coneW = std::max(34, static_cast<int>(h.width * zoom * 0.78f));
            const int rimW = std::max(14, static_cast<int>(coneW * 0.42f));
            const int coneH = std::max(18, static_cast<int>(zoom * 0.48f));
            const int rimY = sy - coneH;
            const int embed = 12;

            // Basalt volcano mound embedded into hillside
            fb.fillTriangle(sx - coneW / 2, sy + embed, sx + coneW / 2, sy + embed, sx, rimY - 4, 0xFF231C1B);
            fb.fillTriangle(sx - coneW / 2, sy + embed, sx, sy + embed, sx - rimW / 3, rimY, 0xFF362724);
            fb.fillRect(sx - rimW / 2, rimY - 2, rimW, 6, 0xFF1A1414);
            fb.fillRect(sx - rimW / 2 + 2, rimY - 1, std::max(6, rimW - 4), 4,
                        (warning || active) ? 0xFFFF8F00 : 0xFFB71C1C);

            if (warning) {
                int glowR = std::max(9, static_cast<int>((0.5f + 0.5f * intensity) * coneW * 0.34f));
                fb.fillCircle(sx, rimY - 6, glowR, 0x66FF9100);
                for (int s = 0; s < 5; ++s) {
                    float sp = std::fmod(gameTime * (1.8f + s * 0.35f) + s * 0.21f, 1.0f);
                    int spx = sx + static_cast<int>(std::sin(s * 2.4f + gameTime * 5.0f) * rimW * 0.25f);
                    int spy = rimY - static_cast<int>(sp * 44.0f * (0.4f + 0.6f * intensity));
                    fb.fillCircle(spx, spy, 2, 0xFFFFAB00);
                }
            } else if (active) {
                int colH = std::max(36, static_cast<int>(h.height * intensity * zoom));
                int colW = std::max(12, static_cast<int>(rimW * 0.85f));
                // Vertical plasma lava jet shooting straight up from caldera rim
                fb.fillRect(sx - colW / 2, rimY - colH, colW, colH, 0xDDFF3D00);
                fb.fillRect(sx - colW / 3, rimY - colH + 2, std::max(6, (colW * 2) / 3), colH, 0xEEFF9100);
                fb.fillRect(sx - colW / 6, rimY - colH + 6, std::max(3, colW / 3), std::max(4, colH - 6), 0xFFFFF59D);
                fb.fillCircle(sx - colW / 3, rimY - colH - 4, std::max(7, colW / 2), 0x88261E1D);
                fb.fillCircle(sx + colW / 3, rimY - colH - 4, std::max(7, colW / 2), 0x88261E1D);
                fb.fillCircle(sx, rimY - colH, std::max(6, colW / 2 + 2), 0xFFFF6D00);
                for (int b = 0; b < 7; ++b) {
                    float bp = std::fmod(gameTime * (1.9f + b * 0.22f) + b * 0.14f, 1.0f);
                    int by = rimY - static_cast<int>(bp * colH * 1.18f);
                    int bx = sx + static_cast<int>(std::sin(b * 1.9f) * (rimW * 0.32f));
                    fb.fillCircle(bx, by, 3, 0xFFFFD54F);
                }
            }
        } else if (h.type == Physics::HazardType::NEON_SPIKES) {
            const int totalW = std::max(18, static_cast<int>(h.width * zoom * 0.72f));
            const int spikeH = std::max(12, static_cast<int>(h.height * zoom * 0.85f));
            const int count = 4;
            const int sw = totalW / count;
            for (int i = 0; i < count; ++i) {
                int x0 = sx - totalW / 2 + i * sw;
                int x1 = x0 + sw;
                int xm = (x0 + x1) / 2;
                fb.fillTriangle(x0, sy + 2, x1, sy + 2, xm, sy - spikeH, 0xFFFF0055);
                fb.drawLine(x0, sy + 2, xm, sy - spikeH, 0xFF00E5FF);
                fb.drawLine(x1, sy + 2, xm, sy - spikeH, 0xFF00E5FF);
            }
        } else if (h.type == Physics::HazardType::NEON_THUNDER) {
            if (warning) {
                uint32_t alpha = static_cast<uint32_t>(45 + intensity * 120.0f);
                uint32_t col = (alpha << 24) | 0x0000E5FF;
                fb.fillRect(sx - 3, 0, 6, std::clamp(sy, 0, H), col);
                fb.fillCircle(sx, sy - 4, 14, (alpha << 24) | 0x00FF00AA);
            } else if (active) {
                fb.fillRect(sx - 6, 0, 12, std::clamp(sy, 0, H), 0x6600E5FF);
                int segY0 = 0;
                int curX = sx;
                int steps = 9;
                int stepY = std::max(12, sy / steps);
                for (int s = 1; s <= steps; ++s) {
                    int segY1 = (s == steps) ? sy : (s * stepY);
                    int nextX = (s == steps) ? sx : (sx + (((s % 2 == 0) ? 1 : -1) * 14));
                    fb.drawLine(curX - 1, segY0, nextX - 1, segY1, 0xFF00E5FF);
                    fb.drawLine(curX, segY0, nextX, segY1, 0xFFFFFFFF);
                    fb.drawLine(curX + 1, segY0, nextX + 1, segY1, 0xFFE040FB);
                    curX = nextX;
                    segY0 = segY1;
                }
                fb.fillCircle(sx, sy - 4, 24, 0xAA00E5FF);
                fb.fillCircle(sx, sy - 4, 12, 0xFFFFFFFF);
            }
        }
    }
}

} // namespace

ScanlineRasterizer::ScanlineRasterizer() {
}



void ScanlineRasterizer::renderItems(Framebuffer& fb, const Camera& cam, const Physics::Terrain& terrain, float gameTime,
                                     const std::vector<bool>* collectedMask) {
    const auto& items = terrain.getItems();
    for (size_t i = 0; i < items.size(); ++i) {
        const auto& item = items[i];
        if (item.collected) continue;
        if (collectedMask && i < collectedMask->size() && (*collectedMask)[i]) continue;
        ItemRenderer::drawItem(fb, cam, terrain, item, gameTime);
    }
}

void ScanlineRasterizer::render(Framebuffer& fb, const Camera& cam, const Physics::Terrain& terrain, float gameTime,
                                const std::vector<bool>* collectedMask) {
    if (fb.width() <= 0 || fb.height() <= 0) return;
    const std::string& biomeId = terrain.getBiome();

    int W = fb.width();
    int H = fb.height();
    float camX = cam.x();
    float camY = cam.y();
    float zoom = cam.zoom();
    float invZoom = 1.0f / zoom;
    int stride = fb.stride();

    // 1. Precalculate Surface Profiles for All Columns
    static std::vector<int> s_surfaceY;
    static std::vector<float> s_worldX;
    static std::vector<Physics::TerrainDeformation> s_deforms;
    if (static_cast<int>(s_surfaceY.size()) != W) {
        s_surfaceY.resize(W);
        s_worldX.resize(W);
        s_deforms.resize(W);
    }

    for (int x = 0; x < W; ++x) {
        float wx = camX + (x - W * 0.5f) * invZoom;
        float wy = terrain.getHeight(wx);
        s_surfaceY[x] = static_cast<int>(H * cam.centerYFrac() - (wy - camY) * zoom);
        s_worldX[x] = wx;
        s_deforms[x] = terrain.getDeformation(wx);
    }

    // 2. Parallax Sky, Celestial Bodies & Distant Mountains (Zero Overdraw: clips to s_surfaceY)
    m_envRenderer.renderSkyAndParallax(fb, cam, biomeId, m_dayNightCycle, s_surfaceY.data(), gameTime);

    // 3. Day-Night Lighting State for Terrain & Scenery
    LightingState lighting = m_dayNightCycle.getLighting(biomeId, W, H, camX);

    // 4. Vertical Column-Scanline Terrain Filling
    const auto& spec = terrain.getBiomeSpec();
    uint32_t crestCol    = spec.crestColor;
    uint32_t grassTopCol = spec.topColor;
    uint32_t grassBodyCol = spec.bodyColor;
    uint32_t dirtBodyCol = spec.soilColor;
    uint32_t bedrockCol  = spec.bedrockColor;

    // Modulate body and strata layers by ambient lighting once outside column loop
    uint32_t colLoamDark = DayNightCycle::applyAmbient(UI::Theme::darken(dirtBodyCol, 16), lighting.ambientColor, lighting.ambientBrightness);
    uint32_t colLoamLight = DayNightCycle::applyAmbient(UI::Theme::lighten(dirtBodyCol, 16), lighting.ambientColor, lighting.ambientBrightness);
    uint32_t colLoamMid = DayNightCycle::applyAmbient(dirtBodyCol, lighting.ambientColor, lighting.ambientBrightness);
    uint32_t colBedrockLight = DayNightCycle::applyAmbient(UI::Theme::lighten(bedrockCol, 22), lighting.ambientColor, lighting.ambientBrightness);
    uint32_t colBedrock = DayNightCycle::applyAmbient(bedrockCol, lighting.ambientColor, lighting.ambientBrightness);
    uint32_t colLoamCap = DayNightCycle::applyAmbient(UI::Theme::darken(dirtBodyCol, 12), lighting.ambientColor, lighting.ambientBrightness);

    for (int x = 0; x < W; ++x) {
        int surfaceScreenY = s_surfaceY[x];
        int startY = std::max(0, surfaceScreenY);
        if (startY >= H) continue;

        float worldX = s_worldX[x];
        const auto& deform = s_deforms[x];

        // Biome base colors and layer thicknesses
        uint32_t colCrest = crestCol;
        uint32_t colTop = grassTopCol;
        uint32_t colBody = grassBodyCol;
        int topThickness = 5;
        int bodyThickness = 14;

        if (biomeId == "countryside") {
            if (deform.grassFlattening > 0.15f || deform.grassTear > 0.15f) {
                // Grass trampled & bent by rolling tyres: crest consistently remains lush green
                colCrest = 0xFF43A047; // Rich compressed green crest
                colTop   = 0xFF388E3C; // Compressed green sub-layer
                topThickness = 3;      // Compressed layer thickness
                bodyThickness = 10;

                // Localized tyre interaction: subtle exposed fertile soil peeking through only under heavy slip/tear
                if (deform.grassTear > 0.45f) {
                    int worldCol = static_cast<int>(std::floor(std::abs(worldX) * 12.0f));
                    if (((worldCol % 5) == 0) || (((worldCol + 2) % 11) == 0)) {
                        colTop = 0xFF4E342E; // Small patch of exposed dark fertile soil beneath blades
                        topThickness = 2;
                    }
                }
            }
        } else if (biomeId == "desert") {
            if (deform.compression > 0.008f) {
                // Deep shadowed sand tire ruts / tracks
                colCrest = 0xFFC29B38; // Shadowed furrow
                colTop   = 0xFFB28728;
            }
        } else if (biomeId == "arctic") {
            if (deform.compression > 0.005f) {
                // Hard-packed icy blue frosted ruts
                colCrest = 0xFFB0BEC5;
                colTop   = 0xFF90A4AE;
            }
        } else if (biomeId == "mountain") {
            if (deform.compression > 0.008f) {
                // Displaced scree and gravel scuffs
                colCrest = 0xFF37474F;
                colTop   = 0xFF263238;
            }
        } else if (biomeId == "volcano") {
            if (deform.compression > 0.008f) {
                // Disturbed ash reveals basalt bedrock & warm cinders
                colCrest = 0xFF212121;
                colTop   = ((x & 7) == 0) ? 0xFFD84315 : 0xFF303030;
            }
        } else if (biomeId == "moon") {
            if (deform.compression > 0.008f) {
                // Dark compacted lunar regolith tracks
                colCrest = 0xFF424242;
                colTop   = 0xFF303030;
            }
        }

        // Modulate column-specific crest, top and body with ambient lighting
        colCrest = DayNightCycle::applyAmbient(colCrest, lighting.ambientColor, lighting.ambientBrightness);
        colTop   = DayNightCycle::applyAmbient(colTop, lighting.ambientColor, lighting.ambientBrightness);
        colBody  = DayNightCycle::applyAmbient(colBody, lighting.ambientColor, lighting.ambientBrightness);

        // World-space coordinate for consistent scrolling geological strata
        int wx = static_cast<int>(std::floor(std::abs(worldX) * 16.0f));

        uint32_t* pPixel = fb.scanLine(startY) + x;
        for (int y = startY; y < H; ++y) {
            int depth = y - surfaceScreenY;
            uint32_t pixelCol;

            if (depth == 0) {
                pixelCol = colCrest;
            } else if (depth < topThickness) {
                pixelCol = colTop;
            } else if (depth < bodyThickness) {
                pixelCol = colBody;
            } else if (depth < 24) {
                pixelCol = colLoamCap; // Biome-specific intermediate transitional layer
            } else if (depth < 85) {
                // Procedural gravel / mineral specks keyed to world coordinates
                int loamNoise = ((wx * 7 + depth * 13) ^ (wx * 3)) & 15;
                if (biomeId == "volcano" && ((wx * 19 + depth * 23) ^ (wx * 7)) % 43 == 0) {
                    pixelCol = DayNightCycle::applyAmbient(0xFFFF5722, lighting.ambientColor, 1.0f); // Glowing magma vein
                } else {
                    pixelCol = (loamNoise == 0) ? colLoamDark :
                               (loamNoise == 3) ? colLoamLight : colLoamMid;
                }
            } else {
                // Subterranean bedrock with stratified stone fissures keyed to world coordinates
                int bedrockNoise = ((wx * 11 + depth * 7) ^ (wx >> 2)) & 31;
                if (biomeId == "volcano" && ((wx * 29 + depth * 17) ^ (wx * 13)) % 59 == 0) {
                    pixelCol = DayNightCycle::applyAmbient(0xFFFF3D00, lighting.ambientColor, 1.0f); // Deep magma fissure
                } else {
                    pixelCol = (bedrockNoise == 0) ? colBedrockLight : colBedrock;
                }
            }

            *pPixel = pixelCol;
            pPixel += stride;
        }

        // Grass blade tufts & wildflowers on countryside ridge
        if (biomeId == "countryside" && surfaceScreenY > 3 && surfaceScreenY < H) {
            if (deform.grassFlattening < 0.15f && deform.grassTear < 0.15f) {
                // Pristine grass: upright tufts & wildflowers
                if (x % 6 == 0) {
                    fb.setPixelFast(x, surfaceScreenY - 1, DayNightCycle::applyAmbient(0xFF66BB6A, lighting.ambientColor, lighting.ambientBrightness));
                    fb.setPixelFast(x + 1, surfaceScreenY - 2, DayNightCycle::applyAmbient(0xFF81C784, lighting.ambientColor, lighting.ambientBrightness));
                }
                // Scattered wildflowers: yellow dandelions & white clovers
                if (x % 17 == 0) {
                    fb.setPixelFast(x, surfaceScreenY - 1, DayNightCycle::applyAmbient(0xFFFFEE58, lighting.ambientColor, lighting.ambientBrightness));
                } else if (x % 31 == 0) {
                    fb.setPixelFast(x, surfaceScreenY - 1, DayNightCycle::applyAmbient(0xFFFFFFFF, lighting.ambientColor, lighting.ambientBrightness));
                }
            } else {
                // Bent grass: flattened green blades along the ground
                if (x % 4 == 0) {
                    fb.setPixelFast(x, surfaceScreenY - 1, DayNightCycle::applyAmbient(0xFF388E3C, lighting.ambientColor, lighting.ambientBrightness));
                }
                // Subtle localized tyre interaction: tiny dislodged grass flecks
                if (deform.grassTear > 0.45f && (x % 9 == 0)) {
                    fb.setPixelFast(x, surfaceScreenY - 1, DayNightCycle::applyAmbient(0xFF558B2F, lighting.ambientColor, lighting.ambientBrightness));
                }
            }
        }
    }

    // 5. Foreground Scenery (Trees, Cacti, Boulders, Fences, Barns, Windmills, Landmarks)
    m_envRenderer.renderForegroundScenery(fb, cam, terrain, m_dayNightCycle, gameTime);

    // 6. Dynamic Biome Hazards (Volcano eruptions, Neon spikes & thunder)
    renderHazards(fb, cam, terrain, gameTime);

    // 7. Distance Milestone Signposts planted in the terrain
    renderMilestones(fb, cam, terrain, lighting);

    // 7. Collectibles (Coins & Fuel)
    renderItems(fb, cam, terrain, gameTime, collectedMask);

    // 8. Atmospheric Weather Particles (Snowflakes, Fireflies, Dust, Embers)
    m_envRenderer.renderAtmosphericParticles(fb, cam, biomeId, m_dayNightCycle, s_surfaceY.data(), gameTime);
}

void ScanlineRasterizer::renderMilestones(Framebuffer& fb, const Camera& cam, const Physics::Terrain& terrain, const LightingState& lighting) {
    const auto& milestones = terrain.getMilestones();
    int W = fb.width();
    int H = fb.height();

    uint32_t postCol = DayNightCycle::applyAmbient(0xFF4E342E, lighting.ambientColor, lighting.ambientBrightness);
    uint32_t postHiCol = DayNightCycle::applyAmbient(0xFF795548, lighting.ambientColor, lighting.ambientBrightness);
    uint32_t boardBaseCol = DayNightCycle::applyAmbient(0xFF6D4C41, lighting.ambientColor, lighting.ambientBrightness);
    uint32_t boardFaceCol = DayNightCycle::applyAmbient(0xFF8D6E63, lighting.ambientColor, lighting.ambientBrightness);
    uint32_t boardBorderCol = DayNightCycle::applyAmbient(0xFF3E2723, lighting.ambientColor, lighting.ambientBrightness);

    for (const auto& ms : milestones) {
        Physics::Vec2 scr = cam.worldToScreen(ms.position);
        int sx = static_cast<int>(scr.x);
        int sy = static_cast<int>(scr.y);

        if (sx < -80 || sx > W + 80 || sy < -120 || sy > H + 120) continue;

        if (ms.isCheckpoint) {
            // Grand Overhead Checkpoint Archway: clearance for vehicle to pass comfortably under
            int archH = 145;
            int archW = 240;
            int p1x = sx - archW / 2;
            int p2x = sx + archW / 2 - 10;
            int topY = sy - archH;

            // Two Heavy Steel Lattice Gantry Towers
            auto drawTower = [&](int tx) {
                fb.fillRect(tx, topY, 10, archH, 0xFF37474F);
                fb.drawRect(tx, topY, 10, archH, 0xFF263238);
                // Heavy truss cross braces
                for (int b = topY + 6; b < sy - 12; b += 18) {
                    fb.drawLine(tx, b, tx + 9, b + 14, 0xFF78909C);
                    fb.drawLine(tx + 9, b, tx, b + 14, 0xFF78909C);
                    fb.drawLine(tx, b, tx + 9, b, 0xFF90A4AE); // Horizontal tie
                }
            };
            drawTower(p1x);
            drawTower(p2x);

            // Grand Overhead Banner Box
            int bannerW = archW + 24;
            int bannerH = 34;
            int bx = sx - bannerW / 2;
            int by = topY - 18;

            uint32_t bannerBg = ms.isFinishLine ? 0xFFC62828 : 0xFF1565C0;
            uint32_t borderCol = ms.isFinishLine ? UI::Theme::GOLD : 0xFF00E5FF;
            fb.fillRect(bx, by, bannerW, bannerH, bannerBg);
            fb.drawRect(bx, by, bannerW, bannerH, borderCol);
            fb.drawRect(bx + 1, by + 1, bannerW - 2, bannerH - 2, 0xFF0D47A1);

            // Checkered border strip on banner (top and bottom)
            for (int cx = bx + 2; cx < bx + bannerW - 2; cx += 8) {
                fb.fillRect(cx, by + 1, 4, 4, 0xFFFFFFFF);
                fb.fillRect(cx + 4, by + 1, 4, 4, 0xFF212121);
                fb.fillRect(cx, by + bannerH - 5, 4, 4, 0xFF212121);
                fb.fillRect(cx + 4, by + bannerH - 5, 4, 4, 0xFFFFFFFF);
            }

            if (ms.isFinishLine) {
                Graphics::RasterFont::drawStringCentered(fb, sx + 1, by + 10, "FINISH LINE", 0xFF05080E, 2);
                Graphics::RasterFont::drawStringCentered(fb, sx, by + 9, "FINISH LINE", UI::Theme::GOLD, 2);
            } else {
                std::string title = "CHECKPOINT " + std::to_string(ms.checkpointIndex);
                Graphics::RasterFont::drawStringCentered(fb, sx + 1, by + 10, title, 0xFF05080E, 2);
                Graphics::RasterFont::drawStringCentered(fb, sx, by + 9, title, 0xFFFFFFFF, 2);
            }

            // Subtitle banner under overhead beam
            std::string subStr = ms.checkpointName + " - " + std::to_string(ms.distanceMeters) + "m";
            int subW = Graphics::RasterFont::getTextWidth(subStr, 1) + 16;
            int subX = sx - subW / 2;
            int subY = by + bannerH + 4;
            fb.fillRect(subX, subY, subW, 14, 0xEE0B1422);
            fb.drawRect(subX, subY, subW, 14, UI::Theme::CARD_BORDER);
            Graphics::RasterFont::drawStringCentered(fb, sx, subY + 3, subStr, UI::Theme::GOLD, 1);

            // Dual Checkered Racing Flags atop towers
            auto drawFlag = [&](int fx, int fy) {
                fb.drawLine(fx, fy + 22, fx, fy, 0xFFCFD8DC);
                fb.fillCircle(fx, fy - 1, 2, UI::Theme::GOLD);
                for (int x = 0; x < 14; ++x) {
                    for (int y = 0; y < 10; ++y) {
                        bool white = ((x / 3 + y / 3) % 2 == 0);
                        fb.setPixelFast(fx + 1 + x, fy + y, white ? 0xFFFFFFFF : 0xFF1A1A1A);
                    }
                }
            };
            drawFlag(p1x - 3, topY - 32);
            drawFlag(p2x + 11, topY - 32);
            continue;
        }

        // 1. Two Wooden Support Stakes Planted in the Ground
        int postW = 5;
        int postH = 55;
        int p1x = sx - 22;
        int p2x = sx + 18;
        int postTopY = sy - postH;

        fb.fillRect(p1x, postTopY, postW, postH, postCol);
        fb.fillRect(p1x + 1, postTopY, 1, postH, postHiCol); // Wood grain highlight
        fb.fillRect(p2x, postTopY, postW, postH, postCol);
        fb.fillRect(p2x + 1, postTopY, 1, postH, postHiCol);

        // 2. Wooden Signboard Plank
        int boardW = 68;
        int boardH = 28;
        int bx = sx - boardW / 2;
        int by = postTopY - 4;

        fb.fillRect(bx, by, boardW, boardH, boardBaseCol);
        fb.fillRect(bx + 2, by + 2, boardW - 4, boardH - 4, boardFaceCol); // Rich oak wood face
        fb.drawRect(bx, by, boardW, boardH, boardBorderCol); // Dark carved wood border

        // Horizontal wood grain lines
        fb.drawLine(bx + 4, by + 8, bx + boardW - 5, by + 8, postHiCol);
        fb.drawLine(bx + 4, by + 19, bx + boardW - 5, by + 19, postHiCol);

        // 4 Corner Iron Nails
        fb.setPixelFast(bx + 3, by + 3, 0xFF212121);
        fb.setPixelFast(bx + boardW - 4, by + 3, 0xFF212121);
        fb.setPixelFast(bx + 3, by + boardH - 4, 0xFF212121);
        fb.setPixelFast(bx + boardW - 4, by + boardH - 4, 0xFF212121);

        // Distance Label (e.g., "100m") with drop shadow
        std::string distStr = std::to_string(ms.distanceMeters) + "m";
        Graphics::RasterFont::drawStringCentered(fb, sx + 1, by + 8, distStr, 0xFF212121, 2);
        Graphics::RasterFont::drawStringCentered(fb, sx, by + 7, distStr, 0xFFFFF9C4, 2);

        // 3. Checkered Pennant / Flag on Top of the Signboard
        int flagPoleX = sx;
        int flagPoleTop = by - 20;
        fb.drawLine(flagPoleX, by, flagPoleX, flagPoleTop, 0xFFB0BEC5);
        fb.fillCircle(flagPoleX, flagPoleTop - 1, 2, UI::Theme::GOLD);

        // Checkered Racing Flag waving from the pole
        for (int fx = 0; fx < 12; ++fx) {
            for (int fy = 0; fy < 8; ++fy) {
                bool isWhite = ((fx / 3 + fy / 2) % 2 == 0);
                fb.setPixelFast(flagPoleX + 1 + fx, flagPoleTop + fy, isWhite ? 0xFFFFFFFF : 0xFF212121);
            }
        }
    }
}

} // namespace Graphics
