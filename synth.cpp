#include <iostream>
#include <vector>
#include <cmath>
#include <fstream>
#include <string>
#include <cstdlib>

struct WAVHeader {
    char riff[4] = {'R', 'I', 'F', 'F'};
    uint32_t fileSize;
    char wave[4] = {'W', 'A', 'V', 'E'};
    char fmt[4] = {'f', 'm', 't', ' '};
    uint32_t fmtSize = 16;
    uint16_t audioFormat = 1; // PCM
    uint16_t channels = 1;
    uint32_t sampleRate;
    uint32_t byteRate;
    uint16_t blockAlign;
    uint16_t bitsPerSample = 16;
    char data[4] = {'d', 'a', 't', 'a'};
    uint32_t dataSize;
};

class WavetableOscillator {
public:
    WavetableOscillator(std::vector<float> table, double sampleRate)
        : table_(std::move(table)), sampleRate_(sampleRate) {
        tableSize_ = table_.size();
    }

    void setFrequency(double freq) {
        phaseInc_ = freq * tableSize_ / sampleRate_;
    }

    float process() {
        int i0 = static_cast<int>(phase_);
        int i1 = (i0 + 1) % tableSize_;
        float frac = phase_ - i0;

        float sample = table_[i0] + frac * (table_[i1] - table_[i0]);

        phase_ += phaseInc_;
        if (phase_ >= tableSize_) phase_ -= tableSize_;

        return sample;
    }

private:
    std::vector<float> table_;
    size_t tableSize_;
    double sampleRate_;
    double phase_ = 0.0;
    double phaseInc_ = 0.0;
};

std::vector<float> generateSineTable(size_t size) {
    std::vector<float> table(size);
    for (size_t i = 0; i < size; ++i) {
        table[i] = std::cos(2.0 * M_PI * i / size);
    }
    return table;
}

std::vector<float> generateSawTable(size_t size){
    std::vector<float> table(size);
    for(size_t i = 0; i < size; ++i){
        table[i] = 2.0f * (static_cast<float>(i) / size) - 1.0f;
    }
    return table;
}

std::vector<float> generateSquareTable(size_t size) {
    std::vector<float> table(size);
    for (size_t i = 0; i < size; ++i) {
        table[i] = i < size / 2 ? 1.0f : -1.0f;
    }
    return table;
}

std::vector<float> generateTriangleTable(size_t size) {
    std::vector<float> table(size);
    for (size_t i = 0; i < size; ++i) {
        float phase = static_cast<float>(i) / size;
        table[i] = 4.0f * std::abs(phase - 0.5f) - 1.0f;
    }
    return table;
}

std::vector<float> generateWaveTable(const std::string& waveform, size_t size) {
    if (waveform == "sine") return generateSineTable(size);
    if (waveform == "saw") return generateSawTable(size);
    if (waveform == "square") return generateSquareTable(size);
    if (waveform == "triangle") return generateTriangleTable(size);

    std::cerr << "bad wave: " << waveform << "\n";
    std::cerr << "try sine/saw/square/triangle\n";
    std::exit(1);
}

void saveWAV(const std::string& filename, const std::vector<int16_t>& samples, uint32_t sampleRate) {
    WAVHeader header;
    header.sampleRate = sampleRate;
    header.byteRate = sampleRate * 1 * 2;
    header.blockAlign = 1 * 2;
    header.dataSize = samples.size() * 2;
    header.fileSize = 36 + header.dataSize;

    std::ofstream file(filename, std::ios::binary);
    file.write(reinterpret_cast<char*>(&header), sizeof(WAVHeader));
    file.write(reinterpret_cast<const char*>(samples.data()), samples.size() * 2);
    file.close();
    std::cout << "wrote " << filename << "\n";
}

int main(int argc, char* argv[]) {
    const double sampleRate = 44100.0;
    const size_t tableSize = 256;
    const double duration = 2.0; // 2 секунды
    const double frequency = 440.0; // A4 нота
    const std::string waveform = argc > 1 ? argv[1] : "sine";
    const std::string outputFilename = waveform + ".wav";

    auto table = generateWaveTable(waveform, tableSize);

    WavetableOscillator osc(table, sampleRate);
    osc.setFrequency(frequency);

    size_t numSamples = static_cast<size_t>(sampleRate * duration);
    std::vector<int16_t> samples(numSamples);

    for (size_t i = 0; i < numSamples; ++i) {
        float sample = osc.process();
        samples[i] = static_cast<int16_t>(sample * 32767.0 * 0.8);
    }

    saveWAV(outputFilename, samples, static_cast<uint32_t>(sampleRate));

    return 0;
}
