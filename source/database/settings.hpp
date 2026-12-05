#pragma once
#include <string>
#include "common/errors.hpp"

class Settings {
public:
    int workMin = 25;
    int shortBreakMin = 5;
    int longBreakMin = 15;
    int sessionsBeforeLongBreak = 4;
    float volume = 60.f;
    int fontId = 0;
    std::string background = "bg1";
    
    void setWorkMinutes(int value) {
		if (value < 1 || value > 180) throw InvalidDuration();
		workMin = value;
	}
	void setShortBreakMinutes(int value) {
		if (value < 1 || value > 60) throw InvalidDuration();
		shortBreakMin = value;
	}
	void setLongBreakMinutes(int value) {
		if (value < 1 || value > 120) throw InvalidDuration();
		longBreakMin = value;
	}
	void setVolume(int value) {
		if (value < 0 || value > 100) throw InvalidVolume();
		volume = value;
	}
};
