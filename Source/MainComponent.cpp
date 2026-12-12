#include "MainComponent.h"

//==============================================================================
MainComponent::MainComponent()
{
    // Make sure you set the size of the component after
    // you add any child components.
    setSize(800, 600);
    waveformSelector.addItem("Sine", 1);
    waveformSelector.addItem("Square", 2);
    waveformSelector.addItem("Sawtooth", 3);
    waveformSelector.addItem("Triangle", 4);

    waveformSelector.setSelectedId(1, juce::dontSendNotification);

    waveformSelector.onChange = [this]()
        {
            const int id = waveformSelector.getSelectedId();


            if (id >= 1 && id <= 4)
            {
                currentWaveform.store(static_cast<Waveform>(id), std::memory_order_relaxed);
                repaint();
            }
        };
    addAndMakeVisible(waveformSelector);

    addAndMakeVisible(exportButton);
    exportButton.onClick = [this]()
        {
            exportWav();
        };

    // Some platforms require permissions to open input channels so request that here
    if (juce::RuntimePermissions::isRequired(juce::RuntimePermissions::recordAudio)
        && !juce::RuntimePermissions::isGranted(juce::RuntimePermissions::recordAudio))
    {
        juce::RuntimePermissions::request(juce::RuntimePermissions::recordAudio,
            [&](bool granted) { setAudioChannels(granted ? 2 : 0, 2); });
    }
    else
    {
        // Specify the number of input and output channels that we want to open
        setAudioChannels(0, 2);
    }
}

MainComponent::~MainComponent()
{
    // This shuts down the audio device and clears the audio source.
    shutdownAudio();
}

float MainComponent::generateWaveform(float phase, Waveform type)
{
    switch (type)
    {
    case Waveform::Sine:
        return std::sin(phase);
    case Waveform::Square:
        return phase < juce::MathConstants<float>::pi ? 1.0f : -1.0f;
    case Waveform::Sawtooth:
        return phase / juce::MathConstants<float>::pi - 1.0f;
    case Waveform::Triangle:
        return 1.0f - 2.0f * std::abs(phase / juce::MathConstants<float>::pi - 1.0f);
    }
    return 0.0f;
}

//==============================================================================
void MainComponent::prepareToPlay(int samplesPerBlockExpected, double newSampleRate)
{
    // This function will be called when the audio device is started, or when
    // its settings (i.e. sample rate, block size, etc) are changed.

    // You can use this function to initialise any resources you might need,
    // but be careful - it will be called on the audio thread, not the GUI thread.

    // For more details, see the help for AudioProcessor::prepareToPlay()
    sampleRate = newSampleRate;
    phase = 0.0f;

    phaseDelta = static_cast<float>(juce::MathConstants<double>::twoPi * frequency / sampleRate);

}

void MainComponent::getNextAudioBlock(const juce::AudioSourceChannelInfo& bufferToFill)
{
    // Your audio-processing code goes here!

    // For more details, see the help for AudioProcessor::getNextAudioBlock()

    // Right now we are not producing any data, in which case we need to clear the buffer
    // (to prevent the output of random noise)
    bufferToFill.clearActiveBufferRegion();

    if (sampleRate <= 0.0)
        return;
    const auto waveform = currentWaveform.load(std::memory_order_relaxed);

    const int numChannel = bufferToFill.buffer->getNumChannels();

    for (int i = 0; i < bufferToFill.numSamples; ++i)
    {
        const float sample = amplitude * generateWaveform(phase, waveform);


        for (int channel = 0; channel < numChannel; ++channel)
        {
            bufferToFill.buffer->setSample(channel, bufferToFill.startSample + i, sample);
        }
        phase = std::fmod(phase + phaseDelta, juce::MathConstants<float>::twoPi);
    }
}
void MainComponent::releaseResources()
{
    // This will be called when the audio device stops, or when it is being
    // restarted due to a setting change.

    // For more details, see the help for AudioProcessor::releaseResources()
}

//==============================================================================
void MainComponent::paint(juce::Graphics& g)
{
    // (Our component is opaque, so we must completely fill the background with a solid colour)
    g.fillAll(getLookAndFeel().findColour(juce::ResizableWindow::backgroundColourId));
}

void MainComponent::resized()
{
    waveformSelector.setBounds(10, 10, 150, 28);
    exportButton.setBounds(170, 10, 120, 28);
}

void MainComponent::exportWav()
{
    constexpr double exportSampleRate = 44100.0;
    constexpr float exportFrequency = 440.0f;
    constexpr float exportAmplitude = 0.1f;
    constexpr double durationSeconds = 3.0;
    const int numSamples = static_cast<int>(exportSampleRate * durationSeconds);

    juce::AudioBuffer<float> buffer(1, numSamples);
    auto* samples = buffer.getWritePointer(0);
    float exportPhase = 0.0f;
    const float exportPhaseDelta = static_cast<float>(
        juce::MathConstants<double>::twoPi * exportFrequency / exportSampleRate);
    const auto waveform = currentWaveform.load(std::memory_order_relaxed);

    for (int i = 0; i < numSamples; ++i)
    {
        samples[i] = exportAmplitude * generateWaveform(exportPhase, waveform);
        exportPhase = std::fmod(exportPhase + exportPhaseDelta,
            juce::MathConstants<float>::twoPi);
    }

    auto outputFile = juce::File::getSpecialLocation(juce::File::userDocumentsDirectory)
        .getNonexistentChildFile("AudioDev101", ".wav", false);
    std::unique_ptr<juce::OutputStream> outputStream = outputFile.createOutputStream();
    if (outputStream == nullptr)
    {
        juce::AlertWindow::showMessageBoxAsync(juce::MessageBoxIconType::WarningIcon,
            "Export Failed", "Unable to create WAV file.");
        return;
    }

    juce::WavAudioFormat wavFormat;
    const auto options = juce::AudioFormatWriterOptions{}
        .withSampleRate(exportSampleRate)
        .withNumChannels(1)
        .withBitsPerSample(16);
    auto writer = wavFormat.createWriterFor(outputStream, options);
    if (writer == nullptr)
    {
        juce::AlertWindow::showMessageBoxAsync(juce::MessageBoxIconType::WarningIcon,
            "Export Failed", "Unable to create WAV writer.");
        return;
    }

    const bool success = writer->writeFromAudioSampleBuffer(buffer, 0, numSamples);
    writer.reset();

    if (success)
    {
        juce::AlertWindow::showMessageBoxAsync(juce::MessageBoxIconType::InfoIcon,
            "Export Complete", outputFile.getFullPathName());
    }
    else
    {
        juce::AlertWindow::showMessageBoxAsync(juce::MessageBoxIconType::WarningIcon,
            "Export Failed", "Unable to write WAV file.");
    }
}
