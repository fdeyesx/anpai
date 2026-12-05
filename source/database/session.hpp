#pragma once
#include <iostream>
#include <ctime>
#include "common/vector.hpp"
#include "common/types.hpp"
#include "settings.hpp"

enum SessionType {
	Work, Short_break, Long_break
};

struct Session {
	int minutes = 0;
	SessionType type = SessionType::Work;
	Date date;
	int task_id = 0;

	bool isWork() const {return type == SessionType::Work;}
};

class SessionLog : public Session {
protected:
	Array<Session> sessions;
public:
	SessionLog() = default;
	~SessionLog() = default;
	
	void add(Session& s) {
		sessions.push_back(s);
	}
	
	void clear(){sessions.clear();}
	//Array<Session> filter() {};

	void save() {};
	void load() {};

	int getsize() const { return sessions.getsize(); }
	Session getSession(int index) { return sessions[index]; }

	int totalMinutes() const {
		int sum = 0;
		for(int i =0; i< sessions.getsize();i++){
			if (sessions[i].isWork()) sum += sessions[i].minutes;
		}
		return sum;
	}

	int workCount() const {
		int count = 0;
		for (int i = 0; i < sessions.getsize(); ++i){
			if (sessions[i].isWork()) count++;
		}
		return count;
	}

	bool hasWorkOn(const Date& day) const {
		bool result = false;
		for (int i = 0; i < sessions.getsize() && result==false; ++i){
			if (sessions[i].isWork() && sessions[i].date == day) result = true;
		}
		return result;
	}

	int minutesOn(const Date& day) const {
		int sum = 0;
		for (int i = 0; i < sessions.getsize(); ++i){
			if (sessions[i].isWork() && sessions[i].date == day) sum += sessions[i].minutes;
		}
		return sum;
	}

	friend class FileStorage;
};

enum class TimerState {
	Idle, Work, Break, Paused
};

class PomodoroTimer {
private:
	TimerState state = TimerState::Idle;
	TimerState pausedFrom = TimerState::Idle;

	float remainingSeconds = 0.f;
	float totalSeconds = 0.f;

	int workMinutes = 25;
	int shortBreakMinutes = 5;
	int longBreakMinutes = 15;
	int sessionsBeforeLongBreak = 4;
	int completedWork = 0;

	bool finished = false;
	SessionType finishedType = SessionType::Work;
	int finishedMinutes = 0;

	SessionType breakType = SessionType::Short_break;
	int breakMinutes = 5;

	void beginWork() {
		state = TimerState::Work;
		totalSeconds = static_cast<float>(workMinutes * 60);
		remainingSeconds = totalSeconds;
	}

	void beginBreak() {
		state = TimerState::Break;
		const bool isLong = (completedWork % sessionsBeforeLongBreak == 0);
		const int minutes = isLong ? longBreakMinutes : shortBreakMinutes;

		totalSeconds = static_cast<float>(minutes * 60);
		remainingSeconds = totalSeconds;

		breakType = isLong ? SessionType::Long_break : SessionType::Short_break;
		breakMinutes = minutes;
	}
public:
	PomodoroTimer() = default;
	~PomodoroTimer() {}

	void applySettings(const Settings& settings){
		workMinutes = settings.workMin;
		shortBreakMinutes = settings.shortBreakMin;
		longBreakMinutes = settings.longBreakMin;
		sessionsBeforeLongBreak = settings.sessionsBeforeLongBreak;
	}

	TimerState getState() const { return state; }

	bool isRunning() const { 
		return state == TimerState::Work || state == TimerState::Break; 
	}

	int completedWorkSessions() const { return completedWork; }

	float progress() {
		if(totalSeconds <= 0.f) return 0.f;
		float done = (totalSeconds - remainingSeconds) / totalSeconds;
		if (done < 0.f) return 0.f;
		if (done > 1.f) return 1.f;
		return done;
	}

	int remainingTotalSeconds() const { return static_cast<int>(remainingSeconds + 0.5f); }
	
	std::string clock(){
		int total = remainingTotalSeconds();
		int minutes = total / 60;
		int seconds = total % 60;

		std::string result;
		if (minutes < 10) result += "0";
		result += std::to_string(minutes) + ":";
		if (seconds < 10) result += "0";
		result += std::to_string(seconds);
		return result;
	}

	void start() {
		if (state == TimerState::Work || state == TimerState::Break) return;
		if (state == TimerState::Paused) { 
			state = pausedFrom; 
			return; 
		}

		beginWork();
	}

	void pause() {
		if (state != TimerState::Work && state != TimerState::Break) return;
		pausedFrom = state;
		state = TimerState::Paused;
	}

	void reset() {
		state = TimerState::Idle;
		remainingSeconds = 0.f;
		totalSeconds = 0.f;
		completedWork = 0;
		finished = false;
	}

	bool justFinished(SessionType& type, int& minutes) {
		if (!finished) return false;
		type = finishedType;
		minutes = finishedMinutes;
		finished = false;
		return true;
	}

	void tick(float dt){
		if (state != TimerState::Work && state != TimerState::Break) return;
		if (dt < 0.f) dt = 0.f;
		if (dt > 1.f) dt = 1.f;

		remainingSeconds -= dt;
		if (remainingSeconds > 0.f) return;
		remainingSeconds = 0.f;

		if (state == TimerState::Work) {
			completedWork++;
			finished = true;
			finishedType = SessionType::Work;
			finishedMinutes = workMinutes;
			beginBreak();
		}
		else {
			finished = true;
			finishedType = breakType;
			finishedMinutes = breakMinutes;
			state = TimerState::Idle;
			totalSeconds = 0.f;
		}

	}
};