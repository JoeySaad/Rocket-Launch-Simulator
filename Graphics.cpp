#include "Graphics.h"
#include <cmath>
#include <algorithm>
#include "rlgl.h"
#include <array>
#include <string>
#include <stdexcept>
#include <charconv>
#include <filesystem>
#include <cctype>

Graphics::Graphics() {
    camera.position = {25.0f, 15.0f, 25.0f};
    camera.target = {0.0f, 6.0f, 0.0f};
    camera.up = {0.0f, 1.0f, 0.0f};
    camera.fovy = 45.0f;
    camera.projection = CAMERA_PERSPECTIVE;
}

void Graphics::loadLighting() {
    const char *vertexShader = R"(
        #version 330

        in vec3 vertexPosition;
        in vec2 vertexTexCoord;
        in vec4 vertexColor;

        uniform mat4 mvp;

        out vec3 fragPosition;
        out vec2 fragTexCoord;
        out vec4 fragColor;

        void main() {
            fragPosition = vertexPosition;
            fragTexCoord = vertexTexCoord;
            fragColor = vertexColor;

            gl_Position = mvp * vec4(vertexPosition, 1.0);
        }
    )";

    const char *fragmentShader = R"(
        #version 330

        in vec3 fragPosition;
        in vec2 fragTexCoord;
        in vec4 fragColor;

        uniform sampler2D texture0;
        uniform vec4 colDiffuse;

        out vec4 finalColor;

        void main() {
            vec3 normal = normalize(cross(
                dFdx(fragPosition),
                dFdy(fragPosition)
            ));

            vec3 sunlight = normalize(vec3(0.6, 1.0, 0.4));

            float diffuse = max(dot(normal, sunlight), 0.0);

            float lighting = 0.50 + diffuse * 0.50;

            vec4 baseColor = texture(texture0, fragTexCoord)
                             * fragColor * colDiffuse;

            finalColor = vec4(
                baseColor.rgb * lighting,
                baseColor.a
            );
        }
    )";

    lightingShader = LoadShaderFromMemory(
        vertexShader, fragmentShader
    );
}

void Graphics::loadTerrain() {
    const int resolution = 257;
    const float terrainSize = 2000.0f;

    Image heightmap = GenImageColor(resolution, resolution, BLACK);
    Image texture = GenImageColor(resolution, resolution, DARKGREEN);

    for (int z = 0; z < resolution; z++) {
        for (int x = 0; x < resolution; x++) {
            float wx = (float) x / (resolution - 1)
                       * terrainSize - terrainSize / 2;

            float wz = (float) z / (resolution - 1)
                       * terrainSize - terrainSize / 2;

            // Rolling terrain
            float height = 35.0f
                           + 10.0f * sin(wx * 0.012f)
                           + 8.0f * cos(wz * 0.009f)
                           + 5.0f * sin((wx + wz) * 0.023f);

            // Generate mountains
            auto mountain = [&](float cx, float cz,
                                float size, float peak) {
                float dx = wx - cx;
                float dz = wz - cz;

                return peak * exp(-(dx * dx + dz * dz)
                                  / (size * size));
            };

            height += mountain(-100, -420, 180, 120);
            height += mountain(200, -480, 220, 160);
            height += mountain(450, 150, 180, 100);
            height += mountain(-300, 350, 150, 80);

            // Lower the western terrain to create a coastline
            float coast = std::clamp(
                (-wx - 250.0f) / 350.0f, 0.0f, 1.0f
            );

            height -= coast * 60.0f;

            // Flatten the area surrounding the launchpad
            float distance = sqrt(wx * wx + wz * wz);

            float blend = std::clamp(
                (distance - 60.0f) / 120.0f, 0.0f, 1.0f
            );

            height = 30.0f + (height - 30.0f) * blend;
            height = std::clamp(height, 0.0f, 255.0f);

            unsigned char h = static_cast<unsigned char>(height);

            ImageDrawPixel(&heightmap, x, z, Color{h, h, h, 255});

            // Terrain colors based on elevation
            Color groundColor;

            if (height < 35) {
                groundColor = {163, 153, 117, 255};
            } else if (height < 100) {
                groundColor = {87, 119, 62, 255};
            } else if (height < 150) {
                groundColor = {110, 119, 79, 255};
            } else {
                groundColor = {142, 137, 123, 255};
            }

            // Add natural color variation
            float shade = 0.9f
                          + 0.1f * sin(wx * 0.13f)
                          * cos(wz * 0.15f);

            groundColor.r = static_cast<unsigned char>(
                groundColor.r * shade
            );
            groundColor.g = static_cast<unsigned char>(
                groundColor.g * shade
            );
            groundColor.b = static_cast<unsigned char>(
                groundColor.b * shade
            );

            ImageDrawPixel(&texture, x, z, groundColor);
        }
    }

    // Convert the heightmap into a 3D mesh
    Mesh mesh = GenMeshHeightmap(
        heightmap, {terrainSize, 255.0f, terrainSize}
    );

    terrainModel = LoadModelFromMesh(mesh);
    terrainTexture = LoadTextureFromImage(texture);

    GenTextureMipmaps(&terrainTexture);
    SetTextureFilter(terrainTexture, TEXTURE_FILTER_TRILINEAR);

    terrainModel.materials[0]
            .maps[MATERIAL_MAP_DIFFUSE].texture = terrainTexture;

    UnloadImage(heightmap);
    UnloadImage(texture);
}

void Graphics::drawEnvironment() {
    // Ocean
    DrawPlane({0, -1.5f, 0}, {100000, 100000},
              Color{30, 75, 115, 255});

    // Mountains and coastal terrain
    DrawModel(terrainModel, {-1000, -30, -1000},
              1.0f, WHITE);

    // Concrete launchpad
    DrawCube({0, 0.25f, 0}, 12, 0.5f, 12, GRAY);

    // Access road
    DrawCube({0, 0.05f, 30}, 5, 0.1f, 48, DARKGRAY);

    // Control building
    DrawCube({18, 2, 12}, 10, 4, 8, LIGHTGRAY);
    DrawCube({18, 4.2f, 12}, 11, 0.4f, 9, GRAY);
}

void Graphics::drawRocket(float altitude) {
    Color body = {225, 230, 235, 255};
    Color accent = {180, 42, 40, 255};
    Color metal = {130, 140, 150, 255};
    Color darkMetal = {45, 50, 58, 255};

    // Engine nozzle
    DrawCylinder({0, altitude + 0.5f, 0},
                 0.45f, 0.78f, 0.85f, 48, darkMetal);

    // Engine connection
    DrawCylinder({0, altitude + 1.35f, 0},
                 0.85f, 0.45f, 0.25f, 48, metal);

    // Lower engine section
    DrawCylinder({0, altitude + 1.6f, 0},
                 1.0f, 0.85f, 1.0f, 48, darkMetal);

    // Lower rocket body
    DrawCylinder({0, altitude + 2.6f, 0},
                 1.0f, 1.0f, 3.0f, 48, body);

    // Red accent band
    DrawCylinder({0, altitude + 5.6f, 0},
                 1.0f, 1.0f, 0.65f, 48, accent);

    // Upper rocket body
    DrawCylinder({0, altitude + 6.25f, 0},
                 1.0f, 1.0f, 3.8f, 48, body);

    // Structural rings
    DrawCylinder({0, altitude + 3.0f, 0},
                 1.025f, 1.025f, 0.12f, 48, metal);

    DrawCylinder({0, altitude + 8.5f, 0},
                 1.025f, 1.025f, 0.12f, 48, darkMetal);

    // Nose cone connection
    DrawCylinder({0, altitude + 10.05f, 0},
                 1.0f, 1.0f, 0.4f, 48, darkMetal);

    // Segmented aerodynamic nose cone
    DrawCylinder({0, altitude + 10.45f, 0},
                 0.88f, 1.0f, 0.7f, 48, accent);

    DrawCylinder({0, altitude + 11.15f, 0},
                 0.65f, 0.88f, 0.7f, 48, accent);

    DrawCylinder({0, altitude + 11.85f, 0},
                 0.32f, 0.65f, 0.7f, 48, accent);

    DrawCylinder({0, altitude + 12.55f, 0},
                 0.0f, 0.32f, 0.6f, 48, accent);

    // External equipment panels
    DrawCube({0.99f, altitude + 7.2f, 0},
             0.1f, 1.1f, 0.35f, darkMetal);

    DrawCube({0, altitude + 7.2f, 0.99f},
             0.35f, 1.1f, 0.1f, darkMetal);

    // Four aerodynamic fins
    for (int i = 0; i < 4; i++) {
        float angle = i * PI / 2.0f;

        float x = cos(angle);
        float z = sin(angle);

        Vector3 upper = {
            x * 0.95f, altitude + 3.8f, z * 0.95f
        };

        Vector3 lower = {
            x * 0.95f, altitude + 1.6f, z * 0.95f
        };

        Vector3 outer = {
            x * 1.85f, altitude + 1.6f, z * 1.85f
        };

        DrawTriangle3D(upper, lower, outer, accent);
        DrawTriangle3D(outer, lower, upper, accent);
    }
}

void Graphics::loadParticles() {
    const int size = 96;

    Image image = GenImageColor(size, size, BLANK);

    for (int y = 0; y < size; y++) {
        for (int x = 0; x < size; x++) {
            float dx = (x - size / 2.0f) / (size / 2.0f);
            float dy = (y - size / 2.0f) / (size / 2.0f);

            float distance = sqrt(dx * dx + dy * dy);

            float alpha = pow(
                std::max(0.0f, 1.0f - distance), 1.7f
            );

            ImageDrawPixel(&image, x, y, Color{
                               255, 255, 255,
                               static_cast<unsigned char>(alpha * 255)
                           });
        }
    }

    particleTexture = LoadTextureFromImage(image);
    SetTextureFilter(particleTexture, TEXTURE_FILTER_BILINEAR);

    UnloadImage(image);
}

void Graphics::drawExhaust(float altitude, double time) {
    float flicker = static_cast<float>(sin(time * 35.0));

    float length = std::min(altitude, 6.0f + flicker);

    if (length <= 0.01f) {
        return;
    }

    for (int i = 18; i >= 0; i--) {
        float fraction = i / 18.0f;

        Vector3 position = {
            0,
            altitude + 0.5f - fraction * length,
            0
        };

        float size = 1.6f * (1.0f - fraction) + 0.3f;

        DrawBillboard(
            camera, particleTexture, position, size * 1.5f,
            Fade(ORANGE, 0.85f)
        );

        DrawBillboard(
            camera, particleTexture, position, size,
            Fade(YELLOW, 0.95f)
        );

        if (fraction < 0.5f) {
            DrawBillboard(
                camera, particleTexture, position, size * 0.6f,
                WHITE
            );
        }
    }
}

void Graphics::drawSmoke(
    const std::vector<FlightData> &history,
    double playbackTime,
    size_t currentFrame
) {
    struct Puff {
        Vector3 position;
        float size;
        Color color;
        float distanceSquared;
    };

    std::vector<Puff> particles;

    for (size_t i = currentFrame + 1; i > 0;) {
        --i;

        if (playbackTime - history[i].time > 6.1) {
            break;
        }

        if (history[i].remainingFuel <= 0.000001 ||
            i + 1 >= history.size()) {
            continue;
        }

        // Generate three particles between each physics step
        for (int k = 0; k < 3; k++) {
            double fraction = k / 3.0;

            double emissionTime = history[i].time +
                                  (history[i + 1].time - history[i].time)
                                  * fraction;

            float age = static_cast<float>(
                playbackTime - emissionTime
            );

            if (age < 0.0f || age > 6.0f) {
                continue;
            }

            double emissionAltitude = history[i].altitude +
                                      (history[i + 1].altitude - history[i].altitude)
                                      * fraction;

            float spread = 0.5f + age * 1.1f;
            float phase = static_cast<float>(emissionTime * 37.0 + k * 2.2);

            Vector3 position = {
                sin(phase) * spread,
                std::max(0.9f,
                         static_cast<float>(emissionAltitude * 0.35)
                         + 0.5f - age * 2.0f),
                cos(phase) * spread
            };

            float size = 1.6f + age * 2.8f;
            float opacity = (1.0f - age / 6.0f) * 0.85f;

            float dx = position.x - camera.position.x;
            float dy = position.y - camera.position.y;
            float dz = position.z - camera.position.z;

            particles.push_back({
                position,
                size,
                Fade(Color{210, 213, 217, 255}, opacity),
                dx * dx + dy * dy + dz * dz
            });
        }
    }

    // Render transparent particles from farthest to nearest
    std::sort(particles.begin(), particles.end(),
              [](const Puff &a, const Puff &b) {
                  return a.distanceSquared > b.distanceSquared;
              }
    );

    for (const Puff &particle: particles) {
        DrawBillboard(
            camera,
            particleTexture,
            particle.position,
            particle.size,
            particle.color
        );
    }
}

void Graphics::loadUI() {
    uiFont = GetFontDefault();

    if (FileExists("C:/Windows/Fonts/segoeui.ttf")) {
        Font loaded = LoadFontEx(
            "C:/Windows/Fonts/segoeui.ttf",
            36, nullptr, 0
        );

        if (loaded.texture.id != 0 &&
            loaded.texture.id != GetFontDefault().texture.id) {
            uiFont = loaded;
            ownsUiFont = true;

            SetTextureFilter(
                uiFont.texture, TEXTURE_FILTER_BILINEAR
            );
        }
    }
}

void Graphics::drawTelemetry(
    const FlightData &data,
    double altitude,
    double playbackTime,
    double totalTime,
    double initialFuel,
    bool playing,
    bool groundCamera
) {
    Color panel = {12, 22, 34, 235};
    Color muted = {156, 177, 195, 255};
    Color accent = {100, 210, 235, 255};
    Color border = {60, 85, 105, 255};
    Color green = {90, 215, 150, 255};
    Color amber = {245, 180, 75, 255};

    auto text = [&](const char *value, float x, float y,
                    float size, Color color) {
        DrawTextEx(uiFont, value, {x, y}, size, 0.5f, color);
    };

    // Determine flight phase
    const char *phase;
    Color phaseColor = green;

    if (playbackTime >= totalTime) {
        phase = "FLIGHT COMPLETE";
        phaseColor = amber;
    } else if (playbackTime == 0) {
        phase = "READY FOR LAUNCH";
    } else if (data.remainingFuel > 0.000001) {
        phase = "POWERED ASCENT";
    } else if (data.velocity >= 0) {
        phase = "COASTING";
        phaseColor = accent;
    } else {
        phase = "DESCENT";
        phaseColor = amber;
    }

    // Main header
    DrawRectangle(0, 0, 1280, 50, panel);

    text("ROCKET LAUNCH SIMULATOR",
         20, 12, 22, WHITE);

    text(TextFormat("T+ %.2f s", playbackTime),
         550, 12, 22, accent);

    text(phase, 780, 15, 18, phaseColor);

    text(TextFormat("%d FPS", GetFPS()),
         1190, 15, 16, muted);

    // Telemetry panel
    DrawRectangleRounded(
        {18, 70, 300, 400}, 0.04f, 8, panel
    );

    text("FLIGHT TELEMETRY", 34, 84, 19, WHITE);

    DrawLine(34, 114, 302, 114, border);

    // Altitude
    text("ALTITUDE", 34, 126, 14, muted);

    text(TextFormat("%.2f m", altitude),
         34, 145, 32, accent);

    // Velocity
    text("VERTICAL VELOCITY", 34, 192, 14, muted);

    text(TextFormat("%.2f m/s", data.velocity),
         34, 211, 27, WHITE);

    // Acceleration
    text("ACCELERATION", 34, 253, 14, muted);

    text(TextFormat("%.2f m/s^2", data.acceleration),
         34, 272, 25, WHITE);

    DrawLine(34, 311, 302, 311, border);

    // Rocket mass
    text("CURRENT MASS", 34, 325, 14, muted);

    text(TextFormat("%.2f kg", data.currentMass),
         196, 322, 20, WHITE);

    // Fuel indicator
    float fuelPercent = 0.0f;

    if (initialFuel > 0.0) {
        fuelPercent = std::clamp(
            static_cast<float>(
                data.remainingFuel / initialFuel
            ),
            0.0f, 1.0f
        );
    }

    text("FUEL REMAINING", 34, 367, 14, muted);

    text(TextFormat("%.2f kg", data.remainingFuel),
         34, 388, 24, WHITE);

    text(TextFormat("%.0f%%", fuelPercent * 100),
         252, 393, 16, muted);

    DrawRectangle(34, 425, 268, 9, border);

    DrawRectangle(
        34, 425,
        static_cast<int>(268 * fuelPercent), 9,
        fuelPercent > 0.25f ? green : amber
    );

    // Camera and playback status
    DrawRectangleRounded(
        {990, 70, 272, 72}, 0.08f, 8, panel
    );

    text(groundCamera ? "GROUND CAMERA" : "CHASE CAMERA",
         1006, 83, 18, WHITE);

    text(playing ? "PLAYBACK RUNNING" : "PLAYBACK PAUSED",
         1006, 110, 14, playing ? green : amber);

    // Bottom control panel
    DrawRectangle(0, 644, 1280, 76, panel);

    float progress = totalTime > 0.0
                         ? std::clamp(
                             static_cast<float>(playbackTime / totalTime),
                             0.0f, 1.0f
                         )
                         : 0.0f;

    DrawRectangle(20, 657, 1240, 5, border);

    DrawRectangle(
        20, 657,
        static_cast<int>(1240 * progress), 5, accent
    );

    DrawCircle(
        20 + static_cast<int>(1240 * progress),
        659, 5, accent
    );

    text("SPACE  Launch / Pause", 20, 683, 16, WHITE);
    text("R  Reset", 245, 683, 16, WHITE);
    text("C  Camera", 360, 683, 16, WHITE);
    text("V  Reset View", 495, 683, 16, WHITE);
    text("RMB  Orbit", 660, 683, 16, WHITE);
    text("Scroll  Zoom", 800, 683, 16, WHITE);
    text("UP/DOWN  Speed", 950, 683, 16, WHITE);
    text("ESC  Exit", 1160, 683, 16, WHITE);
}

void Graphics::drawGraph(
    Rectangle bounds,
    const std::vector<FlightData> &history,
    size_t currentFrame,
    const char *title,
    double FlightData::*property,
    Color color
) {
    if (history.empty()) {
        return;
    }

    Color panel = {12, 22, 34, 235};
    Color grid = {60, 85, 105, 255};
    Color muted = {156, 177, 195, 255};

    DrawRectangleRounded(bounds, 0.05f, 8, panel);

    DrawTextEx(
        uiFont, title,
        {bounds.x + 14, bounds.y + 10},
        16, 0.5f, WHITE
    );

    // Determine the range of recorded values
    double minimum = 0.0;
    double maximum = 0.0;

    for (const FlightData &data: history) {
        minimum = std::min(minimum, data.*property);
        maximum = std::max(maximum, data.*property);
    }

    // Prevent division by zero
    if (maximum - minimum < 0.000001) {
        maximum = minimum + 1.0;
    }

    double totalTime = std::max(history.back().time, 0.001);

    Rectangle plot = {
        bounds.x + 58,
        bounds.y + 36,
        bounds.width - 72,
        bounds.height - 60
    };

    // Draw grid lines and vertical axis labels
    for (int i = 0; i <= 2; i++) {
        float fraction = i / 2.0f;

        float y = plot.y + fraction * plot.height;

        double value = maximum -
                       fraction * (maximum - minimum);

        DrawLineEx(
            {plot.x, y},
            {plot.x + plot.width, y},
            1.0f, grid
        );

        const char *label = TextFormat("%.1f", value);

        float width = MeasureTextEx(
            uiFont, label, 12, 0.5f
        ).x;

        DrawTextEx(
            uiFont, label,
            {plot.x - width - 6, y - 6},
            12, 0.5f, muted
        );
    }

    // Vertical axis
    DrawLineEx(
        {plot.x, plot.y},
        {plot.x, plot.y + plot.height},
        1.0f, grid
    );

    // Horizontal time labels
    DrawTextEx(
        uiFont, "0 s",
        {plot.x, plot.y + plot.height + 5},
        12, 0.5f, muted
    );

    const char *endLabel = TextFormat("%.1f s", totalTime);

    float labelWidth = MeasureTextEx(
        uiFont, endLabel, 12, 0.5f
    ).x;

    DrawTextEx(
        uiFont, endLabel,
        {
            plot.x + plot.width - labelWidth,
            plot.y + plot.height + 5
        },
        12, 0.5f, muted
    );

    // Convert flight data into graph coordinates
    auto getPoint = [&](size_t index) -> Vector2 {
        double value = history[index].*property;

        float x = plot.x +
                  static_cast<float>(
                      history[index].time / totalTime
                  ) * plot.width;

        float y = plot.y + plot.height -
                  static_cast<float>(
                      (value - minimum) / (maximum - minimum)
                  ) * plot.height;

        return {x, y};
    };

    // Reduce the number of lines for very long flights
    size_t stride = std::max<size_t>(
        1, (currentFrame + 299) / 300
    );

    size_t previous = 0;

    // Only draw data that has already occurred in playback
    for (size_t i = stride; i <= currentFrame; i += stride) {
        DrawLineEx(
            getPoint(previous), getPoint(i), 2.0f, color
        );

        previous = i;
    }

    if (previous != currentFrame) {
        DrawLineEx(
            getPoint(previous),
            getPoint(currentFrame),
            2.0f, color
        );
    }

    DrawCircleV(getPoint(currentFrame), 3.0f, color);
}

bool Graphics::configureRocket(Rocket &rocket) {
    std::array<std::string, 7> labels = {
        "Rocket Name",
        "Dry Mass (kg)",
        "Fuel Mass (kg)",
        "Thrust (N)",
        "Fuel Consumption (kg/s)",
        "Drag Coefficient",
        "Cross-Sectional Area (m^2)"
    };

    // Default rocket specifications
    std::array<std::string, 7> values = {
        "Explorer I", "50", "25", "1500",
        "2", "0.5", "0.1"
    };

    // Format numbers without unnecessary trailing zeroes
    auto formatNumber = [](double value) {
        char buffer[64];

        auto result = std::to_chars(
            buffer, buffer + sizeof(buffer), value
        );

        return std::string(buffer, result.ptr);
    };

    // Preserve previously configured specifications
    if (rocket.getDryMass() > 0) {
        values = {
            rocket.getRocketName(),
            formatNumber(rocket.getDryMass()),
            formatNumber(rocket.getFuelMass()),
            formatNumber(rocket.getThrust()),
            formatNumber(rocket.getFuelConsumptionRate()),
            formatNumber(rocket.getDragCoefficient()),
            formatNumber(rocket.getCrossSectionalArea())
        };
    }

    std::array<Rectangle, 7> fields;

    for (int i = 0; i < 7; i++) {
        fields[i] = {
            530, 145.0f + i * 56.0f, 495, 42
        };
    }

    Rectangle confirmButton = {775, 580, 250, 42};
    Rectangle cancelButton = {250, 580, 150, 42};

    int activeField = 0;
    bool selectAll = true;
    bool accepted = false;

    std::string error;

    Color background = {10, 18, 29, 255};
    Color panel = {20, 32, 46, 255};
    Color inputColor = {30, 47, 63, 255};
    Color border = {65, 88, 108, 255};
    Color accent = {100, 210, 235, 255};
    Color muted = {156, 177, 195, 255};

    auto text = [&](const std::string &value,
                    float x, float y,
                    float size, Color color) {
        DrawTextEx(
            uiFont, value.c_str(),
            {x, y}, size, 0.5f, color
        );
    };

    while (!WindowShouldClose() && !IsKeyPressed(KEY_ESCAPE)) {
        Vector2 mouse = GetMousePosition();

        // Select an input field with the mouse
        if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
            for (int i = 0; i < 7; i++) {
                if (CheckCollisionPointRec(mouse, fields[i])) {
                    activeField = i;
                    selectAll = true;
                }
            }
        }

        // Navigate fields using Tab
        if (IsKeyPressed(KEY_TAB)) {
            activeField = (activeField + 1) % 7;
            selectAll = true;
        }

        // Select all text with Ctrl + A
        if ((IsKeyDown(KEY_LEFT_CONTROL) ||
             IsKeyDown(KEY_RIGHT_CONTROL)) &&
            IsKeyPressed(KEY_A)) {
            selectAll = true;
        }

        // Handle keyboard input
        int character = GetCharPressed();

        while (character > 0) {
            if (character >= 32 && character <= 126) {
                char c = static_cast<char>(character);

                bool allowed = activeField == 0 ||
                               std::string("0123456789.+-eE")
                               .find(c) != std::string::npos;

                if (allowed) {
                    error.clear();

                    if (selectAll) {
                        values[activeField].clear();
                        selectAll = false;
                    }

                    if (values[activeField].length() < 32) {
                        values[activeField] += c;
                    }
                }
            }

            character = GetCharPressed();
        }

        // Delete text
        if (IsKeyPressed(KEY_BACKSPACE)) {
            error.clear();

            if (selectAll) {
                values[activeField].clear();
                selectAll = false;
            } else if (!values[activeField].empty()) {
                values[activeField].pop_back();
            }
        }

        bool clicked = IsMouseButtonPressed(MOUSE_BUTTON_LEFT);

        if (clicked &&
            CheckCollisionPointRec(mouse, cancelButton)) {
            break;
        }

        // Validate configuration
        if (IsKeyPressed(KEY_ENTER) ||
            (clicked && CheckCollisionPointRec(mouse, confirmButton))) {
            error.clear();

            auto setError = [&](int field, const std::string &message) {
                error = message;
                activeField = field;
                selectAll = true;
            };

            std::array<double, 6> numbers{};

            if (values[0].find_first_not_of(' ') == std::string::npos) {
                setError(0, "Rocket name cannot be empty.");
            }

            // Individually validate each numerical field
            for (int i = 0; i < 6 && error.empty(); i++) {
                try {
                    size_t processed = 0;

                    numbers[i] = std::stod(values[i + 1], &processed);

                    if (processed != values[i + 1].size() ||
                        !std::isfinite(numbers[i])) {
                        setError(i + 1, labels[i + 1] +
                                        " must contain a valid number.");
                    } else if (i == 4 && numbers[i] < 0) {
                        setError(i + 1,
                                 "Drag coefficient cannot be negative.");
                    } else if (i != 4 && numbers[i] <= 0) {
                        setError(i + 1, labels[i + 1] +
                                        " must be greater than zero.");
                    }
                } catch (const std::exception &) {
                    setError(i + 1, labels[i + 1] +
                                    " must contain a valid number.");
                }
            }

            if (error.empty()) {
                double dry = numbers[0];
                double fuel = numbers[1];
                double thrust = numbers[2];
                double consumption = numbers[3];
                double drag = numbers[4];
                double area = numbers[5];

                double weight = (dry + fuel) * 9.81;

                if (!std::isfinite(weight)) {
                    setError(1, "Combined rocket mass is too large.");
                } else if (thrust <= weight) {
                    setError(3, TextFormat(
                                 "Thrust must exceed %.2f N to lift off.",
                                 weight
                             ));
                } else {
                    rocket = Rocket(
                        values[0], dry, fuel, thrust,
                        consumption, drag, area
                    );

                    accepted = true;
                    break;
                }
            }
        }

        BeginDrawing();

        ClearBackground(background);

        text("ROCKET CONFIGURATION",
             220, 30, 32, WHITE);

        DrawRectangleRounded(
            {220, 85, 840, 560},
            0.03f, 8, panel
        );

        text("FLIGHT SPECIFICATIONS",
             250, 105, 20, accent);

        // Draw input fields
        for (int i = 0; i < 7; i++) {
            text(labels[i], 250, fields[i].y + 9,
                 20, muted);

            DrawRectangleRec(fields[i], inputColor);

            DrawRectangleLinesEx(
                fields[i], i == activeField ? 2 : 1,
                i == activeField ? accent : border
            );

            if (i == activeField && selectAll) {
                DrawRectangle(
                    static_cast<int>(fields[i].x + 8),
                    static_cast<int>(fields[i].y + 7),
                    static_cast<int>(fields[i].width - 16),
                    28, Fade(accent, 0.25f)
                );
            }

            BeginScissorMode(
                static_cast<int>(fields[i].x + 10),
                static_cast<int>(fields[i].y),
                static_cast<int>(fields[i].width - 20),
                static_cast<int>(fields[i].height)
            );

            text(values[i],
                 fields[i].x + 12,
                 fields[i].y + 9, 20, WHITE);

            EndScissorMode();
        }

        text(error, 250, 544, 16, Color{245, 110, 110, 255});

        // Cancel button
        DrawRectangleRounded(
            cancelButton, 0.15f, 8, border
        );

        text("Cancel", 291, 589, 20, WHITE);

        // Confirm button
        DrawRectangleRounded(
            confirmButton, 0.15f, 8,
            CheckCollisionPointRec(mouse, confirmButton)
                ? Color{55, 160, 185, 255}
                : Color{35, 125, 150, 255}
        );

        text("Confirm Configuration",
             794, 589, 20, WHITE);

        text("TAB: Next field    CTRL+A: Select all    ENTER: Confirm",
             250, 665, 16, muted);

        EndDrawing();
    }

    return accepted;
}

std::string Graphics::promptExportName() {
    std::string fileName = "flight_data";
    std::string error;

    bool selectAll = true;

    Rectangle input = {340, 300, 600, 48};
    Rectangle saveButton = {740, 385, 200, 45};
    Rectangle cancelButton = {340, 385, 150, 45};

    auto text = [&](const std::string &value,
                    float x, float y,
                    float size, Color color) {
        DrawTextEx(uiFont, value.c_str(),
                   {x, y}, size, 0.5f, color);
    };

    while (!WindowShouldClose() && !IsKeyPressed(KEY_ESCAPE)) {
        Vector2 mouse = GetMousePosition();
        bool clicked = IsMouseButtonPressed(MOUSE_BUTTON_LEFT);

        if (clicked && CheckCollisionPointRec(mouse, input)) {
            selectAll = true;
        }

        if ((IsKeyDown(KEY_LEFT_CONTROL) ||
             IsKeyDown(KEY_RIGHT_CONTROL)) &&
            IsKeyPressed(KEY_A)) {
            selectAll = true;
        }

        int character = GetCharPressed();

        while (character > 0) {
            if (character >= 32 && character <= 126) {
                char c = static_cast<char>(character);

                if (std::isalnum(static_cast<unsigned char>(c)) ||
                    c == ' ' || c == '_' || c == '-') {
                    if (selectAll) {
                        fileName.clear();
                        selectAll = false;
                    }

                    if (fileName.size() < 36) {
                        fileName += c;
                    }

                    error.clear();
                }
            }

            character = GetCharPressed();
        }

        if (IsKeyPressed(KEY_BACKSPACE)) {
            error.clear();

            if (selectAll) {
                fileName.clear();
                selectAll = false;
            } else if (!fileName.empty()) {
                fileName.pop_back();
            }
        }

        if (clicked &&
            CheckCollisionPointRec(mouse, cancelButton)) {
            return "";
        }

        if (IsKeyPressed(KEY_ENTER) ||
            (clicked && CheckCollisionPointRec(
                 mouse, saveButton))) {
            size_t first = fileName.find_first_not_of(' ');

            if (first == std::string::npos) {
                error = "Please enter a filename.";
            } else {
                std::string name = fileName.substr(
                    first,
                    fileName.find_last_not_of(' ') - first + 1
                );

                std::string upper = name;

                for (char &c: upper) {
                    c = static_cast<char>(
                        std::toupper(static_cast<unsigned char>(c))
                    );
                }

                bool reserved =
                        upper == "CON" || upper == "PRN" ||
                        upper == "AUX" || upper == "NUL" ||
                        (upper.size() == 4 &&
                         (upper.substr(0, 3) == "COM" ||
                          upper.substr(0, 3) == "LPT") &&
                         upper[3] >= '1' && upper[3] <= '9');

                if (reserved) {
                    error = "Choose a different filename.";
                } else {
                    return name;
                }
            }
        }

        BeginDrawing();

        ClearBackground(Color{10, 18, 29, 255});

        DrawRectangleRounded(
            {290, 180, 700, 300},
            0.05f, 8, Color{20, 32, 46, 255}
        );

        text("EXPORT FLIGHT DATA", 340, 210, 30, WHITE);

        text("Destination: Rocket Launch Simulator / CSV Exports",
             340, 255, 18, Color{100, 210, 235, 255});

        DrawRectangleRec(input, Color{30, 47, 63, 255});

        DrawRectangleLinesEx(
            input, 2, Color{100, 210, 235, 255}
        );

        if (selectAll) {
            DrawRectangle(
                350, 307, 580, 34,
                Color{50, 80, 100, 255}
            );
        }

        text(fileName, 355, 309, 25, WHITE);
        text(".csv", 900, 315, 18, LIGHTGRAY);

        text(error, 340, 355, 16, RED);

        DrawRectangleRounded(
            cancelButton, 0.1f, 8,
            Color{60, 85, 105, 255}
        );

        DrawRectangleRounded(
            saveButton, 0.1f, 8,
            Color{35, 125, 150, 255}
        );

        text("Cancel", 380, 396, 20, WHITE);
        text("Save CSV", 793, 396, 20, WHITE);

        EndDrawing();
    }

    return "";
}

void Graphics::start() {
    SetConfigFlags(FLAG_MSAA_4X_HINT);
    InitWindow(1280, 720, "Rocket Launch Simulator");
    SetTargetFPS(60);
    SetExitKey(KEY_NULL);

    rlSetClipPlanes(1.0, 50000.0);

    loadUI();

    Rocket rocket("Explorer I", 50, 25, 1500, 2, 0.5, 0.1);
    Simulation simulation;

    bool hasFlight = false;
    std::string status = "Ready for launch.";

    Color background = {10, 18, 29, 255};
    Color panel = {20, 32, 46, 255};
    Color accent = {100, 210, 235, 255};
    Color muted = {156, 177, 195, 255};

    auto text = [&](const std::string &value,
                    float x, float y,
                    float size, Color color) {
        DrawTextEx(uiFont, value.c_str(),
                   {x, y}, size, 0.5f, color);
    };

    while (!WindowShouldClose()) {
        int action = 0;

        Vector2 mouse = GetMousePosition();
        bool clicked = IsMouseButtonPressed(MOUSE_BUTTON_LEFT);

        BeginDrawing();

        ClearBackground(background);

        text("ROCKET LAUNCH SIMULATOR",
             48, 35, 34, WHITE);

        text("Vertical Flight Simulation", 50, 82, 18, accent);

        DrawRectangleRounded(
            {48, 120, 530, 548}, 0.03f, 8, panel
        );

        DrawRectangleRounded(
            {600, 120, 632, 548}, 0.03f, 8, panel
        );

        text("CURRENT ROCKET", 75, 145, 16, muted);
        text(rocket.getRocketName(), 75, 175, 30, WHITE);

        const char *buttons[] = {
            "Configure Rocket",
            "Launch Rocket",
            "Replay Last Flight",
            "Export Flight Data",
            "Exit"
        };

        for (int i = 0; i < 5; i++) {
            Rectangle button = {
                75, 235.0f + i * 70.0f, 476, 52
            };

            bool enabled = (i != 2 && i != 3) || hasFlight;

            bool hovered =
                    CheckCollisionPointRec(mouse, button);

            Color buttonColor =
                    !enabled ? Color{35, 45, 55, 255} : hovered ? Color{45, 130, 155, 255} : Color{32, 65, 85, 255};

            DrawRectangleRounded(
                button, 0.1f, 8, buttonColor
            );

            text(buttons[i], button.x + 18,
                 button.y + 13, 22,
                 enabled ? WHITE : GRAY);

            if (enabled && hovered && clicked) {
                action = i + 1;
            }
        }

        text(status, 75, 625, 16, accent);

        // Rocket specifications
        text("ROCKET SPECIFICATIONS",
             625, 145, 22, WHITE);

        auto row = [&](const char *label,
                       const char *value, float y) {
            text(label, 625, y, 18, muted);
            text(value, 1000, y, 18, WHITE);
        };

        row("Dry Mass",
            TextFormat("%.6g kg", rocket.getDryMass()), 185);

        row("Fuel Mass",
            TextFormat("%.6g kg", rocket.getFuelMass()), 217);

        row("Thrust",
            TextFormat("%.6g N", rocket.getThrust()), 249);

        row("Fuel Consumption",
            TextFormat("%.6g kg/s",
                       rocket.getFuelConsumptionRate()), 281);

        row("Drag Coefficient",
            TextFormat("%.6g", rocket.getDragCoefficient()), 313);

        row("Cross-Sectional Area",
            TextFormat("%.6g m^2",
                       rocket.getCrossSectionalArea()), 345);

        DrawLine(625, 380, 1205, 380, muted);

        text("LAST FLIGHT RESULTS",
             625, 400, 22, WHITE);

        if (hasFlight) {
            const auto &history = simulation.getFlightHistory();

            double maxAltitude = 0;
            double maxSpeed = 0;
            double maxAcceleration = 0;

            for (const FlightData &data: history) {
                maxAltitude = std::max(
                    maxAltitude, data.altitude
                );

                maxSpeed = std::max(
                    maxSpeed, std::abs(data.velocity)
                );

                maxAcceleration = std::max(
                    maxAcceleration, std::abs(data.acceleration)
                );
            }

            row("Maximum Altitude",
                TextFormat("%.2f m", maxAltitude), 440);

            row("Maximum Speed",
                TextFormat("%.2f m/s", maxSpeed), 472);

            row("Maximum Acceleration",
                TextFormat("%.2f m/s^2", maxAcceleration), 504);

            row("Total Flight Time",
                TextFormat("%.2f s", history.back().time), 536);

            row("Fuel Consumed",
                TextFormat("%.2f kg",
                           history.front().remainingFuel -
                           history.back().remainingFuel), 568);

            row("Ground Impact Speed",
                TextFormat("%.2f m/s",
                           std::abs(history.back().velocity)), 600);
        } else {
            text("No completed flight available.",
                 625, 445, 18, muted);
        }

        EndDrawing();

        // Perform the selected action
        if (action == 1) {
            if (configureRocket(rocket)) {
                hasFlight = false;
                status = "Configuration updated.";
            }
        } else if (action == 2) {
            simulation.launch(rocket);

            hasFlight = simulation.isSimulationComplete();

            if (hasFlight) {
                run(simulation);
                status = "Flight data ready.";
            } else {
                status = "Simulation failed. Check specifications.";
            }
        } else if (action == 3 && hasFlight) {
            run(simulation);
        } else if (action == 4 && hasFlight) {
            std::string fileName = promptExportName();

            if (!fileName.empty()) {
                std::filesystem::path folder =
                        std::filesystem::path(ROCKET_PROJECT_DIR)
                        / "CSV Exports";

                std::error_code ec;

                std::filesystem::create_directories(folder, ec);

                if (ec) {
                    status = "Could not create export folder.";
                } else {
                    std::string originalName = fileName;
                    int suffix = 1;

                    while (std::filesystem::exists(
                        folder / (fileName + ".csv"), ec)) {
                        fileName = originalName + "_" +
                                   std::to_string(suffix++);
                    }

                    if (!ec &&
                        simulation.exportFlightData(folder / fileName)) {
                        status = "Exported: " + fileName + ".csv";
                    } else {
                        status = "CSV export failed.";
                    }
                }
            }
        } else if (action == 5) {
            break;
        }
    }

    if (ownsUiFont) {
        UnloadFont(uiFont);
        ownsUiFont = false;
    }

    CloseWindow();
}

void Graphics::run(const Simulation &simulation) {
    const auto &history = simulation.getFlightHistory();

    if (history.empty()) {
        return;
    }

    loadLighting();
    loadTerrain();
    loadParticles();

    terrainModel.materials[0].shader = lightingShader;

    double playbackTime = 0.0;
    size_t currentFrame = 0;
    bool playing = false;

    const double playbackSpeeds[] = {
        0.25, 0.5, 1.0, 2.0, 5.0, 10.0
    };

    int speedIndex = 2;
    bool scrubbing = false;

    float cameraYaw = PI / 4.0f;
    float cameraPitch = 0.25f;
    float cameraDistance = 36.0f;

    bool groundCamera = false;

    while (!WindowShouldClose() && !IsKeyPressed(KEY_ESCAPE)) {
        // Launch or pause the simulation
        if (IsKeyPressed(KEY_SPACE)) {
            if (playbackTime >= history.back().time) {
                playbackTime = 0.0;
                currentFrame = 0;
                playing = true;
            } else {
                playing = !playing;
            }
        }

        // Reset the simulation playback
        if (IsKeyPressed(KEY_R)) {
            playbackTime = 0.0;
            currentFrame = 0;
            playing = false;
        }

        // Increase or decrease playback speed
        if (IsKeyPressed(KEY_UP) && speedIndex < 5) {
            speedIndex++;
        }

        if (IsKeyPressed(KEY_DOWN) && speedIndex > 0) {
            speedIndex--;
        }

        // Detect interaction with the flight timeline
        Rectangle timeline = {20, 648, 1240, 22};

        if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) &&
            CheckCollisionPointRec(GetMousePosition(), timeline)) {
            scrubbing = true;
            playing = false;
        }

        if (scrubbing) {
            if (IsMouseButtonDown(MOUSE_BUTTON_LEFT) ||
                IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
                float fraction = std::clamp(
                    (GetMouseX() - 20.0f) / 1240.0f,
                    0.0f, 1.0f
                );

                playbackTime = fraction * history.back().time;

                if (history[currentFrame].time > playbackTime) {
                    currentFrame = 0;
                }
            } else {
                scrubbing = false;
            }
        }

        // Advance playback using real elapsed time
        if (playing) {
            playbackTime += GetFrameTime() * playbackSpeeds[speedIndex];

            if (playbackTime >= history.back().time) {
                playbackTime = history.back().time;
                playing = false;
            }
        }

        // Find the current recorded flight state
        while (currentFrame + 1 < history.size() &&
               history[currentFrame + 1].time <= playbackTime) {
            currentFrame++;
        }

        const FlightData &data = history[currentFrame];

        double altitude = data.altitude;

        // Smooth movement between recorded flight states
        if (currentFrame + 1 < history.size()) {
            const FlightData &next = history[currentFrame + 1];

            double fraction = (playbackTime - data.time) /
                              (next.time - data.time);

            altitude += (next.altitude - data.altitude) * fraction;
        }

        // Convert physical altitude to visual units
        float visualAltitude = static_cast<float>(altitude * 0.35);

        // Switch camera mode
        if (IsKeyPressed(KEY_C)) {
            groundCamera = !groundCamera;
        }

        // Reset camera
        if (IsKeyPressed(KEY_V)) {
            cameraYaw = PI / 4.0f;
            cameraPitch = 0.25f;
            cameraDistance = 36.0f;
        }

        // Rotate camera using the mouse
        if (IsMouseButtonDown(MOUSE_BUTTON_RIGHT)) {
            Vector2 mouseDelta = GetMouseDelta();

            cameraYaw -= mouseDelta.x * 0.005f;
            cameraPitch += mouseDelta.y * 0.005f;

            cameraPitch = std::clamp(
                cameraPitch, 0.06f, 1.2f
            );
        }

        // Mouse wheel zoom
        cameraDistance *= exp(-GetMouseWheelMove() * 0.15f);

        cameraDistance = std::clamp(
            cameraDistance, 18.0f, 300.0f
        );

        // Track the center of the rocket
        camera.target = {0, visualAltitude + 6.5f, 0};

        if (groundCamera) {
            // Fixed camera near the launchpad
            camera.position = {55.0f, 12.0f, 55.0f};
        } else {
            // Orbit camera follows the rocket
            camera.position.x =
                    cameraDistance * cos(cameraPitch) * sin(cameraYaw);

            camera.position.y =
                    visualAltitude + 6.5f
                    + cameraDistance * sin(cameraPitch);

            camera.position.z =
                    cameraDistance * cos(cameraPitch) * cos(cameraYaw);
        }

        BeginDrawing();

        ClearBackground(BLACK);

        DrawRectangleGradientV(
            0, 0, 1280, 720,
            Color{42, 102, 165, 255},
            Color{185, 215, 235, 255}
        );

        BeginMode3D(camera);

        drawEnvironment();

        BeginShaderMode(lightingShader);
        drawRocket(visualAltitude);
        EndShaderMode();

        rlDrawRenderBatchActive();
        rlDisableDepthMask();

        drawSmoke(history, playbackTime, currentFrame);

        if (playbackTime > 0.0 &&
            playbackTime < history.back().time &&
            data.remainingFuel > 0.000001) {
            drawExhaust(visualAltitude, playbackTime);
        }

        rlDrawRenderBatchActive();
        rlEnableDepthMask();

        EndMode3D();

        drawTelemetry(data, altitude, playbackTime, history.back().time,
                      history.front().remainingFuel, playing, groundCamera);

        DrawTextEx(uiFont, TextFormat("%.2gx SPEED",
                                      playbackSpeeds[speedIndex]), {1040, 15}, 16, 0.5f, WHITE);

        drawGraph({990, 154, 272, 150}, history, currentFrame,
                  "ALTITUDE (m)", &FlightData::altitude, Color{100, 210, 235, 255});

        drawGraph({990, 314, 272, 150}, history, currentFrame,
                  "VELOCITY (m/s)", &FlightData::velocity, Color{90, 215, 150, 255});

        drawGraph({990, 474, 272, 150}, history, currentFrame,
                  "ACCELERATION (m/s^2)", &FlightData::acceleration, Color{245, 180, 75, 255});

        EndDrawing();
    }

    UnloadTexture(particleTexture);
    UnloadTexture(terrainTexture);
    UnloadModel(terrainModel);
    UnloadShader(lightingShader);
}
