#include "Rocket.h"
#include <iostream>
#include <iomanip>

using namespace std;

Rocket::Rocket(string name, double dry, double fuel, double force,
               double consumptionRate, double drag, double area) {
    rocketName = name;
    dryMass = dry;
    fuelMass = fuel;
    thrust = force;
    fuelConsumptionRate = consumptionRate;
    dragCoefficient = drag;
    crossSectionalArea = area;
}

string Rocket::getRocketName() {
    return rocketName;
}

double Rocket::getDryMass() {
    return dryMass;
}

double Rocket::getFuelMass() {
    return fuelMass;
}

double Rocket::getThrust() {
    return thrust;
}

double Rocket::getFuelConsumptionRate() {
    return fuelConsumptionRate;
}

double Rocket::getDragCoefficient() {
    return dragCoefficient;
}

double Rocket::getCrossSectionalArea() {
    return crossSectionalArea;
}

void Rocket::setRocketName(string name) {
    rocketName = name;
}

void Rocket::setDryMass(double dry) {
    dryMass = dry;
}

void Rocket::setFuelMass(double fuel) {
    fuelMass = fuel;
}

void Rocket::setThrust(double force) {
    thrust = force;
}

void Rocket::setFuelConsumptionRate(double consumptionRate) {
    fuelConsumptionRate = consumptionRate;
}

void Rocket::setDragCoefficient(double drag) {
    dragCoefficient = drag;
}

void Rocket::setCrossSectionalArea(double area) {
    crossSectionalArea = area;
}

double Rocket::getTotalMass() {
    return dryMass + fuelMass;
}

// Calculates remaining fuel and prevents negative fuel mass.
void Rocket::consumeFuel(double elapsedTime) {
    if (elapsedTime > 0) {
        fuelMass = fuelMass - (fuelConsumptionRate * elapsedTime);
    }
    if (fuelMass < 0) {
        fuelMass = 0;
    }
}

void Rocket::displaySpecifications() {
    cout << "====================================" << endl;
    cout << "       ROCKET SPECIFICATIONS" << endl;
    cout << "====================================" << endl << endl;

    cout << fixed << setprecision(2);

    cout << left << setw(24) << "Rocket Name:" << rocketName << endl;
    cout << setw(24) << "Dry Mass:" << dryMass << " kg" << endl;
    cout << setw(24) << "Fuel Mass:" << fuelMass << " kg" << endl;
    cout << setw(24) << "Total Mass:" << getTotalMass() << " kg" << endl;
    cout << setw(24) << "Thrust:" << thrust << " N" << endl;
    cout << setw(24) << "Fuel Consumption Rate:" << fuelConsumptionRate << " kg/s" << endl;
    cout << setw(24) << "Drag Coefficient:" << dragCoefficient << endl;
    cout << setw(24) << "Cross-Sectional Area:" << crossSectionalArea << " m^2" << endl << endl;

    cout << "====================================" << endl;
}
