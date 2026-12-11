// SPDX-License-Identifier: MIT
// SPDX-FileCopyrightText: 2026 CastCue contributors

#pragma once

#include "Theme.h"

#include <juce_audio_formats/juce_audio_formats.h>
#include <juce_gui_basics/juce_gui_basics.h>

#include <atomic>
#include <functional>
#include <memory>
#include <mutex>
#include <thread>
#include <vector>

namespace castcue {
/** Waveform progress display replacing the linear position slider. Peak
    envelopes are computed on a background thread per track; the playhead and
    click-to-seek follow the same conventions as the slider it replaces. */
class WaveformBar : public juce::Component {
public:
    static constexpr int peakBuckets = 1200;

    /** Called with a position in seconds when the user clicks or drags. */
    std::function<void(double seconds)> onSeek;

    WaveformBar() {
        setOpaque(false);
        setBufferedToImage(false);
        formatManager.registerBasicFormats();
    }

    ~WaveformBar() override {
        generation.fetch_add(1, std::memory_order_acq_rel);
        if (loader.joinable())
            loader.join();
    }

    /** Starts a background peak load unless the track is already loaded. */
    void loadTrack(const juce::File& file) {
        {
            const std::lock_guard<std::mutex> lock(peaksMutex);
            if (file == loadedFile && peaksSnapshot != nullptr)
                return;
        }

        generation.fetch_add(1, std::memory_order_acq_rel);
        if (loader.joinable())
            loader.join();

        loadedFile = file;
        {
            const std::lock_guard<std::mutex> lock(peaksMutex);
            peaksSnapshot = nullptr;
        }
        repaint();

        const int gen = generation.load(std::memory_order_acquire);
        loader = std::thread([this, file, gen] { computePeaks(file, gen); });
    }

    /** Clears the waveform when no track is current. */
    void clearTrack() {
        generation.fetch_add(1, std::memory_order_acq_rel);
        if (loader.joinable())
            loader.join();
        loadedFile = juce::File();
        {
            const std::lock_guard<std::mutex> lock(peaksMutex);
            peaksSnapshot = nullptr;
        }
        repaint();
    }

    /** UI timer: updates the playhead. Safe while peaks are still loading. */
    void setPosition(double positionSeconds, double durationSeconds) {
        position = positionSeconds;
        duration = juce::jmax(0.0, durationSeconds);
        repaint();
    }

    void paint(juce::Graphics& g) override {
        const auto bounds = getLocalBounds().toFloat();
        const float midY = bounds.getCentreY();
        const float halfHeight = bounds.getHeight() * 0.5f - 1.0f;

        std::shared_ptr<const Peaks> current;
        {
            const std::lock_guard<std::mutex> lock(peaksMutex);
            current = peaksSnapshot;
        }
        const double playheadFraction =
            duration > 0.0 ? juce::jlimit(0.0, 1.0, position / duration) : 0.0;
        const float playheadX = bounds.getX() + (float)playheadFraction * bounds.getWidth();

        if (current == nullptr || current->high.empty()) {
            g.setColour(theme::barTrack);
            g.fillRect(bounds.getX(), midY - 0.5f, bounds.getWidth(), 1.0f);
            return;
        }

        const int count = (int)current->high.size();
        const float bucketWidth = bounds.getWidth() / (float)count;
        for (int i = 0; i < count; ++i) {
            const float x = bounds.getX() + (float)i * bucketWidth;
            const bool played = x + bucketWidth * 0.5f <= playheadX;
            g.setColour(played ? theme::accent : theme::barTrack);

            const float top = midY - current->high[(size_t)i] * halfHeight;
            const float bottom = midY - current->low[(size_t)i] * halfHeight;
            const float thickness = juce::jmax(1.0f, bottom - top);
            g.fillRect(x, top, juce::jmax(1.0f, bucketWidth - 0.5f), thickness);
        }

        g.setColour(theme::textBright);
        g.fillRect(playheadX - 0.75f, bounds.getY(), 1.5f, bounds.getHeight());
    }

    void mouseDown(const juce::MouseEvent& event) override {
        seeking = true;
        seekFrom(event.position.x);
    }

    void mouseDrag(const juce::MouseEvent& event) override {
        if (seeking)
            seekFrom(event.position.x);
    }

    void mouseUp(const juce::MouseEvent&) override { seeking = false; }

private:
    struct Peaks {
        std::vector<float> low;
        std::vector<float> high;
    };

    void seekFrom(float x) {
        if (duration <= 0.0 || onSeek == nullptr)
            return;
        const float fraction = juce::jlimit(0.0f, 1.0f, x / (float)getWidth());
        onSeek(fraction * duration);
    }

    void computePeaks(const juce::File& file, int expectedGeneration) {
        auto* reader = formatManager.createReaderFor(file);
        if (reader == nullptr)
            return;

        std::vector<float> low(peakBuckets, 0.0f);
        std::vector<float> high(peakBuckets, 0.0f);

        // Publish partial snapshots while reading so long files appear
        // progressively instead of popping in after the full scan.
        auto publishPartial = [&] {
            auto partial = std::make_shared<const Peaks>(Peaks{low, high});
            {
                const std::lock_guard<std::mutex> lock(peaksMutex);
                peaksSnapshot = partial;
            }
            repaint();
        };

        const juce::int64 total = reader->lengthInSamples;
        juce::AudioBuffer<float> chunk(2, 8192);
        juce::int64 readPos = 0;
        int chunksSincePublish = 0;
        while (readPos < total) {
            if (generation.load(std::memory_order_acquire) != expectedGeneration) {
                delete reader;
                return;
            }
            const int samples = (int)juce::jmin<juce::int64>(8192, total - readPos);
            reader->read(&chunk, 0, samples, readPos, true, true);
            for (int s = 0; s < samples; ++s) {
                const size_t bucket = (size_t)((readPos + s) * peakBuckets /
                                               (juce::int64)juce::jmax<juce::int64>(total, 1));
                for (int channel = 0; channel < 2; ++channel) {
                    const float sample = chunk.getSample(channel, s);
                    low[bucket] = juce::jmin(low[bucket], sample);
                    high[bucket] = juce::jmax(high[bucket], sample);
                }
            }
            readPos += samples;
            if (++chunksSincePublish >= 32) {
                chunksSincePublish = 0;
                publishPartial();
            }
        }
        delete reader;

        // Normalize so the loudest point fills the view height.
        float loudest = 0.001f;
        for (int i = 0; i < peakBuckets; ++i)
            loudest = juce::jmax(loudest,
                                 juce::jmax(std::abs(low[(size_t)i]), std::abs(high[(size_t)i])));
        const float scale = 1.0f / loudest;
        for (int i = 0; i < peakBuckets; ++i) {
            low[(size_t)i] *= scale;
            high[(size_t)i] *= scale;
        }

        auto snapshot = std::make_shared<const Peaks>(Peaks{std::move(low), std::move(high)});
        {
            const std::lock_guard<std::mutex> lock(peaksMutex);
            peaksSnapshot = std::move(snapshot);
        }
        repaint();
    }

    juce::AudioFormatManager formatManager;
    juce::File loadedFile;
    std::thread loader;
    std::atomic<int> generation{0};

    /** Guarded snapshot swap: the loader thread publishes a complete Peaks set
        and paint reads it without copying the vectors themselves. */
    std::mutex peaksMutex;
    std::shared_ptr<const Peaks> peaksSnapshot;

    double position = 0.0;
    double duration = 0.0;
    bool seeking = false;
};
} // namespace castcue
