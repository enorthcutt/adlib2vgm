#pragma once

#include "player.h"
#include <vector>
#include <string>

class Cmusic21Player : public CPlayer {
public:
    Cmusic21Player(Copl* newopl);
    ~Cmusic21Player();

    bool load(const std::string& filename, const CFileProvider& fp) override;
    bool update() override;
    void rewind(int subsong) override;
    float getrefresh() override;
    std::string gettype() override { return "music21"; }

private:
    struct Event {
        int type; // 0 for rest, 1 for note
        int pitch;
        float duration;
    };

    std::vector<Event> events;
    size_t current_event_index;
    float time_to_next_event;
};