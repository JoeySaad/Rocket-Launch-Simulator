#ifndef FINAL_PROJECT_SIMULATION_H
#define FINAL_PROJECT_SIMULATION_H

#include <vector>
#include "Rocket.h"
#include <filesystem>

using namespace std;

// Stores flight conditions at a specific moment in time.
struct FlightData {
    double time = 0.0;
    double altitude = 0.0;
    double velocity = 0.0;
    double acceleration = 0.0;
    double remainingFuel = 0.0;
    double currentMass = 0.0;
};

class Simulation {
private:
    Rocket rocket;
    vector<FlightData> flightHistory;
    double time = 0.0;
    double altitude = 0.0;
    double velocity = 0.0;
    double acceleration = 0.0;
    double timeStep = 0.1;
    double maxAltitude = 0.0;
    double maxSpeed = 0.0;
    double maxAcceleration = 0.0;
    double burnTime = 0.0;
    double initialFuelMass = 0.0;
    bool simulationComplete = false;
    const double GRAVITY = 9.81;
    const double AIR_DENSITY = 1.225;

    double calculateGravity();

    double calculateDrag();

    double calculateThrust();

    double calculateAcceleration();

    void recordFlightData();

    void updateStatistics();

    void resetSimulation();

public:
    Simulation() = default;

    void launch(Rocket configuredRocket);

    void displayResults();

    bool exportFlightData(std::filesystem::path fileName);

    bool isSimulationComplete();

    const vector<FlightData> &getFlightHistory() const;
};


#endif //FINAL_PROJECT_SIMULATION_H
