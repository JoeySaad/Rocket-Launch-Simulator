#ifndef GRAPHICS_H
#define GRAPHICS_H

#include "raylib.h"
#include "Simulation.h"

class Graphics {
private:
    Camera3D camera{};
    Model terrainModel{};
    Texture2D terrainTexture{};
    Shader lightingShader{};
    Texture2D particleTexture{};
    Font uiFont{};
    bool ownsUiFont = false;

    std::string promptExportName();

    void drawEnvironment();

    void drawRocket(float altitude);

    void drawExhaust(float altitude, double time);

    void loadTerrain();

    void loadLighting();

    void loadParticles();

    void drawSmoke(const std::vector<FlightData> &history,
                   double playbackTime, size_t currentFrame);

    void loadUI();

    void drawTelemetry(const FlightData &data, double altitude,
                       double playbackTime, double totalTime,
                       double initialFuel, bool playing, bool groundCamera);

    void drawGraph(Rectangle bounds, const std::vector<FlightData> &history,
                   size_t currentFrame, const char *title,
                   double FlightData::*property, Color color);

public:
    Graphics();

    void start();

    void run(const Simulation &simulation);

    bool configureRocket(Rocket &rocket);
};

#endif
