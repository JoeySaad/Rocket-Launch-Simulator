#ifndef FINAL_PROJECT_ROCKET_H
#define FINAL_PROJECT_ROCKET_H

#include <string>
using namespace std;

// Stores the physical properties of the rocket.
class Rocket {
private:
    string rocketName = "----";
    double dryMass = 0.0;
    double fuelMass = 0.0;
    double thrust = 0.0;
    double fuelConsumptionRate = 0.0;
    double dragCoefficient = 0.0;
    double crossSectionalArea = 0.0;

public:
    Rocket() = default;

    Rocket(string rocketName, double dryMass, double fuelMass, double thrust,
           double fuelConsumptionRate, double dragCoefficient, double crossSectionalArea);

    string getRocketName();

    double getDryMass();

    double getFuelMass();

    double getThrust();

    double getFuelConsumptionRate();

    double getDragCoefficient();

    double getCrossSectionalArea();

    void setRocketName(string rocketName);

    void setDryMass(double dryMass);

    void setFuelMass(double fuelMass);

    void setThrust(double thrust);

    void setFuelConsumptionRate(double fuelConsumptionRate);

    void setDragCoefficient(double dragCoefficient);

    void setCrossSectionalArea(double crossSectionalArea);

    double getTotalMass();

    void consumeFuel(double elapsedTime);

    void displaySpecifications();
};


#endif //FINAL_PROJECT_ROCKET_H
