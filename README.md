# Rocket Launch Simulator

A C++ physics simulation application that models rocket flight using configurable rocket specifications, numerical calculations, and graphical visualization.

Developed as an honors final project for CMPSC 121 at Penn State Behrend and subsequently expanded with a graphical interface.

## Features

- Customizable rocket specifications
- Real-time graphical flight visualization
- Thrust, gravity, and aerodynamic drag calculations
- Dynamic fuel consumption and mass calculations
- Altitude, velocity, and acceleration tracking
- Flight statistics and performance analysis
- CSV flight data exports
- Input validation and error handling

## Application Showcase

### Rocket Configuration
![Rocket Configuration](configuration.png.png)

### Flight Simulation
![Flight Simulation](launch.png.png)

### Flight Results
![Flight Results](results.png.png)

## Project Architecture

| Component | Responsibility |
| --- | --- |
| Rocket | Rocket specifications and fuel management |
| Simulation | Flight physics, numerical calculations, and flight data |
| Graphics | Graphical interface and flight visualization |
| Main | Application entry point |

## Technologies

- C++20
- CMake
- raylib 5.5
- Object-oriented programming
- Numerical physics simulation
- CSV data processing

## Physics Model

The simulator calculates vertical rocket motion using thrust,
gravitational force, aerodynamic drag, and changing rocket mass.

The simulation uses a discrete time-step approach to estimate
flight performance under simplified atmospheric conditions.

This application is intended for educational and demonstration
purposes, not real-world aerospace engineering.

## Build and Run

### Requirements

- C++20-compatible compiler
- CMake 4.3 or newer
- Internet connection for initial dependency download

### Dependencies

The application uses raylib 5.5 for graphical rendering.
CMake FetchContent automatically downloads the dependency.

### Build Instructions

Clone the repository:

```bash
git clone https://github.com/JoeySaad/Rocket-Launch-Simulator.git
cd Rocket-Launch-Simulator
```

Configure and build:

```bash
cmake -S . -B build
cmake --build build --config Release
```

Run the generated Final_Project executable from the build
directory or its Release subdirectory.

Alternatively, open the project in CLion using CMakeLists.txt.
```

## Developer

Joey Saad
Computer Science — Penn State Behrend
Class of 2030

## Project Status

Implemented and tested, including graphical visualization
and flight data export functionality.
