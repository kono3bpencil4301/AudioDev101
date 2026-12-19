#pragma once

#include <JuceHeader.h>
#include <array>
#include <functional>

class HarmonicEditor : public juce::Component
{
public:
	HarmonicEditor();

	void paint(juce::Graphics& g) override;
	void resized() override;
	void mouseDown(const juce::MouseEvent& event) override;
	void mouseDrag(const juce::MouseEvent& event) override;
	void mouseMove(const juce::MouseEvent& event) override;
	void mouseExit(const juce::MouseEvent& event) override;
	void setValue(int index, float value);
	void setAmplitude(int index, float newAmplitude);
	void setPhase(int index, float newPhase);

	std::function<void(int, float)> onAmplitudeChanged;
	std::function<void(int, float)> onPhaseChanged;

private:
	static constexpr int numHarmonics = 32;
	std::array<float, numHarmonics> amplitudes{};
	std::array<float, numHarmonics> phases{};

	juce::Rectangle<int> amplitudeArea;
	juce::Rectangle<int> phaseArea;
	int hoveredAmplitude = -1;
	int hoveredPhase = -1;
	void drawAmplitudeBars(juce::Graphics& g);
	void drawPhaseBars(juce::Graphics& g);


	void updateFromMouseEvent(const juce::MouseEvent& e);
};