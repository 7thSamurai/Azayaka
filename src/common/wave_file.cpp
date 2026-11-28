// SPDX-FileCopyrightText: 2020-2026 Zachary Collins
//
// SPDX-License-Identifier: MIT

#include "common/wave_file.hpp"
#include "common/logger.hpp"

WaveFile::WaveFile() {
    num_of_samples = 0;
}

WaveFile::~WaveFile() {
    close();
}

int WaveFile::open(const std::string &file_path, unsigned int rate) {
    if (!file.open(file_path, BinaryFile::Mode_Write)) {
        LOG_ERROR("Unable to open wave-file");
        return -1;
    }
    else
        LOG_DEBUG("Opened wave-file");

    // Write the header info
    write4("RIFF");           // Riff
    file.write32(0x00000000); // File size(Filled in later)
    write4("WAVE");           // File-type
    write4("fmt ");           // Format marker
    file.write32(0x00000010); // Format size
    file.write16(0x0001);     // Format(PCM)
    file.write16(0x0002);     // Number of channels
    file.write32(rate);       // Sample rate
    file.write32(rate*2*2);   // Bytes per second
    file.write16(0x0004);     // Bytes per sample
    file.write16(0x0010);     // Bits per sample
    write4("data");           // Data marker
    file.write32(0x00000000); // Data size(Filled in later)

    num_of_samples = 0;

    return 0;
}

void WaveFile::close() {
    if (!file.is_open())
        return;

    // File size
    file.seek(4, BinaryFile::Pos_Beg);
    file.write32(num_of_samples*4 + 36); // 44 - 8 = 36

    // Data size
    file.seek(40, BinaryFile::Pos_Beg);
    file.write32(num_of_samples*4);

    file.close();

    LOG_DEBUG("Opened wave-file");
}

void WaveFile::write_sample(s16 left, s16 right) {
    // Write the sample
    file.write16(left);
    file.write16(right);

    num_of_samples++;
}

void WaveFile::write4(const char *str) {
    file.write(str, 4);
}
