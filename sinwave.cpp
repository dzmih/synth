#include <iostream>
#include <vector>
#include <cmath>
#include <fstream>
#include <iomanip>

// Структура для сохранения WAV файла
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
        // линейная интерполяция между соседними отсчётами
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

// Функция для генерации синусоидальной таблицы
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

// Функция для сохранения WAV файла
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
    std::cout << "Файл сохранён: " << filename << std::endl;
}

int main() {
    const double sampleRate = 44100.0;
    const size_t tableSize = 256;
    const double duration = 2.0; // 2 секунды
    const double frequency = 440.0; // A4 нота

    // Генерируем синусоидальную таблицу
    auto table = generateSawTable(tableSize);

    // Создаём осциллятор
    WavetableOscillator osc(table, sampleRate);
    osc.setFrequency(frequency);

    // Генерируем аудио сэмплы
    size_t numSamples = static_cast<size_t>(sampleRate * duration);
    std::vector<int16_t> samples(numSamples);

    for (size_t i = 0; i < numSamples; ++i) {
        float sample = osc.process();
        // Конвертируем в int16 (-32768 до 32767)
        samples[i] = static_cast<int16_t>(sample * 32767.0 * 0.8); // 0.8 для защиты от перегруза
    }

    // Сохраняем в WAV файл
    saveWAV("sawwave.wav", samples, static_cast<uint32_t>(sampleRate));

    std::cout << "Готово! Проиграйте output.wav" << std::endl;
    return 0;
}