#include <ios>
#include <iostream>
#include <fstream>
#include <cmath>
#include <vector>
#include <cstdint>
#include <stdexcept>

// user input
const int resolution = 32;
const std::string userFileName = "SineWaves.wav";
const double PI = 3.14159265358979;

// RIFF chunk descriptor
const std::string chunkId = "RIFF";
const std::string chunkSize = "----";
const std::string format = "WAVE";

// fmt sub-chunk (format)
const std::string subchunk1Id = "fmt ";
const int subchunk1Size = 16;
const int audioFormat = 1;
const int numChannels = 1;
const int sampleRate = 48000;
const int byteRate = sampleRate * numChannels * resolution/8;
const int blockAlign =  numChannels * resolution/8;
const int bitsPerSample = resolution;

// data subchunk
const std::string subchunk2Id = "data";
const std::string subchunk2Size = "----";

// generate a sine wave at the beginning of "time" in seconds for the length of "duration" in seconds
void sineWaveWriter(float amplitude, float frequency, float time, float duration,
                    std::streampos dataStartingPtr, std::iostream& file){
    // offset the data pointer, to write after a certain length into data 
    std::streamoff bytesPerFrame = numChannels * (bitsPerSample / 8); //every frame of sound data has this many bytes
    std::streamoff timeOffset = static_cast<std::streamoff>(time * sampleRate); // this many frames are within the time
    std::streampos writePos = dataStartingPtr + bytesPerFrame * timeOffset;
    file.seekp(writePos);
    
    // write sine wave calculation into the data chunk
    std::vector<int32_t> buffer(sampleRate*numChannels);
    int i = 0; // track the buffer location
    for (int n = 0; n < static_cast<int>(static_cast<float>(sampleRate) * duration); ++n){
        double raw = amplitude * std::sin(2 * PI * frequency * n / sampleRate);
        raw +=  amplitude * std::sin(2 * PI * frequency * 2 / 3 * n / sampleRate);
        raw +=  amplitude * std::sin(2 * PI * frequency * 0.5 * n / sampleRate);

        // write the buffer every second to the dataChunk
        for (int ch = 0; ch < numChannels; ++ch){
            buffer[i++] = static_cast<int32_t>(raw * INT32_MAX);
        }
        if (i == static_cast<int>(buffer.size())){
            file.write(reinterpret_cast<const char*>(buffer.data()), buffer.size() * sizeof(int32_t));
            i = 0;
        }
    }
    // write the unfinished seconds, I think it should cut off the random data at the end, not sure tho
    if (i > 0){file.write(reinterpret_cast<const char*>(buffer.data()), i * sizeof(int32_t));}
}

void intByteCaster(std::ostream& file, int intValues, int byteSize){
    file.write(reinterpret_cast<const char*>(&intValues), byteSize);
}

// writes the size of the data chunk to the two nessecary positions
void dataSizeWriter(std::ostream& file, std::streampos dataStartPos, std::streampos dataEndPos){
    uint32_t calcChunkSize = static_cast<uint32_t>(dataEndPos - std::streamoff(8));
    uint32_t calcSubChunk2Size = static_cast<uint32_t>(dataEndPos - dataStartPos);
    file.seekp(4);
    intByteCaster(file, calcChunkSize, 4);
    file.seekp(40);
    intByteCaster(file, calcSubChunk2Size, 4);
}

std::fstream initWave(const std::string& fileName){
    std::fstream file;
    file.open(fileName, std::ios::binary | std::ios::in | std::ios::out | std::ios::trunc);
    if (!file.is_open()){
        throw std::runtime_error("Couldnt create output file, check if file is locked!\n");
    } else {
        std::cout << "Header will be written into " << fileName << "\n";
    }
    // feed the riff chunk
    file << chunkId << chunkSize;
    // feed the fmt sub chunk
    file << format << subchunk1Id;
    // feed all the integers to the byteSizeCaster
    intByteCaster(file, subchunk1Size, 4);
    intByteCaster(file, audioFormat, 2);
    intByteCaster(file, numChannels, 2);
    intByteCaster(file, sampleRate, 4);
    intByteCaster(file, byteRate, 4);
    intByteCaster(file, blockAlign, 2);
    intByteCaster(file, bitsPerSample, 2);
    // feed the data sub chunk
    file << subchunk2Id << subchunk2Size;
  return file;  
};

int main(){
    std::cout << "hello you are genereating a file\n";
    std::fstream file = initWave(userFileName);
    const std::streampos preDataPos = file.tellp();

    // place a 3 second sineWave at the beginning of the wave file
    sineWaveWriter(0.3f, 420.0f, 0.0f, 1, preDataPos, file);
    sineWaveWriter(0.3f, 840.0f, 0.0f, 1, preDataPos, file);
    sineWaveWriter(0.3f, 1260.0f, 0.0f, 1, preDataPos, file);
    sineWaveWriter(0.2f, 1410.0f, 0.0f, 1, preDataPos, file);

    file.seekp(0, std::ios::end);
    const std::streampos postDataPos = file.tellp();
    
    dataSizeWriter(file, preDataPos, postDataPos);
}

