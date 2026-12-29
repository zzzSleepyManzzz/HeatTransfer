#include "HeatTransfer/Orchestration/SimpleSteadyStateApplication.h"

#include "HeatTransfer/SimulationRunner/ExampleParts.h"

namespace HeatTransfer::Orchestration
{
    SimpleSteadyStateApplication::SimpleSteadyStateApplication() {}

    void SimpleSteadyStateApplication::Run()
    {
        auto start = std::chrono::steady_clock::now();

        auto simulationConfig = std::make_shared<HeatTransfer::SimulationRunner::SimulationConfig>(
            HeatTransfer::SimulationRunner::ExampleParts::CreateDefaultConfig());

        auto simulation =
            std::make_shared<HeatTransfer::SimulationRunner::Simulation>(simulationConfig);

        simulation->Run();
        simulation->Print();

        auto end = std::chrono::steady_clock::now();
        auto duration = end - start;

        auto durationInSeconds = std::chrono::duration<double>(duration).count();
        auto durationInMilliseconds = std::chrono::duration<double, std::milli>(duration).count();

        std::cout << std::format("Elapsed time: {} seconds", durationInSeconds) << std::endl;
        std::cout << std::format("Elapsed time: {} milliseconds", durationInMilliseconds)
                  << std::endl;
    }
}