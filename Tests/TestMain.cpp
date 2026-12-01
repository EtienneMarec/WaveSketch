#include <juce_gui_basics/juce_gui_basics.h>

#include <iostream>

int renderSnapshots (const juce::File& folder);

namespace
{
    // By default, JUCE sends test messages to the Windows debugger: show them in the console instead.
    class ConsoleTestRunner final : public juce::UnitTestRunner
    {
        void logMessage (const juce::String& message) override
        {
            std::cout << message.toStdString() << std::endl;
        }
    };
}

// Runs every test in the "WaveSketch" category and returns 1 on failure (for CTest).
// With "--snapshots <folder>", renders screenshots of the UI instead.
int main (int argc, char* argv[])
{
    // The processor and the editor need JUCE's "message thread": this main thread plays that role.
    juce::ScopedJuceInitialiser_GUI juceInitialiser;

    if (argc >= 3 && juce::String (argv[1]) == "--snapshots")
        return renderSnapshots (juce::File::getCurrentWorkingDirectory().getChildFile (juce::String::fromUTF8 (argv[2])));

    ConsoleTestRunner runner;
    runner.setAssertOnFailure (false);
    runner.runTestsInCategory ("WaveSketch");

    int passes = 0, failures = 0;
    for (int i = 0; i < runner.getNumResults(); ++i)
    {
        passes += runner.getResult (i)->passes;
        failures += runner.getResult (i)->failures;
    }

    std::cout << "\n" << runner.getNumResults() << " tests, "
              << passes << " checks passed, " << failures << " failure(s).\n";
    return failures == 0 && passes > 0 ? 0 : 1;
}
