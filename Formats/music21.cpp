#include "music21.h"
#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include <cstdio>
#include <cmath>

Cmusic21Player::Cmusic21Player(Copl* newopl)
    : CPlayer(newopl), current_event_index(0), time_to_next_event(0) {}

Cmusic21Player::~Cmusic21Player() {}

bool Cmusic21Player::load(const std::string& filename, const CFileProvider& fp) {
    std::string command = "python3 ../tools/m21_to_raw.py \"" + filename + "\"";
    FILE* pipe = popen(command.c_str(), "r");
    if (!pipe) {
        std::cerr << "Failed to run command: " << command << std::endl;
        return false;
    }

    char buffer[128];
    std::string result = "";
    while (fgets(buffer, sizeof(buffer), pipe) != NULL) {
        result += buffer;
    }

    pclose(pipe);

    std::stringstream ss(result);
    std::string line;

    while (std::getline(ss, line)) {
        std::stringstream line_ss(line);
        std::string segment;
        std::vector<std::string> seglist;

        while(std::getline(line_ss, segment, ',')) {
            seglist.push_back(segment);
        }

        if (seglist.empty()) continue;

        Event event;
        if (seglist[0] == "NOTE" || seglist[0] == "CHORD") {
            if (seglist.size() < 3) continue;
            event.type = 1; // Note
            try {
                event.pitch = std::stoi(seglist[1]);
                event.duration = std::stof(seglist[2]);
            } catch (const std::invalid_argument& ia) {
                continue; // or handle error
            } catch (const std::out_of_range& oor) {
                continue; // or handle error
            }
        } else if (seglist[0] == "REST") {
            if (seglist.size() < 2) continue;
            event.type = 0; // Rest
            event.pitch = 0;
            try {
                event.duration = std::stof(seglist[1]);
            } catch (const std::invalid_argument& ia) {
                continue; // or handle error
            } catch (const std::out_of_range& oor) {
                continue; // or handle error
            }
        } else {
            continue;
        }
        events.push_back(event);
    }

    return !events.empty();
}

// A simple mapping from MIDI note to OPL frequency
void midi_to_opl(int midi_note, unsigned& block, unsigned& fnum) {
    if (midi_note <= 0) {
        block = 0;
        fnum = 0;
        return;
    }
    double freq = 440.0 * pow(2.0, (midi_note - 69.0) / 12.0);
    double f_interval = 49716.0 / (1 << (7 - 1)); // OPL2 clock / 72 / (2^(7-1))
    double f_num_float = freq / f_interval;

    block = 0;
    while (f_num_float > 1023.0 && block < 7) {
        f_num_float /= 2.0;
        block++;
    }
    fnum = static_cast<unsigned>(f_num_float);
}


bool Cmusic21Player::update() {
    if (current_event_index >= events.size()) {
        return false; // End of song
    }

    if (time_to_next_event > 0) {
        time_to_next_event--;
        return true;
    }

    // Turn off previous note
    opl->write(0xB0, 0x00); // Key-off

    const Event& event = events[current_event_index];

    if (event.type == 1) { // Note
        unsigned block, fnum;
        midi_to_opl(event.pitch, block, fnum);

        // A very simple instrument (sine wave)
        opl->write(0x20, 0x01); // Modulator: Am, Vib, EG, KSR, Mult=1
        opl->write(0x40, 0x10); // Modulator: KSL, TL
        opl->write(0x60, 0xF0); // Modulator: Attack/Decay
        opl->write(0x80, 0x77); // Modulator: Sustain/Release
        opl->write(0xE0, 0x00); // Modulator: Waveform

        opl->write(0x23, 0x01); // Carrier: Am, Vib, EG, KSR, Mult=1
        opl->write(0x43, 0x00); // Carrier: KSL, TL
        opl->write(0x63, 0xF0); // Carrier: Attack/Decay
        opl->write(0x83, 0x77); // Carrier: Sustain/Release
        opl->write(0xE3, 0x00); // Carrier: Waveform

        // Set frequency
        opl->write(0xA0, fnum & 0xFF);
        opl->write(0xB0, (fnum >> 8) | (block << 2) | 0x20); // Key-on
    }

    time_to_next_event = event.duration * 20; // duration in quarter notes, 20 ticks per quarter
    current_event_index++;

    return true;
}

void Cmusic21Player::rewind(int subsong) {
    current_event_index = 0;
    time_to_next_event = 0;
    opl->init();
}

float Cmusic21Player::getrefresh() {
    return 100.0f; // A default value, can be adjusted
}