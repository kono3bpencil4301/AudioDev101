#include "HarmonicEditor.h"

HarmonicEditor::HarmonicEditor()
{
	amplitudes.fill(0.0f);
	phases.fill(0.0f);

	amplitudes[0] = 1.0f;
}

void HarmonicEditor::paint(juce::Graphics& g)
{
	g.fillAll(juce::Colours::darkgrey);
	drawAmplitudeBars(g);
	drawPhaseBars(g);
	g.setColour(juce::Colours::white);
	g.drawHorizontalLine(amplitudeArea.getBottom(), amplitudeArea.getX(), amplitudeArea.getRight());
	g.drawHorizontalLine(phaseArea.getBottom(), phaseArea.getX(), phaseArea.getRight());
	if (hoveredAmplitude >= 0)
	{
		const float barWidth = amplitudeArea.getWidth() / static_cast<float>(numHarmonics);
		const float x = amplitudeArea.getX() + hoveredAmplitude * barWidth;
		g.setColour(juce::Colours::yellow.withAlpha(0.5f));
		g.fillRect(juce::Rectangle<float>(x, static_cast<float> (amplitudeArea.getY()), barWidth, amplitudeArea.getHeight()));
	}
	if (hoveredPhase >= 0)
	{
		const float barWidth = phaseArea.getWidth() / static_cast<float>(numHarmonics);
		const float x = phaseArea.getX() + hoveredPhase * barWidth;
		g.setColour(juce::Colours::green.withAlpha(0.5f));
		g.fillRect(juce::Rectangle<float>(x, static_cast<float> (phaseArea.getY()), barWidth, phaseArea.getHeight()));
	}
}

void HarmonicEditor::resized()
{
	auto area = getLocalBounds().reduced(4);

	amplitudeArea = area.removeFromTop(area.getHeight() / 2);
	area.removeFromTop(2);
	phaseArea = area;
}

void HarmonicEditor::mouseDown(const juce::MouseEvent& event)
{
	updateFromMouseEvent(event);
}

void HarmonicEditor::mouseMove(const juce::MouseEvent& event)
{
	const auto pos = event.getPosition();
	hoveredAmplitude = -1;
	hoveredPhase = -1;
	if (amplitudeArea.contains(pos) || phaseArea.contains(pos))
	{
		const float barWidth = amplitudeArea.getWidth() / static_cast<float>(numHarmonics);
		if (barWidth > 0.0f)
		{
			const int index = static_cast<int>(pos.x-amplitudeArea.getX()) / barWidth;
			if (amplitudeArea.contains(pos))
				hoveredAmplitude = juce::jlimit(0, numHarmonics - 1, index);
			else if (phaseArea.contains(pos))
				hoveredPhase = juce::jlimit(0, numHarmonics - 1, index);
		}
	}
	repaint();
}

void HarmonicEditor::mouseDrag(const juce::MouseEvent& event)
{
	mouseMove(event);
	updateFromMouseEvent(event);

}
void HarmonicEditor::mouseExit(const juce::MouseEvent& event)
{
	hoveredAmplitude = -1;
	hoveredPhase = -1;

	repaint();

}
void HarmonicEditor::setValue(int index, float value)
{
	if (index < 0 || index >= numHarmonics)
		return;
	amplitudes[index] = juce::jlimit(0.0f, 1.0f, value);
	repaint();
}


void HarmonicEditor::updateFromMouseEvent(const juce::MouseEvent& e)
{
	if (amplitudeArea.isEmpty() || phaseArea.isEmpty())
		return;
	const auto pos = e.getPosition();
	const float barWidth = amplitudeArea.getWidth() / static_cast<float>(numHarmonics);
	const int index = juce::jlimit(0, numHarmonics - 1, static_cast<int>(pos.x / barWidth));
	if (amplitudeArea.contains(pos))
	{
		float value = juce::jlimit(0.0f, 1.0f, 1.0f - (pos.y - amplitudeArea.getY()) / static_cast<float>(amplitudeArea.getHeight()));
		if (e.mods.isRightButtonDown())
		{
			value = 0.0f;
		}
		amplitudes[index] = value;
		if(onAmplitudeChanged)
			onAmplitudeChanged(index, value);
	}
	else if (phaseArea.contains(pos))
	{
		float value = juce::jlimit(0.0f, 1.0f, (pos.y - phaseArea.getY()) / static_cast<float>(phaseArea.getHeight()));
		if (e.mods.isRightButtonDown())
		{
			value = 0.0f;
		}
		phases[index] = value;
		if (onPhaseChanged)
			onPhaseChanged(index, value*juce::MathConstants<float>::twoPi);
	}

	repaint();
}

void HarmonicEditor::drawAmplitudeBars(juce::Graphics& g)
{
	const float barWidth = amplitudeArea.getWidth() / static_cast<float>(numHarmonics);
	const float barHeight = static_cast<float>(amplitudeArea.getHeight());
	for (int i = 0; i < numHarmonics; ++i)
	{
		const float x = amplitudeArea.getX() + i * barWidth;
		const float height = amplitudeArea.getHeight();
		const float barHeight = amplitudes[i] * height;
		g.setColour(juce::Colours::lightblue);
		g.fillRect(x, amplitudeArea.getBottom() - barHeight, barWidth - 2.0f, barHeight);
		g.setColour(juce::Colours::white);
		g.fillRect(x + 1.0f, amplitudeArea.getBottom() - barHeight, barWidth - 2.0f, barHeight);
	}
}

void HarmonicEditor::drawPhaseBars(juce::Graphics& g)
{
	const float barWidth = phaseArea.getWidth() / static_cast<float>(numHarmonics);
	const float barHeight = static_cast<float>(phaseArea.getHeight());
	for (int i = 0; i < numHarmonics; ++i)
	{
		const float x = phaseArea.getX() + i * barWidth;
		const float height = phaseArea.getHeight();
		const float barHeight = phases[i] * height;
		g.setColour(juce::Colours::lightgreen);
		g.fillRect(x, static_cast<float>(phaseArea.getY()), barWidth - 2.0f, barHeight);
		g.setColour(juce::Colours::white);
		g.fillRect(x + 1.0f, static_cast<float>(phaseArea.getY()), barWidth - 2.0f, barHeight);
	}
}

void HarmonicEditor::setAmplitude(int index, float value)
{
	if (index >= 0 && index < 32)
	{
		amplitudes[index] = juce::jlimit(0.0f, 1.0f, value);
		repaint();
	}
}

void HarmonicEditor::setPhase(int index, float value)
{
	if (index >= 0 && index < 32)
	{
		phases[index] = juce::jlimit(0.0f, 1.0f, value/juce::MathConstants<float>::twoPi);
		repaint();
	}
}