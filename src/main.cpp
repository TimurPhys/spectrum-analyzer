#define DR_WAV_IMPLEMENTATION
#include <iostream>
#include <vector>
#include <cstdint>
#include <algorithm>
#include <fstream>
using namespace std;

extern "C" {
    #include "../libs/kiss_fft.h"
    #include "../libs/dr_wav.h"
}

#define FFT_SIZE 1024


int main() {
    const char* filename = "C:\\Users\\LVG1614\\Documents\\Timurs_Scepanovs_12.b\\spectrum_analyzer\\src\\example.wav";;

    drwav wav;
    if(!drwav_init_file(&wav, filename, nullptr)) {
        cerr << "Не удалось открыть файл\n";
        return -1;
    }

    uint64_t framesToRead = std::min<uint64_t>(wav.totalPCMFrameCount, FFT_SIZE);

    vector<float> samples(wav.totalPCMFrameCount*wav.channels);
    drwav_read_pcm_frames_f32(&wav, wav.totalPCMFrameCount, samples.data());

    cout << "Файл прочитан:\n";
    cout << "Частота дискретизации: " << wav.sampleRate << "\n";
    cout << "Каналов: " << wav.channels << "\n";
    cout << "Количество сэмплов: " << samples.size() << "\n";

    // Создаем массив, где внутри структура kiss_fft_cpx, держащая в себе амплитуду и частоту каждого чанка
    std::vector<kiss_fft_cpx> in(FFT_SIZE);
    for (size_t i = 0; i < FFT_SIZE; ++i) {
        if (i < framesToRead) {
            // Если аудио стерео — возьмём только первый канал
            in[i].r = samples[i * wav.channels];
        } else {
            // Дополняем нулями, если сэмплов меньше FFT_SIZE
            in[i].r = 0;
        }
        in[i].i = 0; // мнимая часть = 0
    }

    // Выделяем память и выполняем FFT
    kiss_fft_cfg cfg = kiss_fft_alloc(FFT_SIZE, 0, nullptr, nullptr);
    std::vector<kiss_fft_cpx> out(FFT_SIZE);
    kiss_fft(cfg, in.data(), out.data());
    free(cfg);

    // Выводим амплитуды первых 10 частот
    for (int i = 0; i < 10; ++i) {
        float mag = sqrt(out[i].r * out[i].r + out[i].i * out[i].i);
        cout << "Частота " << i << ": " << mag << endl;
    }

    std:ofstream outFile("C:\\Users\\LVG1614\\Documents\\Timurs_Scepanovs_12.b\\spectrum_analyzer\\src\\spectrum.csv");
    if (outFile.is_open()) {
        for (int i = 0; i < FFT_SIZE / 2; i++) { // Спектр симметричен
            float mag = std::sqrt(out[i].r * out[i].r + out[i].i * out[i].i);
            outFile << i << ";" << mag << "\n";  // частотный индекс, амплитуда
        }
        outFile.close();
        std::cout << "Спектр сохранён в файл spectrum.csv\n";
    } else {
        cerr << "Не удалось открыть файл для записи \n";
    }


    drwav_uninit(&wav);

    return 0;
}