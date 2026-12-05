#pragma once
#include <iostream>
#include "tasks_service.hpp"
#include "database/session.hpp"
#include "database/stats.hpp"

class SessionService{
private:
    Database& db;
	PomodoroTimer timer;
	int currentTaskId = 0;
public:
    SessionService(Database& database) : db(database) {
		timer.applySettings(db.settings);
	}

    PomodoroTimer& getTimer() {return timer;}
    void setTaskId(int id) { currentTaskId = id; }
	int getTaskId() const { return currentTaskId; }

    void start() { timer.start(); }
	void pause() { timer.pause(); }
	void reset() { timer.reset(); }

    void update(float dt){
        timer.tick(dt);

        SessionType type;
        int minutes = 0;
        if(!timer.justFinished(type,minutes)) return;

        Session session;
		session.task_id = currentTaskId;
		session.minutes = minutes;
		session.type = type;
		session.date = todayDate();

        db.sessions.add(session);

		try {
			db.saveAll();
		}
		catch (const errors& e) {
			std::cout << "saving session: " << e.msg() << "\n";
		}
    }
};
