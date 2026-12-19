#pragma once

#include <JuceHeader.h>
#include <atomic>

#include "HarmonicEditor.h"

//==============================================================================
/*
    This component lives inside our window, and this is where you should put all
    your controls and content.
*/
class MainComponent : public juce::AudioAppComponent
{
public:
    //==============================================================================
    MainComponent();
    ~MainComponent() override;

    //==============================================================================
    void prepareToPlay(int samplesPerBlockExpected, double sampleRate) override;
    void getNextAudioBlock(const juce::AudioSourceChannelInfo& bufferToFill) override;
    void releaseResources() override;

    //==============================================================================
    void paint(juce::Graphics& g) override;
    void resized() override;

private:
    //==============================================================================
    // Your private member variables go here...
    enum class Waveform
    {
        Sine = 1,
        Square = 2,
        Sawtooth = 3,
        Triangle = 4
    };

	struct Harmonic
	{
		float phaseoffset= 0.0f;
		float amplitude= 0.0f;
	};

    std::array<Harmonic,32> harmonics;

	float additiveSynthesis(float currentPhase, float currentFrequency, double currentSampleRate, const std::array<Harmonic, 32>& currentHarmonics);
	void applyPresets(Waveform currentWaveform);
	std::array<Harmonic, 32> getHarmonicSnapshot();

    juce::ComboBox waveformSelector;
    std::atomic<Waveform> currentWaveform{ Waveform::Sine };
    juce::Slider frequencySlider;
    juce::Slider volumeSlider;
    juce::Slider panSlider;

	HarmonicEditor harmonicEditor;
    juce::CriticalSection harmonicLock;
    
    double sampleRate = 0.0;

    std::atomic<float> frequency{ 440.0f };
    std::atomic<float> volume{ 0.5f };
	std::atomic<float> pan{ 0.0f };

    float phase = 0.0f;
    float phaseDelta = 0.0f;
    float amplitude = 0.1f;

    juce::TextButton exportButton{ "Export WAV" };
	juce::TextButton playButton{ "Play" };

    std::atomic<bool>isPlaying{ false };
    void exportWav();


    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(MainComponent)
};
