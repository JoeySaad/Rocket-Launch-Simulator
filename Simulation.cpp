#include "Simulation.h"
#include <iostream>
#include <cmath>
#include <iomanip>
#include <fstream>

// Calculates gravitational force using F = mg.
double Simulation::calculateGravity() {
    return rocket.getTotalMass() * GRAVITY;
}

// Calculates air resistance opposite to the direction of motion.
double Simulation::calculateDrag() {
    if (velocity >= 0) {
        return 0.5 * AIR_DENSITY * rocket.getDragCoefficient() * rocket.getCrossSectionalArea() * pow(velocity, 2) * -
               1.0;
    }

    return 0.5 * AIR_DENSITY * rocket.getDragCoefficient() * rocket.getCrossSectionalArea() * pow(velocity, 2);
}

// Produces thrust only while fuel remains.
double Simulation::calculateThrust() {
    if (rocket.getFuelMass() > 0) {
        return rocket.getThrust();
    }

    return 0.0;
}

// Calculates acceleration using Newton's second law.
double Simulation::calculateAcceleration() {
    if (rocket.getTotalMass() > 0) {
        return (calculateThrust() - calculateGravity() + calculateDrag()) / rocket.getTotalMass();
    }

    return 0.0;
}

// Saves current flight conditions to the vector.
void Simulation::recordFlightData() {
    FlightData data;
    data.velocity = velocity;
    data.acceleration = acceleration;
    data.altitude = altitude;
    data.currentMass = rocket.getTotalMass();
    data.remainingFuel = rocket.getFuelMass();
    data.time = time;

    flightHistory.push_back(data);
}

// Tracks the maximum values reached during flight.
void Simulation::updateStatistics() {
    if (altitude > maxAltitude) {
        maxAltitude = altitude;
    }
    if (abs(velocity) > maxSpeed) {
        maxSpeed = abs(velocity);
    }
    if (abs(acceleration) > maxAcceleration) {
        maxAcceleration = abs(acceleration);
    }
}

// Clears data from the previous simulation.
void Simulation::resetSimulation() {
    time = 0.0;
    altitude = 0.0;
    velocity = 0.0;
    acceleration = 0.0;
    maxAltitude = 0.0;
    maxSpeed = 0.0;
    maxAcceleration = 0.0;
    burnTime = 0.0;
    initialFuelMass = 0.0;
    simulationComplete = false;

    flightHistory.clear();
}

void Simulation::launch(Rocket configuredRocket) {
    resetSimulation();

    // Copies the rocket to preserve its original properties.
    rocket = configuredRocket;

    initialFuelMass = configuredRocket.getFuelMass();

    if (configuredRocket.getDryMass() <= 0) {
        cout << "ERROR: Dry mass must be greater than zero." << endl;
        return;
    }
    if (configuredRocket.getFuelMass() <= 0) {
        cout << "ERROR: Fuel mass must be greater than zero." << endl;
        return;
    }
    if (configuredRocket.getFuelConsumptionRate() <= 0) {
        cout << "ERROR: Fuel consumption rate must be greater than zero." << endl;
        return;
    }
    if (configuredRocket.getDragCoefficient() < 0) {
        cout << "ERROR: Drag coefficient cannot be negative." << endl;
        return;
    }
    if (configuredRocket.getCrossSectionalArea() <= 0) {
        cout << "ERROR: Cross-sectional area must be greater than zero." << endl;
        return;
    }
    if (configuredRocket.getThrust() <= calculateGravity()) {
        cout << "ERROR: Thrust could not overcome gravity." << endl;
        return;
    }

    acceleration = calculateAcceleration();
    recordFlightData();
    updateStatistics();

    // Simulates flight until the rocket reaches the ground.
    do {
        double elapsedTime = timeStep;

        if (rocket.getFuelMass() > 0) {
            // Shortens the time step when fuel is nearly depleted.
            double remainingBurnTime = rocket.getFuelMass() / rocket.getFuelConsumptionRate();

            if (remainingBurnTime < elapsedTime) {
                elapsedTime = remainingBurnTime;
            }
        }

        // Updates flight conditions using numerical integration.
        acceleration = calculateAcceleration();
        velocity = velocity + (acceleration * elapsedTime);
        altitude = altitude + (velocity * elapsedTime);

        if (abs(velocity) > 10000 || abs(acceleration) > 100000) {
            cout << "ERROR: Simulation became unstable." << endl;
            return;
        }

        if (rocket.getFuelMass() > 0) {
            rocket.consumeFuel(elapsedTime);
            burnTime = burnTime + elapsedTime;
        }
        time += elapsedTime;

        if (altitude < 0) {
            altitude = 0;
        }

        acceleration = calculateAcceleration();
        recordFlightData();
        updateStatistics();

        if (time >= 3600 && altitude > 0) {
            cout << "ERROR: Maximum simulation duration exceeded." << endl;
            return;
        }
    } while (altitude > 0);


    simulationComplete = true;
    cout << "Simulation complete." << endl << endl;
}

void Simulation::displayResults() {
    if (!simulationComplete) {
        cout << "ERROR: No completed simulation is available." << endl;
        return;
    }

    cout << "====================================" << endl;
    cout << "           FLIGHT RESULTS" << endl;
    cout << "====================================" << endl << endl;

    cout << fixed << setprecision(2);

    cout << left << setw(24) << "Rocket Name:" << rocket.getRocketName() << endl << endl;

    cout << setw(24) << "Maximum Altitude:" << maxAltitude << " m" << endl;
    cout << setw(24) << "Maximum Speed:" << maxSpeed << " m/s" << endl;
    cout << setw(24) << "Maximum Acceleration:" << maxAcceleration << " m/s^2" << endl;
    cout << setw(24) << "Engine Burn Time:" << burnTime << " s" << endl;
    cout << setw(24) << "Total Flight Time:" << time << " s" << endl;
    cout << setw(24) << "Initial Mass:" << rocket.getDryMass() + initialFuelMass << " kg" << endl;
    cout << setw(24) << "Final Mass:" << rocket.getTotalMass() << " kg" << endl;
    cout << setw(24) << "Fuel Consumed:" << initialFuelMass - rocket.getFuelMass() << " kg" << endl;
    cout << setw(24) << "Remaining Fuel:" << rocket.getFuelMass() << " kg" << endl;
    cout << setw(24) << "Landing Speed:" << abs(velocity) << " m/s" << endl << endl;

    cout << "====================================" << endl;
}

bool Simulation::exportFlightData(std::filesystem::path fileName) {
    if (!simulationComplete) {
        return false;
    }

    fileName += ".csv";

    ofstream outFile(fileName);

    if (!outFile) {
        return false;
    }

    outFile << "Time,Altitude,Velocity,Acceleration,"
            << "Remaining Fuel,Current Mass" << endl;

    outFile << setprecision(17);

    for (const FlightData &data: flightHistory) {
        outFile << data.time << ","
                << data.altitude << ","
                << data.velocity << ","
                << data.acceleration << ","
                << data.remainingFuel << ","
                << data.currentMass << "\n";
    }

    outFile.close();

    return !outFile.fail();
}

bool Simulation::isSimulationComplete() {
    return simulationComplete;
}

const vector<FlightData> &Simulation::getFlightHistory() const {
    return flightHistory;
}
