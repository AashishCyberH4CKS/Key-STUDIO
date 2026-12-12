#include <juce_core/juce_core.h>
#include <juce_events/juce_events.h>
#include <iostream>

int main(int /*argc*/, char* /*argv*/[])
{
    juce::ScopedJuceInitialiser_GUI juceInit;

    juce::UnitTestRunner runner;
    runner.setAssertOnFailure(false);
    runner.runAllTests();

    int totalFailures = 0;
    for (int i = 0; i < runner.getNumResults(); ++i)
    {
        const auto* res = runner.getResult(i);
        std::cout << "[TEST] " << res->unitTestName.toStdString()
                  << " / " << res->subcategoryName.toStdString()
                  << " -> Passes: " << res->passes
                  << ", Failures: " << res->failures << "\n";

        for (const auto& msg : res->messages)
            std::cout << "   " << msg.toStdString() << "\n";

        totalFailures += res->failures;
    }

    std::cout << "\nTotal failures: " << totalFailures << "\n";
    return totalFailures == 0 ? 0 : 1;
}
