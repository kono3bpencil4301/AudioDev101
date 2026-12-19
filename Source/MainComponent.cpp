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
    waveformSelector.setBounds(10, 10, 150, 25);
    waveformSelector.onChange = [this]()
        {
            const int id = waveformSelector.getSelectedId();


            if (id >= 1 && id <= 4)
            {
				const auto waveform = static_cast<Waveform>(id);
                currentWaveform.store(waveform);
				applyPresets(waveform);
                repaint();
            }
        };
    addAndMakeVisible(waveformSelector);
    frequencySlider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
	frequencySlider.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 80, 20);
	frequencySlider.setRange(20.0, 20000.0, 1.0);
	frequencySlider.setValue(frequency);
	frequencySlider.setTextValueSuffix(" Hz");
	addAndMakeVisible(frequencySlider);
	frequencySlider.onValueChange = [this]()
		{
			frequency = static_cast<float>(frequencySlider.getValue());
			phaseDelta = static_cast<float>(juce::MathConstants<double>::twoPi * frequency / sampleRate);
		};
    
	volumeSlider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
	volumeSlider.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 80, 20);
	volumeSlider.setRange(0.0, 1.0, 0.01);
	volumeSlider.setValue(volume);
	volumeSlider.setTextValueSuffix(" amp");
	addAndMakeVisible(volumeSlider);
	volumeSlider.onValueChange = [this]()
		{
			volume = static_cast<float>(volumeSlider.getValue());
			amplitude = volume * 0.1f; // Scale the amplitude based on volume
		};

	panSlider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
	panSlider.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 80, 20);
	panSlider.setRange(-1.0, 1.0, 0.01);
	panSlider.setValue(pan);
	panSlider.setTextValueSuffix(" LR");
	addAndMakeVisible(panSlider);
	panSlider.onValueChange = [this]()
		{
			pan = static_cast<float>(panSlider.getValue());
		};

    addAndMakeVisible(exportButton);
    exportButton.onClick = [this]()
        {
            exportWav();
        };

    addAndMakeVisible(playButton);
    playButton.onClick = [this]()
        {
			const bool playing = !isPlaying.load();
			isPlaying.store(playing);
			playButton.setButtonText(playing ? "Pause" : "Play");
        };

	addAndMakeVisible(harmonicEditor);
	harmonicEditor.onAmplitudeChanged = [this](int index, float newAmplitude)
	{
		const juce::ScopedLock lock(harmonicLock);
		harmonics[index].amplitude = newAmplitude;
	};
	harmonicEditor.onPhaseChanged = [this](int index, float newPhase)
	{
		const juce::ScopedLock lock(harmonicLock);
		harmonics[index].phaseoffset = newPhase;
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
		waveformSelector.setSelectedId(1, juce::dontSendNotification);
		applyPresets(Waveform::Sine);
        setAudioChannels(0, 2);
    }
}

MainComponent::~MainComponent()
{
    // This shuts down the audio device and clears the audio source.
    shutdownAudio();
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

	if (!isPlaying.load())
		return;

    const float currentFrequency = frequency.load();
    phaseDelta = static_cast<float>(juce::MathConstants<double>::twoPi * currentFrequency / sampleRate);

	const float currentVolume = volume.load();
	const float currentAmplitude = currentVolume * 0.1f; // Scale the amplitude based on volume

    const float currentPan = pan.load();
    const float panAngle = (currentPan + 1.0f) * juce::MathConstants<float>::halfPi * 0.5f; // Map pan from [-1, 1] to [0, π/2]
    const float leftGain = std::cos(panAngle);
    const float rightGain = std::sin(panAngle);

	const auto currentHarmonics = getHarmonicSnapshot();
	const int numChannels = bufferToFill.buffer->getNumChannels();

	for (int i = 0; i < bufferToFill.numSamples; ++i)
	{
         float sampleValue = additiveSynthesis(phase, currentFrequency, sampleRate, currentHarmonics);
		sampleValue *= currentAmplitude; // Apply volume scaling
        if (numChannels >= 1)
        {
			bufferToFill.buffer->setSample(0, bufferToFill.startSample + i, sampleValue * leftGain);
        }
        if (numChannels >= 2)
        {
			bufferToFill.buffer->setSample(1, bufferToFill.startSample + i, sampleValue * rightGain);
        }
		phase += phaseDelta;
		if (phase >= juce::MathConstants<float>::twoPi)
			phase -= juce::MathConstants<float>::twoPi;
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
    playButton.setBounds(310, 10, 100, 28);
	frequencySlider.setBounds(10, 50, 70, 70);
	volumeSlider.setBounds(130, 70, 100, 100);
    panSlider.setBounds(265, 50, 70, 70);
    exportButton.setBounds(170, 10, 120, 28);
	harmonicEditor.setBounds(10, 210, getWidth() - 20, getHeight() - 240);
}

void MainComponent::exportWav()
{
    constexpr double exportSampleRate = 44100.0;
    const float exportFrequency = frequency.load();
	const float exportAmplitude = volume.load() * 0.1f; // Scale the amplitude based on volume
    constexpr double durationSeconds = 3.0;
    const int numSamples = static_cast<int>(exportSampleRate * durationSeconds);

    juce::AudioBuffer<float> buffer(1, numSamples);
    auto* samples = buffer.getWritePointer(0);
    float exportPhase = 0.0f;
    const float exportPhaseDelta = static_cast<float>(
        juce::MathConstants<double>::twoPi * exportFrequency / exportSampleRate);
	const auto currentHarmonics = getHarmonicSnapshot();

    for (int i = 0; i < numSamples; ++i)
    {
		samples[i] = exportAmplitude * additiveSynthesis(exportPhase, exportFrequency, exportSampleRate, currentHarmonics);
        exportPhase = std::fmod(exportPhase + exportPhaseDelta,juce::MathConstants<float>::twoPi);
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

float MainComponent::additiveSynthesis(float currentPhase, float currentFrequency, double currentSampleRate, const std::array<Harmonic, 32>& currentHarmonics)
{
    float sampleValue = 0.0f;
    for (int i = 0; i < 32; ++i)
    {
        int n = i + 1;

		if (currentFrequency * n > currentSampleRate / 2.0)
		{
			continue; // Skip harmonics above Nyquist frequency
		}
		sampleValue += currentHarmonics[i].amplitude * std::sin(currentPhase * n + currentHarmonics[i].phaseoffset);
    }
    return sampleValue;
}

void MainComponent::applyPresets(Waveform currentWaveform)
{
	std::array<Harmonic, 32> newHarmonics{};

    for (int i = 0; i < 32; ++i)
    {
        switch (currentWaveform)
        {
        case Waveform::Sine:
            newHarmonics[i].amplitude = (i == 0) ? 1.0f : 0.0f;
            newHarmonics[i].phaseoffset = 0.0f;
            break;
        case Waveform::Square:
            newHarmonics[i].amplitude = (i % 2 == 0) ? 1.0f / (i + 1) : 0.0f;
            newHarmonics[i].phaseoffset = 0.0f;
            break;
        case Waveform::Sawtooth:
            newHarmonics[i].amplitude = 1.0f / (i + 1);
            newHarmonics[i].phaseoffset = 0.0f;
            break;
        case Waveform::Triangle:
            newHarmonics[i].amplitude = (i % 2 == 0) ? 1.0f / ((i + 1) * (i + 1)) : 0.0f;
            newHarmonics[i].phaseoffset = (i%4==2)?juce::MathConstants<float>::pi:0.0f; // Phase offset for triangle wave
            break;
        default:
            break;
        }
    }
    {
        const juce::ScopedLock lock(harmonicLock);
        harmonics = newHarmonics;
    }
	for (int i = 0; i < 32; ++i)
	{
		harmonicEditor.setAmplitude(i, newHarmonics[i].amplitude);
		harmonicEditor.setPhase(i, newHarmonics[i].phaseoffset);
	}
	harmonicEditor.repaint();
}

std::array<MainComponent::Harmonic, 32> MainComponent::getHarmonicSnapshot()
{
	const juce::ScopedLock lock(harmonicLock);
	return harmonics;
}